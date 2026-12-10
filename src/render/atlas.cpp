#include "Text.h"

#include <wincodec.h>

#include <algorithm>
#include <cstring>
#include <vector>

namespace potassium::render {
namespace {

// One COM init for the process. WIC is apartment-neutral, so the thread that
// happens to decode first decides the apartment and nothing else cares.
void ensure_com() {
    static const HRESULT once = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    (void)once;
}

IWICImagingFactory* wic_factory() {
    static IWICImagingFactory* factory = [] {
        ensure_com();
        IWICImagingFactory* created = nullptr;
        if (FAILED(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(&created)))) {
            return static_cast<IWICImagingFactory*>(nullptr);
        }
        return created;
    }();
    return factory;
}

constexpr int kAtlasColumns = 16;
constexpr int kAtlasFirst = 32;
constexpr int kAtlasLast = 126;
constexpr int kAtlasCell = 48;
constexpr int kAtlasRows = (kAtlasLast - kAtlasFirst + kAtlasColumns) / kAtlasColumns;
constexpr int kAtlasWidth = kAtlasColumns * kAtlasCell;
constexpr int kAtlasHeight = kAtlasRows * kAtlasCell;

}  // namespace

GlyphAtlas::~GlyphAtlas() { release(); }

void GlyphAtlas::release() {
    if (view_ != nullptr) {
        view_->Release();
        view_ = nullptr;
    }
}

const GlyphAtlas::Glyph& GlyphAtlas::glyph(char c) const {
    const int index = static_cast<unsigned char>(c) - kAtlasFirst;
    if (index < 0 || index > kAtlasLast - kAtlasFirst) return fallback_;
    return glyphs_[index];
}

float GlyphAtlas::measure(const std::string& text, float size) const {
    const float scale = size / base_size_;
    float width = 0.0f;
    for (const char c : text) width += glyph(c).advance * scale;
    return width;
}

bool GlyphAtlas::build(ID3D11Device* device, const char* face, std::string& error) {
    release();
    if (device == nullptr) {
        error = "no device";
        return false;
    }

    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = kAtlasWidth;
    info.bmiHeader.biHeight = -kAtlasHeight;  // top-down: row 0 is the top row
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    void* pixels = nullptr;
    const HBITMAP bitmap = ::CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (bitmap == nullptr || pixels == nullptr) {
        error = "CreateDIBSection failed";
        if (bitmap != nullptr) ::DeleteObject(bitmap);
        return false;
    }

    const HDC screen = ::GetDC(nullptr);
    const HDC memory = ::CreateCompatibleDC(screen);
    const HGDIOBJ previous = ::SelectObject(memory, bitmap);

    RECT all{0, 0, kAtlasWidth, kAtlasHeight};
    ::FillRect(memory, &all, static_cast<HBRUSH>(::GetStockObject(BLACK_BRUSH)));

    const HFONT font = ::CreateFontA(-static_cast<int>(base_size_), 0, 0, 0, FW_NORMAL, FALSE,
                                     FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                                     CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                     DEFAULT_PITCH | FF_DONTCARE, face);
    const HGDIOBJ previous_font = ::SelectObject(memory, font);
    ::SetBkMode(memory, TRANSPARENT);
    ::SetTextColor(memory, RGB(255, 255, 255));

    TEXTMETRICA metrics = {};
    ::GetTextMetricsA(memory, &metrics);
    line_height_ = static_cast<float>(metrics.tmHeight);

    for (int index = kAtlasFirst; index <= kAtlasLast; ++index) {
        const char text = static_cast<char>(index);
        const int column = (index - kAtlasFirst) % kAtlasColumns;
        const int row = (index - kAtlasFirst) / kAtlasColumns;

        SIZE extent = {};
        ::GetTextExtentPoint32A(memory, &text, 1, &extent);
        ::TextOutA(memory, column * kAtlasCell, row * kAtlasCell, &text, 1);

        Glyph& glyph = glyphs_[index - kAtlasFirst];
        glyph.u0 = static_cast<float>(column * kAtlasCell) / static_cast<float>(kAtlasWidth);
        glyph.v0 = static_cast<float>(row * kAtlasCell) / static_cast<float>(kAtlasHeight);
        glyph.u1 = static_cast<float>(column * kAtlasCell + kAtlasCell) / static_cast<float>(kAtlasWidth);
        glyph.v1 = static_cast<float>(row * kAtlasCell + kAtlasCell) / static_cast<float>(kAtlasHeight);
        glyph.advance = static_cast<float>(extent.cx);
        glyph.left = 0.0f;
    }

    // Missing glyph: a blank cell of the same advance as a space, so an
    // out-of-range character advances the pen instead of drawing noise.
    fallback_ = glyphs_[static_cast<int>(' ') - kAtlasFirst];

    ::SelectObject(memory, previous_font);
    ::DeleteObject(font);
    ::SelectObject(memory, previous);
    ::DeleteDC(memory);
    ::ReleaseDC(nullptr, screen);

    // GDI gave white text on black. Turn coverage into the alpha channel and make
    // the colour channels white, so the pixel shader's texel * vertex-colour
    // produces the glyph tinted by the object's own colour.
    auto* rgba = static_cast<std::uint8_t*>(pixels);
    for (int i = 0; i < kAtlasWidth * kAtlasHeight; ++i) {
        std::uint8_t* pixel = rgba + i * 4;
        const std::uint8_t coverage = (std::max)({pixel[0], pixel[1], pixel[2]});
        pixel[0] = 255;
        pixel[1] = 255;
        pixel[2] = 255;
        pixel[3] = coverage;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = kAtlasWidth;
    desc.Height = kAtlasHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    const D3D11_SUBRESOURCE_DATA data{rgba, static_cast<UINT>(kAtlasWidth * 4), 0};
    ID3D11Texture2D* texture = nullptr;
    const HRESULT created = device->CreateTexture2D(&desc, &data, &texture);
    ::DeleteObject(bitmap);

    if (FAILED(created)) {
        error = "atlas texture creation failed";
        return false;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = desc.Format;
    view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    view.Texture2D.MipLevels = 1;
    const HRESULT viewed = device->CreateShaderResourceView(texture, &view, &view_);
    texture->Release();
    if (FAILED(viewed)) {
        error = "atlas view creation failed";
        return false;
    }
    return true;
}

ImageCache::~ImageCache() { release(); }

void ImageCache::release() {
    for (auto& entry : textures_) {
        if (entry.second.view != nullptr) entry.second.view->Release();
    }
    textures_.clear();
}

ID3D11ShaderResourceView* ImageCache::get(ID3D11Device* device, const std::string& bytes,
                                         std::string& error) {
    if (device == nullptr || bytes.empty()) return nullptr;

    const auto found = textures_.find(bytes);
    if (found != textures_.end()) {
        found->second.last_used = ++clock_;
        return found->second.view;
    }

    IWICImagingFactory* factory = wic_factory();
    if (factory == nullptr) {
        error = "WIC unavailable";
        return nullptr;
    }

    IStream* stream = nullptr;
    HGLOBAL block = ::GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (block == nullptr) {
        error = "out of memory";
        return nullptr;
    }
    void* destination = ::GlobalLock(block);
    std::memcpy(destination, bytes.data(), bytes.size());
    ::GlobalUnlock(block);
    if (FAILED(::CreateStreamOnHGlobal(block, TRUE, &stream))) {
        ::GlobalFree(block);
        error = "stream creation failed";
        return nullptr;
    }

    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    std::vector<std::uint8_t> pixels;

    const auto finish = [&](bool ok, const char* why) -> bool {
        if (converter != nullptr) converter->Release();
        if (frame != nullptr) frame->Release();
        if (decoder != nullptr) decoder->Release();
        stream->Release();
        if (!ok) {
            error = why;
            if (view != nullptr) {
                view->Release();
                view = nullptr;
            }
        }
        return ok;
    };

    if (FAILED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand,
                                                &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) ||
        FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame, GUID_WICPixelFormat32bppPBGRA,
                                     WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom))) {
        finish(false, "image decode failed");
        return nullptr;
    }

    UINT width = 0;
    UINT height = 0;
    if (FAILED(converter->GetSize(&width, &height)) || width == 0 || height == 0 ||
        width > 4096 || height > 4096) {
        finish(false, "image dimensions rejected");
        return nullptr;
    }

    const UINT stride = width * 4;
    pixels.resize(static_cast<std::size_t>(stride) * height);
    if (FAILED(converter->CopyPixels(nullptr, stride, static_cast<UINT>(pixels.size()),
                                     pixels.data()))) {
        finish(false, "image pixels unavailable");
        return nullptr;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    const D3D11_SUBRESOURCE_DATA data{pixels.data(), stride, 0};
    ID3D11Texture2D* texture = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, &data, &texture))) {
        finish(false, "image texture creation failed");
        return nullptr;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC view_desc = {};
    view_desc.Format = desc.Format;
    view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    view_desc.Texture2D.MipLevels = 1;
    const HRESULT viewed = device->CreateShaderResourceView(texture, &view_desc, &view);
    texture->Release();
    if (FAILED(viewed)) {
        finish(false, "image view creation failed");
        return nullptr;
    }
    finish(true, "");

    // Bounded: the oldest entry is evicted rather than letting a script that
    // generates images per frame grow this without limit.
    if (textures_.size() >= kMaxEntries) {
        auto oldest = textures_.begin();
        for (auto it = textures_.begin(); it != textures_.end(); ++it) {
            if (it->second.last_used < oldest->second.last_used) oldest = it;
        }
        if (oldest->second.view != nullptr) oldest->second.view->Release();
        textures_.erase(oldest);
    }

    textures_[bytes] = Entry{view, ++clock_};
    return view;
}

}  // namespace potassium::render
