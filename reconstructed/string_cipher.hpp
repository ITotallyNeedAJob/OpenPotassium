// Potassium.dll loader stub — reconstructed from bin/Potassium.exe
//
// The original is built by a junk-instruction obfuscator (see docs/stub.md).
// Every routine below was recovered from the mutational dump in
// ida/decompiled/all.c after stripping 135,473 dead-register instructions
// across 30,849 of the 50,145 functions IDA discovered.
//
// What the binary actually is:
//   * a PE32+ console executable, not a protector. Payload is plaintext x86.
//   * its own loader — it maps Potassium.dll from a resource-less blob.
//   * an anti-debug gate keyed on six driver/module names.
//
// Symbol/section names in the original are junk (.Ht:, .I%:, .U[:) as a
// side-effect of the obfuscator rewriting the section table.
#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstring>

namespace potassium {

// Seed for the inline string cipher. Constant recovered at RVA 0x15F76A
// and cross-checked against the compare path at 0x15F689 — both use the
// same polynomial, so every encrypted literal in the image shares this key.
constexpr uint32_t kStringSeed = 0x8CB073B8u;

// Highest index the cipher touches. The decryptor refuses to write past
// this, which is what pins the buffer size to 256 + 4 in the original.
constexpr size_t kMaxDecodedLength = 0x104;

inline uint8_t CipherByte(uint32_t index) {
    const uint32_t n = index & 31u;
    const uint32_t rol = (kStringSeed << n) | (kStringSeed >> (32u - n));
    return static_cast<uint8_t>((rol + index) & 0xFFu);
}

// In-place decryptor. `out` receives a NUL-terminated copy of `cipher`.
// Returns the number of bytes written, excluding the terminator. The bound
// mirrors the original, which breaks out of the loop as soon as it emits a
// zero byte or reaches kMaxDecodedLength.
inline size_t DecryptString(const uint8_t* cipher, char* out, size_t outLen) {
    if (outLen == 0) return 0;
    size_t i = 0;
    for (; i < kMaxDecodedLength; ++i) {
        const uint8_t plain = cipher[i] ^ CipherByte(static_cast<uint32_t>(i));
        if (i + 1 >= outLen) break;
        out[i] = static_cast<char>(plain);
        if (plain == 0) return i;
    }
    out[(i < outLen - 1) ? i : outLen - 1] = '\0';
    return i;
}

}  // namespace potassium