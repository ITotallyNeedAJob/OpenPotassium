#pragma once
// Attach orchestration, lifted from Potassium.exe.
//
// This is the only unit in the tree that does not come from Potassium.dll. The
// front-end is a Rust/Tauri x64 GUI linked at 0x140000000, so addresses here read
// 0x140351150 where the DLL's read 0x18029E470. Same convention, different image.
//
//   0x140351150  attach(pid)             the command body
//   0x140352610  find_client()           CreateToolhelp32Snapshot walk
//   0x140352300  client_image_path(pid)  OpenProcess + QueryFullProcessImageNameW
//   0x140352C60  AttachError             serde surface for the webview
//   0x14035303A  close_client(pid)       OpenProcess + TerminateProcess
//
// THE FINDING THAT MATTERS
//
// The front-end contains no injection primitive. Its whole import table -- 517
// functions across 28 modules -- has no VirtualAllocEx, WriteProcessMemory,
// CreateRemoteThread, NtCreateThreadEx, QueueUserAPC, SetWindowsHookEx,
// OpenProcessToken, NtLoadDriver or CreateService. CreateProcessW,
// WaitForSingleObject and GetExitCodeProcess are referenced only from the
// std::sys::process region at 0x140b8xxxx-0x140b9xxxx, i.e. through
// std::process::Command, never hand-rolled.
//
// So this module cannot inject, and does not pretend to. It finds the client,
// resolves <app dir>\bin\Potassium.exe, runs it with the pid as its only
// argument and CREATE_NO_WINDOW, and reports the child's exit code. The
// primitive lives in that second binary.
//
// That second binary is not in this tree. `bin/` here holds Decompiler.exe and
// Potassium.dll only. The vendor ships the stub separately -- files.potassium.pro
// /resource serves Potassium.dll, Potassium.exe and Decompiler.exe by name -- and
// the "Injector not found. Turn off your antivirus and restart Potassium."
// string is what the user sees when their AV has already eaten it.
//
// Consequently: nothing below performs injection, and nothing below should be
// read as a working injector. It is the launcher's half of the handshake.

#include <cstdint>
#include <optional>
#include <string>

namespace potassium::win {

// The client the front-end looks for. Wide, because the Toolhelp32 walk compares
// against PROCESSENTRY32W::szExeFile.
inline constexpr wchar_t kClientExeName[] = L"RobloxPlayerBeta.exe";

// The second-stage stub, relative to the app directory. The two joins are at
// 0x14035131E ("bin", 3) and 0x1403513A3 ("Potassium.exe", 13) -- both go through
// the same 5-argument join helper at 0x140b8d460, which takes (out, base_ptr,
// base_len, comp_ptr, comp_len).
inline constexpr wchar_t kInjectorDir[] = L"bin";
inline constexpr wchar_t kInjectorExeName[] = L"Potassium.exe";

// 0x08000000. Passed to CommandExt::creation_flags at 0x140351635, immediately
// before the spawn at 0x140b91590. The stub is a console program; without this it
// flashes a window on every attach.
inline constexpr std::uint32_t kCreationFlags = 0x08000000;

// A live client, as the front-end models it: an id and the image path the pid
// resolved to. The path is what installDir is derived from.
struct Client {
    std::uint32_t pid = 0;
    std::string   image_path;
};

// Why an attach did not happen. The variants and their field names are the serde
// surface at 0x140352C60-0x140353106; the webview receives
// { kind, pid, installDir, message } and switches on `kind`.
enum class AttachKind {
    NoClient,        // "No Roblox client found. Start the game, then attach."
    InjectorMissing, // "Injector not found. Turn off your antivirus and restart Potassium."
    InjectFailed,    // "Injection failed (exit code N)."
    ChannelMismatch, // the stub and the payload disagree on build channel
    CloseFailed,     // "could not close the Roblox client: <detail>"
};

struct AttachError {
    AttachKind    kind = AttachKind::NoClient;
    std::uint32_t pid = 0;
    std::string   install_dir;  // "<drive>:\...\Roblox\Versions\version-<hash>"
    std::string   message;      // the exact literal, or the literal plus detail

    // The `kind` discriminant as the webview sees it. Recovered from the string
    // table at 0x14157AFE8 ("kind") / 0x14157AFEC ("channelMismatch").
    const char* kind_name() const noexcept;
};

// 0x140351150. The command body. Finds nothing on its own -- it takes the pid the
// frontend already has, resolves the stub, runs it, and maps the exit code.
//
// Returns the error rather than throwing, because the caller serialises it
// straight into the IPC reply.
std::optional<AttachError> attach(std::uint32_t pid);

// 0x140352610. Walks the process list with CreateToolhelp32Snapshot and returns
// the first entry whose image name is kClientExeName. The snapshot handle is
// closed on every path, including the failure one -- the binary does this at
// 0x14035268D, before it even checks the walk result.
std::optional<Client> find_client();

// 0x140352300. OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION) then
// QueryFullProcessImageNameW. Returns empty when the process is gone or protected
// -- a client that died between the walk and the query is normal, not an error.
std::string client_image_path(std::uint32_t pid);

// %LOCALAPPDATA%\Potassium. The directory the front-end owns: bin\, settings.json,
// scripts\, autoexec\. The literals are contiguous in .rdata at 0x14156CF40.
//
// Returns empty when LOCALAPPDATA is unset, which the binary reports as
// "LOCALAPPDATA is not set" rather than falling back to a default.
std::string app_dir();

// app_dir()\bin\Potassium.exe.
std::string injector_path();

// 0x14035303A. OpenProcess(PROCESS_TERMINATE) then TerminateProcess. Used by the
// "kill client" command, not by attach -- the two are separate entry points and
// attach never terminates anything.
std::optional<AttachError> close_client(std::uint32_t pid);

// The directory holding the client image, i.e. what the frontend reports back as
// installDir. Empty when the path has no parent.
std::string install_dir_of(const std::string& image_path);

// Exposed so the selftest can pin the literals without opening a process.
constexpr const char* kNoClientMessage =
    "No Roblox client found. Start the game, then attach.";
constexpr const char* kInjectorMissingMessage =
    "Injector not found. Turn off your antivirus and restart Potassium.";
constexpr const char* kInjectFailedPrefix = "Injection failed (exit code ";
constexpr const char* kCloseFailedPrefix = "could not close the Roblox client: ";

}  // namespace potassium::win
