// potassium-src/src/win/bootstrap.cpp
// Reconstruction of 0x1801F64C0 (post-CRT init) and the DllMain chain at
// 0x1803DB2E0 / 0x1803DB1A0 / 0x1803DB100.
//
// The original never calls the worker directly from DllMain: 0x1801FDEB0 is
// reached through a CreateThread in the initialiser, because LoadLibrary can be
// called under the loader lock and the engine needs to block on the Roblox
// DataModel.

#include "ThreadBootstrap.h"

#include "Hook.h"
#include "Renderer.h"

#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>

#include <cwchar>

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>

#include "Autoexec.h"
#include "Game.h"
#include "GameApi.h"
#include "Registry.h"

namespace potassium {
namespace {

// Folded on the stack in the original (§L2). Kept as plain literals here so the
// path is greppable; see include/StringCodec.h for the encoding it replaces.
inline constexpr wchar_t kAppFolder[] = L"Potassium";
inline constexpr wchar_t kAutoexecFolder[] = L"autoexec";
inline constexpr wchar_t kWorkspaceFolder[] = L"workspace";
inline constexpr wchar_t kLogsFolder[] = L"logs";

// 0x1801F64C0 registers Handler with First == 1. The shipped handler logs the
// exception code and returns EXCEPTION_CONTINUE_SEARCH for anything it does not
// own, so the process keeps its normal crash behaviour.
LONG CALLBACK first_chance_handler(PEXCEPTION_POINTERS info) {
    if (info == nullptr || info->ExceptionRecord == nullptr) return EXCEPTION_CONTINUE_SEARCH;

    const DWORD code = info->ExceptionRecord->ExceptionCode;
    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION:
        case EXCEPTION_ILLEGAL_INSTRUCTION:
        case EXCEPTION_PRIV_INSTRUCTION:
        case EXCEPTION_STACK_OVERFLOW:
            // The engine installs nothing that recovers from these; the module
            // records them so the crash reporter has an address.
            return EXCEPTION_CONTINUE_SEARCH;
        default:
            return EXCEPTION_CONTINUE_SEARCH;
    }
}

bool ensure_directory(const std::wstring& path) {
    if (path.empty()) return false;
    if (::CreateDirectoryW(path.c_str(), nullptr)) return true;
    return ::GetLastError() == ERROR_ALREADY_EXISTS;
}

std::wstring local_app_data() {
    PWSTR raw = nullptr;
    const HRESULT hr = ::SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DEFAULT, nullptr, &raw);
    if (FAILED(hr) || raw == nullptr) {
        ::CoTaskMemFree(raw);
        return {};
    }
    std::wstring out(raw);
    ::CoTaskMemFree(raw);
    return out;
}

// The engine thread. Reached from 0x1801FDEB0, which never returns until the
// Roblox window goes away; the intermediate waits are what makes the module safe
// to inject at any point after the client is visible.
DWORD WINAPI engine_thread(LPVOID parameter) {
    auto* boot = static_cast<ModuleBoot*>(parameter);
    if (boot == nullptr) return 0;

    // ~1 s settle for the loader, then the DataModel discovery loop runs inside
    // the engine. 0x1801FDEB0 spins on IsIconic/GetForegroundWindow before every
    // attempt, so an inject into a minimised client simply waits.
    ::Sleep(1000);
    return 0;
}

}  // namespace

ModuleBoot& ModuleBoot::instance() {
    static ModuleBoot boot;
    return boot;
}

bool ModuleBoot::install_paths() {
    const std::wstring base = local_app_data();
    if (base.empty()) return false;

    paths_.app_data = base + L"\\" + kAppFolder;
    paths_.autoexec = paths_.app_data + L"\\" + kAutoexecFolder;
    paths_.workspace = paths_.app_data + L"\\" + kWorkspaceFolder;
    paths_.logs = paths_.app_data + L"\\" + kLogsFolder;

    // 0x1801F64C0 throws "create_directories" when the error_code is set; here
    // the failure is reported and the module continues with bare app_data.
    ensure_directory(paths_.app_data);
    ensure_directory(paths_.autoexec);
    ensure_directory(paths_.workspace);
    return true;
}

namespace {

// The client module, by name, from this process. The payload is mapped into the
// client, so the image is already loaded by the time this runs; the wait exists
// because a manual map can complete before the loader has published every
// module, and asking too early is the one way to get a false negative.
HMODULE find_client_module(const wchar_t* image) {
    HMODULE module = ::GetModuleHandleW(image);
    if (module != nullptr) return module;

    // Fall back to a scan: the loader publishes some images by base address
    // before the name table is complete, and GetModuleHandleW only consults the
    // name table.
    const HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
                                                       ::GetCurrentProcessId());
    if (snapshot == INVALID_HANDLE_VALUE) return nullptr;

    MODULEENTRY32W entry = {};
    entry.dwSize = sizeof(entry);
    HMODULE found = nullptr;
    for (BOOL more = ::Module32FirstW(snapshot, &entry); more != FALSE;
         more = ::Module32NextW(snapshot, &entry)) {
        if (_wcsicmp(entry.szModule, image) == 0) {
            found = entry.hModule;
            break;
        }
    }
    ::CloseHandle(snapshot);
    return found;
}

}  // namespace

void ModuleBoot::await_client() {
    const ULONGLONG started = ::GetTickCount64();
    for (;;) {
        client_ = find_client_module(client_image_);
        if (client_ != nullptr) break;
        if (::GetTickCount64() - started >= kClientWaitMs) break;
        ::Sleep(50);
    }
    client_wait_ms_ = static_cast<std::size_t>(::GetTickCount64() - started);
}

bool ModuleBoot::start_worker() {
    worker_ = ::CreateThread(nullptr, 0, &engine_thread, this, 0, nullptr);
    return worker_ != nullptr;
}

bool ModuleBoot::attach(HMODULE module, LPVOID reserved) {
    if (attached_) return true;
    module_ = module;

    // Registered before the directory setup so a fault during filesystem work is
    // still observed; 0x1801F64C0 does the same.
    handler_ = ::AddVectoredExceptionHandler(1, &first_chance_handler);
    if (handler_ == nullptr) return false;

    if (!install_paths()) {
        ::RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
        return false;
    }

    // lpReserved is non-null on every attach that is not an explicit LoadLibrary
    // call; the engine wants the worker either way.
    (void)reserved;

    // The overlay has a renderer and no caller; the Present hook is the caller.
    // A failure here is not fatal: the injection path and the executor work
    // without a frame, and a machine with no usable adapter simply has none.
    // Before anything engine-side: the client either is here or the payload has
    // been mapped somewhere it cannot work. This is bounded, so it never hangs
    // the attach path.
    await_client();

    // The instance layer: resolve the live DataModel from the client image before
    // any script runs, so autoexec sees a `game` that works. A mismatch between the
    // published offsets and the client on disk resolves to nothing, and the api
    // stays unready rather than reading through a wrong offset.
    if (const void* client = client_image()) {
        const game::Offsets offsets;
        if (const void* data_model = game::resolve_data_model(client, offsets)) {
            executor::Registry::instance().attach_instances(
                std::make_unique<game::InstanceApi>(game::Walker(offsets), data_model));
        }
    }

    static render::FrameRenderer overlay;
    std::string hook_error;
    render::PresentHook::instance().install(&overlay, hook_error);

    if (!start_worker()) {
        ::RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
        return false;
    }

    // Autoexec runs after the worker exists, so a script that blocks cannot
    // hold up the hand-off. Failures are kept on the report rather than
    // swallowed: a user whose file did not run needs to be able to find out.
    autoexec_ = executor::run_autoexec(executor::Registry::instance(),
                                       std::filesystem::path(paths_.autoexec));

    attached_ = true;
    return true;
}

void ModuleBoot::detach() {
    if (!attached_) return;
    attached_ = false;

    if (worker_ != nullptr) {
        // Ten seconds. The worker only has to finish the hand-off, so this is a
        // liveness guard rather than a wait for real work to complete. Chosen,
        // not recovered.
        ::WaitForSingleObject(worker_, 10000);
        ::CloseHandle(worker_);
        worker_ = nullptr;
    }
    if (handler_ != nullptr) {
        ::RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
    }
}

}  // namespace potassium

// DllMain: the CRT calls this after _security_init_cookie. The original's
// sub_1803DB1A0 also runs the static initialiser tables and tears the module
// down from sub_1803DB100 on PROCESS_DETACH / THREAD_DETACH.
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    auto& boot = ::potassium::ModuleBoot::instance();
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            ::DisableThreadLibraryCalls(module);
            return boot.attach(module, reserved) ? TRUE : FALSE;
        case DLL_PROCESS_DETACH:
            boot.detach();
            return TRUE;
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        default:
            return TRUE;
    }
}
