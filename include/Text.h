#pragma once
// Text and image resources for the frame renderer.
//
// The recovered module draws TextType and ImageType objects, but the glyph atlas
// and the image decoder were never in the binary this tree was rebuilt from --
// there is no D3D11 texture creation for either anywhere in it. These are
// replacements built on system components instead: GDI bakes the ASCII range into
// one atlas at startup, and WIC decodes whatever PNG or JPEG an ImageType carries.
#include <Windows.h>
#include <d3d11.h>
#include <string>
#include <unordered_map>

namespace potassium::render {

class GlyphAtlas {
public:
    struct Glyph {
        float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
        float advance = 0.0f;   // pen step, in atlas pixels at base_size
        float left = 0.0f;      // left edge of the inked cell, atlas pixels
    };

    ~GlyphAtlas();

    bool build(ID3D11Device* device, const char* face, std::string& error);
    void release();

    [[nodiscard]] ID3D11ShaderResourceView* view() const noexcept { return view_; }
    [[nodiscard]] float base_size() const noexcept { return base_size_; }
    [[nodiscard]] float line_height() const noexcept { return line_height_; }
    [[nodiscard]] bool ready() const noexcept { return view_ != nullptr; }

    [[nodiscard]] const Glyph& glyph(char c) const;
    [[nodiscard]] float measure(const std::string& text, float size) const;

private:
    static constexpr int kFirst = 32;
    static constexpr int kLast = 126;
    static constexpr int kColumns = 16;
    static constexpr int kCell = 48;

    ID3D11ShaderResourceView* view_ = nullptr;
    Glyph   glyphs_[kLast - kFirst + 1] = {};
    Glyph   fallback_{};
    float   base_size_ = 32.0f;
    float   line_height_ = 32.0f;
};

// Decoded images, keyed by their bytes. A script that re-uses the same payload
// every frame must not decode every frame; a script that swaps images must not
// grow this without bound.
class ImageCache {
public:
    ~ImageCache();

    ID3D11ShaderResourceView* get(ID3D11Device* device, const std::string& bytes,
                                  std::string& error);
    void release();
    [[nodiscard]] std::size_t size() const noexcept { return textures_.size(); }

private:
    static constexpr std::size_t kMaxEntries = 64;

    struct Entry {
        ID3D11ShaderResourceView* view = nullptr;
        std::uint64_t             last_used = 0;
    };

    std::unordered_map<std::string, Entry> textures_;
    std::uint64_t                          clock_ = 0;
};

}  // namespace potassium::render
