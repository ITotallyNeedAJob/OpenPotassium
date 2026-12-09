// Entry point — reconstruction of the chain at 0x1411332F3.
//
// The original entry is:
//
//     call  loc_140B03968        ; anti-debug + trampoline
//     icebp                      ; traps a debugger that let the call through
//     ; far-jump trampoline into the payload region
//
// and loc_140B03968 is not a function. It seeds fake return addresses on the
// stack with push imm32 / call pairs so that any unwinder walking up from the
// payload lands inside junk rather than in real code. Nothing here needs that
// trick; the reconstruct keeps the ordering and drops the stack noise.
#include "anti_debug.hpp"
#include "loader.hpp"
#include <Windows.h>
#include <cstdio>

namespace {

// The two descriptors the stub actually consumes, recovered from the call
// sites into the loader cluster. RVAs and seeds are read at runtime from the
// section the linker places the payload in; see make_payload.py.
constexpr uint32_t kDescriptorCountRva = 0;  // FILL: descriptor table RVA in the rebuilt image

int Run(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (potassium::DebuggerPresent()) {
        // The original does not MessageBox here. It exits silently, which is
        // why an attached debugger sees a clean ExitProcess with code 0.
        return 0;
    }

    const auto* base = static_cast<const uint8_t*>(potassium::ImageBase());
    const auto* table = reinterpret_cast<const potassium::PayloadDescriptor*>(
        base + kDescriptorCountRva);

    for (size_t i = 0; i < potassium::WatchListSize(); ++i) {
        (void)potassium::WatchListName(i);
    }

    DWORD error = 0;
    for (size_t i = 0; table[i].nameRva != 0; ++i) {
        if (!potassium::LoadPayload(table[i], &error)) {
            std::fprintf(stderr, "payload %zu failed: %lu\n", i, error);
            potassium::UnloadAll();
            return 1;
        }
    }

    potassium::UnloadAll();
    return 0;
}

}  // namespace

int main(int argc, char** argv) { return Run(argc, argv); }