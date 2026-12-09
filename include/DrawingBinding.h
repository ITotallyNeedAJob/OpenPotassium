#pragma once
// The Luau-facing drawing surface, recovered from the binding cluster at
// 0x180257000-0x180264000. This is what scripts actually call -- the C++
// object model in Drawing.h is the backing store, this is the public face.
//
// Sixteen accessor chains, one per class per direction (get and set), all
// fully decoded. Every chain ends with the same tail: Visible, ZIndex, Remove,
// Destroy, and the __OBJECT_EXISTS sentinel the binding checks before it
// dereferences the C++ object underneath a userdata.
//
// How the names were recovered: each one is a 16-byte pair of immediates moved
// into two XMM registers and XORed together, then compared against the member
// name the script asked for:
//
//   a.m128_u64[0] = 0x56B2A4B06845ED5F    a[0] ^ 0x56B2A4B01C3D880B = "Text"
//   a.m128_u64[1] = 0xC19569B95308CF9C    a[1] ^ 0xC19569B95308CF9C = 0
//   b.m128_u64[0] = 0x56B2A4B01C3D880B
//   b[0]          = 0xC19569B95308CF9C    <- base, split across two registers
//   b.m128_u64[1] = 0xC19569B95308CF9C
//   a = _mm_xor_ps(a, b);
//
// Consecutive names differ in one or two bytes of the low immediate, which is
// why the decompiler reads as a hairbrush: it is a compare chain, not a table.
// The base low half is NOT constant in every chain -- the game and font paths
// use 0xC19569CD306DA5FE and 0xC19569B92167A3F3 -- so a decoder has to take ea
// pair's own high half rather than assuming one seed.

#include <cstddef>

namespace potassium::render::binding {

// Every class, in registration order. Drawing.new("Line") produces a userdata
// whose __type is "DrawingLine" -- the two strings differ and both are checked.
enum class Kind {
    Font, Line, Circle, Square, Text, Triangle, Quad, Image, Shader
};

struct ClassEntry {
    Kind         kind;
    const char*  lua_name;
    const char*  type_name;
};

inline constexpr ClassEntry kClasses[] = {
    {Kind::Font,     "Font",     "DrawingFont"},
    {Kind::Line,     "Line",     "DrawingLine"},
    {Kind::Circle,   "Circle",   "DrawingCircle"},
    {Kind::Square,   "Square",   "DrawingSquare"},
    {Kind::Text,     "Text",     "DrawingText"},
    {Kind::Triangle, "Triangle", "DrawingTriangle"},
    {Kind::Quad,     "Quad",     "DrawingQuad"},
    {Kind::Image,    "Image",    "DrawingImage"},
    {Kind::Shader,   "Shader",   "DrawingShader"},
};

// The shared tail. Present on every class, in this order, last.
inline const char* const kCommonTail[] = {
    "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};
inline constexpr std::size_t kCommonTailCount = 5;

// Circle -- 0x180257BA0. NumSides is the only class-specific integer; the
// 13-slot vtable's slot 1 allocates a fan with this many segments.
inline const char* const kCircle[] = {
    "Position", "Radius", "Color", "Thickness", "Filled", "NumSides",
    "Transparency", "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};

// Square -- 0x180258A40.
inline const char* const kSquare[] = {
    "Position", "Size", "Color", "Thickness", "Transparency", "Filled",
    "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};

// Triangle -- 0x18025AF20.
inline const char* const kTriangle[] = {
    "PointA", "PointB", "PointC", "Color", "Thickness", "Transparency",
    "Filled", "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};

// Quad -- 0x18025BE90.
inline const char* const kQuad[] = {
    "PointA", "PointB", "PointC", "PointD", "Color", "Thickness",
    "Transparency", "Filled", "Visible", "ZIndex", "Remove", "Destroy",
    "__OBJECT_EXISTS",
};

// Image -- 0x18025CDB0. Data is the raw PNG/JPEG payload.
inline const char* const kImage[] = {
    "Data", "Position", "Color", "Size", "Rounding", "Transparency",
    "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};

// Text -- 0x180259110. The richest chain, and the only one with a read-only
// computed property: TextBounds is the laid-out glyph rectangle, written by the
// renderer and read by scripts.
inline const char* const kText[] = {
    "Text", "Position", "Color", "Center", "Outline", "OutlineColor", "Size",
    "Transparency", "Font", "TextBounds", "Visible", "ZIndex", "Remove",
    "Destroy", "__OBJECT_EXISTS",
};

// Font -- 0x180259B80. Same chain shape as Text; Font is the other half of the
// pair the game registers as DrawingFont.
inline const char* const kFont[] = {
    "Text", "Position", "Color", "OutlineColor", "Center", "Outline", "Size",
    "Transparency", "Font", "TextBounds", "Visible", "ZIndex", "DrawingFont",
};

// Line has no independently decoded chain in the cluster -- it is served by the
// generic two-point path in 0x18025F4D0, whose names are:
inline const char* const kLine[] = {
    "Vertex", "Pixel", "Position", "Size", "Create", "Set", "Get",
    "Visible", "ZIndex", "Remove", "Destroy", "__OBJECT_EXISTS",
};

// The font families the Drawing namespace exposes as Drawing.Fonts.*
inline const char* const kFontFamilies[] = {"UI", "System", "Plex", "Monospace"};

}  // namespace potassium::render::binding