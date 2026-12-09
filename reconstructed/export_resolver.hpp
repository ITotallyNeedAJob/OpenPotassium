#pragma once
#include <Windows.h>
#include <cstdint>

namespace potassium {

// Walks the export directory of `module` and returns the address of the named
// or ordinal export. `procName` is either a name pointer or, when its value is
// at or below 0xFFFF, an ordinal biased by the module's export base — the same
// overloading the original relies on.
//
// `keyed` non-zero XORs the candidate name against the string cipher before
// comparing, which lets the caller pass an encrypted literal directly.
FARPROC ResolveExport(HMODULE module, const uint8_t* procName, uint8_t keyed);

}  // namespace potassium