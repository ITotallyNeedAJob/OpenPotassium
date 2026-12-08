# Potassium — reconstructed source tree

A source-level reconstruction of `Potassium.dll`, a 10.5 MB Roblox executor payload, built entirely
from the shipped binary. RTTI names, recovered import tables, decompiled functions, decoded string
blobs — no leaked repo, no source dump.

The point is not to rebuild the cheat. It is to document, function by function, how one is assembled:
where the strings are hidden, how identity is folded, how a script's purchase request is intercepted,
what the packer actually protected and what it left in the clear.

```
10 units      14,377 functions in the image     58 selftest checks
1.79 MB DLL   links, loads, unloads             ALL PASS
```

---

## The interesting parts

Five findings worth reading the source for.

**The strings are stack-built, not stored.** Four of the purchase gate's five strings —
`"BlockPurchases"`, `"Confirmation"`, `"dangerous call"`, `"Are you sure you want to go through with
this purchase?"` — exist nowhere in the image. They are assembled from 64-bit immediates XORed against
a single shared 16-byte mask, so a string scan finds nothing. The same mask appears in the HWID fold and
the comms unit, which is how all four fell out: a constant mask makes every ciphertext a plaintext.
[`src/executor/guard.cpp`](src/executor/guard.cpp)

**Identity is a join, not a hash.** `Collector` walks volume fingerprints, the computer name,
`MachineGuid`, the physical drive serial and the BIOS product ID, then joins them with `'\0'`. Not a
hash — so two machines differing in one component produce fingerprints differing in exactly one field.
That is what makes a partial replacement recognisable; a hash would erase it.
[`src/win/hwid.cpp`](src/win/hwid.cpp) · [`docs/identity.md`](docs/identity.md)

**The purchase gate blocks by not calling through.** It does not raise. It returns without invoking the
handler and writes a sentinel into the pending result slot, so a refusal is indistinguishable from a
client that does not implement the call. A script cannot tell "blocked" from "unsupported".
[`src/executor/guard.cpp`](src/executor/guard.cpp)

**Request signing is DES in 2026.** A 7-byte seed is transposed into an 8-byte key by a bit-level
window that puts 56 bits into 64 and discards seven, then imported as a `PLAINTEXTKEYBLOB` and
encrypted one block in place. It is the only CryptoAPI call site in the image — everything else is
Crypto++ or mbedTLS. DES is not a security decision; it is a wire format the server still accepts.
[`src/crypto/session.cpp`](src/crypto/session.cpp)

**The keybind arm is an event id, not a boolean.** The capture is armed when a stored sequence number
equals the *current* input event id. So the arm survives any number of frames with no new input and is
broken by the first one that arrives — which is why the capture engages when you stop moving the mouse.
[`src/win/input.cpp`](src/win/input.cpp)

---

## What the module is

Three layers in one DLL:

1. **Execution engine** — a statically linked Luau (`Luau::AstExpr*`, `Luau::Compiler` visitors,
   `Luau::CompileOptions` FFlag names) with the executor's global environment layered on top:
   `getgenv`, `getfenv`, `identifyexecutor`, `setnamecallmethod`, `newcclosure`, `console*`.
2. **Environment hooks** — `RBX::Instance`, `RBX::Variant`, the offset-aware accessor used by the
   SaveInstance serializer, and a `RobloxEncoder` for the XML property format.
3. **Render + input** — `DrawingAPI` / `ImmediateDrawingAPI` object families on D3D11 with runtime
   shader compilation (`D3DCompile` + `D3DReflect`), raw-input registration, Win32 input synthesis.

Libraries linked statically into the original: Crypto++ (AES, SHA-1/2/3, RSA, base64, ASN.1),
mbedTLS 3.6.2, libcurl 8.13.0-DEV on mbedTLS, ixwebsocket, nlohmann json 3.12.0, zlib 1.3.1, and an
embedded Luau script.

## Start here

| document | what it answers |
|---|---|
| [`docs/reading-guide.md`](docs/reading-guide.md) | which file to open first, and why |
| [`docs/module-map.md`](docs/module-map.md) | every unit, its address, its size, what it leaves out |
| [`docs/verification.md`](docs/verification.md) | what compiles, what links, what is actually tested |
| [`docs/protection.md`](docs/protection.md) | what the packer did, and what it did not do |
| [`docs/identity.md`](docs/identity.md) | the HWID fold and why it is a join, not a hash |
| [`docs/imports.md`](docs/imports.md) | all 485 imports across 26 modules |
| [`docs/strings.md`](docs/strings.md) | the 1,492-string corpus and the one tool deliberately absent |

## Layout

```text
docs/       reading guide, module map, verification, protection, identity, imports, strings
include/    reconstructed headers for the app's own types
src/        reconstructed C++, one concern per file
lua/        Luau source carved byte-exact out of the image
data/       imports.json, rtti.txt, strings_immediate_xor.json
ida/        raw Hex-Rays exports, one file per function (ground truth)
tools/      the scripts that rebuilt and decrypted the image
third_party/ upstream headers; dependency clones fetched by build_deps.bat
```

`ida/` is authoritative. `src/` is the reconstruction: same control flow, original names where RTTI or
strings preserved them. When a decision is unclear, the `.cpp` comment names the line it came from.

## Status

| artifact | state |
|---|---|
| imports | recovered in full — 26 modules, 485 imports |
| RTTI | 334 type names |
| string blobs | 1,492 inline strings + 615 classes + 25 FFlags |
| Luau source | 30,855 bytes of `SaveInstance`, carved intact |
| C++ | ten units, clean under `/W4 /permissive-`; all ten link |
| selftest | 58 checks, `ALL PASS` |
| loadable image | `Potassium.dll`, 1.79 MB, x64, loads and unloads |

Ten units against 14,377 functions. That is the honest denominator: this is the app surface, not the
library bodies, which reconstruct by linking upstream rather than by rewriting.

## Building

Requires MSVC 2022 (x64), CMake, Ninja and Git. `build_deps.bat` clones curl, ixwebsocket and Luau,
then builds the first two as static libraries.

```bat
build_deps.bat       :: clone + build curl and ixwebsocket
build_units.bat      :: ten units, /W4 /permissive-, one at a time
build_selftest.bat   :: eight units + harness, links, runs
build_dll.bat        :: all ten + Luau, into build\Potassium.dll
build_lib.bat        :: the eight without deps, into build\potassium_core.lib
```

Expected output:

```text
PASS  environment created
PASS  getgenv installed
...
PASS  clipboard round-trips
ALL PASS
```

Three things that will otherwise cost you an afternoon:

- `rc.exe` and `mt.exe` live in the **SDK bin**, not next to `cl.exe`. Without them CMake fails with
  `RC Pass 1 ... no such file or directory`, which reads like a broken toolchain.
- `CryptAcquireContext` is in **`advapi32`**, not `crypt32` — that one is certificates only.
  `ShellExecuteA` is in **`shell32`**, not `user32`.
- Pass import libraries as **full paths**. PowerShell silently drops `C:\Program Files (x86)\...` from
  an argument array, and the link then reports unresolved `__imp_` symbols that look like a missing
  library.

## Rebuilding the loadable image

`.rdata` is XOR-encrypted with `0xC4` on disk. That single byte is why the import directory, the IAT,
the hint/name tables and all string data read as filler. `tools/decrypt_rdata.py` flips the section; the
result parses cleanly with pefile and IDA.

```bash
python tools/decrypt_rdata.py bin/Potassium.dll out/Potassium_repaired.dll
# 26 modules, 485 imports -> out/Potassium_repaired.dll
```

## What this is not

The DLL links and loads. It is not the shipped binary, and three things are deliberately documented
rather than papered over:

- **The vendored dependencies are upstream HEAD**, not the versions in the image. libcurl is 8.24.0-DEV
  here; the binary shipped 8.13.0-DEV.
- **The vendored ixwebsocket has no TLS.** Its backends are OpenSSL or mbedTLS, neither vendored, so it
  is built `USE_TLS=OFF`. `wss://` would fail at runtime; `ws://` works. `comms.cpp` is unaffected —
  curl uses schannel and does its own TLS.
- **`Drawing.h` declares 43 methods with no bodies.** The linker stays quiet only because nothing
  references them. A DLL that loads is not a DLL that draws.

[`docs/verification.md`](docs/verification.md) states exactly what the build proves and what it does
not.

## Notes

Analysis and reverse engineering for study. The original binary is not redistributed here. If you are
the rights holder and want something removed, open an issue.
