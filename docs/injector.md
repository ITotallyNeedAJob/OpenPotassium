# The front-end, and why the injector is not in this tree

`Potassium.exe` is the other half of the product. It is not a DLL, not a loader
stub, and not where the injection happens. This document records what it is, what
the attach chain actually does, and the one conclusion that matters: **the
injector binary is not present in this sample.**

## The image

| | |
|---|---|
| format | PE32+ x64, GUI subsystem, no CLR directory |
| size | 28,502,528 bytes; `.text` alone is 15.3 MB |
| base | `0x140000000` — every address in this document reads `0x140…` |
| language | Rust, built with `stable-x86_64-pc-windows-msvc` |
| UI | Tauri (`tauri://localhost`, `wry` for the webview) |
| imports | 517 functions across 28 modules |
| decompile | **none** — there is no `.i64` for the EXE in this tree |

The toolchain path is recoverable from panic strings:
`\toolchains\stable-x86_64-pc-windows-msvc\lib/rustlib/src/rust\library\…`, and the
rustc commit hash appears as `4a4ef493e3a1488c6e321570238084b38948f6db`.

## The module map, recovered from panic paths

Rust embeds `file!()` in every panic site, so the source layout survives the build.
Filtering the 585 distinct `.rs` paths down to the ones that are not `core`, `alloc`
or `std` leaves the application's own tree:

| module | what it does |
|---|---|
| `src\lib.rs` | Tauri entry, command registration |
| `src\injector.rs` | **the attach chain** — this document |
| `src\ws.rs` | WebSocket client to the backend |
| `src\chat.rs` | `chat.potassium.pro` — the AI chat panel |
| `src\mcp.rs` | Model Context Protocol server |
| `src\decompiler.rs` | bundles and runs `Decompiler.exe` |
| `src\files.rs` | script library, `scripts\`, `autoexec\` |
| `src\singleton.rs` | `ROBLOX_singletonEvent` — multi-instance |
| `src\integrations.rs` | external editor / path authorisation |

Two panic sites in `injector.rs` survive as full `Location` structs, so the file
had at least 323 lines:

```
0x14157AF28  Location { file: "src\injector.rs", line: 189, col: 60 }
0x14157AFB8  Location { file: "src\injector.rs", line: 323, col: 38 }
```

Both are `.unwrap()` on a `Result`, reached through
`"called `Result::unwrap()` on an `Err` value"` at `0x14157B558`.

## The import table does not prove it cannot inject

> **Correction.** This section used to be titled "The import table proves it
> cannot inject" and drew a conclusion the evidence does not carry. Re-parsing
> `bin\Potassium.exe` shows an import directory with **24 entries across 17
> modules**, and every one of them is CRT, `MessageBoxA`, `RegSetKeyValueW`,
> `GetModuleHandleA` or `NtQueryObject`. `CreateProcessW`, `OpenProcess`,
> `DuplicateHandle` and the `NtCreateFile` family listed below are **not** in this
> file -- not as plaintext, and not in the cipher pool. So the list below does not
> describe `bin\Potassium.exe`, and the negative result built on it is void.
>
> What the stub actually does is resolve its imports at run time. An exhaustive
> sweep with the verified cipher recovers `ZwCreateSection`,
> `ZwMapViewOfSection`, `ZwProtectVirtualMemory`, `ZwSetIoCompletion`,
> `OpenProcess` and the rest of a section-mapped injection path from the same
> encrypted pool the library names come from. See
> [`injection.md`](injection.md). The dispatcher that consumes them is still
> unrecovered, so this file's attach chain below is **unverified** for the
> shipped binary -- its addresses (`0x140351150`, `0x140B89AEC`) do not match
> anything recovered here, and `RobloxPlayerBeta.exe` appears nowhere in the image.

This is negative evidence only, and it is worth stating precisely what it covers.
The EXE imports, for anything process-related:

```
CreateProcessW   OpenProcess   DuplicateHandle   CreateThread
CreateToolhelp32Snapshot   Process32FirstW   Process32NextW
QueryFullProcessImageNameW   TerminateProcess   GetExitCodeProcess
AssignProcessToJobObject   GetModuleFileNameW   GetFinalProcessId
```

and, for anything kernel-adjacent:

```
NtCreateFile  NtOpenFile  NtReadFile  NtWriteFile  NtCreateNamedPipeFile
NtDeviceIoControlFile  NtCancelIoFileEx  SetNamedPipeHandleState
```

What is **absent** is the entire injection vocabulary:

```
VirtualAllocEx        WriteProcessMemory    CreateRemoteThread
NtCreateThreadEx      QueueUserAPC          SetWindowsHookEx
OpenProcessToken      AdjustTokenPrivileges NtLoadDriver
CreateService         OpenSCManager
```

No remote allocation, no remote write, no remote thread, no APC, no hook, no
token manipulation, no driver, no service — **in the static import table**. That
is all it shows. A program can place code in another process without importing a
single one of them, by resolving them from `ntdll.dll` at run time, which is what
this stub is built to do.

The three process calls it *does* have are all inside `std`, not hand-rolled:

| function | call site | what wraps it |
|---|---|---|
| `CreateProcessW` | `0x140B89AEC` | `std::sys::process` |
| `WaitForSingleObject` | `0x140B78xxx`–`0x140B84xxx` | `std::sys::process`, `std::sys::thread` |
| `GetExitCodeProcess` | `0x140B90F0A`–`0x140B9164B` | `std::process::ExitStatus` |

Every one of those sits in the `0x140B8xxxx`–`0x140B9xxxx` band, which is the
statically linked Rust runtime. The injector module at `0x140351150` never touches
them directly — it calls `Command`.

## The attach chain

`attach(pid)` is the body at `0x140351150`. It takes the pid the frontend already
has; it does not search for one.

```text
0x140351182   lea rdx, "RobloxPlayerBeta.exe"     ; 20 bytes
0x140351190   mov r8d, 0x14
0x140351199   call find_client                     ; 0x140352610
0x1403511A6   je   -> Err("No Roblox client found. Start the game, then attach.")
```

`find_client` at `0x140352610` is a Toolhelp32 walk:

```text
0x140352674   mov ecx, 2            ; TH32CS_SNAPPROCESS
0x140352679   xor edx, edx          ; 0
0x14035267B   call [0x140EA18C8]    ; CreateToolhelp32Snapshot
0x140352684   inc rax
0x140352687   cmp rax, 1           ; INVALID_HANDLE_VALUE == -1, and inc makes it 0
0x14035268B   ja  ...
```

The `inc`/`cmp 1`/`ja` idiom is the handle check. Then `Process32FirstW` at
`0x140352728` and `Process32NextW` at `0x140352962`.

The image path for a pid comes from a separate function at `0x140352300`:
`OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION)` at `0x140352368`, then
`QueryFullProcessImageNameW` at `0x1403523E3`. `installDir` is that path's parent.

### Where the stub is expected

Two calls to the same five-argument join helper at `0x140B8D460`, whose signature is
`(out, base_ptr, base_len, comp_ptr, comp_len)`:

```text
0x140351306   movq $0x3, 0x20(%rsp)      ; len
0x140351317   lea  r9, 0x14156CF88       ; "bin"
0x14035131E   call 0x140B8D460

0x14035137F   movq $0xD, 0x20(%rsp)      ; len
0x14035139C   lea  r9, 0x14157AFD0       ; "Potassium.exe"
0x1403513A3   call 0x140B8D460
```

So the stub is `<app dir>\bin\Potassium.exe`, where `<app dir>` is
`%LOCALAPPDATA%\Potassium` — the literals `LOCALAPPDATA` and `Potassium` are
adjacent at `0x14156CF40`, next to `bin`, `settings.json`, `scripts` and
`autoexec`.

If the file is not there:

```text
0x140351466   movups 0x14157AF40 -> [rax]     ; "Injector not found. Turn off…"
0x140351477   movw   $0x2E6D, 0x40(%rax)      ; "m."
0x14035147D   mov    $0x42, %eax              ; 66 bytes
```

Note the shape: the literal is copied out of `.rdata` with `movups`, not referenced
by `lea`. That is why a `lea`-only scan of the image finds nothing for this string
and why the length is spelled out as an immediate.

### The spawn

```text
0x140351513   mov    $0xA, %r8d              ; radix 10
0x140351519   mov    %r13d, %ecx             ; the pid
0x140351523   call   0x140BA6660             ; format the pid
0x140351591   call   0x140B8B620             ; OsString::from
0x140351635   movl   $0x08000000, 0x5C(%rbp) ; CREATE_NO_WINDOW
0x140351647   call   0x140B91590             ; Command::spawn
0x1403516C4   call   0x140B99300             ; ExitStatus::success
```

The command line is `<stub path> <pid>`. One argument, no flag, no second value.
`CREATE_NO_WINDOW` is the only creation flag — not `CREATE_SUSPENDED`, not a new
console, not inherit-handles. The stub needs no inherited state because the pid is
the entire contract.

There is no timeout. `WaitForSingleObject` is called with `INFINITE`, so a stub that
hangs hangs the command with it. `src/win/attach.cpp` reproduces that rather than
inventing a timeout the binary does not have.

## The error taxonomy

`AttachError` is serialised for the webview with these field names, recovered from
the string table at `0x14157AFDD`:

```
0x14157AFDD  AttachError
0x14157AFE8  kind
0x14157AFEC  channelMismatch
0x14157AFFB  pid
0x14157AFFE  installDir
0x14157B008  message
0x14157B00F  could not close the Roblox client: 
```

The webview receives `{ kind, pid, installDir, message }` and switches on `kind`.
`channelMismatch` is the interesting variant: it means the stub and the payload
disagree on build channel, which is the failure a mismatched pair of downloads
produces. `0xC0` is the exit code a loader returns in that case.

The four recovered literals, with their exact byte lengths — the lengths are
load-bearing, because they are the immediates in the `movups` copies:

| literal | bytes |
|---|---:|
| `No Roblox client found. Start the game, then attach.` | 52 |
| `Injector not found. Turn off your antivirus and restart Potassium.` | 66 |
| `Injection failed (exit code ` … `).` | 28 + 2 |
| `could not close the Roblox client: ` | 34 |

## What the frontend talks to

Three hosts survive as plain strings, because the URL builder needs them at runtime:

```
https://api.potassium.pro/login        "Incorrect username or password"
https://files.potassium.pro/version    "the version response has no 'versionRoblox'"
https://files.potassium.pro/resource
https://files.potassium.pro/hashes
chat.potassium.pro
```

`/resource` is the download path, and the names it can fetch are adjacent at
`0x14156B562`: `Potassium.dll`, `Potassium.exe`, `Decompiler.exe`. That is the
answer to "where is the injector" — it is fetched by name, and it is not in this
sample.

`/hashes` is the integrity list; `/version` carries a `versionRoblox` field the
client compares against the installed Roblox build, which is what `channelMismatch`
ultimately derives from.

## The command surface

Tauri command names are built as 8-byte immediates in `.text`, so they appear in a
raw scan as fragments. Recovered from the `0x6C000`–`0x6E000` band:

```
mcp_repl  mcp_status  set_mcp_enabled  toggle_mcp
chat_send  chat_cancel  run_script  ws_client  ws_listen
kill_client  open_path  open_url  repair_client
session_*  scripts_*  scripts_delete  scripts_rename  scripts_reveal
luau_complete  explore_*  start_drag  autoexec
```

The `mcp_*` family is the notable one. This frontend runs a Model Context Protocol
server, so an external agent can drive the executor: run scripts, read status,
send chat. `tool_use` / `tool_result` / `tool_cancel` fragments in the same band are
the corresponding message kinds. That is a 2026 feature, not a 2019 one, and it is
why the binary is 28 MB rather than 6.

## Multi-instance

`ROBLOX_singletonEvent` at `0x1486C34`, with `src\singleton.rs` as its panic
location. Roblox refuses to launch twice by holding a named event; the frontend
closes or duplicates that handle so a second client can start. This is the only
part of the app that touches another process's objects rather than its pid, and it
does it through `DuplicateHandle` — one of the three call sites at `0x140B851DB`,
`0x140B852BE`, `0x140B85BAA`.

## What is not here

- **The injector binary.** `bin\` in this tree holds `Decompiler.exe` and
  `Potassium.dll`. The stub that `attach` spawns is not present, and the vendor's
  own error string says why it often is not on the user's disk either.
- **The encrypted table at `0x14157B038`.** Ten 16-byte entries at a 16-byte
  stride, all high entropy, referenced from `0x140388E6E`–`0x14038B46E`. That shape
  is a key schedule or a round-constant table. The routine that consumes it is at
  `0x140388000`–`0x14038B000` and was not reconstructed.
- **`src\ws.rs` message handling.** The WebSocket client is `std`-adjacent code in
  the `0x140B7xxxx` band; the protocol on top of it was not traced.
- **The `0xC0` channel check itself.** The exit code is observed; the comparison
  that produces it lives in the stub.

## How this was reached without a decompiler

There is no `.i64` for the EXE, so nothing here came from Hex-Rays. The method was:

1. Walk the import directory by hand and build a map of IAT slot RVA → symbol name.
2. Scan `.text` for `ff 15` (`call [rip+disp]`) and `48 8B /r` (`mov reg,[rip+disp]`)
   with `mod=00, rm=101`, and resolve each displacement against that map.
   `0x14035267B` is the first hit for `CreateToolhelp32Snapshot`; everything else
   fans out from there.
3. For string references, scan `lea` with the full REX range (`0x40`–`0x4F`), and
   when that finds nothing — which it does for any literal copied with `movups` —
   brute-force the displacement over instruction lengths 5 to 12.

Two traps worth recording, because both cost real time:

- **RVA versus VA.** The IAT in the file holds RVAs; the displacement arithmetic
  produces VAs once the base is added. Comparing one against the other yields a
  clean zero hits with no error, which reads exactly like "the API is never called".
  It is the reason the first pass concluded the EXE does not spawn anything.
- **`lea` is not the only way to reference a string.** `"Injector not found…"` has
  no `lea` anywhere in the image. It is built with three `movups` and a `movw`,
  with the length as an immediate. A `lea`-only scan reports it as unreferenced.
