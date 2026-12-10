// End-to-end check of the dispatcher: spawn a host, inject the probe payload,
// wait for the marker, and report what the remote loader actually returned.
#include "dispatcher.hpp"
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
std::wstring SelfDirectory() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring full(path);
    const size_t slash = full.find_last_of(L'\\');
    return slash == std::wstring::npos ? std::wstring() : full.substr(0, slash + 1);
}

bool FileExists(const wchar_t* path) {
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
}  // namespace

int main() {
    const std::wstring dir = SelfDirectory();
    const std::wstring payload = dir + L"probe_payload.dll";
    const std::wstring marker  = dir + L"probe_marker.txt";

    if (!FileExists(payload.c_str())) {
        std::printf("payload missing: probe_payload.dll\n");
        return 2;
    }
    DeleteFileW(marker.c_str());

    wchar_t environment[512] = {};
    wcscpy_s(environment, L"POTASSIUM_PROBE_MARKER=");
    wcscat_s(environment, marker.c_str());
    wcscat_s(environment, L"\0");

    STARTUPINFOW startup = {};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION host = {};
    std::wstring command = L"cmd.exe /c ping -n 30 127.0.0.1 >nul";
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE,
                        0, nullptr, nullptr,
                        &startup, &host)) {
        std::printf("could not spawn host, error %lu\n",
                    static_cast<unsigned long>(GetLastError()));
        return 2;
    }
    WaitForInputIdle(host.hProcess, 10000);

    uint32_t pid = 0;
    void* remoteBase = nullptr;
    const auto status = potassium::inject::InjectModule("cmd", payload.c_str(),
                                                       &pid, &remoteBase);
    std::printf("inject status : %s\n", potassium::inject::Describe(status));
    std::printf("target pid    : %lu (host %lu)\n",
                static_cast<unsigned long>(pid),
                static_cast<unsigned long>(host.dwProcessId));
    std::printf("remote base   : %p\n", remoteBase);

    // The payload creates the file and then fills it, and this side can see the
    // create before the write: wait for content, not for existence.
    char content[64] = {};
    for (int i = 0; i < 100 && content[0] == 0; ++i) {
        std::FILE* f = nullptr;
        if (_wfopen_s(&f, marker.c_str(), L"rb") == 0 && f != nullptr) {
            std::fread(content, 1, sizeof content - 1, f);
            std::fclose(f);
        }
        if (content[0] == 0) Sleep(50);
    }
    const bool marked = content[0] != 0;
    std::printf("marker        : %s %s\n", marked ? "written" : "absent", content);

    TerminateProcess(host.hProcess, 0);
    CloseHandle(host.hThread);
    CloseHandle(host.hProcess);

    // The pid in the marker is the only proof that the write happened inside
    // the target rather than here.
    char expected[32] = {};
    std::snprintf(expected, sizeof expected, "pid=%lu", static_cast<unsigned long>(host.dwProcessId));
    const bool ok = status == potassium::inject::Status::Ok && marked &&
                    pid == host.dwProcessId &&
                    std::strncmp(content, expected, std::strlen(expected)) == 0;
    std::printf("RESULT=%s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}