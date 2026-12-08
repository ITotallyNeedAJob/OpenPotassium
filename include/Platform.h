#pragma once
// Win32 platform helpers lifted out of .text.
//
// These are the calls the overlay makes when it needs something from the shell
// rather than from D3D11: the clipboard the text fields paste from, the browser
// a "join the Discord" button opens, the module bounds used by the hook scanner,
// and the worker thread that puts an error in front of the user without
// stalling the render loop.

#include <cstdint>
#include <string>
#include <string_view>

namespace potassium::win {

// 0x1800C1DC0. Reads CF_UNICODETEXT, converts to UTF-8, and caches the result in
// the caller's buffer so repeated pastes do not re-open the clipboard. Returns
// an empty string when the clipboard is empty or held by another process.
std::string clipboard_text();

// 0x1800C1EF0. Writes CF_UNICODETEXT. Returns false when OpenClipboard fails,
// which happens whenever a clipboard viewer holds the lock; the caller is
// expected to retry rather than treat it as fatal.
bool set_clipboard_text(std::string_view text);

// 0x1800C1FC0. ShellExecuteA with the verb built on the stack. The verb is
// `open`, decoded from 0x14BF08BD2629216A / 0x339CD8F482E1382A against
// 0x14BF08BD484C5105 / 0x339CD8F482E1382A. SW_SHOWDEFAULT (10) rather than
// SW_SHOWNORMAL, so the target window takes the shell's own placement.
bool shell_open(std::string_view path);

// 0x1802CE160. True when `address` falls inside the main module's image. The
// bounds are resolved once through K32GetModuleInformation and cached in two
// globals, because the scanner calls this per hook candidate.
bool is_in_main_module(std::uintptr_t address);

// 0x180289670. std::thread body: MessageBoxA, then broadcast at thread exit.
// Detached by design -- a modal on the render thread would freeze the overlay.
void message_box_async(std::string text, std::string caption, unsigned int flags);

}  // namespace potassium::win
