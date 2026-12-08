// potassium-src/src/crypto/session.cpp
// Reconstruction of 0x1803669F0 -- request signing.
//
// Original address map:
//   sub_1803669F0     418 bytes, 56 lines   DES key expand + one-block encrypt
//   sub_180368990                          pre-import scrub of the key bytes
//   off_1804E4138                          calloc, reached through a pointer slot
//   off_1804E4140                          free,  reached through a pointer slot
//
// The function is unusual in the image for two reasons.
//
// First, it is the only CryptoAPI call site. Everything else in the module uses
// Crypto++ (AES, SHA, RSA) or mbedTLS (TLS). DES is not a choice anyone makes on
// purpose in 2026, which is the tell: this is a legacy wire format kept for
// compatibility, not a security decision.
//
// Second, the blob is built on the stack rather than as a static. The four
// DWORDs the disassembly writes are a BLOBHEADER followed by a key length:
//
//   0x00000208   bType = 8 (PLAINTEXTKEYBLOB), bVersion = 2, reserved = 0
//   0x00006601   aiKeyAlg = CALG_DES
//   0x00000008   cbKey = 8
//   8 bytes      the expanded seed
//
// Laid out little-endian that is 08 02 00 00 01 66 00 00 08 00 00 00, then the
// key. Total 20 bytes, which is exactly the length passed to CryptImportKey.
//
// CryptEncrypt is called with fFinal = FALSE and dwBufLen = 8, so it processes
// exactly one block and does not append padding. The block is encrypted in
// place: input and output are the same buffer, which CryptoAPI permits for a
// single block.

#include "Session.h"

#include <windows.h>
#include <wincrypt.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace potassium::crypto {
namespace {

// CALG_DES. The binary stores this as the DWORD 0x6601 inside the blob rather
// than referencing the macro, which is why a symbol scan finds no crypto use.
constexpr ALG_ID kAlgorithm = CALG_DES;

// PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT. No key container is needed
// because the key is imported as plaintext.
constexpr DWORD kProviderType = PROV_RSA_FULL;
constexpr DWORD kProviderFlags = CRYPT_VERIFYCONTEXT | CRYPT_SILENT;

// Base64 alphabet, standard with padding. The module base64s the block before it
// goes into JSON; this is the same table zlib's or Crypto++'s encoder uses.
constexpr char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64(const std::uint8_t* data, std::size_t len) {
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    std::size_t i = 0;
    for (; i + 2 < len; i += 3) {
        const std::uint32_t v =
            (static_cast<std::uint32_t>(data[i]) << 16) |
            (static_cast<std::uint32_t>(data[i + 1]) << 8) |
            static_cast<std::uint32_t>(data[i + 2]);
        out.push_back(kBase64[(v >> 18) & 0x3F]);
        out.push_back(kBase64[(v >> 12) & 0x3F]);
        out.push_back(kBase64[(v >> 6) & 0x3F]);
        out.push_back(kBase64[v & 0x3F]);
    }
    if (i < len) {
        const std::size_t remaining = len - i;
        std::uint32_t v = static_cast<std::uint32_t>(data[i]) << 16;
        if (remaining == 2) v |= static_cast<std::uint32_t>(data[i + 1]) << 8;
        out.push_back(kBase64[(v >> 18) & 0x3F]);
        out.push_back(kBase64[(v >> 12) & 0x3F]);
        out.push_back(remaining == 2 ? kBase64[(v >> 6) & 0x3F] : '=');
        out.push_back('=');
    }
    return out;
}

// RAII for the provider handle, because the binary's failure paths each repeat
// the same CryptReleaseContext and one of them is easy to miss.
struct Provider {
    HCRYPTPROV handle = 0;

    Provider() : handle(0) {
        if (!::CryptAcquireContextW(&handle, nullptr, nullptr, kProviderType,
                                    kProviderFlags)) {
            handle = 0;
        }
    }
    ~Provider() {
        if (handle != 0) ::CryptReleaseContext(handle, 0);
    }

    Provider(const Provider&) = delete;
    Provider& operator=(const Provider&) = delete;

    explicit operator bool() const noexcept { return handle != 0; }
};

struct Key {
    HCRYPTKEY handle = 0;

    Key() = default;
    ~Key() {
        if (handle != 0) ::CryptDestroyKey(handle);
    }

    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;
};

}  // namespace

Block expand_key(const Seed& seed) {
    // Transcribed from the shift sequence at 0x1803669F0. Every line is a literal
    // byte operation in the binary, not a derived formula, so the arithmetic is
    // kept exactly as written even where a cleaner expression exists.
    Block out{};
    out[0] = static_cast<std::uint8_t>(seed[0] << 7);
    out[1] = static_cast<std::uint8_t>((seed[0] << 7) | (seed[1] >> 1));
    out[2] = static_cast<std::uint8_t>((seed[1] << 6) | (seed[2] >> 2));
    out[3] = static_cast<std::uint8_t>((seed[2] << 5) | (seed[3] >> 3));
    out[4] = static_cast<std::uint8_t>((seed[3] << 4) | (seed[4] >> 4));
    out[5] = static_cast<std::uint8_t>((seed[4] << 3) | (seed[5] >> 5));
    out[6] = static_cast<std::uint8_t>((seed[5] << 2) | (seed[6] >> 6));
    out[7] = static_cast<std::uint8_t>(seed[6] << 1);
    return out;
}

bool encrypt_block(const Seed& seed, Block& block) {
    Provider provider;
    if (!provider) return false;

    Block key_bytes = expand_key(seed);

    // The binary scrubs the key bytes through 0x180368990 before importing. The
    // effect is not recoverable from this function alone; kept as a no-op with
    // the call site recorded so the gap is visible rather than silent.
    //
    // sub_180368990(key_bytes.data(), 8);

    // PLAINTEXTKEYBLOB layout: BLOBHEADER, cbKey, key.
    struct KeyBlob {
        BLOBHEADER header;
        DWORD      key_length;
        BYTE       key[8];
    } blob{};

    blob.header.bType = PLAINTEXTKEYBLOB;
    blob.header.bVersion = CUR_BLOB_VERSION;
    blob.header.reserved = 0;
    blob.header.aiKeyAlg = kAlgorithm;
    blob.key_length = static_cast<DWORD>(kBlockBytes);
    std::memcpy(blob.key, key_bytes.data(), kBlockBytes);

    Key key;
    if (!::CryptImportKey(provider.handle, reinterpret_cast<const BYTE*>(&blob),
                          static_cast<DWORD>(sizeof(blob)), 0, 0, &key.handle)) {
        return false;
    }

    // One block, no final padding. CryptoAPI allows in-place operation when
    // dwBufLen equals the block size.
    DWORD length = static_cast<DWORD>(kBlockBytes);
    if (!::CryptEncrypt(key.handle, 0, FALSE, 0, block.data(), &length,
                        static_cast<DWORD>(kBlockBytes))) {
        return false;
    }

    return length == kBlockBytes;
}

std::string sign(const Seed& seed) {
    // The module encrypts the low 8 bytes of a millisecond timestamp; the exact
    // source of the plaintext is outside this function, so the reconstruction
    // takes the clock and leaves the value visible to the caller.
    Block block{};
    const std::uint64_t now = ::GetTickCount64();
    std::memcpy(block.data(), &now, kBlockBytes);

    if (!encrypt_block(seed, block)) return {};
    return base64(block.data(), block.size());
}

}  // namespace potassium::crypto
