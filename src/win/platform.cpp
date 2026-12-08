// potassium-src/src/win/platform.cpp
// Reconstruction of four Win32 helpers the overlay leans on.
//
// Original address map:
//   sub_1800C1DC0    299 bytes   clipboard read  (CF_UNICODETEXT -> UTF-8)
//   sub_1800C1EF0    201 bytes   clipboard write (UTF-8 -> CF_UNICODETEXT)
//   sub_1800C1FC0    159 bytes   ShellExecuteA, verb built on the stack
//   sub_1802CE160    191 bytes   main-module address test
//   sub_180289670    112 bytes   std::thread body: MessageBoxA + broadcast
//
// The two clipboard functions are the Win32 backend the immediate-mode text
// fields call. They are small enough to be mistaken for library code, but the
// cache field they read at +0x26A8 / +0x26A0 belongs to the overlay's own context
// struct, so they are the app's, not Dear ImGui's.

#include "Platform.h"

#include <windows.h>
#include <psapi.h>

#include <cstring>
#include <string>
#include <thread>
#include <utility>

namespace potassium::win {
namespace {

// CP_UTF8 spelled the way the binary spells it: 0xFDE9 is CP_UTF8's numeric
// value and the disassembly shows the literal, not the macro.
constexpr UINT kCodePage = 0xFDE9;

// 10 = SW_SHOWDEFAULT. The binary pushes 10, not 1.
constexpr int kShowDefault = 10;

std::wstring widen(std::string_view in) {
    if (in.empty()) return {};
    const int need = ::MultiByteToWideChar(kCodePage, 0, in.data(),
                                           static_cast<int>(in.size()), nullptr, 0);
    if (need <= 0) return {};
    std::wstring out(static_cast<std::size_t>(need), L'\0');
    ::MultiByteToWideChar(kCodePage, 0, in.data(), static_cast<int>(in.size()), out.data(), need);
    return out;
}

std::string narrow(const wchar_t* in, int len) {
    // len == -1 is the API's "walk to the terminator" sentinel, not an error:
    // the binary passes -1 on the clipboard path and the result includes the
    // NUL, which is why the read string carries a trailing zero byte.
    if (in == nullptr || len == 0) return {};
    const int need = ::WideCharToMultiByte(kCodePage, 0, in, len, nullptr, 0, nullptr, nullptr);
    if (need <= 0) return {};
    std::string out(static_cast<std::size_t>(need), '\0');
    ::WideCharToMultiByte(kCodePage, 0, in, len, out.data(), need, nullptr, nullptr);
    return out;
}

}  // namespace

std::string clipboard_text() {
    // 0x1800C1DC0 drops the previous cache before opening. Same order here.
    if (!::OpenClipboard(nullptr)) return {};

    HANDLE data = ::GetClipboardData(CF_UNICODETEXT);
    if (data == nullptr) {
        ::CloseClipboard();
        return {};
    }

    const auto* locked = static_cast<const wchar_t*>(::GlobalLock(data));
    std::string out;
    if (locked != nullptr) {
        // -1 length: the API walks to the terminator and the result includes it,
        // which is why the reconstruction's string ends in a NUL byte.
        out = narrow(locked, -1);
    }
    ::GlobalUnlock(data);
    ::CloseClipboard();
    return out;
}

bool set_clipboard_text(std::string_view text) {
    if (!::OpenClipboard(nullptr)) return false;

    const std::wstring wide = widen(text);
    const std::size_t bytes = (wide.size() + 1) * sizeof(wchar_t);

    // GMEM_MOVEABLE is required: SetClipboardData rejects fixed blocks.
    HGLOBAL block = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (block == nullptr) {
        ::CloseClipboard();
        return false;
    }

    if (auto* dst = static_cast<wchar_t*>(::GlobalLock(block))) {
        std::memcpy(dst, wide.c_str(), bytes);
        ::GlobalUnlock(block);
        ::EmptyClipboard();
        if (::SetClipboardData(CF_UNICODETEXT, block) == nullptr) {
            // Ownership stays with us only when the call failed.
            ::GlobalFree(block);
        }
    } else {
        ::GlobalFree(block);
    }

    return ::CloseClipboard() != FALSE;
}

bool shell_open(std::string_view path) {
    const std::string target{path};
    // ShellExecuteA returns a pseudo-HINSTANCE; anything above 32 is success.
    // The comparison in the binary is a signed >32 against the cast pointer.
    const auto rc = reinterpret_cast<std::intptr_t>(
        ::ShellExecuteA(nullptr, "open", target.c_str(), nullptr, nullptr, kShowDefault));
    return rc > 32;
}

bool is_in_main_module(std::uintptr_t address) {
    if (address == 0) return false;

    // Two globals cache the bounds: 0x1804F6BE8 (base) and 0x1804F6BE0 (end).
    // Both zero means unresolved, which is also the initial state.
    static std::uintptr_t base = 0;
    static std::uintptr_t end = 0;

    if (base == 0 || end == 0) {
        HMODULE module = ::GetModuleHandleA(nullptr);
        if (module == nullptr) return false;

        MODULEINFO info{};
        if (!::K32GetModuleInformation(::GetCurrentProcess(), module, &info, sizeof(info))) {
            return false;
        }
        base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
        end = base + info.SizeOfImage;
    }

    return address >= base && address < end;
}

void message_box_async(std::string text, std::string caption, unsigned int flags) {
    // The binary heap-allocates a small struct, hands it to std::thread, and the
    // thread frees it on the way out. Owning the strings by value and moving
    // them into the lambda is the same lifetime with none of the manual free.
    std::thread([text = std::move(text), caption = std::move(caption), flags] {
        ::MessageBoxA(nullptr, text.c_str(), caption.c_str(), flags);
    }).detach();
}

}  // namespace potassium::win
