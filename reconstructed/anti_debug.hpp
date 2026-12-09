#pragma once
#include <cstdint>
#include <cstddef>

namespace potassium {

// True when the process looks debugged: a hardware breakpoint, a single-step
// trap flag left set, one of the six watch-listed debugger drivers loaded, or
// a clock delta consistent with instruction-level stepping.
bool DebuggerPresent();

// Name of the nth watch-listed module as stored in the original, for
// diagnostics and for the report table. Returns null past the end.
const char* WatchListName(size_t index);
size_t WatchListSize();

}  // namespace potassium