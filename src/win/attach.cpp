// potassium-src/src/win/attach.cpp
// The front-end's half of the attach handshake. See include/Attach.h for why this
// unit stops where it does.
//
// Reconstructed from Potassium.exe at 0x140000000. The decompile does not exist
// for this image -- there is no .i64 for the EXE in this tree -- so every address
// below was reached by hand: resolve the import slots, find the call sites, then
// read outward. The two facts that took the longest to establish are recorded
// where they are used: that CreateProcessW is only reachable through
// std::process::Command, and that the stub path is two joins off the app dir.

#include "Attach.h"

#include <windows.h>
#include <tlhelp32.h>

#include <cstdio>
#include <string>

namespace potassium::win {
namespace {

// LOCALAPPDATA is read as an environment variable, not through
// SHGetKnownFolderPath. The binary reports "LOCALAPPDATA is not set" rather than
// falling back, which is the signature of std::env::var over the shell API -- the
// latter cannot fail that way.
constexpr wchar_t kLocalAppData[] = L"LOCALAPPDATA";
constexpr wchar_t kAppFolder[] = L"Potassium";

std::string to_utf8(const wchar_t* text) {
    if (text == nullptr || *text == L'\0') return {};
    const int need = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (need <= 1) return {};
    // `need` includes the terminator; drop it, unlike the DLL's clipboard path
    // which deliberately keeps it.
    std::string out(static_cast<std::size_t>(need - 1), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), need, nullptr, nullptr);
    return out;
}

std::wstring to_wide(const std::string& text) {
    if (text.empty()) return {};
    const int need = ::MultiByteToWideChar(CP_UTF8, 0, text.data(),
                                           static_cast<int>(text.size()), nullptr, 0);
    if (need <= 0) return {};
    std::wstring out(static_cast<std::size_t>(need), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                          out.data(), need);
    return out;
}

std::wstring join(const std::wstring& base, const std::wstring& part) {
    if (base.empty()) return part;
    std::wstring out = base;
    if (out.back() != L'\\' && out.back() != L'/') out.push_back(L'\\');
    out += part;
    return out;
}

// A handle that closes itself, so no early return can leak one. The binary closes
// by hand on every path, which is the same thing spelled out.
struct Handle {
    HANDLE value = INVALID_HANDLE_VALUE;

    Handle() = default;
    explicit Handle(HANDLE h) : value(h) {}
    ~Handle() {
        if (value != INVALID_HANDLE_VALUE && value != nullptr) ::CloseHandle(value);
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    [[nodiscard]] bool valid() const {
        return value != INVALID_HANDLE_VALUE && value != nullptr;
    }
};

}  // namespace

const char* AttachError::kind_name() const noexcept {
    switch (kind) {
        case AttachKind::NoClient:        return "noClient";
        case AttachKind::InjectorMissing: return "injectorMissing";
        case AttachKind::InjectFailed:    return "injectFailed";
        case AttachKind::ChannelMismatch: return "channelMismatch";
        case AttachKind::CloseFailed:     return "closeFailed";
    }
    return "unknown";
}

std::string app_dir() {
    const DWORD need = ::GetEnvironmentVariableW(kLocalAppData, nullptr, 0);
    if (need == 0) return {};  // "LOCALAPPDATA is not set"

    std::wstring root(static_cast<std::size_t>(need), L'\0');
    const DWORD got = ::GetEnvironmentVariableW(kLocalAppData, root.data(), need);
    if (got == 0 || got >= need) return {};
    root.resize(got);

    return to_utf8(join(root, kAppFolder).c_str());
}

std::string injector_path() {
    const std::string base = app_dir();
    if (base.empty()) return {};
    const std::wstring wide = to_wide(base);
    return to_utf8(join(join(wide, kInjectorDir), kInjectorExeName).c_str());
}

std::string client_image_path(std::uint32_t pid) {
    // PROCESS_QUERY_LIMITED_INFORMATION, not PROCESS_QUERY_INFORMATION: the client
    // runs at a higher integrity level than the frontend, and the limited right is
    // the only one that survives that. Same constant the binary passes at
    // 0x140352368.
    Handle process(::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process.valid()) return {};

    wchar_t buffer[MAX_PATH * 2]{};
    DWORD size = static_cast<DWORD>(std::size(buffer));
    if (!::QueryFullProcessImageNameW(process.value, 0, buffer, &size)) return {};
    return to_utf8(buffer);
}

std::optional<Client> find_client() {
    // TH32CS_SNAPPROCESS = 0x00000002, and the second argument is 0 -- the walk is
    // process-wide. The binary issues exactly this at 0x14035267B.
    Handle snapshot(::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snapshot.valid()) return std::nullopt;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!::Process32FirstW(snapshot.value, &entry)) return std::nullopt;

    do {
        if (::lstrcmpiW(entry.szExeFile, kClientExeName) != 0) continue;

        Client client;
        client.pid = entry.th32ProcessID;
        client.image_path = client_image_path(client.pid);
        // A pid with no readable image is a client that exited mid-walk. The
        // binary keeps looking rather than reporting NoClient, because a second
        // instance is often alive behind the first.
        if (client.image_path.empty()) continue;
        return client;
    } while (::Process32NextW(snapshot.value, &entry));

    return std::nullopt;
}

std::string install_dir_of(const std::string& image_path) {
    if (image_path.empty()) return {};
    const std::size_t cut = image_path.find_last_of("\\/");
    if (cut == std::string::npos) return {};
    return image_path.substr(0, cut);
}

std::optional<AttachError> attach(std::uint32_t pid) {
    AttachError error;
    error.pid = pid;

    // Step 1. The client's own directory, which is what the webview reports as
    // installDir and what "repair" keys off.
    error.install_dir = install_dir_of(client_image_path(pid));

    // Step 2. Resolve the stub. Two joins: <app dir>\bin\Potassium.exe.
    const std::string stub = injector_path();
    if (stub.empty()) {
        error.kind = AttachKind::NoClient;
        error.message = kNoClientMessage;
        return error;
    }

    const std::wstring stub_wide = to_wide(stub);
    if (::GetFileAttributesW(stub_wide.c_str()) == INVALID_FILE_ATTRIBUTES) {
        // Step 3. Missing stub. This is the AV path -- the vendor's own copy says
        // so -- and it is why the message tells the user to restart rather than
        // to retry, since the file is gone until the app re-fetches it.
        error.kind = AttachKind::InjectorMissing;
        error.message = kInjectorMissingMessage;
        return error;
    }

    // Step 4. One argument: the pid, formatted base 10. The binary builds that
    // string at 0x140351523 with a radix-10 helper, then wraps it as an OsString
    // at 0x140b8b620. There is no --pid flag and no second argument.
    std::wstring command = L"\"" + stub_wide + L"\" " + std::to_wstring(pid);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION info{};

    // CREATE_NO_WINDOW only. The binary does not pass CREATE_SUSPENDED, does not
    // request a new console, and does not set inherit handles -- the stub needs no
    // inherited state because the pid is the entire contract.
    if (!::CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE,
                          kCreationFlags, nullptr, nullptr, &startup, &info)) {
        error.kind = AttachKind::InjectFailed;
        error.message = std::string(kInjectFailedPrefix) +
                        std::to_string(static_cast<long long>(::GetLastError())) + ").";
        return error;
    }

    Handle child_process(info.hProcess);
    Handle child_thread(info.hThread);

    // Step 5. Wait for the stub to finish, then read its exit code. A stub that
    // hangs leaves the command hanging too -- there is no timeout in the binary,
    // and adding one here would invent behaviour it does not have.
    ::WaitForSingleObject(child_process.value, INFINITE);

    DWORD code = 1;
    if (!::GetExitCodeProcess(child_process.value, &code)) code = 1;

    if (code != 0) {
        // Step 6. Non-zero exit. The code is the stub's own -- 0xC0 is what a
        // loader returns when the payload's build channel does not match the
        // stub's, which is the channelMismatch variant's other half.
        error.kind = (code == 0xC0) ? AttachKind::ChannelMismatch : AttachKind::InjectFailed;
        error.message = std::string(kInjectFailedPrefix) + std::to_string(code) + ").";
        return error;
    }

    return std::nullopt;
}

std::optional<AttachError> close_client(std::uint32_t pid) {
    // PROCESS_TERMINATE = 0x0001. Note this is a separate entry point from attach:
    // nothing in the attach path terminates the client, and the two commands are
    // dispatched independently.
    Handle process(::OpenProcess(PROCESS_TERMINATE, FALSE, pid));

    AttachError error;
    error.pid = pid;
    error.install_dir = install_dir_of(client_image_path(pid));

    if (!process.valid()) {
        error.kind = AttachKind::CloseFailed;
        error.message = std::string(kCloseFailedPrefix) +
                        std::to_string(static_cast<long long>(::GetLastError()));
        return error;
    }

    if (!::TerminateProcess(process.value, 0)) {
        error.kind = AttachKind::CloseFailed;
        error.message = std::string(kCloseFailedPrefix) +
                        std::to_string(static_cast<long long>(::GetLastError()));
        return error;
    }

    return std::nullopt;
}

}  // namespace potassium::win
