// The draw path.
//
// drawing.cpp reconstructs the object model and the two shader compiles; it never
// talked to a device. This file is the other half: it owns the pipeline state,
// turns each registry object into triangles, uploads them once per frame, and
// issues the draw.
//
// Where the pieces come from: the vertex shader is the object program compiled at
// 0x18025D4C0 (vs_5_0, POSITION float2 / COLOR float4 / TEXCOORD0 float2, 32-byte
// stride), and the projection is the orthographic transform the overlay uses --
// pixel space with the origin at the top left. State is chosen for an overlay:
// no depth, no culling, straight alpha.
#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>

namespace potassium::render {
namespace {

// A circle with more than this many segments costs more than it shows at the
// sizes an overlay draws, and a script can ask for any number it likes.
constexpr int kMaxSegments = 128;
constexpr int kMinSegments = 3;

// Floor on the line width: a zero-width quad is invisible and a negative one
// inverts the winding, and scripts do pass both.
constexpr float kMinThickness = 1.0f;

struct Mat4 {
    float m[16] = {};
};

// Pixel space, origin top left, for mul(float4(pos, 0, 1), mvp) in the shader.
//
// HLSL packs cbuffer matrices column-major unless the source opts into
// row_major, so the array below is the *column-major* form of
//
//     [ 2/w    0     0   -1 ]
//     [  0   -2/h    0    1 ]
//     [  0     0   1/d    0 ]
//     [  0     0     0    1 ]
//
// which is the row-vector transform that maps (0,0) to the top-left corner and
// (w,h) to the bottom-right. Written row-major instead, every vertex collapses
// onto one corner and the frame comes out empty.
Mat4 orthographic(float width, float height, float depth) {
    Mat4 out;
    const float w = width > 0.0f ? width : 1.0f;
    const float h = height > 0.0f ? height : 1.0f;
    out.m[0]  = 2.0f / w;
    out.m[3]  = -1.0f;
    out.m[5]  = -2.0f / h;
    out.m[7]  = 1.0f;
    out.m[10] = 1.0f / (depth > 0.0f ? depth : 1.0f);
    out.m[15] = 1.0f;
    return out;
}

FrameRenderer::Vertex vertex(float x, float y, Color4 c) {
    return FrameRenderer::Vertex{x, y, c.r, c.g, c.b, c.a, 0.0f, 0.0f};
}

FrameRenderer::Vertex textured(float x, float y, float u, float v, Color4 c) {
    return FrameRenderer::Vertex{x, y, c.r, c.g, c.b, c.a, u, v};
}

void push_textured_quad(std::vector<FrameRenderer::Vertex>& out, float x0, float y0, float x1,
                        float y1, float u0, float v0, float u1, float v1, Color4 color) {
    out.push_back(textured(x0, y0, u0, v0, color));
    out.push_back(textured(x1, y0, u1, v0, color));
    out.push_back(textured(x1, y1, u1, v1, color));
    out.push_back(textured(x0, y0, u0, v0, color));
    out.push_back(textured(x1, y1, u1, v1, color));
    out.push_back(textured(x0, y1, u0, v1, color));
}

// Glyph quads come out of the atlas cell by cell. The atlas is baked at one size
// and scaled here, so a script asking for anything from 8 to 200 draws the same
// texture with a different pen scale.
void push_text(std::vector<FrameRenderer::Vertex>& out, const GlyphAtlas& atlas,
               const std::string& text, Vec2 position, float size, bool centered,
               Color4 color) {
    const float scale = size > 0.0f ? size / atlas.base_size() : 1.0f;
    const float line = atlas.line_height() * scale;
    float pen = position.x;
    if (centered) pen -= atlas.measure(text, size) * 0.5f;

    for (const char glyph : text) {
        const GlyphAtlas::Glyph& cell = atlas.glyph(glyph);
        if (cell.advance <= 0.0f) continue;
        push_textured_quad(out, pen, position.y, pen + cell.advance * scale,

                           position.y + line, cell.u0, cell.v0, cell.u1, cell.v1, color);
        pen += cell.advance * scale;
    }
}

void push_triangle(std::vector<FrameRenderer::Vertex>& out, float ax, float ay, float bx,
                   float by, float cx, float cy, Color4 color) {
    out.push_back(vertex(ax, ay, color));
    out.push_back(vertex(bx, by, color));
    out.push_back(vertex(cx, cy, color));
}

void push_quad(std::vector<FrameRenderer::Vertex>& out, float x0, float y0, float x1,
               float y1, float x2, float y2, float x3, float y3, Color4 color) {
    push_triangle(out, x0, y0, x1, y1, x2, y2, color);
    push_triangle(out, x0, y0, x2, y2, x3, y3, color);
}

// A segment as a quad, expanded by half the thickness on each side. The
// normal is perpendicular to the run, so the width is constant along it.
void push_line(std::vector<FrameRenderer::Vertex>& out, Vec2 a, Vec2 b, float thickness,
               Color4 color) {
    const float half = (std::max)(thickness, kMinThickness) * 0.5f;
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 0.0f) return;
    dx /= length;
    dy /= length;
    const float nx = -dy * half;
    const float ny = dx * half;
    push_quad(out, a.x + nx, a.y + ny, b.x + nx, b.y + ny, b.x - nx, b.y - ny, a.x - nx,
              a.y - ny, color);
}

void push_filled_circle(std::vector<FrameRenderer::Vertex>& out, Vec2 centre, float radius,
                        int segments, Color4 color) {
    if (radius <= 0.0f) return;
    const int count = std::clamp(segments, kMinSegments, kMaxSegments);
    const float step = 6.283185307179586f / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);
        push_triangle(out, centre.x, centre.y, centre.x + std::cos(a0) * radius,
                      centre.y + std::sin(a0) * radius, centre.x + std::cos(a1) * radius,
                      centre.y + std::sin(a1) * radius, color);
    }
}

void push_circle_outline(std::vector<FrameRenderer::Vertex>& out, Vec2 centre, float radius,
                         int segments, float thickness, Color4 color) {
    if (radius <= 0.0f) return;
    const int count = std::clamp(segments, kMinSegments, kMaxSegments);
    const float step = 6.283185307179586f / static_cast<float>(count);
    const float half = (std::max)(thickness, kMinThickness) * 0.5f;
    const float inner = (std::max)(radius - half, 0.0f);
    const float outer = radius + half;
    for (int i = 0; i < count; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        push_quad(out, centre.x + c0 * inner, centre.y + s0 * inner,
                  centre.x + c0 * outer, centre.y + s0 * outer,
                  centre.x + c1 * outer, centre.y + s1 * outer,
                  centre.x + c1 * inner, centre.y + s1 * inner, color);
    }
}

void push_rect(std::vector<FrameRenderer::Vertex>& out, Vec2 origin, Vec2 size, bool filled,
               float thickness, Color4 color) {
    // Parenthesised: this translation unit is compiled inside a build that pulls in
    // windows.h without NOMINMAX, and the min/max macros would eat the call.
    const float x0 = (std::min)(origin.x, origin.x + size.x);
    const float y0 = (std::min)(origin.y, origin.y + size.y);
    const float x1 = (std::max)(origin.x, origin.x + size.x);
    const float y1 = (std::max)(origin.y, origin.y + size.y);
    if (x1 - x0 <= 0.0f || y1 - y0 <= 0.0f) return;

    if (filled) {
        push_quad(out, x0, y0, x1, y0, x1, y1, x0, y1, color);
        return;
    }
    const Vec2 a{x0, y0}, b{x1, y0}, c{x1, y1}, d{x0, y1};
    push_line(out, a, b, thickness, color);
    push_line(out, b, c, thickness, color);
    push_line(out, c, d, thickness, color);
    push_line(out, d, a, thickness, color);
}

struct EmitContext {
    std::vector<FrameRenderer::Vertex>& out;
    const GlyphAtlas&                   atlas;
    ImageCache&                         images;
    ID3D11Device*                       device = nullptr;
    ID3D11ShaderResourceView*           white = nullptr;
    ID3D11ShaderResourceView*           texture = nullptr;  // out: which texture the run needs
    std::size_t*                        text_count = nullptr;
    std::size_t*                        image_count = nullptr;
};

// One object to triangles. Returns false when the object produced no geometry,
// which now includes a TextType with an empty string rather than a whole family.
bool emit_object(DrawingAPI::BaseType* object, EmitContext& emit) {
    if (object == nullptr) return false;
    std::vector<FrameRenderer::Vertex>& out = emit.out;
    emit.texture = emit.white;
    const Color4 color = object->color();
    const float thickness = object->thickness();

    if (auto* line = dynamic_cast<DrawingAPI::LineType*>(object)) {
        push_line(out, line->from, line->to, thickness, color);
        return true;
    }
    if (auto* circle = dynamic_cast<DrawingAPI::CircleType*>(object)) {
        if (circle->filled) {
            push_filled_circle(out, circle->position, circle->radius, circle->segments, color);
        } else {
            push_circle_outline(out, circle->position, circle->radius, circle->segments,
                                thickness, color);
        }
        return true;
    }
    if (auto* square = dynamic_cast<DrawingAPI::SquareType*>(object)) {
        push_rect(out, square->position, square->size, square->filled, thickness, color);
        return true;
    }
    if (auto* quad = dynamic_cast<DrawingAPI::QuadType*>(object)) {
        const Vec4& p = quad->points;
        if (quad->filled) {
            push_quad(out, p.x, p.y, p.z, p.w, p.w, p.z, p.y, p.x, color);
        } else {
            const Vec2 a{p.x, p.y}, b{p.z, p.y}, c{p.z, p.w}, d{p.x, p.w};
            push_line(out, a, b, thickness, color);
            push_line(out, b, c, thickness, color);
            push_line(out, c, d, thickness, color);
            push_line(out, d, a, thickness, color);
        }
        return true;
    }
    if (auto* tri = dynamic_cast<DrawingAPI::TriangleType*>(object)) {
        if (tri->filled) {
            push_triangle(out, tri->a.x, tri->a.y, tri->b.x, tri->b.y, tri->c.x, tri->c.y,
                          color);
        } else {
            push_line(out, tri->a, tri->b, thickness, color);
            push_line(out, tri->b, tri->c, thickness, color);
            push_line(out, tri->c, tri->a, thickness, color);
        }
        return true;
    }
    if (auto* text = dynamic_cast<DrawingAPI::TextType*>(object)) {
        if (text->text.empty() || !emit.atlas.ready()) return false;
        emit.texture = emit.atlas.view();
        if (emit.text_count != nullptr) *emit.text_count += 1;

        // Shadow and outline are drawn as offset copies underneath, which is
        // how the original overlay produced them -- there is no second program.
        const float scale = text->size / emit.atlas.base_size();
        if (text->shadow) {
            Color4 shadow{0.0f, 0.0f, 0.0f, color.a};
            push_text(out, emit.atlas, text->text,
                      Vec2{text->position.x + scale, text->position.y + scale}, text->size,
                      text->center, shadow);
        }
        if (text->outline) {
            const float step = (std::max)(1.0f, scale);
            const Vec2 offsets[4] = {{-step, 0.0f}, {step, 0.0f}, {0.0f, -step}, {0.0f, step}};
            for (const Vec2& offset : offsets) {
                push_text(out, emit.atlas, text->text,
                          Vec2{text->position.x + offset.x, text->position.y + offset.y},
                          text->size, text->center, text->outline_color);
            }
        }
        push_text(out, emit.atlas, text->text, text->position, text->size, text->center, color);
        return true;
    }
    if (auto* image = dynamic_cast<DrawingAPI::ImageType*>(object)) {
        if (image->data.empty() || image->size.x == 0.0f || image->size.y == 0.0f) return false;
        std::string decode_error;
        ID3D11ShaderResourceView* texture =
            emit.images.get(emit.device, image->data, decode_error);
        if (texture == nullptr) return false;
        emit.texture = texture;
        if (emit.image_count != nullptr) *emit.image_count += 1;
        push_textured_quad(out, image->position.x, image->position.y,
                           image->position.x + image->size.x,
                           image->position.y + image->size.y, 0.0f, 0.0f, 1.0f, 1.0f,
                           color);
        return true;
    }
    return false;
}

template <typename T>
void safe_release(T*& pointer) {
    if (pointer != nullptr) {
        pointer->Release();
        pointer = nullptr;
    }
}

}  // namespace

FrameRenderer::~FrameRenderer() { shutdown(); }

void FrameRenderer::release_device_objects() {
    runs_.clear();
    images_.release();
    atlas_.release();
    safe_release(vs_);
    safe_release(ps_);
    safe_release(layout_);
    safe_release(vertex_buffer_);
    safe_release(constants_);
    safe_release(white_);
    safe_release(sampler_);
    safe_release(blend_);
    safe_release(raster_);
    safe_release(depth_);
    safe_release(device_);
    capacity_ = 0;
    pipeline_ok_ = false;
}

void FrameRenderer::shutdown() {
    release_device_objects();
    staging_.clear();
    stats_ = Stats{};
}

bool FrameRenderer::build_pipeline(ID3D11Device* device, std::string& error) {
    ShaderPair pair;
    if (!compile_object_shaders(pair, error)) return false;

    struct BlobGuard {
        ID3DBlob* blob;
        ~BlobGuard() {
            if (blob != nullptr) blob->Release();
        }
    } vs_guard{pair.vs}, ps_guard{pair.ps};

    if (pair.vs == nullptr || pair.ps == nullptr) {
        error = "object shaders compiled to nothing";
        return false;
    }

    if (FAILED(device->CreateVertexShader(pair.vs->GetBufferPointer(), pair.vs->GetBufferSize(),
                                          nullptr, &vs_))) {
        error = "CreateVertexShader failed";
        return false;
    }
    if (FAILED(device->CreatePixelShader(pair.ps->GetBufferPointer(), pair.ps->GetBufferSize(),
                                         nullptr, &ps_))) {
        error = "CreatePixelShader failed";
        return false;
    }

    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    if (FAILED(device->CreateInputLayout(elements, ARRAYSIZE(elements),
                                         pair.vs->GetBufferPointer(),
                                         pair.vs->GetBufferSize(), &layout_))) {
        error = "CreateInputLayout failed: the vertex shader signature does not match";
        return false;
    }

    D3D11_BUFFER_DESC constants = {};
    constants.ByteWidth = 96;  // float4x4 mvp + float4 viewport, both padded to 16
    constants.Usage = D3D11_USAGE_DYNAMIC;
    constants.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    constants.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&constants, nullptr, &constants_))) {
        error = "constant buffer creation failed";
        return false;
    }

    // A 1x1 white texel: the pixel shader always samples, and an unbound texture
    // reads as black, which would make every draw silently invisible.
    const uint32_t white_pixel = 0xFFFFFFFFu;
    D3D11_TEXTURE2D_DESC texture = {};
    texture.Width = 1;
    texture.Height = 1;
    texture.MipLevels = 1;
    texture.ArraySize = 1;
    texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texture.SampleDesc.Count = 1;
    texture.Usage = D3D11_USAGE_IMMUTABLE;
    texture.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA pixel = {&white_pixel, 4, 0};

    ID3D11Texture2D* texture_object = nullptr;
    if (FAILED(device->CreateTexture2D(&texture, &pixel, &texture_object))) {
        error = "white texture creation failed";
        return false;
    }
    const HRESULT view = device->CreateShaderResourceView(texture_object, nullptr, &white_);
    texture_object->Release();
    if (FAILED(view)) {
        error = "white texture view creation failed";
        return false;
    }

    D3D11_SAMPLER_DESC sampler = {};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(device->CreateSamplerState(&sampler, &sampler_))) {
        error = "sampler creation failed";
        return false;
    }

    D3D11_BLEND_DESC blend = {};
    blend.RenderTarget[0].BlendEnable = TRUE;
    blend.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(device->CreateBlendState(&blend, &blend_))) {
        error = "blend state creation failed";
        return false;
    }

    // Geometry is emitted in screen space with either winding depending on the
    // shape, so culling is off; an overlay has nothing behind it to occlude, so
    // the depth test is off too.
    D3D11_RASTERIZER_DESC raster = {};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    raster.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&raster, &raster_))) {
        error = "rasterizer state creation failed";
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC depth = {};
    depth.DepthEnable = FALSE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    depth.StencilEnable = FALSE;
    if (FAILED(device->CreateDepthStencilState(&depth, &depth_))) {
        error = "depth state creation failed";
        return false;
    }

    pipeline_ok_ = true;
    error.clear();
    return true;
}

bool FrameRenderer::ensure_capacity(ID3D11Device* device, std::size_t vertices) {
    if (vertices <= capacity_ && vertex_buffer_ != nullptr) return true;

    std::size_t wanted = capacity_ != 0 ? capacity_ : 4096;
    while (wanted < vertices) wanted *= 2;

    safe_release(vertex_buffer_);
    capacity_ = 0;

    D3D11_BUFFER_DESC desc = {};
    desc.ByteWidth = static_cast<UINT>(wanted * sizeof(Vertex));
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&desc, nullptr, &vertex_buffer_))) return false;
    capacity_ = wanted;
    return true;
}

bool FrameRenderer::initialize(ID3D11Device* device, std::string& error) {
    if (device == nullptr) {
        error = "no device";
        return false;
    }
    if (device_ == device && pipeline_ok_) return true;

    shutdown();
    device->AddRef();
    device_ = device;

    if (!build_pipeline(device, error)) {
        release_device_objects();
        return false;
    }

    // A missing atlas is not a missing pipeline: shapes still draw, text is
    // counted as skipped. GDI can fail for reasons a D3D11 device cannot.
    std::string atlas_error;
    if (!atlas_.build(device, "Segoe UI", atlas_error)) atlas_.release();
    stats_ = Stats{};
    return true;
}

void FrameRenderer::render(ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                           float width, float height) {
    stats_ = Stats{};
    if (context == nullptr || !pipeline_ok_ || device_ == nullptr) return;

    auto objects = ObjectRegistry::instance().snapshot();
    stats_.objects = objects.size();
    if (objects.empty()) return;

    // Painter's order: the registry hands objects out in creation order, and the
    // only ordering contract the scripting surface has is the z index.
    std::stable_sort(objects.begin(), objects.end(),
                     [](DrawingAPI::BaseType* a, DrawingAPI::BaseType* b) {
                         return a->zindex() < b->zindex();
                     });

    staging_.clear();
    runs_.clear();
    EmitContext emit{staging_, atlas_, images_};
    emit.device = device_;
    emit.white = white_;
    emit.text_count = &stats_.text;
    emit.image_count = &stats_.images;

    for (DrawingAPI::BaseType* object : objects) {
        if (object == nullptr || !object->visible()) continue;
        const std::size_t before = staging_.size();
        if (!emit_object(object, emit) || staging_.size() == before) {
            // A run that started for this object would leave nothing to draw, so
            // the staging cursor is restored before the batch is cut.
            staging_.resize(before);
            stats_.skipped += 1;
            continue;
        }
        stats_.submitted += 1;
        const std::size_t added = staging_.size() - before;
        if (!runs_.empty() && runs_.back().texture == emit.texture) {
            runs_.back().count += added;
        } else {
            runs_.push_back(Run{emit.texture, before, added});
        }
    }
    stats_.vertices = staging_.size();
    if (staging_.empty()) return;

    if (!ensure_capacity(device_, staging_.size())) return;

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(context->Map(vertex_buffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;
    std::copy(staging_.begin(), staging_.end(), static_cast<Vertex*>(mapped.pData));
    context->Unmap(vertex_buffer_, 0);

    const Mat4 projection = orthographic(width, height, 1.0f);
    struct {
        float mvp[16];
        float viewport[4];
    } constants = {};
    for (int i = 0; i < 16; ++i) constants.mvp[i] = projection.m[i];
    constants.viewport[0] = width;
    constants.viewport[1] = height;
    constants.viewport[2] = 1.0f / (width > 0.0f ? width : 1.0f);
    constants.viewport[3] = 1.0f / (height > 0.0f ? height : 1.0f);

    if (FAILED(context->Map(constants_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;
    std::memcpy(mapped.pData, &constants, sizeof constants);
    context->Unmap(constants_, 0);

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;
    context->IASetInputLayout(layout_);
    context->IASetVertexBuffers(0, 1, &vertex_buffer_, &stride, &offset);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(vs_, nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &constants_);
    context->PSSetShader(ps_, nullptr, 0);
    context->PSSetConstantBuffers(0, 1, &constants_);
    context->PSSetSamplers(0, 1, &sampler_);
    context->OMSetBlendState(blend_, nullptr, 0xFFFFFFFFu);
    context->OMSetDepthStencilState(depth_, 0);
    context->RSSetState(raster_);
    if (target != nullptr) context->OMSetRenderTargets(1, &target, nullptr);

    const D3D11_VIEWPORT viewport = {0.0f, 0.0f, width, height, 0.0f, 1.0f};
    context->RSSetViewports(1, &viewport);

    for (const Run& run : runs_) {
        ID3D11ShaderResourceView* texture = run.texture != nullptr ? run.texture : white_;
        context->PSSetShaderResources(0, 1, &texture);
        context->Draw(static_cast<UINT>(run.count), static_cast<UINT>(run.first));
        stats_.draws += 1;
    }
    stats_.draw_issued = !runs_.empty();
}

}  // namespace potassium::render
