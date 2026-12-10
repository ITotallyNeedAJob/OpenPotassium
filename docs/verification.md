# Verification

What has been proved about this tree, and what has not. Read this before quoting a
build result as evidence.

The short version: **all eleven units compile clean under `/W4 /permissive-`,
`build\Potassium.dll` links at 1,762,304 bytes from current sources, and loads
and unloads clean in a process of its own. Two caveats survive that, and neither
is a link error: the vendored ixwebsocket has no TLS, and nothing ever submits a
draw call -- the objects and the shaders exist, the frame loop does not.**

The eleventh unit is `src/win/attach.cpp`, reconstructed from `Potassium.exe`
rather than from the payload. It is the only unit here that came out of an image
with no decompile at all — see [`injector.md`](injector.md) for the method and for
the negative result that made it necessary.

## The matrix

| unit | compiles `/W4` | links | exercised at runtime |
|---|:---:|:---:|:---:|
| `src/executor/registry.cpp` | yes | yes | 18 checks |
| `src/executor/guard.cpp` | yes | yes | 9 checks |
| `src/crypto/session.cpp` | yes | yes | 4 checks |
| `src/win/platform.cpp` | yes | yes | 4 checks |
| `src/win/input.cpp` | yes | yes | 8 checks |
| `src/win/hwid.cpp` | yes | yes | 5 checks |
| `src/win/bootstrap.cpp` | yes | yes | 3 checks |
| `src/render/drawing.cpp` | yes | yes | 7 checks |
| `src/win/attach.cpp` | yes | yes | 16 checks |
| `src/net/comms.cpp` | yes | yes | none |
| `src/net/socket.cpp` | yes | yes | none |

74 checks, `ALL PASS`, no skips on a machine with a clipboard.

`comms.cpp` and `socket.cpp` link but are still untested: nothing calls them
except `DllMain`'s worker, which the selftest does not run. `attach.cpp` is tested
only on the paths that do not need a running client — path arithmetic, the error
taxonomy, and the refusal when the stub is absent. It has never successfully
attached, because the stub it spawns is not in this tree.

## What the tree produces

| artifact | command | state |
|---|---|---|
| per-unit objects | `build_units.bat` | 11 of 11, zero warnings |
| `build\potassium_core.lib` | `build_lib.bat` | 8 units, ~3.4 MB |
| `build\selftest.exe` | `build_selftest.bat` | 74 checks, `ALL PASS` |
| **`build\Potassium.dll`** | `build_deps.bat` then `build_dll.bat` | **1,762,304 B, x64, loads and unloads** |

The DLL was verified with an actual `LoadLibrary`/`FreeLibrary` round trip in a
separate process, not by inspecting the file. `DllMain` runs, the worker thread
starts, and the module unloads without a fault. The round trip is reproducible:
`tools\selftest\load_test.cpp` loads the path you give it, sleeps 1.5 s so the
worker reaches its wait, then releases the module. Last run, on the build from
current sources:

```
loaded C:\...\potassium-src\build\Potassium.dll at 00007FFDFD5D0000
unloaded clean
```

## The two surviving caveats

### ixwebsocket has no TLS

Its TLS backends are OpenSSL or mbedTLS; there is no schannel path. Neither is
vendored, so it was built `USE_TLS=OFF`. The DLL links and loads, but `wss://`
would fail at runtime. `ws://` works.

`comms.cpp` is unaffected: libcurl was built with `CURL_USE_SCHANNEL=ON` and does
its own TLS, so the HTTPS path is intact.

To close it: vendor mbedTLS, rebuild ixwebsocket with `-DUSE_MBED_TLS=ON`, then
add `-DIXWEBSOCKET_USE_TLS -DIXWEBSOCKET_USE_MBED_TLS` and link `mbedtls`,
`mbedcrypto`, `mbedx509`.

### The drawing objects have bodies; the frame loop does not

`Drawing.h`'s 43 methods are defined in `src/render/drawing.cpp`, as are
`compile_immediate_shaders`, `compile_object_shaders` and `ObjectRegistry`. The
link is satisfied because the code is there and the DLL that carries it rebuilds.

What is **not** there is the call that draws. A search of `src/` finds no
`IASetInputLayout`, no `VSSetShader`, no `PSSetShader` and no `DrawIndexed`, and
`ObjectRegistry::snapshot()` -- defined at `drawing.cpp:179` -- has no callers at
all. So objects register, unregister and answer property reads; both shader
families compile; and no geometry ever reaches a frame.

That is the honest form of "a DLL that loads is not a DLL that draws." It is no
longer a missing body. It is a missing submit step, and closing it needs a swap
chain owner, a per-frame tick, and the input-element layouts -- the last of which
is still open in [`module-map.md`](module-map.md).

## Version mismatch in the vendored dependencies

The vendored copies are **shallow clones of upstream HEAD**, not the versions in
the shipped image:

| library | shipped image | vendored |
|---|---|---|
| libcurl | 8.13.0-DEV | 8.24.0-DEV |
| ixwebsocket | (RTTI only, version not recovered) | HEAD |
| Luau | bytecode range `[3..14]` | shallow clone |

This matters for behaviour, not for the link. If you need the DLL to match the
original, check out the tag whose version string appears in `.rdata` before
running `build_deps.bat`.

## Import libraries, and three that surprise people

| library | what needs it |
|---|---|
| `crypt32` | schannel's `CertOpenStore`, `CertFindCertificateInStore` |
| `advapi32` | `CryptAcquireContext`, `CryptImportKey`, `CryptEncrypt` |
| `bcrypt` | `BCryptGenRandom`, `BCryptOpenAlgorithmProvider` -- curl's RNG and SHA-256 |
| `secur32` | `InitSecurityInterfaceA` |
| `shell32` | `ShellExecuteA` |
| `user32` | clipboard, `MessageBoxA` |
| `ole32` | `CoTaskMemFree`, via `SHGetKnownFolderPath` |
| `iphlpapi` | `if_nametoindex` |
| `d3d11`, `d3dcompiler`, `dxgi` | shader compile and reflection |
| `dxguid` | `IID_ID3D11ShaderReflection` -- one GUID |
| `psapi` | `K32GetModuleInformation` |

`CryptAcquireContext` is **advapi32**, not crypt32 -- that one is certificates
only. `ShellExecuteA` is **shell32**, not user32. `CURL_STATICLIB` is a define,
not a library, and without it the curl headers declare `__declspec(dllimport)`
and the link fails with `__imp_curl_*` despite `libcurl.lib` being right there.

## What "compiles clean" does and does not mean

`build_units.bat` compiles each unit separately with `/W4 /permissive-`. All eleven
report zero warnings. That is a statement about the *code in the file* and nothing
else -- it does not imply the unit's dependencies exist, because a compiler never
asks.

`Drawing.h` is the case in point. It declares 43 methods across twenty classes.
`src/render/drawing.cpp` defines none of them. The tree compiles, the DLL links,
and nothing complains -- because nothing instantiates those types. The absence is
invisible to every automated check here. It is stated in a banner at the top of
the header precisely because the tooling cannot catch it.

## What the runtime checks actually assert

Not "it ran". Each check pins a property that a plausible wrong implementation
would break:

| area | the property |
|---|---|
| executor | identity can be raised but never lowered; one shared table across two states |
| purchase gate | blocked means *the handler was not called*, not that an error was returned |
| session | the 7-to-8 byte transpose matches an exact vector, not a round-trip |
| keybind | the arm is an event id, so the next event breaks it -- a boolean fails all four |
| hwid | the fold has `volumes + 4` separators, i.e. one per field boundary |
| drawing | `remove` unlinks by pointer and is idempotent; null is never stored |
| bootstrap | nothing is created before `attach()` |

The bootstrap checks deliberately stop short of `attach()`: it creates four
directories under `%LOCALAPPDATA%`, and a test binary should not write there. The
DLL load test does run it, which is why that test is a separate process.

## Reproducing

Outside a sandbox:

```bat
build_deps.bat       :: curl + ixwebsocket, static
build_units.bat      :: eleven units, /W4 /permissive-, one at a time
build_lib.bat        :: the eight payload units, into build\potassium_core.lib
build_selftest.bat   :: nine units + harness, links, runs
build_dll.bat        :: the eleven payload units + Luau, into build\Potassium.dll

reconstructed\build_stub.bat  :: generates payloads.cpp, links the manual loader
build_hooktest.bat            :: installs the Present hook on a real chain (scratch, outside the repo)
build_frameselftest.bat       :: WARP renderer, reads pixels back (scratch, outside the repo)
```

`build_dll.bat` is self-contained: it compiles Luau into `build\luau` and does not
depend on a previous `build_selftest.bat` run. It used to check for
`build\selftest\VM.obj`, a filename that no longer exists, so a clean checkout
failed before reaching the linker. It also deletes its object directories first --
an older layout left `StringUtils.obj` in both `build\dll` and `build\luau`, which
surfaces as `LNK2005 ... already defined in StringUtils.obj` against a symbol that
appears once in the source tree.

`attach.cpp` is deliberately in `build_units.bat` and `build_selftest.bat` but not
in `build_lib.bat` or `build_dll.bat`. It belongs to the front-end, not the
payload — adding it to the DLL would compile a launcher into the thing it
launches.

Inside one, `vcvars64.bat` may be blocked (it shells out to `reg.exe`). Drive the
compiler directly:

```powershell
$env:INCLUDE = "$msvc\include;$sdk\ucrt;$sdk\um;$sdk\shared;$sdk\winrt;$sdk\cppwinrt"
$env:LIB     = "$msvc\lib\x64;$sdkLib\ucrt\x64;$sdkLib\um\x64"
$env:PATH    = "$msvc\bin\Hostx64\x64;$sdkBin;$env:PATH"   # sdkBin for rc.exe
```

Two things that will waste your afternoon otherwise:

`rc.exe` and `mt.exe` live in the **SDK bin**, not next to `cl.exe`. Without them
CMake's compiler check fails with `RC Pass 1 ... no such file or directory`,
which reads like a broken toolchain.

Pass import libraries as **full paths**. PowerShell drops
`C:\Program Files (x86)\...` from an argument array without an error, and the
result is a wall of unresolved `__imp_` symbols that looks like a missing library.

