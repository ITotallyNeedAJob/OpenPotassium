#pragma once
// The stub's dispatcher.
//
// The original reaches the resolver cluster (sub_14115F71F / sub_14115F7D2)
// through a computed call, so the call site is not visible to a static
// cross-reference: the ciphertext pool is walked by base+index at run time and
// every name is compared in place. Five functions live in the cluster
// (0x14115F45D sigscan, 0x14115F614 compare, 0x14115F71F load library,
// 0x14115F7D2 export walk), and nothing outside it names any of them.
//
// This is that missing half, written against the recovered resolver rather than
// recovered from it: the same surface, the same order, the same fail-closed
// discipline. Every primitive is resolved by name at run time, so the stub's
// import table stays as empty of injection calls as the original's.
#include <cstdint>
#include <cstddef>
#include <string>

namespace potassium::inject {

enum class Status {
    Ok,
    TargetNotFound,      // no process holds the image name
    OpenFailed,          // OpenProcess refused the access mask
    AllocationFailed,    // VirtualAllocEx in the target
    WriteFailed,         // WriteProcessMemory
    ResolverFailed,      // the dispatcher could not resolve a primitive
    ThreadFailed,        // CreateRemoteThread
    ThreadTimeout,       // the loader thread did not finish in time
    LoaderFailed,        // the thread finished, but LoadLibrary returned null
};

const char* Describe(Status status);

struct Target {
    uint32_t pid = 0;
    std::string image;   // module name as the snapshot reports it
};

// Snapshots the process list and returns the first pid whose image name matches
// case-insensitively. `image` may be given without the .exe suffix.
bool FindProcess(const char* image, Target* out);

// Resolves the target of `image`, opens it, writes `dllPath` into it, and runs
// LoadLibraryW on that path from a fresh thread. Returns when the loader thread
// has finished and its exit code has been checked against a null module handle.
//
// Every handle and every allocation is released on every path, including the
// failures. `injectedBase` receives the load address the remote loader returns,
// which is the only way to tell a successful attach from a silent no-op.
Status InjectModule(const char* image, const wchar_t* dllPath,
                    uint32_t* targetPid, void** injectedBase);

// Milliseconds the caller waits for the remote loader thread. The original
// does not wait at all, which is why it cannot tell a refused load from a
// successful one.
inline constexpr uint32_t kLoadTimeoutMs = 15000;

}  // namespace potassium::inject
