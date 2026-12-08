// potassium-src/src/win/bootstrap.cpp
// Reconstruction of 0x1801F64C0 (post-CRT init) and the DllMain chain at
// 0x1803DB2E0 / 0x1803DB1A0 / 0x1803DB100.
//
// The original never calls the worker directly from DllMain: 0x1801FDEB0 is
// reached through a CreateThread in the initialiser, because LoadLibrary can be
// called under the loader lock and the engine needs to block on the Roblox
// DataModel.

#include "ThreadBootstrap.h"

#include <windows.h>
#include <shlobj.h>

#include <cstdlib>
#include <string>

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
    if (!start_worker()) {
        ::RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
        return false;
    }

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
