#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstddef>

namespace potassium {

// One entry of the stub's payload descriptor table (layout recovered from the
// two live call sites into the loader cluster; see loader.cpp).
struct PayloadDescriptor {
    uint32_t nameLength;  // ciphertext length of the file name, excluding NUL
    uint32_t nameRva;     // RVA of the encrypted file name
    uint32_t imageSize;   // decrypted payload size in bytes
    uint32_t imageRva;    // RVA of the encrypted payload
    uint32_t key;         // per-payload stream seed
};

// Base of the currently loaded image, resolved without a global initialiser so
// the loader can run before the CRT has finished starting up.
void* ImageBase();

// Maps an in-memory PE image: places sections at their preferred RVAs, applies
// DIR64 relocations, resolves imports through ResolveExport, and protects the
// result read-only. Returns null and writes the failing GetLastError value.
HMODULE MapImage(void* image, size_t imageSize, DWORD* lastError);

// Decrypts and maps one descriptor. The payload's DllMain is invoked with
// DLL_PROCESS_ATTACH on the calling thread.
bool LoadPayload(const PayloadDescriptor& descriptor, DWORD* lastError);

// Releases every image mapped by LoadPayload, newest first.
void UnloadAll();

}  // namespace potassium