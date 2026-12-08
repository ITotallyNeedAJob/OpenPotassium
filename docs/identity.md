# Module identity

| field | value |
|---|---|
| file | Potassium.dll |
| size | 10,570,240 |
| architecture | x86-64, PE32+ |
| image base | 0x180000000 |
| entry point | 0x1803DB2E0 (`_DllMainCRTStartup`) |
| exports | none |
| toolchain | MSVC 19.4x, /GS, /GS- cookie present |
| runtime | MSVCP140 + VCRUNTIME140_1 + UCRT API sets |
| functions | 14,377 (11,198 `.pdata` entries) |
| imports | 26 DLLs / 485 functions (encrypted at rest) |
| overlay | 5,242,880 bytes of zeros |
| version string | `v2.7.1` (inline XOR blob, .text+0x69884) |

## Sections

```
.text    0x180001000 - 0x1803F0000   4,030,464   code
.idata   0x1803F0000 - 0x1803F0FF8   4,088       import table (0xC4 at rest)
.rdata   0x1803F0FF8 - 0x1804E4000   1,003,016   XOR 0xC4 on disk
.data    0x1804E4000 - 0x180500000   114,688     vtables, RTTI, globals
.pdata   0x180500000 - 0x180521000   135,168     exception directory
.rsrc    0x180521000 -                   small     manifest + version
.reloc   0x180523000 -                   blocks    base relocations
```

## DllMain chain

```text
DllEntryPoint (0x1803DB2E0)
  _security_init_cookie()
  -> sub_1803DB1A0            CRT dispatch: initterm_e, initterm, atexit table
       sub_1801F64C0          core init: AddVectoredExceptionHandler + LoadLibraryW set
       sub_1801FDEB0          CreateThread -> engine main (Luau state, hooks, render loop)
       sub_1803DB100          shutdown: flush, unregister, free
```

The thread started from `sub_1801FDEB0` is the module's real entry. It resolves the Roblox job
(`ClientSt/ServerSt`, `FullProcess`, `GetJobStatus` string blobs), waits for the `DataModel`, then
builds the Luau state and installs the executor globals.

## Why it is not loadable as shipped

The DOS/PE headers, `.text`, `.data`, `.pdata`, `.reloc` and `.rsrc` are all intact and valid. Only
`.idata` and `.rdata` are encrypted, which is enough to make the loader reject it: the import director
points at ciphertext and the IAT holds `0xC4`-xor'd RVAs. It is a single-byte layer, not compression
and not a packer. See `protection.md`.