#include "Hook.h"

#include <dxgi1_4.h>  // IDXGISwapChain3, for the current back buffer index

namespace potassium::render {
namespace {

constexpr std::size_t kPresentSlot = 8;  // IUnknown(3) + IDXGIObject(4) + Present
constexpr wchar_t     kProbeClass[] = L"PotassiumPresentProbe";

LRESULT CALLBACK probe_window(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    return ::DefWindowProcW(window, message, wparam, lparam);
}

// A hidden window for the throwaway chain. Its only purpose is to give
// CreateSwapChain a valid HWND so DXGI produces a real IDXGISwapChain whose
// vtable is the one every other chain in the process shares.
HWND create_probe_window() {
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW description = {};
        description.cbSize = sizeof(description);
        description.lpfnWndProc = &probe_window;
        description.hInstance = ::GetModuleHandleW(nullptr);
        description.lpszClassName = kProbeClass;
        if (::RegisterClassExW(&description) == 0 && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return nullptr;
        }
        registered = true;
    }
    return ::CreateWindowExW(0, kProbeClass, L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr,
                             ::GetModuleHandleW(nullptr), nullptr);
}

}  // namespace

PresentHook& PresentHook::instance() {
    static PresentHook hook;
    return hook;
}

HRESULT WINAPI PresentHook::detour(IDXGISwapChain* chain, UINT sync, UINT flags) {
    PresentHook& hook = instance();
    PresentFn forward = hook.original_;
    if (chain != nullptr && chain != hook.dummy_) hook.render_frame(chain);
    return forward != nullptr ? forward(chain, sync, flags) : E_FAIL;
}

bool PresentHook::install(FrameRenderer* renderer, std::string& error) {
    std::lock_guard<std::mutex> guard(mutex_);
    if (installed_) return true;
    if (renderer == nullptr) {
        error = "no renderer";
        return false;
    }
    renderer_ = renderer;

    DXGI_SWAP_CHAIN_DESC description = {};
    description.BufferCount = 1;
    description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.BufferDesc.Width = 8;
    description.BufferDesc.Height = 8;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.OutputWindow = create_probe_window();
    description.SampleDesc.Count = 1;
    description.Windowed = TRUE;
    description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    if (description.OutputWindow == nullptr) {
        error = "probe window creation failed";
        return false;
    }

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                                        D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL reached = D3D_FEATURE_LEVEL_11_0;
    HRESULT created = ::D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                          D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
                                          ARRAYSIZE(levels), D3D11_SDK_VERSION, &device,
                                          &reached, &context);
    if (FAILED(created)) {
        // A machine with no usable adapter still gets a hook: WARP is slower and
        // wrong for an overlay, but it is a device, and the vtable is identical.
        created = ::D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
                                      D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels,
                                      ARRAYSIZE(levels), D3D11_SDK_VERSION, &device, &reached,
                                      &context);
    }
    if (FAILED(created)) {
        error = "no device for the probe chain";
        return false;
    }

    IDXGIDevice* dxgi_device = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory* factory = nullptr;
    IDXGISwapChain* chain = nullptr;
    if (FAILED(device->QueryInterface(__uuidof(IDXGIDevice),
                                       reinterpret_cast<void**>(&dxgi_device))) ||
        FAILED(dxgi_device->GetAdapter(&adapter)) ||
        FAILED(adapter->GetParent(__uuidof(IDXGIFactory), reinterpret_cast<void**>(&factory))) ||
        FAILED(factory->CreateSwapChain(device, &description, &chain))) {
        if (factory != nullptr) factory->Release();
        if (adapter != nullptr) adapter->Release();
        if (dxgi_device != nullptr) dxgi_device->Release();
        context->Release();
        device->Release();
        error = "probe chain creation failed";
        return false;
    }
    factory->Release();
    adapter->Release();
    dxgi_device->Release();
    context->Release();
    device->Release();

    void** entries = *reinterpret_cast<void***>(chain);
    slot_ = entries + kPresentSlot;
    original_ = reinterpret_cast<PresentFn>(*slot_);
    if (original_ == nullptr) {
        chain->Release();
        error = "Present resolved to null";
        return false;
    }

    DWORD previous = 0;
    if (!::VirtualProtect(slot_, sizeof(void*), PAGE_READWRITE, &previous)) {
        chain->Release();
        error = "the swap chain vtable is not writable";
        return false;
    }
    *slot_ = reinterpret_cast<void*>(&PresentHook::detour);
    ::VirtualProtect(slot_, sizeof(void*), previous, &previous);

    // The probe chain keeps working through the detour; it is filtered out by
    // pointer so it can never render the overlay into its own 8x8 backbuffer.
    dummy_ = chain;
    installed_ = true;
    error.clear();
    return true;
}

void PresentHook::uninstall() {
    std::lock_guard<std::mutex> guard(mutex_);
    if (!installed_) return;

    DWORD previous = 0;
    if (slot_ != nullptr && ::VirtualProtect(slot_, sizeof(void*), PAGE_READWRITE, &previous)) {
        *slot_ = reinterpret_cast<void*>(original_);
        ::VirtualProtect(slot_, sizeof(void*), previous, &previous);
    }
    slot_ = nullptr;
    original_ = nullptr;

    for (auto& target : targets_) {
        if (target.second != nullptr) target.second->Release();
    }
    targets_.clear();
    if (context_ != nullptr) {
        context_->Release();
        context_ = nullptr;
    }
    if (device_ != nullptr) {
        device_->Release();
        device_ = nullptr;
    }
    if (dummy_ != nullptr) {
        dummy_->Release();
        dummy_ = nullptr;
    }
    installed_ = false;
}

ID3D11RenderTargetView* PresentHook::target_for(ID3D11Device* device, IDXGISwapChain* chain,
                                               UINT index) {
    ID3D11Texture2D* buffer = nullptr;
    if (FAILED(chain->GetBuffer(index, __uuidof(ID3D11Texture2D),
                                reinterpret_cast<void**>(&buffer)))) {
        return nullptr;
    }
    ID3D11RenderTargetView* view = nullptr;
    const HRESULT created = device->CreateRenderTargetView(buffer, nullptr, &view);
    buffer->Release();
    if (FAILED(created)) return nullptr;
    targets_[index] = view;
    return view;
}

void PresentHook::render_frame(IDXGISwapChain* chain) {
    if (inside_ || renderer_ == nullptr) return;
    inside_ = true;

    if (device_ == nullptr) {
        if (FAILED(chain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device_)))) {
            inside_ = false;
            return;
        }
        device_->GetImmediateContext(&context_);
        std::string error;
        if (!renderer_->initialize(device_, error)) {
            error_ = error;
            inside_ = false;
            return;
        }
    }

    DXGI_SWAP_CHAIN_DESC description = {};
    if (FAILED(chain->GetDesc(&description))) {
        inside_ = false;
        return;
    }
    const float width = static_cast<float>(description.BufferDesc.Width);
    const float height = static_cast<float>(description.BufferDesc.Height);
    if (width <= 0.0f || height <= 0.0f) {
        inside_ = false;
        return;
    }

    UINT index = 0;
    IDXGISwapChain3* modern = nullptr;
    if (SUCCEEDED(chain->QueryInterface(__uuidof(IDXGISwapChain3),
                                        reinterpret_cast<void**>(&modern)))) {
        index = modern->GetCurrentBackBufferIndex();
        modern->Release();
    } else if (description.BufferCount > 1) {
        index = 0;
    }

    ID3D11RenderTargetView* target = nullptr;
    const auto found = targets_.find(index);
    if (found != targets_.end()) target = found->second;
    if (target == nullptr) target = target_for(device_, chain, index);

    if (target != nullptr && context_ != nullptr) {
        renderer_->render(context_, target, width, height);
        frames_ += 1;
    }
    inside_ = false;
}

}  // namespace potassium::render
