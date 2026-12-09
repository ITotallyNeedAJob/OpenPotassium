#include "DrawingBinding.h"
#include <cstdio>

using namespace potassium::render::binding;

int main() {
    const auto check = [](const char* const* names, std::size_t n, const char* label) {
        std::size_t seen = 0;
        for (std::size_t i = 0; i < n; ++i) {
            if (names[i] == nullptr || names[i][0] == 0) {
                std::printf("%s: null name at %zu\n", label, i);
                return false;
            }
            ++seen;
        }
        std::printf("%-9s %2zu names, tail=%s\n", label, seen, names[n - 1]);
        return true;
    };

    bool ok = true;
    ok &= check(kCircle,   sizeof(kCircle)   / sizeof(kCircle[0]),   "Circle");
    ok &= check(kSquare,   sizeof(kSquare)   / sizeof(kSquare[0]),   "Square");
    ok &= check(kTriangle, sizeof(kTriangle) / sizeof(kTriangle[0]), "Triangle");
    ok &= check(kQuad,     sizeof(kQuad)     / sizeof(kQuad[0]),     "Quad");
    ok &= check(kImage,    sizeof(kImage)    / sizeof(kImage[0]),    "Image");
    ok &= check(kText,     sizeof(kText)     / sizeof(kText[0]),     "Text");
    ok &= check(kFont,     sizeof(kFont)     / sizeof(kFont[0]),     "Font");
    ok &= check(kLine,     sizeof(kLine)     / sizeof(kLine[0]),     "Line");

    // Shader is registered but has no decoded chain; it must still have a name.
    bool shader = false;
    for (const auto& c : kClasses) {
        if (c.kind == Kind::Shader && c.lua_name && c.type_name) shader = true;
    }
    std::printf("classes=%zu shader_named=%s\n",
                sizeof(kClasses) / sizeof(kClasses[0]), shader ? "yes" : "no");

    // Colour type carries no alpha -- opacity is a separate float.
    static_assert(sizeof(kCommonTail) / sizeof(kCommonTail[0]) == kCommonTailCount,
                  "common tail length must match kCommonTailCount");
    return (ok && shader) ? 0 : 1;
}