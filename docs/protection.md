# Protection layers

Three layers, all custom. No VMProtect, no Themida, no WinLicense, no virtualization, no anti-debug.

## L1 — `.rdata` single-byte XOR (`0xC4`)

Every byte of `.rdata` is stored XOR `0xC4`. The ciphertext is why the section looks like filler:
zero bytes are stored as `0xC4`, so a naive string scan reports 24.5% `0xC4` density and almost no
text. `0xC4` is also what the IAT slots hold, and what terminates the wiped import descriptors.

Significance: the entire import table, hint/name table, all format strings, the mbedTLS/Crypto++
error text and the Luau AST diagnostics live under this one byte.

```text
on disk : 2a cb 8a c4 c4 c4 c4 c4     (IAT slot -> bogus pointer)
xor C4  : ee 0f 4e 00 00 00 00 00     -> RVA 0x4E0FEE -> hint/name 'RegCreateKeyExW'
```

Recovery is `section ^= 0xC4`, nothing else. `.text` and `.data` are NOT encrypted.

## L2 — inline XOR-immediate strings in `.text`

Application strings are not stored anywhere. They are materialised on the stack from two
`movabs` 64-bit immediates that are XOR-folded at runtime (`_mm_xor_ps` for the SSE form):

```asm
movabs rax, 0xB9D7A652B3272C78     ; body
movabs rdx, 0xB9D7A652B3272C1D     ; key
xorps  xmm0, xmm1                  ; fold -> 'DeviceIoControl' ^ ... -> plaintext
```

Each string is emitted in two 8-byte halves with separate keys, so a single movabs never shows
text. The decoder that produced the 1,492-string corpus is not shipped -- see `docs/strings.md` for
why. The corpus itself pairs immediates within 200
bytes and testing both halves for printability, then joining adjacent halves.

Recovered content: executor globals, Luau FFlag names (`LuauOptimizeExportTable`,
`LuauCompileBuiltins`, `LuauGcTraceUdata`, ...), the Roblox class-name table (615 entries),
Roblox service names, input key names, and terminal colour codes.

## L3 — zero overlay

5,242,880 zero bytes past the last section. No data, no encrypted payload. It only inflates the file.

## Not present

```text
VMProtect / Themida / WinLicense / Enigma / Obsidium / UPX   absent
section entropy                                              .text 6.4 (normal compiled code)
entry stub                                                   real CRT startup, no unpacker
.pdata                                                       11,198 coherent entries
anti-debug (PEB, NtQueryInformationProcess)                  none
anti-VM (CPUID hypervisor, registry keys)                    none
TLS callbacks                                                none
```

A virtualizer would have gutted `.pdata`, pushed entropy to ~7.9 and left one dispatcher. This file
has none of those signatures.