#pragma once
// Shader plumbing shared by both drawing families. The compile entry points are
// reconstructions of 0x1800D5BD0 (immediate, vs_4_0/ps_4_0) and 0x18025D4C0
// (object path, vs_5_0/ps_5_0 + D3DReflect).

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "Drawing.h"
#include "Text.h"

#include <d3d11.h>
// ID3DBlob arrives with d3dcommon.h via d3d11.h; declaring it again makes it a
// distinct type and D3DCompile then rejects the out-parameter.

namespace potassium::render {

struct ShaderPair {
    ID3DBlob*           vs = nullptr;
    ID3DBlob*           ps = nullptr;
    ID3D11VertexShader* vs_object = nullptr;
    ID3D11PixelShader*  ps_object = nullptr;
    ID3D11InputLayout*  layout = nullptr;
    unsigned int        constant_buffers = 0;
    std::string         error;
};

bool compile_immediate_shaders(ShaderPair& pair, std::string& error);
bool compile_object_shaders(ShaderPair& pair, std::string& error);

// One entry per live DrawingAPI object. Ids are monotonic; Remove() unlinks by
// pointer so a destroyed object can never be re-rendered from a stale copy.
class ObjectRegistry {
public:
    static ObjectRegistry& instance();

    void add(DrawingAPI::BaseType* object);
    void remove(DrawingAPI::BaseType* object);
    [[nodiscard]] std::vector<DrawingAPI::BaseType*> snapshot() const;
    [[nodiscard]] std::size_t size() const;

private:
    ObjectRegistry() = default;

    mutable std::mutex                                          mutex_;
    std::unordered_map<unsigned int, DrawingAPI::BaseType*>     objects_;
    unsigned int                                                next_id_ = 0;
};

// Submits the registry to a device. The caller owns the device, the context and
// the render targets -- the overlay path gets them from the Present hook, an
// offline harness from D3D11CreateDevice -- so this owns only what the geometry
// needs: programs, input layout, vertex buffer, constant buffer, sampler, and the
// 1x1 white texture that stands in for a missing image.
class FrameRenderer {
public:
    struct Vertex {
        float x, y;        // POSITION, pixels before projection
        float r, g, b, a;  // COLOR
        float u, v;        // TEXCOORD0
    };

    FrameRenderer() = default;
    FrameRenderer(const FrameRenderer&) = delete;
    FrameRenderer& operator=(const FrameRenderer&) = delete;
    ~FrameRenderer();

    // Compiles the object programs, builds the input layout from the vertex
    // shader signature, and allocates the device-side buffers. Safe to call
    // again with a different device: the previous set is released first.
    bool initialize(ID3D11Device* device, std::string& error);
    void shutdown();

    // Walks ObjectRegistry::snapshot(), emits geometry, uploads it, and issues
    // the draw. `target` may be null when the caller has already bound its own
    // render target. Width and height are the current backbuffer size.
    void render(ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                float width, float height);

    struct Stats {
        std::size_t objects = 0;    // visible objects the registry reported
        std::size_t submitted = 0;  // objects that produced triangles
        std::size_t skipped = 0;    // objects that could not be turned into geometry
        std::size_t text = 0;       // TextType objects that reached the glyph atlas
        std::size_t images = 0;     // ImageType objects that decoded
        std::size_t vertices = 0;
        std::size_t draws = 0;      // one per texture change, so batched shapes cost one
        bool        draw_issued = false;  // the draw call was actually submitted
    };
    [[nodiscard]] const Stats& stats() const noexcept { return stats_; }
    [[nodiscard]] bool ready() const noexcept { return pipeline_ok_; }
    // The geometry as it was staged for the last frame, for harnesses.
    [[nodiscard]] const std::vector<Vertex>& last_vertices() const noexcept { return staging_; }

private:
    bool build_pipeline(ID3D11Device* device, std::string& error);
    bool ensure_capacity(ID3D11Device* device, std::size_t vertices);
    void release_device_objects();

    // Geometry is batched by texture: shapes share the white texel, text shares
    // the atlas, and every distinct image gets its own run. Reordering into
    // three passes would break the z index, so runs are cut where the texture
    // changes and drawn in the order they were staged.
    struct Run {
        ID3D11ShaderResourceView* texture = nullptr;
        std::size_t               first = 0;
        std::size_t               count = 0;
    };
    std::vector<Run> runs_;

    ID3D11VertexShader*       vs_ = nullptr;
    ID3D11PixelShader*        ps_ = nullptr;
    ID3D11InputLayout*        layout_ = nullptr;
    ID3D11Buffer*             vertex_buffer_ = nullptr;
    ID3D11Buffer*             constants_ = nullptr;
    ID3D11ShaderResourceView* white_ = nullptr;
    ID3D11SamplerState*       sampler_ = nullptr;
    ID3D11BlendState*         blend_ = nullptr;
    ID3D11RasterizerState*    raster_ = nullptr;
    ID3D11DepthStencilState*  depth_ = nullptr;
    GlyphAtlas                atlas_;
    ImageCache                images_;
    ID3D11Device*             device_ = nullptr;
    std::size_t               capacity_ = 0;
    std::vector<Vertex>       staging_;
    Stats                     stats_{};
    bool                      pipeline_ok_ = false;
};

}  // namespace potassium::render
