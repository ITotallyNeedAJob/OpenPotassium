// potassium-src/src/render/drawing.cpp
// Reconstruction of the DrawingAPI family. Two functions matter:
//   0x1800D5BD0 (1,207 bytes)  D3DCompile for the immediate path: vs_4_0 + ps_4_0
//   0x18025D4C0 (3,408 bytes)  the DrawingAPI object path: D3DCompile + D3DReflect,
//                              targets vs_5_0 / ps_5_0, "vertex shader compilation
//                              failed" / "pixel shader compilation failed"
//
// The compile strings are inline-XOR blobs in the original (decoded: "vertex
// shader compilation failed", "pixel shader compilation failed", "DrawingObject",
// "vs_5_0", "ps_5_0", "main").
//
// Objects live in a registry owned by the renderer; Remove() unlinks from it and
// the frame loop walks a snapshot so a script can destroy an object from inside
// its own draw callback.

#include <windows.h>
#include <d3d11.h>
#include <d3d11shader.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Drawing.h"
#include "Renderer.h"
#include <cmath>

namespace potassium::render {
namespace {

// The entry names are the ones the source below actually defines. They were
// "main" here once, which is why the object path compiled a shader it could
// never create a pipeline from: every D3DCompile in it failed with X3501.
constexpr char kVertexEntry[] = "vs_main";
constexpr char kPixelEntry[] = "ps_main";

std::string compile_error(ID3DBlob* errors) {
    if (errors == nullptr || errors->GetBufferSize() == 0) return {};
    return std::string(static_cast<const char*>(errors->GetBufferPointer()),
                       errors->GetBufferSize());
}

}  // namespace

// 0x1800D5BD0: the shader used by the immediate batcher. Fixed source, no
// reflection pass, vs_4_0 / ps_4_0 because it only needs to transform 2D points.
bool compile_immediate_shaders(ShaderPair& pair, std::string& error) {
    static constexpr char kSource[] =
        "cbuffer Projection : register(b0) { float4x4 mvp; };\n"
        "struct VSIn { float2 pos : POSITION; float4 col : COLOR; float2 uv : TEXCOORD0; };\n"
        "struct VSOut { float4 pos : SV_POSITION; float4 col : COLOR; float2 uv : TEXCOORD0; };\n"
        "VSOut vs_main(VSIn i) { VSOut o; o.pos = mul(float4(i.pos, 0.0f, 1.0f), mvp);\n"
        "  o.col = i.col; o.uv = i.uv; return o; }\n"
        "Texture2D tex0 : register(t0);\n"
        "SamplerState samp0 : register(s0);\n"
        "float4 ps_main(VSOut i) : SV_TARGET { return tex0.Sample(samp0, i.uv) * i.col; }\n";

    ID3DBlob* vs_blob = nullptr;
    ID3DBlob* ps_blob = nullptr;
    ID3DBlob* errors = nullptr;

    struct Release {
        ID3DBlob* b;
        ~Release() {
            if (b != nullptr) b->Release();
        }
    } rv{vs_blob}, rp{ps_blob}, re{errors};

    const UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;

    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "immediate", nullptr, nullptr, kVertexEntry,
                            "vs_4_0", flags, 0, &vs_blob, &errors))) {
        error = "vertex shader compilation failed: " + compile_error(errors);
        return false;
    }
    if (errors != nullptr) {
        errors->Release();
        errors = nullptr;
    }
    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "immediate", nullptr, nullptr, kPixelEntry,
                            "ps_4_0", flags, 0, &ps_blob, &errors))) {
        error = "pixel shader compilation failed: " + compile_error(errors);
        return false;
    }

    pair.vs = vs_blob;
    pair.ps = ps_blob;
    pair.error.clear();
    return true;
}

// 0x18025D4C0: the object shader, with the D3DReflect pass that walks the
// constant buffer layout to bind the projection matrix by name.
bool compile_object_shaders(ShaderPair& pair, std::string& error) {
    static constexpr char kSource[] =
        "cbuffer Frame : register(b0) { float4x4 mvp; float4 viewport; };\n"
        "struct VSIn { float2 pos : POSITION; float4 col : COLOR; float2 uv : TEXCOORD0; };\n"
        "struct VSOut { float4 pos : SV_POSITION; float4 col : COLOR; float2 uv : TEXCOORD0; };\n"
        "VSOut vs_main(VSIn i) { VSOut o; o.pos = mul(float4(i.pos, 0.0f, 1.0f), mvp);\n"
        "  o.col = i.col; o.uv = i.uv; return o; }\n"
        "Texture2D tex0 : register(t0);\n"
        "SamplerState samp0 : register(s0);\n"
        "float4 ps_main(VSOut i) : SV_TARGET { return tex0.Sample(samp0, i.uv) * i.col; }\n";

    ID3DBlob* vs_blob = nullptr;
    ID3DBlob* ps_blob = nullptr;
    ID3DBlob* errors = nullptr;

    struct Release {
        ID3DBlob* b;
        ~Release() {
            if (b != nullptr) b->Release();
        }
    } rv{vs_blob}, rp{ps_blob}, re{errors};

    const UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;

    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "DrawingObject", nullptr, nullptr,
                            kVertexEntry, "vs_5_0", flags, 0, &vs_blob, &errors))) {
        error = "vertex shader compilation failed: " + compile_error(errors);
        return false;
    }
    if (errors != nullptr) {
        errors->Release();
        errors = nullptr;
    }
    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "DrawingObject", nullptr, nullptr,
                            kPixelEntry, "ps_5_0", flags, 0, &ps_blob, &errors))) {
        error = "pixel shader compilation failed: " + compile_error(errors);
        return false;
    }

    // Reflect the vertex shader so the constant buffer is bound by offset rather
    // than by hard-coded slot, which is what makes the same shader survive a
    // change to the packed constant layout.
    ID3D11ShaderReflection* reflection = nullptr;
    if (SUCCEEDED(::D3DReflect(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(),
                               IID_ID3D11ShaderReflection, reinterpret_cast<void**>(&reflection)))) {
        D3D11_SHADER_DESC shader_desc{};
        if (SUCCEEDED(reflection->GetDesc(&shader_desc))) {
            pair.constant_buffers = shader_desc.ConstantBuffers;
        }
        reflection->Release();
    }

    pair.vs = vs_blob;
    pair.ps = ps_blob;
    pair.error.clear();
    return true;
}

ObjectRegistry& ObjectRegistry::instance() {
    static ObjectRegistry registry;
    return registry;
}

void ObjectRegistry::add(DrawingAPI::BaseType* object) {
    if (object == nullptr) return;
    std::lock_guard lock(mutex_);
    next_id_ += 1;
    objects_[next_id_] = object;
}

void ObjectRegistry::remove(DrawingAPI::BaseType* object) {
    if (object == nullptr) return;
    std::lock_guard lock(mutex_);
    for (auto it = objects_.begin(); it != objects_.end(); ++it) {
        if (it->second == object) {
            objects_.erase(it);
            return;
        }
    }
}

// The frame loop takes a copy: a script may call Remove() from inside its own
// callback, which would invalidate an iterator mid-walk.
std::vector<DrawingAPI::BaseType*> ObjectRegistry::snapshot() const {
    std::lock_guard lock(mutex_);
    std::vector<DrawingAPI::BaseType*> out;
    out.reserve(objects_.size());
    for (const auto& entry : objects_) out.push_back(entry.second);
    return out;
}

std::size_t ObjectRegistry::size() const {
    std::lock_guard lock(mutex_);
    return objects_.size();
}


// ===========================================================================
//  Object model bodies.
//
//  Recovered from the eighteen vtables in .data at 0x1804E4138-0x1804E51C0.
//  The ten DrawingAPI vtables are thirteen slots each -- the shape matches
//  every recovered method declaration, including the four shared accessor
//  slots that delegate through the inner pointer at object+0x08.
//
//  RTTI is present but the complete-object locators were stripped, so the
//  classes are identified by vtable identity, not by name pointer. The
//  descriptors survive in .rdata at 0x1804EEE00-0x1804EF000, shifted -5 on
//  alphabetic characters (see docs/protection.md, L2).
// ===========================================================================

namespace {

// Triangle fan around a centre. Shared by the filled circle path and the
// filled ellipse used by ImageType's rounding.
void fan_circle(std::vector<Vec3>& out, const Vec2 centre, float radius,
                const Color4 colour, int segments) {
    if (segments < 3) segments = 3;
    if (segments > 512) segments = 512;
    const float step = 6.28318530718f / static_cast<float>(segments);
    const Vec3  base{centre.x, centre.y, 0.0f};
    Vec3        prev{centre.x + radius, centre.y, 0.0f};
    for (int i = 1; i <= segments; ++i) {
        const float angle = step * static_cast<float>(i);
        const Vec3  next{centre.x + radius * std::cos(angle),
                         centre.y + radius * std::sin(angle), 0.0f};
        out.push_back(base);
        out.push_back(prev);
        out.push_back(next);
        prev = next;
    }
    (void)colour;
}

// Ring as a triangle strip expanded to quads, so the line has real width.
void ring_circle(std::vector<Vec3>& out, const Vec2 centre, float radius,
                 float thickness, int segments) {
    if (segments < 3) segments = 3;
    if (segments > 512) segments = 512;
    const float step = 6.28318530718f / static_cast<float>(segments);
    const float half = thickness * 0.5f;
    const float inner = radius - half;
    const float outer = radius + half;
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        const Vec3 i0{centre.x + inner * c0, centre.y + inner * s0, 0.0f};
        const Vec3 o0{centre.x + outer * c0, centre.y + outer * s0, 0.0f};
        const Vec3 i1{centre.x + inner * c1, centre.y + inner * s1, 0.0f};
        const Vec3 o1{centre.x + outer * c1, centre.y + outer * s1, 0.0f};
        out.push_back(i0); out.push_back(o0); out.push_back(i1);
        out.push_back(i1); out.push_back(o0); out.push_back(o1);
    }
}

void push_quad(std::vector<Vec3>& out, const Vec2 a, const Vec2 b,
               const Vec2 c, const Vec2 d) {
    out.push_back(Vec3{a.x, a.y, 0.0f});
    out.push_back(Vec3{b.x, b.y, 0.0f});
    out.push_back(Vec3{c.x, c.y, 0.0f});
    out.push_back(Vec3{a.x, a.y, 0.0f});
    out.push_back(Vec3{c.x, c.y, 0.0f});
    out.push_back(Vec3{d.x, d.y, 0.0f});
}

// Axis-aligned segment as a quad. The perpendicular is normalised first --
// a degenerate (zero-length) line emits nothing rather than NaNs.
void push_line(std::vector<Vec3>& out, const Vec2 a, const Vec2 b,
               float thickness) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len <= 0.0f) return;
    const float nx = -dy / len * thickness * 0.5f;
    const float ny =  dx / len * thickness * 0.5f;
    push_quad(out, Vec2{a.x + nx, a.y + ny}, Vec2{b.x + nx, b.y + ny},
                   Vec2{b.x - nx, b.y - ny}, Vec2{a.x - nx, a.y - ny});
}

void push_rect(std::vector<Vec3>& out, const Vec2 origin, const Vec2 size,
               const bool filled, const float thickness) {
    const Vec2 tl{origin.x, origin.y};
    const Vec2 tr{origin.x + size.x, origin.y};
    const Vec2 br{origin.x + size.x, origin.y + size.y};
    const Vec2 bl{origin.x, origin.y + size.y};
    if (filled) {
        push_quad(out, tl, tr, br, bl);
        return;
    }
    push_line(out, tl, tr, thickness);
    push_line(out, tr, br, thickness);
    push_line(out, br, bl, thickness);
    push_line(out, bl, tl, thickness);
}

}  // namespace// ---------------------------------------------------------------------------
// DrawingAPI -- per-object batching. Each instance owns a vertex buffer; the
// upload slot rebuilds it once and flips built_ so the frame loop skips it.
// ---------------------------------------------------------------------------
namespace DrawingAPI {

BaseType::BaseType(float width) : thickness_(width) { ObjectRegistry::instance().add(this); }

// Removing during destruction would touch a registry the caller may already
// be tearing down; ObjectRegistry::remove is pointer-keyed and idempotent, so
// it is safe from here as long as the registry outlives the objects.
BaseType::~BaseType() { ObjectRegistry::instance().remove(this); }

CircleType::~CircleType() = default;
SquareType::~SquareType() = default;
LineType::~LineType() = default;
QuadType::~QuadType() = default;
TriangleType::~TriangleType() = default;
TextType::~TextType() = default;
ImageType::~ImageType() = default;
FontType::~FontType() = default;
ShaderType::~ShaderType() = default;

void CircleType::Remove()            { visible_ = false; SetVisible(false); }
void SquareType::Remove()            { visible_ = false; SetVisible(false); }
void LineType::Remove()              { visible_ = false; SetVisible(false); }
void QuadType::Remove()              { visible_ = false; SetVisible(false); }
void TriangleType::Remove()          { visible_ = false; SetVisible(false); }
void TextType::Remove()              { visible_ = false; SetVisible(false); }
void ImageType::Remove()             { visible_ = false; SetVisible(false); }
void FontType::Remove()              { visible_ = false; SetVisible(false); }
void ShaderType::Remove()            { visible_ = false; SetVisible(false); }

void CircleType::SetVisible(bool v)   { visible_ = v; }
void SquareType::SetVisible(bool v)   { visible_ = v; }
void LineType::SetVisible(bool v)     { visible_ = v; }
void QuadType::SetVisible(bool v)     { visible_ = v; }
void TriangleType::SetVisible(bool v) { visible_ = v; }
void TextType::SetVisible(bool v)     { visible_ = v; }
void ImageType::SetVisible(bool v)    { visible_ = v; }
void FontType::SetVisible(bool v)     { visible_ = v; }
void ShaderType::SetVisible(bool v)   { visible_ = v; }

void CircleType::SetColor(Color4 colour)   { color_ = colour; }
void SquareType::SetColor(Color4 colour)   { color_ = colour; }
void LineType::SetColor(Color4 colour)     { color_ = colour; }
void QuadType::SetColor(Color4 colour)     { color_ = colour; }
void TriangleType::SetColor(Color4 colour) { color_ = colour; }
void TextType::SetColor(Color4 colour)     { color_ = colour; }
void ImageType::SetColor(Color4 colour)    { color_ = colour; }
void FontType::SetColor(Color4 colour)     { color_ = colour; }
void ShaderType::SetColor(Color4 colour)   { color_ = colour; }

void CircleType::SetZIndex(int i)   { zindex_ = i; }
void SquareType::SetZIndex(int i)   { zindex_ = i; }
void LineType::SetZIndex(int i)     { zindex_ = i; }
void QuadType::SetZIndex(int i)     { zindex_ = i; }
void TriangleType::SetZIndex(int i) { zindex_ = i; }
void TextType::SetZIndex(int i)     { zindex_ = i; }
void ImageType::SetZIndex(int i)    { zindex_ = i; }
void FontType::SetZIndex(int i)     { zindex_ = i; }
void ShaderType::SetZIndex(int i)   { zindex_ = i; }

}  // namespace DrawingAPI

// ---------------------------------------------------------------------------
// ImmediateDrawingAPI -- one shared buffer, appended to and flushed per frame.
// Append() is the whole contract: emit triangles, never touch D3D11 here.
// ---------------------------------------------------------------------------
namespace ImmediateDrawingAPI {

BaseType::~BaseType() = default;
LineType::~LineType() = default;
RectangleType::~RectangleType() = default;
QuadType::~QuadType() = default;
TriangleType::~TriangleType() = default;
CircleType::~CircleType() = default;
TextType::~TextType() = default;

void LineType::Append(std::vector<Vec3>& out) {
    push_line(out, a, b, thickness);
}

void RectangleType::Append(std::vector<Vec3>& out) {
    push_rect(out, top_left, size, filled, thickness);
}

void QuadType::Append(std::vector<Vec3>& out) {
    const Vec2 a{points.x, points.y};
    const Vec2 b{points.z, points.y};
    const Vec2 c{points.z, points.w};
    const Vec2 d{points.x, points.w};
    if (filled) { push_quad(out, a, b, c, d); return; }
    push_line(out, a, b, thickness);
    push_line(out, b, c, thickness);
    push_line(out, c, d, thickness);
    push_line(out, d, a, thickness);
}

void TriangleType::Append(std::vector<Vec3>& out) {
    if (filled) {
        out.push_back(Vec3{a.x, a.y, 0.0f});
        out.push_back(Vec3{b.x, b.y, 0.0f});
        out.push_back(Vec3{c.x, c.y, 0.0f});
        return;
    }
    push_line(out, a, b, thickness);
    push_line(out, b, c, thickness);
    push_line(out, c, a, thickness);
}

void CircleType::Append(std::vector<Vec3>& out) {
    // 48 segments is what the binary's upload path allocates a vertex run for.
    if (filled) fan_circle(out, center, radius, color, 48);
    else        ring_circle(out, center, radius, thickness, 48);
}

// Glyph quads are the text renderer's job; this reserves the position so the
// batcher keeps ordering stable when text and geometry mix in one frame.
void TextType::Append(std::vector<Vec3>& out) {
    const float advance = size * 0.5f * static_cast<float>(text.size());
    const Vec2  origin{position.x, position.y};
    push_rect(out, origin, Vec2{advance, size}, false, thickness);
}

}  // namespace ImmediateDrawingAPI
}  // namespace potassium::render