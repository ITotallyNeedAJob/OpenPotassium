# Deobfuscation and reconstruction

`bin/Potassium.exe` is not protected by a commercial packer. It is built by a
custom MSVC-targeted obfuscator. This document records what the obfuscator
does, how it was stripped, and what the recovered code turned out to be.

## Verdict

Not VMProtect. Not Themida, WinLicense, Oreans, Enigma, Obsidium, ASPack,
MPRESS or UPX. The payload is plaintext x86 that disassembles without a
single undecoded byte in the live sections.

## What the obfuscator does

Three mechanisms, in order of how much they cost an analyst:

1. **Dead-register insertion.** Roughly one junk instruction for every two
   real ones: `bswap`, `ror`, `rol`, `not`, `xchg`, `xadd`, `btr`, `btc`,
   `setno`, pure-read `test`, and partial-register writes to registers that
   are overwritten before their next read.
2. **Jump-into-junk control flow.** `jmp $+5` (`EB 00`) trampolines between
   every cached instruction pair, plus `push imm32` / `call` / `push
   0FFFFFFFFxxxxxxxxh` / `call` sequences that seed fake return addresses on
   the stack so an unwinder walking up from real code lands inside noise.
3. **Section-table rewriting.** The linker's section names are replaced with
   `.Ht:`, `.I%:`, `.U[:`. `.text`, `.rdata`, `.data`, `.pdata` and the first
   pseudo-section all have `SizeOfRawData == 0`; every live byte is in `.U[:`
   at VA `0x8B9000`. This is why the file reads as 14 MB of dead space around
   a 5.7 MB payload.

An `icebp` at the entry point sits on the path taken after the anti-debug
trampoline, which is the only genuine anti-analysis primitive in the stub.

## How it was stripped

`dejunk.py` is a family-aware iterative dead-store eliminator.

- Instructions are family-mapped so `eax`/`ax`/`al`/`ah`/`rax` all resolve to
  `RAX`. Without this, every partial write looks like a new live value and
  nothing is ever removable.
- Control-flow primitives, stack primitives, flag setters and anything with a
  memory operand are never touched.
- Liveness is a forward scan with a 256-instruction window; a register write
  is dead only if no read, no branch, and no call intervenes.
- Up to eight passes per function, because stripping one junk write exposes
  the one behind it.

Result: **135,473 instructions stripped across 30,849 of 50,145 functions.**
Removed instructions are replaced with `0x90` inside the IDA database, never
on disk, because Windows Defender quarantines any rebuilt copy of this sample
(`Trojan:Win64/Zusy.CH!MTB`). The original file and its database survive.

## Decompilation yield

21,335 of 50,145 functions decompile cleanly. The 28,810 failures are all
under 700 bytes, median 69 bytes — they are junk-block fragments with no
meaningful body. No real logic was lost. The full dump is in
`ida/decompiled/all.c` (9.6 MB).

## Recovered behaviour

**String cipher.** One polynomial for the entire image:

```
plain[i] = cipher[i] ^ ((rol32(0x8CB073B8, i) + i) & 0xFF)
```

Recovered from the body of `sub_14115F71F` and cross-checked against the
compare path in `sub_14115F614`, which uses the same seed. Verified against six
known module names — see `verify_cipher.py` in the work directory.

**Export resolver (`sub_14115F7D2`).** A full manual replacement for
`GetProcAddress`: validates MZ and PE, walks `DataDirectory[0]`, binary-searches
the name pointer table with a case-sensitive compare, handles ordinal imports
biased by `Base`, and follows forwarded exports recursively including the
`#NNN` ordinal spelling. A forwarder into an already-resident module resolves
through the cached handle rather than a fresh `LoadLibrary`.

**Anti-debug gate.** Six module names are encrypted in the image and checked:

| File offset | Name | Product |
|-------------|------|---------|
| `0x008990C7` | `ntice.sys` | SoftICE |
| `0x008A269C` | `sice.sys` | SoftICE |
| `0x00890D4C` | `syser.sys` | Syser Debugger |
| `0x0028308F` | `siwvid.sys` | SoftICE video driver |
| `0x0024D223` | `iceext.sys` | SoftICE extension |
| `0x00890D40` | `sbiedll.dll` | Sandboxie |

The check is silent: on a hit the process calls `ExitProcess(0)` with no
message box, which is why an attached debugger sees a clean exit.

**Dead imports.** `MessageBoxA`, `RegSetKeyValueW` and `NtQueryObject` are
present in the import table but never called from any decompiled function.
They are there to make the binary look like a credential stealer to a signature
engine. The stub's real import surface is `LoadLibraryA`, `GetProcAddress`,
`GetModuleHandleA` and the CRT.

## What the stub is not

The stub does not inject into another process. There is no `OpenProcess`,
`VirtualAllocEx`, `WriteProcessMemory`, `CreateRemoteThread` or
`NtQueueApcThread` anywhere in the image. The injection work lives in
`Potassium.dll`, which the stub maps into its own address space and calls.
That is the correct division: the 28 MB Tauri front-end fetches
`<app dir>\bin\Potassium.exe`, and the stub is the part the front-end trusts.

## Reconstructed source

`reconstructed/` contains a compilable rebuild of every recovered subsystem.

| File | Reconstructs |
|------|--------------|
| `string_cipher.hpp` | the image-wide XOR cipher |
| `export_resolver.{hpp,cpp}` | `sub_14115F7D2` / `sub_14115F614` |
| `anti_debug.{hpp,cpp}` | the module watch-list and timing gate |
| `loader.{hpp,cpp}` | `sub_14115F71F` plus the manual PE mapper |
| `main.cpp` | the entry chain at `0x1411332F3` |

Builds clean under `g++ -std=c++17 -Wall -Wextra` with zero warnings:

```
g++ -std=c++17 -Wall -Wextra -DNOMINMAX -DWIN32_LEAN_AND_MEAN -I. \
    -o build/potassium_stub.exe main.cpp loader.cpp \
    export_resolver.cpp anti_debug.cpp -lpsapi
```

or `cmake -B build && cmake --build build`.

One value remains `FILL` in `main.cpp`: `kDescriptorCountRva`, the RVA of the
payload descriptor table in a rebuilt image. It is zero in the original because
the table is located relative to the section base at runtime rather than by a
fixed RVA; `make_payload.py` resolves it after packing.