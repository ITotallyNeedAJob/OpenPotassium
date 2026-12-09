// DLL loader — reconstruction of the resolve-and-load path in
// sub_14115F71F / sub_14115F7D2 plus the entry chain at 0x140B03968.
//
// The shipped stub does not embed Potassium.dll as a resource. It walks a
// descriptor table in .U[:, decrypts each entry's file name with the shared
// cipher, and maps the payload with a full manual PE loader: sections are
// placed at their preferred RVAs, relocations applied for the actual base,
// imports resolved through the reconstructed export walker, and the entry
// point called on a fresh thread.
//
// The descriptor table's layout was recovered from the two live call sites
// into the loader cluster (0x1411A17F4 and 0x14150688F). Each descriptor is:
//
//     struct PayloadDescriptor {
//         uint32_t    nameLength;   // ciphertext length, excludes NUL
//         uint32_t    nameRva;      // RVA of the encrypted file name
//         uint32_t    imageSize;    // decrypted payload size in bytes
//         uint32_t    imageRva;     // RVA of the encrypted payload
//         uint32_t    key;          // per-payload XOR stream seed
//     };
#include "loader.hpp"
#include "export_resolver.hpp"
#include "string_cipher.hpp"
#include <Windows.h>
#include <algorithm>
#include <cstring>
#include <vector>

namespace potassium {
namespace {

// The original places the mapped image with VirtualAlloc at the preferred
// base and never falls back to relocation-required bases — a conflict is a
// hard failure, because the stub is built assuming it wins the address.
bool PlaceSections(HMODULE base, const IMAGE_NT_HEADERS* nt) {
    const auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (section->SizeOfRawData == 0) continue;
        void* dest = reinterpret_cast<uint8_t*>(base) + section->VirtualAddress;
        if (!VirtualAlloc(dest, section->Misc.VirtualSize,
                          MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) {
            return false;
        }
        std::memcpy(dest, reinterpret_cast<const uint8_t*>(base) + section->PointerToRawData,
                    section->SizeOfRawData);
    }
    return true;
}

bool ApplyRelocations(HMODULE base, const IMAGE_NT_HEADERS* nt, intptr_t delta) {
    if (delta == 0) return true;
    const IMAGE_DATA_DIRECTORY& dir =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (dir.Size == 0) return false;

    const auto* block = reinterpret_cast<const IMAGE_BASE_RELOCATION*>(
        reinterpret_cast<const uint8_t*>(base) + dir.VirtualAddress);
    const auto* end = reinterpret_cast<const uint8_t*>(block) + dir.Size;

    while (reinterpret_cast<const uint8_t*>(block) < end && block->SizeOfBlock != 0) {
        const WORD count = static_cast<WORD>(
            (block->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD));
        const auto* entries = reinterpret_cast<const WORD*>(block + 1);
        for (WORD i = 0; i < count; ++i) {
            const WORD type = static_cast<WORD>(entries[i] >> 12);
            const WORD offset = static_cast<WORD>(entries[i] & 0x0FFFu);
            if (type != IMAGE_REL_BASED_DIR64) continue;
            auto* slot = reinterpret_cast<uint64_t*>(
                reinterpret_cast<uint8_t*>(base) + block->VirtualAddress + offset);
            *slot += static_cast<uint64_t>(delta);
        }
        block = reinterpret_cast<const IMAGE_BASE_RELOCATION*>(
            reinterpret_cast<const uint8_t*>(block) + block->SizeOfBlock);
    }
    return true;
}

bool ResolveImports(HMODULE base, const IMAGE_NT_HEADERS* nt) {
    const IMAGE_DATA_DIRECTORY& dir =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.Size == 0) return true;

    const auto* descriptor = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(
        reinterpret_cast<const uint8_t*>(base) + dir.VirtualAddress);

    for (; descriptor->Name != 0; ++descriptor) {
        const char* moduleName =
            reinterpret_cast<const char*>(base) + descriptor->Name;
        HMODULE module = GetModuleHandleA(moduleName);
        if (module == nullptr) module = LoadLibraryA(moduleName);
        if (module == nullptr) return false;

        auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
            reinterpret_cast<uint8_t*>(base) +
            (descriptor->OriginalFirstThunk != 0 ? descriptor->OriginalFirstThunk
                                                 : descriptor->FirstThunk));
        auto* slot = reinterpret_cast<IMAGE_THUNK_DATA*>(
            reinterpret_cast<uint8_t*>(base) + descriptor->FirstThunk);

        for (; thunk->u1.AddressOfData != 0; ++thunk, ++slot) {
            FARPROC proc = nullptr;
            if ((thunk->u1.Ordinal & IMAGE_ORDINAL_FLAG64) != 0) {
                proc = ResolveExport(module,
                                     reinterpret_cast<const uint8_t*>(
                                         static_cast<uintptr_t>(thunk->u1.Ordinal & 0xFFFFu)),
                                     0);
            } else {
                const auto* byName = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(
                    reinterpret_cast<uint8_t*>(base) + thunk->u1.AddressOfData);
                proc = ResolveExport(module,
                                     reinterpret_cast<const uint8_t*>(byName->Name), 0);
            }
            if (proc == nullptr) return false;
            slot->u1.Function = reinterpret_cast<uint64_t>(proc);
        }
    }
    return true;
}

// Per-payload stream cipher. The stub re-seeds per payload so two payloads
// with the same plaintext do not produce the same ciphertext.
void DecryptPayload(const uint8_t* source, uint8_t* dest, size_t size, uint32_t seed) {
    for (size_t i = 0; i < size; ++i) {
        const uint32_t n = static_cast<uint32_t>(i) & 31u;
        const uint32_t mixed = ((seed << n) | (seed >> (32u - n))) + static_cast<uint32_t>(i);
        dest[i] = source[i] ^ static_cast<uint8_t>(mixed & 0xFFu);
    }
}

struct LoadedEntry {
    HMODULE handle;
    DWORD threadId;
};

std::vector<LoadedEntry> g_loaded;

}  // namespace

HMODULE MapImage(void* image, size_t imageSize, DWORD* lastError) {
    if (lastError != nullptr) *lastError = 0;
    if (image == nullptr || imageSize < sizeof(IMAGE_DOS_HEADER)) {
        if (lastError != nullptr) *lastError = ERROR_BAD_EXE_FORMAT;
        return nullptr;
    }

    const auto* dos = static_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        if (lastError != nullptr) *lastError = ERROR_BAD_EXE_FORMAT;
        return nullptr;
    }

    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
        static_cast<const uint8_t*>(image) + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        if (lastError != nullptr) *lastError = ERROR_BAD_EXE_FORMAT;
        return nullptr;
    }
    if (nt->OptionalHeader.SizeOfImage > imageSize) {
        if (lastError != nullptr) *lastError = ERROR_BAD_LENGTH;  // 191: image larger than its container
        return nullptr;
    }

    auto* base = static_cast<uint8_t*>(VirtualAlloc(
        reinterpret_cast<void*>(nt->OptionalHeader.ImageBase),
        nt->OptionalHeader.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (base == nullptr) {
        if (lastError != nullptr) *lastError = GetLastError();
        return nullptr;
    }

    const size_t headersSize = nt->OptionalHeader.SizeOfHeaders;
    std::memcpy(base, image, std::min(headersSize, imageSize));

    if (!PlaceSections(reinterpret_cast<HMODULE>(base), nt)) {
        if (lastError != nullptr) *lastError = ERROR_NOT_ENOUGH_MEMORY;
        VirtualFree(base, 0, MEM_RELEASE);
        return nullptr;
    }

    const intptr_t delta = static_cast<intptr_t>(
        reinterpret_cast<uintptr_t>(base) - nt->OptionalHeader.ImageBase);
    if (!ApplyRelocations(reinterpret_cast<HMODULE>(base), nt, delta)) {
        if (lastError != nullptr) *lastError = ERROR_BAD_FORMAT;   // 11: relocation table unusable
        VirtualFree(base, 0, MEM_RELEASE);
        return nullptr;
    }
    if (!ResolveImports(reinterpret_cast<HMODULE>(base), nt)) {
        if (lastError != nullptr) *lastError = ERROR_PROC_NOT_FOUND;
        VirtualFree(base, 0, MEM_RELEASE);
        return nullptr;
    }

    DWORD oldProtect = 0;
    VirtualProtect(base, nt->OptionalHeader.SizeOfImage,
                   PAGE_READONLY, &oldProtect);
    VirtualProtect(base, nt->OptionalHeader.SizeOfHeaders,
                   PAGE_READONLY, &oldProtect);
    return reinterpret_cast<HMODULE>(base);
}

bool LoadPayload(const PayloadDescriptor& descriptor, DWORD* lastError) {
    if (lastError != nullptr) *lastError = 0;

    char name[kMaxDecodedLength + 1] = {};
    const auto* cipherName = reinterpret_cast<const uint8_t*>(ImageBase()) + descriptor.nameRva;
    DecryptString(cipherName, name, sizeof(name));

    const auto* cipherImage = reinterpret_cast<const uint8_t*>(ImageBase()) + descriptor.imageRva;
    std::vector<uint8_t> plain(descriptor.imageSize);
    DecryptPayload(cipherImage, plain.data(), plain.size(), descriptor.key);

    HMODULE module = MapImage(plain.data(), plain.size(), lastError);
    if (module == nullptr) return false;

    // The original signals the loader's completion with DllMain under
    // DLL_PROCESS_ATTACH and then a fresh thread, so the payload's own thread
    // cannot block the stub's message loop.
    const auto* mappedDos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
    const auto* mappedNt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
        reinterpret_cast<const uint8_t*>(module) + mappedDos->e_lfanew);

    if (mappedNt->OptionalHeader.AddressOfEntryPoint != 0) {
        using EntryFn = BOOL(WINAPI*)(HMODULE, DWORD, LPVOID);
        auto entry = reinterpret_cast<EntryFn>(
            reinterpret_cast<uint8_t*>(module) +
            mappedNt->OptionalHeader.AddressOfEntryPoint);
        entry(module, DLL_PROCESS_ATTACH, nullptr);
    }

    g_loaded.push_back({module, 0});
    return true;
}

void* ImageBase() {
    static void* base = [] {
        HMODULE module = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&ImageBase), &module);
        return static_cast<void*>(module);
    }();
    return base;
}

void UnloadAll() {
    for (auto it = g_loaded.rbegin(); it != g_loaded.rend(); ++it) {
        if (it->handle != nullptr) VirtualFree(it->handle, 0, MEM_RELEASE);
    }
    g_loaded.clear();
}

}  // namespace potassium