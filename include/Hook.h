#pragma once
// The Present hook.
//
// The renderer is complete without it, but nothing ever called it: the overlay
// only becomes reachable when a swap chain is presented, and the recovered tree
// never installed that hook. This one patches the shared IDXGISwapChain vtable,
// which every chain in the process is dispatched through, so a single write covers
// the client without needing a trampoline over the original prologue.
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>

#include "Renderer.h"

namespace potassium::render {

class PresentHook {
public:
    static PresentHook& instance();

    // Builds a throwaway chain on a hidden window purely to obtain the vtable
    // address, then swaps the Present entry. `renderer` is initialized against
    // the first real device seen, not against the throwaway one.
    bool install(FrameRenderer* renderer, std::string& error);
    void uninstall();

    [[nodiscard]] bool installed() const noexcept { return installed_; }
    [[nodiscard]] std::size_t frames() const noexcept { return frames_; }
    [[nodiscard]] const std::string& last_error() const noexcept { return error_; }

private:
    PresentHook() = default;
    PresentHook(const PresentHook&) = delete;
    PresentHook& operator=(const PresentHook&) = delete;

    using PresentFn = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);
    static HRESULT WINAPI detour(IDXGISwapChain* chain, UINT sync, UINT flags);

    ID3D11RenderTargetView* target_for(ID3D11Device* device, IDXGISwapChain* chain, UINT index);
    void render_frame(IDXGISwapChain* chain);

    FrameRenderer*            renderer_ = nullptr;
    std::mutex                mutex_;
    PresentFn                 original_ = nullptr;
    void**                    slot_ = nullptr;
    IDXGISwapChain*           dummy_ = nullptr;
    ID3D11Device*             device_ = nullptr;
    ID3D11DeviceContext*      context_ = nullptr;
    std::unordered_map<UINT, ID3D11RenderTargetView*> targets_;
    std::size_t               frames_ = 0;
    std::string               error_;
    bool                      installed_ = false;
    bool                      inside_ = false;
};

}  // namespace potassium::render
