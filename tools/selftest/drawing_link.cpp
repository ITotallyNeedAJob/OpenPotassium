// Link coverage for the DrawingAPI object surface.
// Instantiating and destroying every concrete type forces the linker to
// resolve each vtable slot -- this is the check the header banner says the
// tree never had. Compiled and linked by build_all.bat.
#include "Drawing.h"
#include "Renderer.h"

#include <cstdio>

using namespace potassium::render;

int main() {
    std::vector<Vec3> verts;

    {
        DrawingAPI::CircleType   circle(1.5f);
        DrawingAPI::SquareType   square(2.0f);
        DrawingAPI::LineType     line(1.0f);
        DrawingAPI::QuadType     quad(1.0f);
        DrawingAPI::TriangleType tri(1.0f);
        DrawingAPI::TextType     text(1.0f);
        DrawingAPI::ImageType    image(1.0f);
        DrawingAPI::FontType     font(1.0f);
        DrawingAPI::ShaderType   shader(1.0f);

        circle.SetVisible(true);  circle.SetColor(Color4{1, 0, 0, 1}); circle.SetZIndex(3);
        square.SetVisible(true);  square.SetColor(Color4{0, 1, 0, 1}); square.SetZIndex(2);
        line.SetVisible(true);    line.SetColor(Color4{0, 0, 1, 1});   line.SetZIndex(1);
        quad.SetVisible(true);    quad.SetColor(Color4{1, 1, 1, 1});   quad.SetZIndex(0);
        tri.SetVisible(true);     tri.SetColor(Color4{1, 1, 0, 1});    tri.SetZIndex(4);
        text.SetVisible(true);    text.SetColor(Color4{0, 1, 1, 1});   text.SetZIndex(5);
        image.SetVisible(true);   image.SetColor(Color4{1, 0, 1, 1});  image.SetZIndex(6);
        font.SetVisible(true);    font.SetColor(Color4{0.5f, 0.5f, 0.5f, 1});
        shader.SetVisible(true);  shader.SetColor(Color4{0, 0, 0, 1}); shader.SetZIndex(7);
    }

    {
        ImmediateDrawingAPI::LineType      line;
        ImmediateDrawingAPI::RectangleType rect;
        ImmediateDrawingAPI::QuadType      quad;
        ImmediateDrawingAPI::TriangleType  tri;
        ImmediateDrawingAPI::CircleType    circle;
        ImmediateDrawingAPI::TextType      text;

        line.a = Vec2{0, 0}; line.b = Vec2{100, 100}; line.thickness = 2.0f;
        rect.top_left = Vec2{10, 10}; rect.size = Vec2{50, 40};
        quad.points = Vec4{0, 0, 64, 64};
        tri.a = Vec2{0, 0}; tri.b = Vec2{32, 0}; tri.c = Vec2{16, 32};
        circle.center = Vec2{80, 80}; circle.radius = 20.0f; circle.filled = false;
        text.text = "Plex"; text.position = Vec2{5, 5}; text.size = 14.0f;

        line.Append(verts);
        rect.Append(verts);
        quad.Append(verts);
        tri.Append(verts);
        circle.Append(verts);
        text.Append(verts);
    }

    // 6 per segment for the ring, 6 for the line, 6 for the rect outline,
    // 24 for the quad, 18 for the triangle, 288 for the circle, 24 for the text.
    std::printf("verts=%zu registry=%zu\n",
                verts.size(), ObjectRegistry::instance().size());
    return verts.size() == 0 ? 1 : 0;
}