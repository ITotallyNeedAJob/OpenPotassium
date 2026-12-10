// Headless proof that the Present hook reaches the renderer.
//
// A real swap chain on a real (offscreen) window, the hook installed the way the
// module installs it, one object in the registry, one Present. If the detour, the
// lazy device hand-off or the back buffer view were wrong, the frame counter or
// the renderer statistics would stay at zero.
#include "Drawing.h"
#include "Hook.h"
#include "Renderer.h"

#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <cstdio>

namespace {

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    return ::DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace

int main() {
    WNDCLASSEXW description = {};
    description.cbSize = sizeof(description);
    description.lpfnWndProc = &window_proc;
    description.hInstance = ::GetModuleHandleW(nullptr);
    description.lpszClassName = L"PotassiumHookSelftest";
    ::RegisterClassExW(&description);

    HWND window = ::CreateWindowExW(0, description.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0,
                                    160, 160, nullptr, nullptr, description.hInstance, nullptr);
    if (window == nullptr) {
        std::printf("window creation failed\n");
        return 2;
    }

    DXGI_SWAP_CHAIN_DESC chain_description = {};
    chain_description.BufferCount = 1;
    chain_description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    chain_description.BufferDesc.Width = 160;
    chain_description.BufferDesc.Height = 160;
    chain_description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    chain_description.OutputWindow = window;
    chain_description.SampleDesc.Count = 1;
    chain_description.Windowed = TRUE;
    chain_description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* chain = nullptr;
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                                        D3D_FEATURE_LEVEL_10_0};
    HRESULT created = ::D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, ARRAYSIZE(levels),
        D3D11_SDK_VERSION, &chain_description, &chain, &device, &level, &context);
    if (FAILED(created)) {
        created = ::D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, ARRAYSIZE(levels),
            D3D11_SDK_VERSION, &chain_description, &chain, &device, &level, &context);
    }
    if (FAILED(created)) {
        std::printf("device and chain creation failed: 0x%08lX\n",
                    static_cast<unsigned long>(created));
        return 2;
    }

    potassium::render::FrameRenderer renderer;
    potassium::render::PresentHook& hook = potassium::render::PresentHook::instance();

    std::string error;
    const bool installed = hook.install(&renderer, error);
    std::printf("install=%d%s%s\n", installed ? 1 : 0, installed ? "" : " error=",
                installed ? "" : error.c_str());
    if (!installed) return 1;

    potassium::render::DrawingAPI::SquareType square(1.0f);
    square.position = {16.0f, 16.0f};
    square.size = {64.0f, 64.0f};
    square.filled = true;
    square.SetColor({1.0f, 0.0f, 0.0f, 1.0f});

    for (int frame = 0; frame < 2; ++frame) {
        const HRESULT presented = chain->Present(0, 0);
        context->Flush();
        std::printf("present %d: hresult=0x%08lX\n", frame,
                    static_cast<unsigned long>(presented));
    }

    const std::size_t frames = hook.frames();
    const auto& stats = renderer.stats();
    std::printf("frames=%zu objects=%zu submitted=%zu draws=%zu vertices=%zu\n", frames,
                stats.objects, stats.submitted, stats.draws, stats.vertices);

    hook.uninstall();
    chain->Release();
    context->Release();
    device->Release();
    ::DestroyWindow(window);

    // Two presents, and the renderer must have submitted geometry into the back
    // buffer at least once for the frame counter to mean anything.
    const bool pass = frames == 2 && stats.submitted == 1;
    std::printf("RESULT=%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
