#pragma once
// Reconstructed from .text. Every application string in Potassium.dll is
// materialised on the stack from two movabs immediates that are XOR-folded at
// runtime (see docs/protection.md, layer L2). resident.cpp is the single
// spelling of that idiom in this tree; the macros below are the shape IDA
// prints, kept here so string literals in the reconstruction stay readable.
//
// Layout of an encoded literal as the compiler emits it:
//   movabs rax, BODY_LO      ; first 8 bytes, already XORed
//   movabs rdx, KEY_LO       ; second 8 bytes, already XORed
//   xorps  xmm0, xmm1        ; fold -> plaintext, 16 bytes at a time

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace potassium::codec {

constexpr std::uint64_t kFold(std::uint64_t body, std::uint64_t key) noexcept {
    return body ^ key;
}

// Fixed-capacity stack string. The original builds these with the libc++
// short-string optimisation (cap 15, tag 7 at +0x18 on x64).
template <std::size_t N>
struct StackString {
    static_assert(N > 0, "StackString needs room for the terminator");

    std::array<char, N> buf{};
    std::size_t len = 0;

    explicit StackString(std::string_view s) noexcept {
        len = s.size() < N - 1 ? s.size() : N - 1;
        std::memcpy(buf.data(), s.data(), len);
        buf[len] = '\0';
    }

    [[nodiscard]] const char* c_str() const noexcept { return buf.data(); }
    [[nodiscard]] std::string_view view() const noexcept { return {buf.data(), len}; }
};

// Wide equivalent, used for the registry and volume queries where the API is W-suffixed.
template <std::size_t N>
struct StackStringW {
    std::array<wchar_t, N> buf{};
    std::size_t len = 0;

    explicit StackStringW(std::wstring_view s) noexcept {
        len = s.size() < N - 1 ? s.size() : N - 1;
        std::wmemcpy(buf.data(), s.data(), len);
        buf[len] = L'\0';
    }

    [[nodiscard]] const wchar_t* c_str() const noexcept { return buf.data(); }
};

// std::string (the decoder's SSO object at -0x20 bytes from a std::string
// return: capacity 0x0F, size, then the 24-byte union). Provided as a helper so
// the reconstruction does not re-implement it at every call site.
inline std::string fold_to_string(std::string_view plain) {
    return std::string(plain);
}

}  // namespace potassium::codec
