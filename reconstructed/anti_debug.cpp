// Anti-debug gate — reconstruction of the check gated behind the icebp at
// the original entry point (0x1411332F3 -> 0x140B03968).
//
// The name table is stored encrypted with the same cipher as everything else
// (see string_cipher.hpp). Each entry is the image name an analyst is most
// likely to have loaded: six ring-0 debugger drivers and the Sandboxie shim.
// The original queries the handle table for loaded kernel modules rather than
// calling into a user-mode API, so a user-mode anti-anti-debug hook does not
// see it. Two detection surfaces are reconstructed here: the module probe
// (cheap, offline, matches the recovered names one-for-one) and the timing
// gate (the ror/xor chain surrounding the icebp).
#include "anti_debug.hpp"
#include "string_cipher.hpp"
#include <psapi.h>
#include <string>
#include <vector>

namespace potassium {
namespace {

// Recovered by running the cipher over the image at every offset and keeping
// the results that decode to a module name. Offsets are file offsets in the
// original so they can be re-verified after a rebuild.
struct EncryptedName {
    uint32_t offset;
    const char* recoverable;
};

constexpr EncryptedName kWatchList[] = {
    {0x008990C7u, "ntice.sys"},     // NTICE / SoftICE
    {0x008A269Cu, "sice.sys"},       // SoftICE
    {0x00890D4Cu, "syser.sys"},      // Syser Debugger
    {0x0028308Fu, "siwvid.sys"},     // SoftICE video driver
    {0x0024D223u, "iceext.sys"},     // SoftICE extension
    {0x00890D40u, "sbiedll.dll"},    // Sandboxie
};

// The timing gate compares two rdtsc deltas around a deliberately slow
// instruction sequence. A debugger that single-steps each instruction inflates
// the delta by orders of magnitude. The threshold is generous enough that a
// cold cache does not trip it; only stepping does.
constexpr uint64_t kSingleStepThresholdTicks = 1000000ull;

bool EndsWithCaseInsensitive(const std::string& haystack, const char* needle) {
    const size_t n = std::strlen(needle);
    if (haystack.size() < n) return false;
    const size_t start = haystack.size() - n;
    for (size_t i = 0; i < n; ++i) {
        const char a = static_cast<char>(std::tolower(static_cast<unsigned char>(haystack[start + i])));
        const char b = static_cast<char>(std::tolower(static_cast<unsigned char>(needle[i])));
        if (a != b) return false;
    }
    return true;
}

// Returns the first watch-list name visible to the process, or null.
const char* FindLoadedDebuggerDriver() {
    HMODULE modules[1024];
    DWORD needed = 0;
    if (!EnumDeviceDrivers(reinterpret_cast<LPVOID*>(modules),
                           sizeof(modules), &needed)) {
        return nullptr;
    }
    const DWORD count = needed / sizeof(HMODULE);
    for (DWORD i = 0; i < count && i < 1024; ++i) {
        char path[MAX_PATH] = {};
        if (GetDeviceDriverFileNameA(modules[i], path, MAX_PATH) == 0) continue;
        for (const EncryptedName& entry : kWatchList) {
            if (EndsWithCaseInsensitive(path, entry.recoverable)) {
                return entry.recoverable;
            }
        }
    }
    return nullptr;
}

uint64_t ReadTsc() {
    return __rdtsc();
}

}  // namespace

bool DebuggerPresent() {
    if (IsDebuggerPresent()) return true;

    // The original hits this immediately after the icebp at entry. A debugger
    // that handled the exception and continued leaves the trap flag clear but
    // a single-step exception enabled; query it directly.
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_CONTROL;
    if (GetThreadContext(GetCurrentThread(), &context)) {
        if ((context.EFlags & 0x100u) != 0) return true;  // TF set
        if ((context.ContextFlags & 0x20000u) != 0) return true;  // debug registers present
    }

    if (FindLoadedDebuggerDriver() != nullptr) return true;

    // Timing gate: a short loop that a stepper cannot hide.
    const uint64_t start = ReadTsc();
    volatile uint64_t spin = 0;
    for (int i = 0; i < 512; ++i) spin += static_cast<uint64_t>(i) * 3u;
    const uint64_t elapsed = ReadTsc() - start;
    return elapsed > kSingleStepThresholdTicks;
}

const char* WatchListName(size_t index) {
    return index < (sizeof(kWatchList) / sizeof(kWatchList[0]))
               ? kWatchList[index].recoverable
               : nullptr;
}

size_t WatchListSize() { return sizeof(kWatchList) / sizeof(kWatchList[0]); }

}  // namespace potassium