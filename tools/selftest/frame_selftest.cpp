// Headless proof that the draw path draws.
//
// Creates a WARP device (no GPU, no window), renders a filled red circle into a
// 64x64 offscreen target through the same FrameRenderer the overlay uses, and
// reads the centre pixel back. A pipeline that compiles but never submits would
// leave the target at its clear colour and fail here.
#include "Drawing.h"
#include "Renderer.h"

#include <Windows.h>
#include <d3d11.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr UINT kSize = 64;

struct ComGuard {
    template <typename T>
    static void release(T*& p) {
        if (p != nullptr) {
            p->Release();
            p = nullptr;
        }
    }
};

bool read_pixel(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11Texture2D* target,
                UINT x, UINT y, unsigned char out[4]) {
    D3D11_TEXTURE2D_DESC desc = {};
    target->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ID3D11Texture2D* staging = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging))) return false;
    context->CopyResource(staging, target);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
        staging->Release();
        return false;
    }
    const auto* row = static_cast<const unsigned char*>(mapped.pData) + y * mapped.RowPitch + x * 4;
    out[0] = row[0]; out[1] = row[1]; out[2] = row[2]; out[3] = row[3];
    context->Unmap(staging, 0);
    staging->Release();
    return true;
}

// A 24-bit bottom-up BMP, which is the smallest thing WIC will decode and the
// only format cheap enough to build by hand in a harness.
std::string make_bmp(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    constexpr int width = 2;
    constexpr int height = 2;
    constexpr int stride = 8;  // 2 pixels * 3 bytes, padded to a 4-byte boundary
    constexpr int pixels = stride * height;
    constexpr int total = 54 + pixels;

    std::string out(static_cast<std::size_t>(total), '\0');
    auto* bytes = reinterpret_cast<std::uint8_t*>(out.data());
    bytes[0] = 'B';
    bytes[1] = 'M';
    *reinterpret_cast<std::uint32_t*>(bytes + 2) = total;
    *reinterpret_cast<std::uint32_t*>(bytes + 10) = 54;
    *reinterpret_cast<std::uint32_t*>(bytes + 14) = 40;
    *reinterpret_cast<std::int32_t*>(bytes + 18) = width;
    *reinterpret_cast<std::int32_t*>(bytes + 22) = height;
    *reinterpret_cast<std::uint16_t*>(bytes + 26) = 1;
    *reinterpret_cast<std::uint16_t*>(bytes + 28) = 24;
    *reinterpret_cast<std::uint32_t*>(bytes + 34) = pixels;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::uint8_t* pixel = bytes + 54 + y * stride + x * 3;
            pixel[0] = b;
            pixel[1] = g;
            pixel[2] = r;
        }
    }
    return out;
}

// Counts lit pixels in a rectangle, so a glyph check does not depend on which
// individual pixel a stem of the letter happens to land on.
std::size_t lit_pixels(ID3D11Device* device, ID3D11DeviceContext* context,
                       ID3D11Texture2D* target, UINT x0, UINT y0, UINT x1, UINT y1) {
    D3D11_TEXTURE2D_DESC desc = {};
    target->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ID3D11Texture2D* staging = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging))) return 0;
    context->CopyResource(staging, target);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
        staging->Release();
        return 0;
    }
    std::size_t lit = 0;
    for (UINT y = y0; y < y1 && y < desc.Height; ++y) {
        const auto* row = static_cast<const std::uint8_t*>(mapped.pData) + y * mapped.RowPitch;
        for (UINT x = x0; x < x1 && x < desc.Width; ++x) {
            if (row[x * 4] > 40 || row[x * 4 + 1] > 40 || row[x * 4 + 2] > 40) ++lit;
        }
    }
    context->Unmap(staging, 0);
    staging->Release();
    return lit;
}

}  // namespace

int main() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    const HRESULT created = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
                                              nullptr, 0, D3D11_SDK_VERSION, &device,
                                              &level, &context);
    if (FAILED(created)) {
        std::printf("device creation failed: 0x%08lX\n", static_cast<unsigned long>(created));
        return 2;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = kSize;
    desc.Height = kSize;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;

    ID3D11Texture2D* target = nullptr;
    ID3D11RenderTargetView* view = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &target)) ||
        FAILED(device->CreateRenderTargetView(target, nullptr, &view))) {
        std::printf("render target creation failed\n");
        return 2;
    }

    potassium::render::FrameRenderer renderer;
    std::string error;
    if (!renderer.initialize(device, error)) {
        std::printf("pipeline failed: %s\n", error.c_str());
        return 2;
    }

    potassium::render::DrawingAPI::CircleType circle(1.0f);
    circle.position = {kSize / 2.0f, kSize / 2.0f};
    circle.radius = kSize / 4.0f;
    circle.filled = true;
    circle.SetColor({1.0f, 0.0f, 0.0f, 1.0f});
    // BaseType's constructor already registered it; adding again would draw the
    // same object twice and make the counts below meaningless.

    // Control: a clear to a known colour proves the readback path before the
    // draw path is judged by it.
    const float probe[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    context->ClearRenderTargetView(view, probe);
    context->Flush();
    unsigned char control[4] = {};
    read_pixel(device, context, target, kSize / 2, kSize / 2, control);
    std::printf("control clear  : %u,%u,%u,%u\n", control[0], control[1], control[2], control[3]);

    const float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    context->ClearRenderTargetView(view, clear);
    context->OMSetRenderTargets(1, &view, nullptr);
    renderer.render(context, view, static_cast<float>(kSize), static_cast<float>(kSize));
    context->Flush();

    unsigned char centre[4] = {};
    unsigned char corner[4] = {};
    if (!read_pixel(device, context, target, kSize / 2, kSize / 2, centre) ||
        !read_pixel(device, context, target, 0, 0, corner)) {
        std::printf("readback failed\n");
        return 2;
    }

    for (std::size_t i = 0; i < 3 && i < renderer.last_vertices().size(); ++i) {
        const auto& v = renderer.last_vertices()[i];
        std::printf("v%zu=(%.2f,%.2f) rgba=(%.2f,%.2f,%.2f,%.2f) uv=(%.2f,%.2f)\n", i, v.x,
                    v.y, v.r, v.g, v.b, v.a, v.u, v.v);
    }

    const auto& stats = renderer.stats();
    std::printf("objects=%zu submitted=%zu skipped=%zu vertices=%zu draw=%d\n", stats.objects,
                stats.submitted, stats.skipped, stats.vertices,
                stats.draw_issued ? 1 : 0);
    std::printf("centre=%u,%u,%u,%u corner=%u,%u,%u,%u\n", centre[0], centre[1], centre[2],
                centre[3], corner[0], corner[1], corner[2], corner[3]);

    // shutdown() resets the statistics, so the verdict has to latch what it needs
    // before the teardown -- an earlier version read them afterwards and always
    // reported FAIL on a frame that had drawn correctly.
    const std::size_t submitted = stats.submitted;
    const std::size_t vertices = stats.vertices;
    const bool draw_issued = stats.draw_issued;
    const std::size_t shape_draws = stats.draws;

    // ---- text and images ---------------------------------------------------
    //
    // Same target, second frame: the circle is hidden, a string and a decoded
    // bitmap go in. Both are counted and both leave pixels behind.
    circle.SetVisible(false);

    potassium::render::DrawingAPI::TextType text(1.0f);
    text.text = "HI";
    text.position = {0.0f, 0.0f};
    text.size = 40.0f;
    text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

    potassium::render::DrawingAPI::ImageType image(1.0f);
    image.data = make_bmp(0, 0, 255);
    image.position = {32.0f, 32.0f};
    image.size = {32.0f, 32.0f};
    image.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

    context->ClearRenderTargetView(view, clear);
    renderer.render(context, view, static_cast<float>(kSize), static_cast<float>(kSize));
    context->Flush();

    const std::size_t text_lit = lit_pixels(device, context, target, 0, 0, 40, 40);
    unsigned char pixel[4] = {};
    read_pixel(device, context, target, 48, 48, pixel);
    const auto& second = renderer.stats();
    const std::size_t text_objects = second.text;
    const std::size_t image_objects = second.images;
    const std::size_t texture_draws = second.draws;
    std::printf("text: lit=%zu objects=%zu image=%zu draws=%zu pixel=%u,%u,%u\n", text_lit,
                text_objects, image_objects, texture_draws, pixel[0], pixel[1], pixel[2]);

    renderer.shutdown();
    ComGuard::release(view);
    ComGuard::release(target);
    ComGuard::release(context);
    ComGuard::release(device);

    const bool centre_red = centre[0] > 200 && centre[1] < 60 && centre[2] < 60;
    const bool corner_black = corner[0] < 40 && corner[1] < 40;
    const bool drew = submitted == 1 && vertices > 0 && draw_issued && shape_draws == 1;
    const bool text_drew = text_lit > 20 && text_objects == 1;
    const bool image_drew = pixel[2] > 180 && pixel[0] < 80 && image_objects == 1;
    // Two families, two textures: the frame has to cut a second run, not draw
    // one batch and silently drop the other.
    const bool batched = texture_draws >= 2;

    const bool pass = centre_red && corner_black && drew && text_drew && image_drew && batched;
    std::printf("RESULT=%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
