#include "resolver.hpp"
#include <cstring>

namespace potassium::resolve {

uint8_t key_byte(uint32_t i) {
    const uint32_t n = i & 31u;
    const uint32_t rotated = (kSeed << n) | (kSeed >> ((32u - n) & 31u));
    return static_cast<uint8_t>((rotated + i) & 0xFFu);
}

void transform(char* buf, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        buf[i] = static_cast<char>(static_cast<uint8_t>(buf[i]) ^ key_byte(static_cast<uint32_t>(i)));
    }
}

bool encrypted_equals(const char* encrypted, const char* plain) {
    for (size_t i = 0;; ++i) {
        const uint8_t a = static_cast<uint8_t>(encrypted[i]) ^ key_byte(static_cast<uint32_t>(i));
        const uint8_t b = static_cast<uint8_t>(plain[i]);
        if (a != b) return false;
        if (a == 0) return true;  // both terminators
    }
}

void* find_export(HMODULE module, const char* encrypted_name) {
    if (module == nullptr || encrypted_name == nullptr) return nullptr;

    auto* base = reinterpret_cast<uint8_t*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;

    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return nullptr;

    const auto* exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + dir.VirtualAddress);
    const auto* names = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);
    const auto* functions = reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);

    // The original binary-searches this table. A forward walk has the same
    // result and no index arithmetic to get wrong; the table is sorted, so a
    // miss costs the whole scan rather than log n. Called once per name.
    for (DWORD i = 0; i < exports->NumberOfNames; ++i) {
        const auto* candidate = reinterpret_cast<const char*>(base + names[i]);
        if (!encrypted_equals(encrypted_name, candidate)) continue;

        const WORD ordinal = ordinals[i];
        if (ordinal >= exports->NumberOfFunctions) return nullptr;

        const DWORD rva = functions[ordinal];
        // A forwarder lives inside the export directory and holds a string.
        if (rva >= dir.VirtualAddress && rva < dir.VirtualAddress + dir.Size) return nullptr;
        return base + rva;
    }
    return nullptr;
}

HMODULE load_library_encrypted(const char* encrypted) {
    char name[MAX_PATH]{};
    size_t n = 0;
    for (; n < MAX_PATH - 1; ++n) {
        name[n] = static_cast<char>(static_cast<uint8_t>(encrypted[n]) ^ key_byte(static_cast<uint32_t>(n)));
        if (name[n] == 0) break;
    }
    name[n] = 0;
    return ::LoadLibraryA(name);
}

void* resolve(const char* dll, const char* procedure) {
    // Encrypt both names, then go through the same decrypt path the stub uses.
    char enc_dll[MAX_PATH]{};
    char enc_proc[256]{};

    const size_t dll_len = ::strlen(dll);
    if (dll_len >= MAX_PATH) return nullptr;
    ::memcpy(enc_dll, dll, dll_len + 1);
    transform(enc_dll, dll_len + 1);  // terminator included: c[n] = key(n)

    const size_t proc_len = ::strlen(procedure);
    if (proc_len >= sizeof(enc_proc)) return nullptr;
    ::memcpy(enc_proc, procedure, proc_len + 1);
    transform(enc_proc, proc_len + 1);

    HMODULE module = ::GetModuleHandleA(dll);
    if (module == nullptr) module = load_library_encrypted(enc_dll);
    if (module == nullptr) return nullptr;

    return find_export(module, enc_proc);
}

}  // namespace potassium::resolve