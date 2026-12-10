// The stub's dispatcher, written against the recovered resolver.
//
// Order, and why the order is what it is:
//
//   1. every primitive is resolved by name before the target is touched, so a
//      missing export fails before any handle exists;
//   2. the path is written into the target first and freed last, because the
//      remote loader thread reads it while it runs;
//   3. the loader thread is waited on and its exit code checked, because a
//      CreateRemoteThread that returns a handle proves nothing about load;
//   4. every handle and every allocation is released on every path.
#include "dispatcher.hpp"
#include "resolver.hpp"
#include <Windows.h>
#include <TlHelp32.h>
#include <cwchar>
#include <cstring>

namespace potassium::inject {
namespace {

using CreateToolhelp32SnapshotFn = HANDLE(WINAPI*)(DWORD, DWORD);
using Process32FirstWFn          = BOOL(WINAPI*)(HANDLE, LPPROCESSENTRY32W);
using Process32NextWFn           = BOOL(WINAPI*)(HANDLE, LPPROCESSENTRY32W);
using OpenProcessFn              = HANDLE(WINAPI*)(DWORD, BOOL, DWORD);
using VirtualAllocExFn           = LPVOID(WINAPI*)(HANDLE, LPVOID, SIZE_T, DWORD, DWORD);
using VirtualFreeExFn            = BOOL(WINAPI*)(HANDLE, LPVOID, SIZE_T, DWORD);
using WriteProcessMemoryFn       = BOOL(WINAPI*)(HANDLE, LPVOID, LPCVOID, SIZE_T, SIZE_T*);
using CreateRemoteThreadFn       = HANDLE(WINAPI*)(HANDLE, LPSECURITY_ATTRIBUTES, SIZE_T,
                                                  LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
using WaitForSingleObjectFn      = DWORD(WINAPI*)(HANDLE, DWORD);
using GetExitCodeThreadFn        = BOOL(WINAPI*)(HANDLE, LPDWORD);
using CloseHandleFn              = BOOL(WINAPI*)(HANDLE);

struct Primitives {
    CreateToolhelp32SnapshotFn snap = nullptr;
    Process32FirstWFn          first = nullptr;
    Process32NextWFn           next = nullptr;
    OpenProcessFn              open = nullptr;
    VirtualAllocExFn           alloc = nullptr;
    VirtualFreeExFn            free = nullptr;
    WriteProcessMemoryFn       write = nullptr;
    CreateRemoteThreadFn       thread = nullptr;
    WaitForSingleObjectFn      wait = nullptr;
    GetExitCodeThreadFn        exitCode = nullptr;
    CloseHandleFn              close = nullptr;
    void*                      loadLibrary = nullptr;
    bool ok = false;
};

template <typename Fn>
void Bind(Fn& slot, const char* module, const char* procedure) {
    slot = reinterpret_cast<Fn>(resolve::resolve(module, procedure));
}

const Primitives& Get() {
    static const Primitives primitives = [] {
        Primitives p;
        Bind(p.snap,       "kernel32.dll", "CreateToolhelp32Snapshot");
        Bind(p.first,      "kernel32.dll", "Process32FirstW");
        Bind(p.next,       "kernel32.dll", "Process32NextW");
        Bind(p.open,       "kernel32.dll", "OpenProcess");
        Bind(p.alloc,      "kernel32.dll", "VirtualAllocEx");
        Bind(p.free,       "kernel32.dll", "VirtualFreeEx");
        Bind(p.write,      "kernel32.dll", "WriteProcessMemory");
        Bind(p.thread,     "kernel32.dll", "CreateRemoteThread");
        Bind(p.wait,       "kernel32.dll", "WaitForSingleObject");
        Bind(p.exitCode,   "kernel32.dll", "GetExitCodeThread");
        Bind(p.close,      "kernel32.dll", "CloseHandle");
        Bind(p.loadLibrary,"kernel32.dll", "LoadLibraryW");
        p.ok = p.snap && p.first && p.next && p.open && p.alloc && p.free &&
               p.write && p.thread && p.wait && p.exitCode && p.close &&
               p.loadLibrary;
        return p;
    }();
    return primitives;
}

// Case-insensitive match of a snapshot name against a caller-supplied image.
// The caller may omit the .exe suffix, which is the form every other part of
// this project uses.
bool MatchesImage(const wchar_t* snapshotName, const wchar_t* wanted) {
    const size_t wantedLen = wcslen(wanted);
    if (wantedLen == 0) return false;
    if (_wcsicmp(snapshotName, wanted) == 0) return true;
    if (snapshotName[wantedLen] != L'.') return false;
    return _wcsnicmp(snapshotName, wanted, wantedLen) == 0 &&
           _wcsicmp(snapshotName + wantedLen, L".exe") == 0;
}

void ToWide(const char* narrow, wchar_t* out, size_t outCount) {
    if (outCount == 0) return;
    size_t i = 0;
    for (; narrow[i] != 0 && i + 1 < outCount; ++i) {
        out[i] = static_cast<wchar_t>(static_cast<unsigned char>(narrow[i]));
    }
    out[i] = L'\0';
}

}  // namespace

const char* Describe(Status status) {
    switch (status) {
        case Status::Ok:              return "ok";
        case Status::TargetNotFound:  return "target process not running";
        case Status::OpenFailed:      return "OpenProcess refused the access mask";
        case Status::AllocationFailed:return "VirtualAllocEx failed in the target";
        case Status::WriteFailed:     return "WriteProcessMemory failed";
        case Status::ResolverFailed:  return "a primitive could not be resolved";
        case Status::ThreadFailed:    return "CreateRemoteThread failed";
        case Status::ThreadTimeout:   return "the remote loader thread did not finish";
        case Status::LoaderFailed:    return "the remote loader returned a null module";
    }
    return "unknown";
}

bool FindProcess(const char* image, Target* out) {
    if (image == nullptr || out == nullptr) return false;
    const Primitives& p = Get();
    if (!p.ok) return false;

    wchar_t wanted[MAX_PATH] = {};
    ToWide(image, wanted, MAX_PATH);

    HANDLE snapshot = p.snap(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32W entry = {};
    entry.dwSize = sizeof entry;
    bool found = false;
    for (BOOL more = p.first(snapshot, &entry); more; more = p.next(snapshot, &entry)) {
        if (!MatchesImage(entry.szExeFile, wanted)) continue;
        out->pid = entry.th32ProcessID;
        out->image = std::string();
        found = true;
        break;
    }
    p.close(snapshot);
    return found;
}

Status InjectModule(const char* image, const wchar_t* dllPath,
                    uint32_t* targetPid, void** injectedBase) {
    if (injectedBase != nullptr) *injectedBase = nullptr;
    if (targetPid != nullptr) *targetPid = 0;
    if (image == nullptr || dllPath == nullptr) return Status::TargetNotFound;

    const Primitives& p = Get();
    if (!p.ok) return Status::ResolverFailed;

    Target target;
    if (!FindProcess(image, &target)) return Status::TargetNotFound;
    if (targetPid != nullptr) *targetPid = target.pid;

    // Every right this needs, and nothing else: a write-agent handle is enough
    // for allocation, write and thread creation, and it does not carry
    // PROCESS_TERMINATE or the read rights the original asks for.
    const DWORD access = PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                         PROCESS_VM_OPERATION | PROCESS_VM_WRITE;
    HANDLE process = p.open(access, FALSE, target.pid);
    if (process == nullptr) return Status::OpenFailed;

    const SIZE_T bytes = (wcslen(dllPath) + 1) * sizeof(wchar_t);
    void* remote = p.alloc(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE,
                           PAGE_READWRITE);
    if (remote == nullptr) {
        p.close(process);
        return Status::AllocationFailed;
    }

    Status result = Status::Ok;
    HANDLE thread = nullptr;
    SIZE_T written = 0;

    do {
        if (!p.write(process, remote, dllPath, bytes, &written) || written != bytes) {
            result = Status::WriteFailed;
            break;
        }

        // LoadLibraryW inside kernel32 is at the same address in both images:
        // kernel32 has a single shared mapping for a given architecture, so the
        // local address is the remote address. This is the assumption the
        // whole path rests on, and the exit-code check below is what catches it
        // when it does not hold.
        thread = p.thread(process, nullptr, 0,
                          reinterpret_cast<LPTHREAD_START_ROUTINE>(p.loadLibrary),
                          remote, 0, nullptr);
        if (thread == nullptr) {
            result = Status::ThreadFailed;
            break;
        }

        const DWORD wait = p.wait(thread, kLoadTimeoutMs);
        if (wait != WAIT_OBJECT_0) {
            result = Status::ThreadTimeout;
            break;
        }

        DWORD exitValue = 0;
        if (!p.exitCode(thread, &exitValue)) {
            result = Status::LoaderFailed;
            break;
        }
        if (exitValue == 0) {
            // A null HMODULE: the path resolved but the load was refused, which
            // is what a blocked DLL looks like from out here.
            result = Status::LoaderFailed;
            break;
        }
        if (injectedBase != nullptr) {
            *injectedBase = reinterpret_cast<void*>(static_cast<uintptr_t>(exitValue));
        }
    } while (false);

    if (thread != nullptr) p.close(thread);
    p.free(process, remote, 0, MEM_RELEASE);
    p.close(process);
    return result;
}

}  // namespace potassium::inject
