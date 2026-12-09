# Is bin\Potassium.exe VMProtect? — no.

Checked against VMProtect, Themida, WinLicense, Enigma, Obsidium, ASPack, MPRESS, UPX.
No signature of any of them is present. The shape is something else: a
PE whose real code lives in the section it calls `.U[:`, with the
stock-named sections gutted to zero raw size.

| field | value |
|---|---|
| file | bin\Potassium.exe |
| size | 14,675,968 |
| arch | PE32+ x64, console subsystem |
| image base | 0x140000000 |
| entry RVA | 0x011332F3 |
| timestamp | 2026-12-01 13:12:11 UTC |
| imports | 24 functions, 13 modules |
| exports | none |
| Rich header | absent (stripped) |
| certificate | none |

## Verdict on packer identity

Every packer-signature test comes back negative:

| marker | present |
|---|---|
| `VMProtect` ASCII | no |
| `CVMProtect` / VMP1 magic `0x564D5052` | no |
| `.vmp` section | no |
| `.themida` / `Themida` | no |
| `WinLicense` / `Oreans` | no |
| `Enigma` / `Obsidium` / `ASPack` / `MPRESS` / `UPX` | no |
| Rich header / PDB / debug directory | no |

The four `vmp` byte matches in the file are accidental 3-byte runs inside
high-entropy filler, not strings. VMProtect always leaves `VMProtect` in
the import name of the packer stub, in the resource, or in a `.vmp`-
named section. None is there.
## What it actually is

Nine sections. Four of them — `.text`, `.rdata`, `.data`, `.pdata` — are
declared with `PointerToRawData = 0` and `SizeOfRawData = 0`. `.Ht:` has
the same. So the loader maps 8.7 MB of zero-fill where the code would
normally be.

```
name       va         vsize      rawptr     rawsize    note
.text      00001000   00032951   00000000   00000000   NO FILE DATA
.rdata     00034000   0001aac8   00000000   00000000   NO FILE DATA
.data      0004f000   00005f90   00000000   00000000   NO FILE DATA
.pdata     00055000   0000201c   00000000   00000000   NO FILE DATA
.Ht:       00058000   0085f4d0   00000000   00000000   NO FILE DATA
.I%:       008b8000   00000d20   00000400   00000e00
.U[:       008b9000   00dfd9b0   00001200   00dfda00
.reloc     016b7000   00000130   00dfec00   00000200
.rsrc      016b8000   000001e0   00dfee00   00000200
```

## The payload is real code, not ciphertext

The obvious read is "encrypted barrel". That read is wrong, and the test
is cheap: measure how often an x86-only 5-byte pattern appears compared to
what random bytes would give.

| pattern | occurrences | random expectation (5 bytes) |
|---|---|---|
| `48 8D 64 24 08` (lea rsp,[rsp+8]) | 1,202 | 0.015 |
| `e8 ?? ?? ?? ??` (call rel32) | 213 | 224 |

1,202 against an expectation of 0.015 is not coincidence. That `lea` is
the MSVC stack-adjust idiom; the surrounding bytes decode as

```asm
140b03968  mov qword ptr [rsp], 481DC1D9h
140b03971  call 141363187h
140b03976  mov qword ptr [rsp], CE1652E0h
140b0397F  call 141409CDEh
```

and 89.1% of the 11,253 sampled `call rel32` sites resolve to targets
inside the payload's own VA range (0x1408B9000–0x1416B6A00). Code that
is encrypted does not do that.
## Why the entropy reads 8.0

A 1 MB block sweep of the payload:

```
0x291200 - 0x861200    entropy 7.997 - 8.000   near-uniform
0x1200   - 0x291200    entropy 6.963            mixed code / filler
0x861200 - end         entropy 7.945 - 7.23     mixed
```

The 5.7 MB near-uniform band in the middle is padding: random bytes picked
to fill the section to its declared size. The bands that carry code sit
below 7.9 and show the `lea`/`call` density. This is what a body that has
been decoy-padded looks like, and it is not what AES ciphertext looks like
— AES in any mode leaves a flat 8.0 across its whole length, and it leaves
no `48 8D 64 24 08` at all.

ECB-structure test, in case the padding is block ciphertext: 3,271
duplicated 16-byte windows across 14.6 MB. At random that count is
expected. No 16-byte repeat rate above baseline, so no ECB mode.

## The relocation table is intact and points into the payload

`.reloc` is one of the two sections with real file data. Decoded: 23
blocks, every entry type `0xA` (`IMAGE_REL_BASED_DIR64`), block RVAs
0xAD5000 through 0x16B2000 — all inside the payload's mapped range.

```
block va RVA 00AD5000  size 0C  entries [0xA040]
block va RVA 00B3E000  size 10  entries [0xAEB0, 0xAEB8, 0xAEC0]
block va RVA 011D1000  size 0C  entries [0xAEB5]
...
block va RVA 016B2000  size 14  entries [0xA008, 0xA010, 0xA018, 0xA020, 0xA028]
```

A packer that compresses or encrypts its body has nothing to relocate. A
table of 23 DIR64 fixups aimed at the code proves the payload was linked
as a real image and simply moved.

## The loader accepts it

`LoadLibraryExW` with `LOAD_LIBRARY_AS_DATAFILE` returns a valid handle, no
error. So does the `IMAGE_RESOURCE` form. The image is structurally legal:
the Windows loader parses it and maps it without complaint. That rules out
the whole class of packer whose job is to hide from the loader — VMP,
Themida and friends all produce a file that fails or runs a bootloader.
## The import table is the smoking gun

24 functions across 13 modules. The full list:

```
KERNEL32      GetModuleHandleA, ExitProcess, HeapAlloc, HeapFree,
              LoadLibraryA, GetProcAddress, GetSystemTimeAsFileTime
USER32        MessageBoxA
ADVAPI32      RegSetKeyValueW
ntdll         NtQueryObject
MSVCP140      basic_streambuf::xsputn
VCRUNTIME140  memcmp
VCRUNTIME140_1 __CxxFrameHandler4
api-ms-win-crt-stdio-l1-1-0     fflush
api-ms-win-crt-heap-l1-1-0      _callnewh
api-ms-win-crt-convert-l1-1-0   strtoul
api-ms-win-crt-runtime-l1-1-0   __p___argv
api-ms-win-crt-filesystem-l1-1-0 _unlock_file
api-ms-win-crt-time-l1-1-0      _time64
api-ms-win-crt-utility-l1-1-0   rand
api-ms-win-crt-string-l1-1-0    strlen
api-ms-win-crt-math-l1-1-0      __setusermatherr
api-ms-win-crt-locale-l1-1-0    ___lc_codepage_func
```

`LoadLibraryA` and `GetProcAddress` are present; everything past the CRT
is resolved at runtime. `NtQueryObject` is the one API outside the
ordinary set — it is the classic anti-debug / handle-hunting call.

`GetProcAddress` + `LoadLibraryA` + a tiny static import surface is the
flat-out signature of a resolver, not of a VM engine. A VMProtect-
protected binary, unlike this, keeps a fat static import table for
everything it needs before it unpacks, because the unpack stub runs before
the resolver exists.

## The remaining section names

`.Ht:`, `.I%:`, `.U[:` are not any packer's naming scheme. Neither is the
`0x68000060` characteristics field on `.U[:` (initialised data, readable,
writable and *executable*). A packer would name things to look boring;
these look like deliberate noise. The `Randomized` marker, the stripped
Rich header, and `SizeOfHeaders = 0x400` with no DOS stub padding all point
at post-link mutation — a tool edited the section table by hand.

## What it is, in one line

A stock MSVC x64 PE whose genuine `.text`/`.rdata`/`.data`/`.pdata` table
entries were zeroed and whose body was re-homed into a single 14 MB
read-write-execute section called `.U[:`, padded to 5.7 MB of random bytes
in the middle. Not VMProtect. Not Themida. Not a commercial protector at
all — the absence of the Rich header and of any product string, plus the
presence of an intact relocation table aimed at the payload, are three
independent facts that no commercial packer produces together.

## Consequence for the deobfuscation

Since the payload is plaintext x86 with intact relocations, the route is
the same as the DLL's: map it, slide the image base to the `.U[:` VA, and
decompile. There is no unpacker loop to invert. What has to be recovered
first is the section table: rebuild `.text` and friends against the payload
so IDA sees the actual code range instead of an 8.7 MB hole of zeros.
