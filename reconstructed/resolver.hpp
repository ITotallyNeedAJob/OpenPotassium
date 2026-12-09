#pragma once
// Reconstruction of the stub's dynamic import path.
//
// Verified against bin\Potassium.exe rather than inferred:
//
//   sub_14115F71F   decrypts a library name in place, then LoadLibraryA
//   sub_14115F7D2   walks a module's export directory
//   sub_14115F614   compares a *ciphertext* export name against a plaintext one
//
// The stub imports 24 functions statically and resolves everything else by name
// at runtime, which is why its import table carries no injection primitive. The
// names it resolves are in the same ciphertext pool as the library names. See
// docs/injection.md for the recovered surface.
#include <windows.h>
#include <cstdint>
#include <cstddef>

namespace potassium::resolve {

inline constexpr uint32_t kSeed = 0x8CB073B8u;

// key(i) = ROL32(kSeed, i & 31) + i, truncated to a byte. The cipher is XOR, so
// this is both the encoder and the decoder.
uint8_t key_byte(uint32_t i);

// Encrypts or decrypts in place. `buf` must hold `length` bytes. The two
// operations are the same function; apply it twice to get the original back.
void transform(char* buf, size_t length);

// sub_14115F614: compares an encrypted name against a plaintext one, one byte
// at a time, decrypting as it goes. Returns 0 on a full match.
bool encrypted_equals(const char* encrypted, const char* plain);

// sub_14115F7D2: resolves an export of an already-loaded module. `name` is
// *ciphertext* -- the export table holds plaintext, and the comparison decrypts
// the query one byte at a time. Returns null when the module is not a PE image
// or the name is not exported.
void* find_export(HMODULE module, const char* encrypted_name);

// sub_14115F71F: decrypts a library name into a local buffer and loads it.
HMODULE load_library_encrypted(const char* encrypted);

// The two above, composed. Both names are encrypted and decrypted on the way
// through, so this exercises the cipher as well as the loader.
void* resolve(const char* dll, const char* procedure);

}  // namespace potassium::resolve