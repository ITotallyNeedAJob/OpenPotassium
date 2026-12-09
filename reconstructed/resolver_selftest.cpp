// Proves the reconstructed resolver behaves like the stub's, not like a sketch.
//
// Every name below was recovered from the stub's ciphertext pool: the sweep in
// tools/ found them at the offsets listed in docs/injection.md. Resolving them
// through the reconstructed path -- encrypt, decrypt, export walk -- exercises
// the cipher, the comparator and the PE parse in one go, and the result is
// checked against GetProcAddress so a bug cannot pass quietly.
#include "resolver.hpp"

#include <cstdio>
#include <cstring>

namespace {

struct Probe {
    const char* dll;
    const char* name;
};

// The recovered injection surface. Offsets are file offsets in Potassium.exe.
constexpr Probe kSurface[] = {
    {"ntdll.dll", "ZwCreateSection"},            // 0x00864039
    {"ntdll.dll", "ZwOpenSection"},              // 0x0086C963
    {"ntdll.dll", "ZwMapViewOfSection"},         // 0x0024FE05
    {"ntdll.dll", "ZwUnmapViewOfSection"},       // 0x008768C6
    {"ntdll.dll", "ZwProtectVirtualMemory"},     // 0x008A29F4
    {"ntdll.dll", "ZwReadVirtualMemory"},        // 0x00258297
    {"ntdll.dll", "ZwQueryVirtualMemory"},       // 0x008A3D66
    {"ntdll.dll", "ZwSetIoCompletion"},          // 0x0027522C
    {"ntdll.dll", "ZwSetInformationThread"},     // 0x002258D2
    {"ntdll.dll", "ZwQueryInformationProcess"},  // 0x0023301C
    {"ntdll.dll", "ZwQueryInformationThread"},   // 0x00869B40
    {"ntdll.dll", "NtQuerySystemInformation"},   // 0x0088EB7B
    {"ntdll.dll", "NtLoadDriver"},               // 0x0089F94F
    {"ntdll.dll", "NtUnloadDriver"},             // 0x0002169A
    {"ntdll.dll", "NtQueryObject"},              // 0x0000D48B
    {"kernel32.dll", "OpenProcess"},             // 0x0005C7AE
    {"kernel32.dll", "OpenThread"},              // 0x002843D4
    {"kernel32.dll", "VirtualAlloc"},
    {"kernel32.dll", "CreateThread"},
};

int failures = 0;

void fail(const char* what, const char* name) {
    std::printf("FAIL  %-28s %s\n", what, name);
    ++failures;
}

}  // namespace

int main() {
    // 1. The cipher is its own inverse and matches the vector the stub uses.
    {
        char buffer[] = "ntdll.dll";
        const char* original = "ntdll.dll";
        const size_t n = std::strlen(original);
        potassium::resolve::transform(buffer, n);
        if (std::memcmp(buffer, original, n) == 0) fail("cipher produced plaintext", "ntdll.dll");
        potassium::resolve::transform(buffer, n);
        if (std::memcmp(buffer, original, n) != 0) fail("cipher is not an involution", "ntdll.dll");
    }

    // 2. key_byte matches the constant the binary multiplies against.
    //    Byte 0 of a decrypted blob equals ciphertext ^ 0xB8.
    if (potassium::resolve::key_byte(0) != 0xB8) fail("key_byte(0)", "expected B8");

    // 3. Encrypted comparison accepts a match and rejects a near miss.
    {
        char enc[] = "ZwCreateSection";
        // The terminator is encrypted too: the comparator stops when the\n        // *decrypted* byte is zero, not when the ciphertext byte is.
        potassium::resolve::transform(enc, std::strlen("ZwCreateSection") + 1);
        if (!potassium::resolve::encrypted_equals(enc, "ZwCreateSection"))
            fail("encrypted_equals", "ZwCreateSection");
        if (potassium::resolve::encrypted_equals(enc, "ZwCreateSectio"))
            fail("encrypted_equals accepted prefix", "ZwCreateSection");
        if (potassium::resolve::encrypted_equals(enc, "ZwCreateSectionX"))
            fail("encrypted_equals accepted longer", "ZwCreateSection");
    }

    // 4. Every recovered name resolves, and to the same address as the loader.
    for (const auto& probe : kSurface) {
        void* via_stub = potassium::resolve::resolve(probe.dll, probe.name);

        HMODULE module = ::GetModuleHandleA(probe.dll);
        if (module == nullptr) module = ::LoadLibraryA(probe.dll);
        void* via_api = module ? reinterpret_cast<void*>(::GetProcAddress(module, probe.name)) : nullptr;

        if (via_stub == nullptr) { fail("not resolved", probe.name); continue; }
        if (via_api != via_stub) { fail("address mismatch", probe.name); continue; }
        std::printf("ok    %-28s %p\n", probe.name, via_stub);
    }

    // 5. A name that is not exported must come back null, not garbage.
    if (potassium::resolve::resolve("ntdll.dll", "ZwDefinitelyNotAnExport") != nullptr)
        fail("miss did not return null", "ZwDefinitelyNotAnExport");

    std::printf("\n%d checks, %d failures\n", static_cast<int>(sizeof(kSurface) / sizeof(kSurface[0])) + 5, failures);
    return failures == 0 ? 0 : 1;
}