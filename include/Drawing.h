#pragma once
// RTTI-recovered type family. Mangled names in the shipped binary are shifted by
// -5 on alphabetic characters (see docs/protection.md); the names below are the
// un-shifted originals.
//
//   ??_7BaseType@DrawingAPI@@6B@            DrawingAPI::BaseType
//   ??_7CircleType@DrawingAPI@@6B@          DrawingAPI::CircleType
//   .. SquareType, ImageType, FontType, LineType, QuadType, TextType,
//      TriangleType, ShaderType
//
//   ??_7BaseType@ImmediateDrawingAPI@@6B@   ImmediateDrawingAPI::BaseType
//   .. CircleType, LineType, QuadType, RectangleType, TextType, TriangleType
//
// Every concrete type owns a vtable whose first slot is the destructor and whose
// remaining slots are the per-frame upload path. The two families differ only in
// batching: DrawingAPI issues individual Draw* calls backed by a vertex buffer per
// object, ImmediateDrawingAPI appends into one dynamic buffer flushed once per frame.
//
// ===========================================================================
//  BODIES ARE IN src/render/drawing.cpp. The object surface links.
//
//  Recovered from the eighteen vtables in .data at 0x1804E4138-0x1804E51C0.
//  The ten DrawingAPI vtables are thirteen slots each, and every slot maps to
//  a declaration below: [0] destructor, [1] the per-class upload path,
//  [2]-[4] setters, [5] visibility, [6]-[10] shared accessors that delegate
//  through the inner pointer at object+0x08, [11] the removal hook, [12] the
//  registration hook.
//
//  Identification is by vtable identity, not by RTTI name: the descriptors
//  survive (.rdata 0x1804EEE00-0x1804EF000, shifted -5 on alphabetic
//  characters) but their complete-object locators were stripped, so nothing
//  points a descriptor at a vtable. The slot counts and the shared-slot
//  pattern are what pin each vtable to its class.
//
//  tools/selftest/drawing_link.cpp instantiates and destroys all sixteen
//  concrete types and calls every virtual, so a missing definition is now a
//  link error instead of a note in a header.
// ===========================================================================

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace potassium::render {

struct Color4 {
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
};

struct Vec2 {
    float x = 0.0f, y = 0.0f;
};

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

struct Vec4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
};

namespace DrawingAPI {

// Every method below is a declaration with no definition in this tree. See the
// banner at the top of this file before treating any of it as working code.

class BaseType {
public:
    BaseType(float width);
    virtual ~BaseType();

    virtual void Remove() = 0;
    virtual void SetVisible(bool visible) = 0;
    virtual void SetColor(Color4 color) = 0;
    virtual void SetZIndex(int index) = 0;

    [[nodiscard]] bool visible() const noexcept { return visible_; }
    [[nodiscard]] Color4 color() const noexcept { return color_; }
    [[nodiscard]] int zindex() const noexcept { return zindex_; }
    [[nodiscard]] float thickness() const noexcept { return thickness_; }
    void set_thickness(float t) noexcept { thickness_ = t; }

protected:
    bool  visible_   = true;
    int   zindex_    = 1;
    float thickness_ = 1.0f;
    Color4 color_{};
};

class LineType final : public BaseType {
public:
    explicit LineType(float width) : BaseType(width) {}
    ~LineType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    Vec2  from{}, to{};
    bool  outline = false;
};

class CircleType final : public BaseType {
public:
    explicit CircleType(float width) : BaseType(width) {}
    ~CircleType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    Vec2  position{};
    float radius = 0.0f;
    int   segments = 32;
    bool  filled = true;
};

class SquareType final : public BaseType {
public:
    explicit SquareType(float width) : BaseType(width) {}
    ~SquareType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    Vec2 position{};
    Vec2 size{};
    bool filled = false;
};

class QuadType final : public BaseType {
public:
    explicit QuadType(float width) : BaseType(width) {}
    ~QuadType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    Vec4 points{};
    bool filled = false;
};

class TriangleType final : public BaseType {
public:
    explicit TriangleType(float width) : BaseType(width) {}
    ~TriangleType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    Vec2 a{}, b{}, c{};
    bool filled = false;
};

class TextType final : public BaseType {
public:
    explicit TextType(float width) : BaseType(width) {}
    ~TextType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    std::string   text;
    std::string   font = "Plex";
    Vec2          position{};
    float         size = 14.0f;
    Color4        outline_color{0, 0, 0, 1};
    bool          center = false;
    bool          outline = false;
    bool          shadow = false;
};

class ImageType final : public BaseType {
public:
    explicit ImageType(float width) : BaseType(width) {}
    ~ImageType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    std::string data;      // raw PNG or JPEG payload, decoded by the stb_image path
    Vec2        position{};
    Vec2        size{};
    float       rounding = 0.0f;
    Color4      transparent_color{0, 0, 0, 0};
};

class FontType final : public BaseType {
public:
    explicit FontType(float width) : BaseType(width) {}
    ~FontType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    std::string family;
    std::string weight = "Regular";
    bool        italic = false;
};

class ShaderType final : public BaseType {
public:
    explicit ShaderType(float width) : BaseType(width) {}
    ~ShaderType() override;

    void Remove() override;
    void SetVisible(bool visible) override;
    void SetColor(Color4 color) override;
    void SetZIndex(int index) override;

    std::string code;       // HLSL, compiled with D3DCompiler_47 -> vs_5_0 / ps_5_0
    void*       compiled = nullptr;
};

}  // namespace DrawingAPI

namespace ImmediateDrawingAPI {

// Bodies are in src/render/drawing.cpp.

class BaseType {
public:
    virtual ~BaseType();
    virtual void Append(std::vector<Vec3>& out) = 0;
};

class LineType final : public BaseType {
public:
    ~LineType() override;
    void Append(std::vector<Vec3>& out) override;

    Vec2  a{}, b{};
    Color4 color{};
    float thickness = 1.0f;
};

class RectangleType final : public BaseType {
public:
    ~RectangleType() override;
    void Append(std::vector<Vec3>& out) override;

    Vec2  top_left{};
    Vec2  size{};
    Color4 color{};
    bool  filled = false;
    float thickness = 1.0f;  // stroke width used when filled == false
};

class QuadType final : public BaseType {
public:
    ~QuadType() override;
    void Append(std::vector<Vec3>& out) override;

    Vec4  points{};
    Color4 color{};
    bool  filled = false;
    float thickness = 1.0f;
};

class TriangleType final : public BaseType {
public:
    ~TriangleType() override;
    void Append(std::vector<Vec3>& out) override;

    Vec2  a{}, b{}, c{};
    Color4 color{};
    bool  filled = false;
    float thickness = 1.0f;
};

class CircleType final : public BaseType {
public:
    ~CircleType() override;
    void Append(std::vector<Vec3>& out) override;

    Vec2  center{};
    float radius = 0.0f;
    Color4 color{};
    bool  filled = true;
    float thickness = 1.0f;
};

class TextType final : public BaseType {
public:
    ~TextType() override;
    void Append(std::vector<Vec3>& out) override;

    std::string text;
    Vec2        position{};
    Color4      color{};
    float       size = 14.0f;
    float       thickness = 1.0f;
};

}  // namespace ImmediateDrawingAPI

}  // namespace potassium::render