# Module map

Every reconstructed unit, the address range it came from, and what it deliberately leaves out.
Addresses are RVA-relative `0x180...` absolute addresses in `Potassium.dll` as loaded at its preferred image base.

One unit is not from that image. `src/win/attach.cpp` comes from `Potassium.exe`, the Rust/Tauri
front-end, which is linked at `0x140000000` — so its addresses read `0x140351150` where the DLL's read
`0x18029E470`. Same convention, different base. See [`injector.md`](injector.md).

## Reconstruction status

| unit | source address | original size | reconstructed | coverage |
|---|---|---:|---:|---|
| `src/win/hwid.cpp` | `0x1801FBD50` (HWID fold), `0x1801FB810` (disk), `0x1801FB010` (registry), `0x180337530` (replace) | 31.2 KB + 4.7 KB + 5.0 KB + 1.0 KB | 11.5 KB | volume walk, SMBIOS, registry read, fold order, replace-file |
| `src/win/bootstrap.cpp` | `0x1801F64C0` | 6.3 KB | 5.6 KB | handler install, known-path resolution, directory creation, worker thread |
| `src/net/comms.cpp` | `0x180325AD0` (WSAIoctl probe) + libcurl call sites | 1.9 KB + call sites | 6.4 KB | base URL, URL assembly, local-address probe, POST |
| `src/net/socket.cpp` | ixwebsocket call sites across `.text` | n/a (library-bound) | 3.0 KB | outbound queue, open/close, reconnect |
| `src/render/drawing.cpp` | `0x1800D5BD0` (vs_4_0/ps_4_0), `0x18025D4C0` (vs_5_0/ps_5_0) | 5.7 KB + 18.4 KB | 7.0 KB | both shader families, reflection, object registry -- **not** the object model, see below |
| `src/executor/registry.cpp` | Luau API surface across `.text` | n/a (library-bound) | 10.6 KB | globals, identity stack, namecall, metatable, closure, console |
| `src/executor/guard.cpp` | `0x18029E470` | 1.4 KB | 7.1 KB | purchase gate, policy check, call-site map, block path |
| `src/crypto/session.cpp` | `0x1803669F0` | 418 B | 7.1 KB | 7-to-8 key transpose, DES blob, one-block encrypt |
| `src/win/platform.cpp` | `0x1800C1DC0`, `0x1800C1EF0`, `0x1800C1FC0`, `0x1802CE160`, `0x180289670` | 299 + 201 + 159 + 191 + 112 B | 5.5 KB | clipboard read/write, shell open, module bounds, async modal |
| `src/win/input.cpp` | `0x1802C46F0`, `0x1800E2920`, `0x1800D6ED0` | 966 + 473 + 714 B | 12.7 KB | raw-input sink, displacement log, keybind capture, mouse tracking |
| `src/win/attach.cpp` | `0x140351150` (attach), `0x140352610` (client walk), `0x140352300` (image path), `0x14035303A` (close) — **Potassium.exe** | n/a (Rust, no decompile) | 7.4 KB | client discovery, stub path, spawn, exit-code mapping, error taxonomy |

Eleven units. Ten against 14,377 functions in `Potassium.dll` — that is the honest denominator for the
payload: this is the app surface, not the library bodies (Luau, Crypto++, mbedTLS, libcurl, ixwebsocket,
zlib), which are third-party and reconstruct by linking the same upstream projects, not by rewriting them.
The eleventh is the front-end's attach chain, reconstructed by hand from an image that has no decompile in
this tree at all.

## Address-by-address

### `0x1801FBD50` -- HWID collector (8,538 bytes)

Opens each drive letter, calls `GetVolumeInformationW`, reads `MachineGuid` through `RegGetValueW`, and
folds the parts with `GetComputerNameA`. Feeds `src/win/hwid.cpp`.

Kept: every pass, in order, including the `ERROR_NOT_READY` skip for removable media and the fold delimiter.
Dropped: the exception unwinding path around the registry read, which throws `bnswjl::WjlJchjuynts` --
a reconstructed struct that exists only to carry an HRESULT. The reconstruction returns an empty string instead.

### `0x1801FB810` -- disk serial (4,711 bytes)

Opens `\\.\PhysicalDrive0`, issues `DeviceIoControl(..., 0x2D1400, ...)` twice: the first call with an
8-byte output buffer returns the required size in `HIDWORD(OutBuffer)`; the second fills a heap block.
The serial string lives at `buffer[dword +0x20]` read as a NUL-terminated `char*`. A zero offset is not a
failure -- it is the client's signal to substitute the literal `Unknown`.

Kept: both passes, the offset read, the `Unknown` fallback, the free of the heap block.
Dropped: nothing observable.

### `0x1801FB010` -- registry string (5,044 bytes)

`RegGetValueW` with the `RRF_RT_REG_SZ` flag, called once with a null buffer to size the value, then again
into a resized `std::wstring`. `ERROR_MORE_DATA` on the second call means the value grew between passes;
the client loops. The reconstruction caps that loop at eight attempts.

Kept: both passes, the retry, the trailing-NUL trim, the narrow conversion.
Dropped: the module exception type, replaced by an empty return.

### `0x1801F64C0` -- bootstrap (6,257 bytes)

`AddVectoredExceptionHandler(1, ...)`, `SHGetKnownFolderPath(FOLDERID_LocalAppData)`, then
`Potassium`, `autoexec`, `workspace`, `logs` under it. Thread creation follows a `Sleep(1000)` so the
injecting process finishes mapping before the worker touches anything.

Kept: every call, in order, including the sleep and the four directory names.
Dropped: the handler body itself. The client's vectored handler exists to survive a specific access
violation during script load; reconstructing it without knowing which instruction it guards would be guessing.

### `0x1800D5BD0` and `0x18025D4C0` -- shader compilation

Two separate paths. The first compiles with `vs_4_0`/`ps_4_0` and no reflection. The second compiles with
`vs_5_0`/`ps_5_0` and then runs `D3DReflect` to bind constant buffers by name. Both return an error string
containing `shader compilation failed`; the second also carries the `DrawingObject` RTTI name.

Kept: both profile pairs, both error strings, the reflection walk, the object registry.
Dropped: the input-layout construction, which depends on vertex formats described in `include/Drawing.h`
rather than recovered from the binary.

### `0x180325AD0` -- local address probe (1,902 bytes)

`WSAIoctl(socket, SIO_LOCAL_ADDRESS, ...)`. The control code is `_WSAIOR(IOC_WS2, 13)`.

Kept: the ioctl, the result struct, the failure path.
Dropped: the socket setup around it, which belongs to whatever created the handle.

### `0x18029E470` -- purchase gate (1,404 bytes)

The most interesting function in the set, and the one that took the longest to read, because four of
its five strings are built on the stack from 64-bit immediates XORed against a single shared 16-byte
mask. Nothing in the string corpus contains them:

```text
mask   0x019EEEFCA788C9CF 0xF76FA749B925C7B8
       "dangerous call"
       "BlockPurchases"
       "Confirmation"
       "Are you sure you want to go through with this purchase?"
```

Same mask as `hwid.cpp` and `comms.cpp`, which is how they fell out -- a constant mask makes every
ciphertext a plaintext.

The gate intercepts the namecall dispatch for the purchase path. If `BlockPurchases` is set in the
settings map, it puts a system-modal `MB_OKCANCEL | MB_ICONWARNING` in front of the call and forwards
only on `IDOK`. A script looping `PromptPurchase` gets one dialog per iteration, which is the point.

Kept: the refcount protocol (interlocked increment, zero-means-dying bail-out, decrement-and-destroy),
the call-site map lookup, the policy read, the modal, both forward and block branches.
Dropped: the instance-identity fast path, which compares against a 32-bit self-relative pointer that
only means something with the client's own object layout. `guard.cpp` documents the comparison rather
than guessing at it.

### `0x1803669F0` -- request signing (418 bytes)

The only CryptoAPI call site in the image. Everything else uses Crypto++ or mbedTLS; this one builds a
`PLAINTEXTKEYBLOB` on the stack and imports it:

```text
08 02 00 00   bType = PLAINTEXTKEYBLOB, bVersion = 2, reserved = 0
01 66 00 00   aiKeyAlg = CALG_DES (0x6601)
08 00 00 00   cbKey = 8
8 bytes       the key
```

The key comes from a 7-byte seed through a bit-level transpose -- each output byte is a sliding window
over the seed, so 56 bits land in 64 with the top seven discarded. `CryptEncrypt` is then called with
`fFinal = FALSE` and `dwBufLen = 8`, i.e. exactly one block, in place, no padding.

DES in 2026 is not a security decision. It is a legacy wire format kept because the server still
accepts it.

Kept: the transpose, byte for byte; the blob; the one-block encrypt; every failure path.
Dropped: the pre-import scrub at `0x180368990`, whose effect is not recoverable from this function
alone. The call site is left in the source as a comment so the gap is visible.

### `0x1800C1DC0` / `0x1800C1EF0` -- clipboard (299 + 201 bytes)

`CF_UNICODETEXT` read and write, with a cache on the read side. The cache field at `+0x26A8` belongs to
the overlay's context struct, which is what makes these app code rather than Dear ImGui's Win32 backend
even though the shape is identical.

One trap worth recording: the read path passes `-1` to `WideCharToMultiByte`, the "walk to the
terminator" sentinel, and keeps the terminator in the resulting `std::string`. A guard written as
`len <= 0` rejects the call and silently returns an empty string. That bug was in the first draft and
the clipboard selftest is what caught it.

### `0x1802C46F0` -- raw-input sink (966 bytes)

Re-registers the generic mouse and keyboard collections with `RIDEV_INPUTSINK` so the overlay keeps
receiving input while the game window has focus. Because `RegisterRawInputDevices` replaces the
registration for a usage page outright, the function first captures what the host had registered into a
displacement vector, so `restore_raw_input()` can put it back.

The usage test is `((usage - 2) & 0xFFFB) == 0` -- a branchless `usage == 2 || usage == 6`.

### `0x1800D6ED0` -- mouse tracking (714 bytes)

Foreground-window resolution, the cursor lock the aim features drive (`SetCursorPos` against a stored
position, with a `0x400` flag meaning "already screen space"), and the raw-input device-change record
appended to a 28-byte-per-entry store. The record layout is `pack(4)`: the `qword` at `+4` is
unaligned, so natural alignment would pad the struct to 32 and walk the count arithmetic off the end.

### `0x1800E2920` -- keybind capture (473 bytes)

The bind widget's per-frame step. Scans `GetAsyncKeyState` over 1..255; `VK_ESCAPE` clears the bind
rather than binding Escape, because otherwise there is no way out of the capture without rebinding.

### `0x1800C1FC0`, `0x1802CE160`, `0x180289670` -- small helpers

`ShellExecuteA` with a stack-built verb (`open`), a cached main-module bounds test through
`K32GetModuleInformation`, and a detached `std::thread` that shows a `MessageBoxA` and broadcasts at
thread exit -- a modal on the render thread would freeze the overlay.

## Library surfaces

These are not reconstructed from disassembly; they are linked from upstream and the reconstruction only
mirrors the call shapes the binary uses.

| library | version evidence | reconstructed as |
|---|---|---|
| Luau | bytecode version range `[3..14]`, FFlag names (`LuauFastpcall`, `LuauBufferCage`, ...) | `third_party/luau` shallow clone |
| Crypto++ | `BERDecodeErr`, `InvalidCiphertext`, `EC2NPoint` RTTI | linked upstream |
| mbedTLS 3.6.2 | version string in `.rdata` | linked upstream |
| libcurl 8.13.0-DEV | version string in `.rdata` | headers in `third_party/include/curl` |
| ixwebsocket | `NoChannelSupport`, `InvalidChannelName` RTTI | headers in `third_party/include/ixwebsocket` |
| zlib 1.3.1 | version string | linked upstream |

## What is not here

- ~~The vectored exception handler body.~~ **Closed.** `0x1801F6470`, 76 bytes. It is a C++ EH
  filter, not a guard on an instruction: it matches `ExceptionCode == 0xE06D7363` (MSVC
  `CPP_EH_EXCEPTION`), requires `ExceptionInformation[0] == 0x1994000`, and requires
  `ExceptionInformation[2]` to point inside the mapped image
  (`[qword_1804F56F8, qword_1804F56F8 + qword_1804F5688)`). If all three hold and
  `ExceptionInformation[3]` is still zero, it stamps `ExceptionInformation[3]` with the image base
  and rewrites `ExceptionInformation[0]` to `0x19930520`, the EH4 magic. The effect is that a C++
  throw from inside the loaded module is unwound against the module's own base rather than being
  swallowed by a foreign SEH frame. It always returns `EXCEPTION_CONTINUE_SEARCH` -- it edits the
  record, it does not handle the exception.
- ~~The `DrawingAPI` / `ImmediateDrawingAPI` object surface.~~ **Closed.** All 43 methods across
  twenty classes are defined in `src/render/drawing.cpp`. See `docs/drawing.md` for how the vtables
  were located, why RTTI alone could not identify them, and what the slot layout says. A link test
  (`tools/selftest/drawing_link.cpp`) now instantiates every concrete type, so a missing body is a
  build failure rather than a note in a header.
  The layer scripts actually touch is above that: the Luau `Drawing` namespace. Its property
  names, nine classes, four font families and the two-name (`Drawing.new("Circle")` /
  `__type = "DrawingCircle"`) convention are in [`drawing-binding.md`](drawing-binding.md),
  with the header at `include/DrawingBinding.h` and the machine-readable copy in
  `data/drawing_binding.json`.
- The autoexec bytecode cache. The directory exists in the bootstrap; the loader that reads it is not
  reconstructed.
- ~~The pre-import key scrub at `0x180368990`.~~ **Closed.** 102 bytes, 31 instructions, no crypto
  in it. Per byte it computes `r9 = ~(v >> 1) ^ v`, then applies `r9 >>= 1; r9 ^= v` five more
  times, and writes `v | 1` if bit 1 of the result is set, `v & 0xFE` otherwise. Simulated over all
  256 inputs: the transform is **idempotent**, leaves exactly **128** values unchanged, and every
  output has **odd popcount parity**. It is a parity repair on the key bytes, not encryption --
  so a key that survived import still round-trips, and a key with one bit flipped is normalised
  before it reaches the cipher.
- Library bodies, by design: Luau is built from the vendored tree, and libcurl and ixwebsocket are
  linked from `third_party`. **This is not a link blocker** -- all eleven units and
  `build\Potassium.dll` build today; see [`verification.md`](verification.md). The earlier claim that
  it stopped `comms.cpp` and `socket.cpp` from linking was wrong. `comms.cpp` links against
  `libcurl.lib`; `socket.cpp` links against `ixwebsocket.lib`. Nothing else is missing at link time.
- Crypto++ and mbedTLS are **not** used by the reconstruction. The shipped image carries both (Crypto++
  RTTI, mbedTLS 3.6.2 strings), but `src/crypto/session.cpp` implements the 7-to-8 key transpose and the
  one-block encrypt against Windows CryptoAPI instead -- `CryptAcquireContext`, `CryptImportKey`,
  `CryptEncrypt` from `advapi32`. That is a deliberate deviation, not a gap, and it removes two
  dependencies from the build. It is also unverified against the original's output: the DES blob and the
  transpose are reproduced, the cipher provider is not the same one.
- **The injector's dispatcher.** `attach.cpp` reconstructs the front-end's half of the handshake, which
  ends at `CreateProcessW`. The stub it spawns — `<app dir>\bin\Potassium.exe` — is not in this tree.
  **Correction:** an earlier revision of this file said the stub "has no import that could inject on its
  own" and called that negative evidence. It is not. The stub imports 24 functions and resolves
  everything else at run time through an encrypted export walker; the recovered name pool contains
  `ZwCreateSection`, `ZwMapViewOfSection`, `ZwProtectVirtualMemory`, `ZwSetIoCompletion`, `OpenProcess`
  and the rest of a section-mapped injection path. See [`injection.md`](injection.md). What is still
  missing is the dispatcher that holds those names, not the capability.
- The encrypted 160-byte table at `0x14157B038` in the front-end, and the routine that consumes it at
  `0x140388000`-`0x14038B000`.
- The D3D11 input-element layouts behind the drawing shaders. `0x18025D4C0` builds them inline and
  `0x18025F4D0` is its only caller; the semantic strings are XOR-encrypted and were not recovered.
- The `Shader` class property chain. The class is registered, but its compare chain is shaped
  differently from the geometry classes and did not decode.

`docs/imports.md` lists all 485 imports across 26 modules. `data/rtti.txt` lists the 334 recovered type
names. `data/strings_immediate_xor.json` holds the 1,492 decoded inline-XOR strings.