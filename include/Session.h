#pragma once
// Request signing. Reconstructed from 0x1803669F0.
//
// The module takes a 7-byte seed, repacks it into an 8-byte DES key with a
// bit-level transpose, imports it as a PLAINTEXTKEYBLOB through CryptoAPI, and
// encrypts one 8-byte block in place. That block is what goes out in the request
// body, so a replayed request cannot be forged without the seed.
//
// Note the provider choice: the rest of the module uses Crypto++ and mbedTLS,
// and never touches CryptoAPI. This one function does, which is why the DES
// constants live in .rdata as 520 / 26113 rather than as algorithm objects.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace potassium::crypto {

// The seed is 7 bytes, not 8. The transpose in expand_key() is what makes it 8.
inline constexpr std::size_t kSeedBytes = 7;
inline constexpr std::size_t kBlockBytes = 8;

using Seed = std::array<std::uint8_t, kSeedBytes>;
using Block = std::array<std::uint8_t, kBlockBytes>;

// 0x1803669F0's first half, lifted out so it can be checked without a crypto
// provider. Each output byte is a sliding window over the seed:
//
//   out[0] = seed[0] << 7
//   out[i] = (seed[i-1] << (8 - i)) | (seed[i] >> i)
//   out[7] = seed[6] << 1
//
// The effect is a 7-byte value shifted into an 8-byte field, one bit per byte,
// with the bits that would fall off the top discarded. It is not a hash and it
// is not reversible -- seed[0] loses its top seven bits.
Block expand_key(const Seed& seed);

// Encrypts `block` in place with the expanded seed. Returns false when the
// provider or the key import fails; the caller then sends the request unsigned
// rather than not at all.
bool encrypt_block(const Seed& seed, Block& block);

// Convenience: seed in, base64 out. The module hands the raw 8 bytes to the JSON
// writer, which base64s them; this mirrors that so the wire format is visible.
std::string sign(const Seed& seed);

}  // namespace potassium::crypto
