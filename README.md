# OpenPotassium

MADE BY IQEA : https://discord.gg/TQeYuCP6F
ALL REPOSTER WITHOUT CRED GET THEIR BALL SNATCH

Somebody shipped a 10.5 MB Roblox executor. We took it apart.

This is what came out: ten C++ units reconstructed from the actual binary — RTTI names, import tables,
decompiled functions, decoded strings. No leaked repo, no paste, no "source" that turned out to be a
renamed Sk8r base. Everything here was dug out of the image with a disassembler and a lot of patience.

It compiles. It links. The DLL loads and unloads without eating itself.

```
10 units      14,377 functions in the image     58 selftest checks
1.79 MB DLL   links, loads, unloads             ALL PASS
```

---

## The bits worth reading

**They hid the strings on the stack.** Four of the purchase gate's five strings — `"BlockPurchases"`,
`"Confirmation"`, `"dangerous call"`, `"Are you sure you want to go through with this purchase?"` —
exist nowhere in the image. Not in `.rdata`, not in the string table, nowhere. They get assembled at
runtime from 64-bit immediates XORed against one shared 16-byte mask.

Which is a great trick right up until you notice the same mask shows up in the HWID collector and the
comms unit. Constant mask, meet known plaintext. All four fell out in about ten minutes.
[`src/executor/guard.cpp`](src/executor/guard.cpp)

**The HWID "hash" is a join.** Not a hash. A `'\0'`-separated concatenation of volume fingerprints,
computer name, `MachineGuid`, physical drive serial and BIOS product ID. Which means if you swap one
component, exactly one field changes and the rest of the fingerprint still matches.

That is not a bug. That's a design decision, and it's the reason your HWID ban follows you across a
disk swap. Congratulations, you played yourself.
[`src/win/hwid.cpp`](src/win/hwid.cpp) · [`docs/identity.md`](docs/identity.md)

**The purchase gate blocks by not calling through.** It doesn't throw. It doesn't return an error. It
just... doesn't call the handler, and drops a sentinel in the result slot so the caller's frame unwinds
with a value. A blocked purchase is indistinguishable from a client that never implemented purchases.

Genuinely the most passive-aggressive thing in the codebase. A script can't detect it. It can't catch
it. It just silently does nothing, forever. Whoever wrote this has clearly been annoyed by a script hub
before.
[`src/executor/guard.cpp`](src/executor/guard.cpp)

**Request signing uses DES. In 2026.** A 7-byte seed gets transposed into an 8-byte key by a bit-window
that stuffs 56 bits into 64 and throws seven away, then it's imported as a `PLAINTEXTKEYBLOB` and one
block gets encrypted in place.

It's the only CryptoAPI call site in the entire image. Everything else is Crypto++ or mbedTLS. So
somewhere in this codebase there is mbedTLS 3.6.2 — modern, audited, fine — sitting next to a DES call
that somebody left in because the server still accepts it and nobody wanted to touch the wire format.

DES. 2026. Never change.
[`src/crypto/session.cpp`](src/crypto/session.cpp)

**The keybind capture arms on an event ID, not a boolean.** The "armed" flag is the sequence number of
the input event you clicked on, and it stays armed while that equals the *current* event id. So the arm
survives every frame where nothing happens, and dies the instant a new event shows up.

Practical upshot: click the bind, stop moving your mouse, and it captures. Keep twitching and it never
fires. Nobody designed that. It's an emergent property of comparing against a moving counter, and it's
the kind of thing you only find by reading the disassembly line by line.
[`src/win/input.cpp`](src/win/input.cpp)

---

## What's actually in here

Three layers, one DLL:

1. **The interpreter** — statically linked Luau. Real one, not a shim: `Luau::AstExpr*`,
   `Luau::Compiler` visitors, `Luau::CompileOptions` FFlag names. Then the usual executor globals bolted
   on top — `getgenv`, `getfenv`, `identifyexecutor`, `setnamecallmethod`, `newcclosure`, `console*`.
2. **The hooks** — `RBX::Instance`, `RBX::Variant`, the offset-aware accessor the SaveInstance
   serializer leans on, plus a `RobloxEncoder` for the XML property format. This is the part that
   touches the game.
3. **The drawing** — `DrawingAPI` and `ImmediateDrawingAPI`, ten object families, D3D11 with runtime
   shader compilation through `D3DCompile` and `D3DReflect`. Plus raw input registration, because of
   course.

Statically linked into the original: Crypto++ (AES, SHA-1/2/3, RSA, base64, ASN.1), mbedTLS 3.6.2,
libcurl 8.13.0-DEV on mbedTLS, ixwebsocket, nlohmann json 3.12.0, zlib 1.3.1, and an embedded Luau
script.

## Read these, in this order

| document | what it answers |
|---|---|
| [`docs/reading-guide.md`](docs/reading-guide.md) | which file to open first, and why |
| [`docs/module-map.md`](docs/module-map.md) | every unit, its address, its size, what it leaves out |
| [`docs/injector.md`](docs/injector.md) | the front-end, the attach chain, and why the injector isn't here |
| [`docs/verification.md`](docs/verification.md) | what compiles, what links, what's actually tested |
| [`docs/protection.md`](docs/protection.md) | what the packer did, and what it didn't |
| [`docs/identity.md`](docs/identity.md) | the HWID fold, and why it's a join not a hash |
| [`docs/imports.md`](docs/imports.md) | all 485 imports across 26 modules |
| [`docs/strings.md`](docs/strings.md) | the 1,492-string corpus, and the one tool that's deliberately absent |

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

`ida/` is the truth. `src/` is the reconstruction — same control flow, original names wherever RTTI or
strings bothered to preserve them. When a decision looks arbitrary, the comment names the line it came
from.

## Status

| artifact | state |
|---|---|
| imports | recovered in full — 26 modules, 485 imports |
| RTTI | 334 type names |
| string blobs | 1,492 inline strings + 615 classes + 25 FFlags |
| Luau source | 30,855 bytes of `SaveInstance`, carved intact |
| C++ | eleven units, clean under `/W4 /permissive-`; all eleven link |
| selftest | 74 checks, `ALL PASS` |
| loadable image | `Potassium.dll`, 1.79 MB, x64, loads and unloads |

Ten units against 14,377 functions. That's the honest denominator — this is the app surface. The
library bodies aren't rewritten, they're linked from upstream, which is what the original did too.

The eleventh is the front-end's attach chain, pulled out of `Potassium.exe`. That image has no
decompile in this tree, so it was done by hand off the import table. It also produced the one negative
result worth reading: the front-end has no injection primitive, which is why the stub it spawns isn't
here either.

## Building it

MSVC 2022 (x64), CMake, Ninja, Git. `build_deps.bat` clones curl, ixwebsocket and Luau, then builds the
first two static.

```bat
build_deps.bat       :: clone + build curl and ixwebsocket
build_units.bat      :: eleven units, /W4 /permissive-, one at a time
build_selftest.bat   :: nine units + harness, links, runs
build_dll.bat        :: the ten payload units + Luau, into build\Potassium.dll
build_lib.bat        :: the eight without deps, into build\potassium_core.lib
```

You want to see this:

```text
PASS  environment created
PASS  getgenv installed
...
PASS  clipboard round-trips
ALL PASS
```

Three things that will otherwise eat your afternoon:

- `rc.exe` and `mt.exe` live in the **SDK bin**, not next to `cl.exe`. Miss that and CMake dies with
  `RC Pass 1 ... no such file or directory`, which looks like a broken toolchain and isn't.
- `CryptAcquireContext` is in **`advapi32`**, not `crypt32`. `crypt32` is certificates only.
  `ShellExecuteA` is in **`shell32`**, not `user32`. Both wrong guesses produce `__imp_` errors that
  read like "library missing" and are not.
- Pass import libraries as **full paths**. PowerShell will silently drop `C:\Program Files (x86)\...`
  from an argument array and then report unresolved symbols like it's your fault.

## Rebuilding the loadable image

`.rdata` is XOR'd with `0xC4` on disk. One byte. That single byte is why the import directory, the IAT,
the hint/name tables and every string read as filler — which is also why the first person to look at
this thought the binary was packed.

```bash
python tools/decrypt_rdata.py bin/Potassium.dll out/Potassium_repaired.dll
# 26 modules, 485 imports -> out/Potassium_repaired.dll
```

## What this isn't

The DLL links and loads. It is not the original, and the gaps are written down rather than hidden:

- **The vendored deps are upstream HEAD.** libcurl here is 8.24.0-DEV; the binary shipped 8.13.0-DEV.
  Close enough to link, not close enough to be identical.
- **The vendored ixwebsocket has no TLS.** Its backends are OpenSSL or mbedTLS, neither is vendored, so
  it's built `USE_TLS=OFF`. `wss://` is decorative. `ws://` works. `comms.cpp` is fine — curl uses
  schannel and does its own TLS.
- **`Drawing.h` declares 43 methods and defines zero of them.** The linker stays quiet because nothing
  references them. A DLL that loads is not a DLL that draws. The header has a banner about this because
  no automated check will ever catch it.
- **There is no injector here.** `src/win/attach.cpp` reconstructs the front-end's half of the handshake
  and stops at `CreateProcessW`. The stub it spawns lives at `<app dir>\bin\Potassium.exe` and isn't in
  this tree — the vendor fetches it from `files.potassium.pro/resource`. `Potassium.exe` has no import
  that could inject on its own, which is the negative evidence that settles it.

[`docs/verification.md`](docs/verification.md) spells out exactly what the build proves and what it
doesn't.


## FAQ



**Is it detected?**
It's source code, mate. It can't be detected. It also can't be injected.

**Can I use this for my executor?**
You can do whatever you want, it's a public repo. But if you're asking, you're going to paste it badly
and then wonder why it crashes.

## Notes

Analysis and reverse engineering for study. The original binary is not redistributed here. If you own
the rights and want something gone, open an issue — no drama needed.
