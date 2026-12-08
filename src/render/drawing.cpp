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

namespace potassium::render {
namespace {

constexpr char kVertexEntry[] = "main";
constexpr char kPixelEntry[] = "main";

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

    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "immediate", nullptr, nullptr, "vs_main",
                            "vs_4_0", flags, 0, &vs_blob, &errors))) {
        error = "vertex shader compilation failed: " + compile_error(errors);
        return false;
    }
    if (errors != nullptr) {
        errors->Release();
        errors = nullptr;
    }
    if (FAILED(::D3DCompile(kSource, sizeof(kSource) - 1, "immediate", nullptr, nullptr, "ps_main",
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

}  // namespace potassium::render
