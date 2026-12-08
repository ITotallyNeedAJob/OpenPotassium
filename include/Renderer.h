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

}  // namespace potassium::render
