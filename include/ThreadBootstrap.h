#pragma once
// 0x1801F64C0 (1,676 bytes) — the module's post-CRT initialiser. Runs once from
// DllMain PROCESS_ATTACH with lpReserved == 1, then hands the engine off to a
// worker thread started at 0x1801FDEB0 (8,173 bytes).
//
// Sequence recovered from the decompilation:
//   1. AddVectoredExceptionHandler(1, Handler)  — first-chance, before anything else
//   2. %LOCALAPPDATA% expansion via getenv
//   3. std::filesystem::create_directories(<data>/Potassium)
//   4. std::filesystem::create_directories(<data>/Potassium/autoexec)
//   5. std::filesystem::create_directories(<data>/Potassium/workspace)
//   6. Cache-directory pointer installed into the module global
//
// The handler is first-chance (First == 1) and registered before the data
// directories exist, so a fault during filesystem setup is still caught.
//
// Steps 2-5 are re-run on every process attach; the create_directories calls are
// noexcept in the original except for the standard error_code path, which throws
// the string "create_directories".

#include <windows.h>
#include <string>

#include "Autoexec.h"

namespace potassium {

struct Paths {
    std::wstring app_data;      // %LOCALAPPDATA%\Potassium
    std::wstring autoexec;      // ...\Potassium\autoexec
    std::wstring workspace;     // ...\Potassium\workspace
    std::wstring logs;          // ...\Potassium\logs   (opened lazily)
};

class ModuleBoot {
public:
    static ModuleBoot& instance();

    // Called from DllMain. True when the hand-off to the worker succeeded.
    bool attach(HMODULE module, LPVOID reserved);
    void detach();

    const Paths& paths() const noexcept { return paths_; }
    HANDLE       worker() const noexcept { return worker_; }

    // The engine only does anything useful inside the client, and the module can
    // be mapped before the loader has finished bringing the client up. Discovery
    // is bounded: it polls the module list for a fixed budget and then reports
    // what it found, so a payload in the wrong process fails rather than spins.
    static constexpr DWORD kClientWaitMs = 5000;
    bool          client_ready() const noexcept { return client_ != nullptr; }
    std::size_t   client_wait_ms() const noexcept { return client_wait_ms_; }
    const executor::AutoexecReport& autoexec() const noexcept { return autoexec_; }
    const wchar_t* client_image() const noexcept { return client_image_; }

private:
    ModuleBoot() = default;

    bool install_paths();
    bool start_worker();
    void await_client();

    Paths      paths_{};
    HMODULE    client_ = nullptr;
    std::size_t client_wait_ms_ = 0;
    executor::AutoexecReport autoexec_{};
    const wchar_t* client_image_ = L"RobloxPlayerBeta.exe";
    HMODULE    module_ = nullptr;
    HANDLE   worker_ = nullptr;
    PVOID    handler_ = nullptr;
    bool     attached_ = false;
};

}  // namespace potassium
