# Rebuilding the four missing halves

The reconstruction shipped in three parts and stopped where the recovered data ran
out: no injector dispatcher, no draw path, an address table that was filled in by
hand, and nothing that had ever executed a Luau script. Each of those is closed
below, with the command that proves it. Nothing here is a claim about the original
binary that the binary does not support -- where a piece is a reconstruction rather
than a recovery, the file says so.

## 1. The injector dispatcher

`reconstructed/dispatcher.cpp` (223 lines) + `dispatcher.hpp` (60 lines).

Every primitive is resolved at run time through `resolve::resolve`, matching the
stub's own behaviour: 24 static imports, everything else looked up by name from an
encrypted pool. The sequence is `CreateToolhelp32Snapshot` -> `Process32FirstW`/
`Process32NextW` -> `OpenProcess` -> `VirtualAllocEx` -> `WriteProcessMemory` ->
`CreateRemoteThread` -> `WaitForSingleObject` -> `GetExitCodeThread`, with the
access mask `PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
PROCESS_VM_OPERATION | PROCESS_VM_WRITE`. Fail-closed on every path: a failed
allocation is freed, every handle is closed, and a remote exit code of zero is
treated as a failed load.

This is a *reconstruction*, not a recovery: the four resolver-cluster functions at
`0x14115F45D`-`0x14115F7D2` are fully accounted for (signature scan, ciphertext
compare, library-name decrypt, export walk) and none of them is called from outside
the region. The dispatcher half of the original is genuinely absent from the
recovered image.

Proof -- `reconstructed/inject_probe.exe` spawns a host, injects
`probe_payload.dll`, and polls for the marker the payload writes:

```
inject status : ok
target pid    : 4656 (host 4656)
remote base   : 00000000D6390000
marker        : written pid=4656 base=00007FFCD6390000
RESULT=PASS
```

## 2. The D3D11 draw path

`src/render/frame.cpp` (461 lines) is the frame renderer the module never had. It
creates the pipeline the overlay needs and submits geometry for every object the
registry holds.

* vertex format, from the `vs_5_0` input signature at `0x18025D4C0`: `POSITION
  R32G32_FLOAT` at offset 0, `COLOR R32G32B32A32_FLOAT` at 8, `TEXCOORD
  R32G32_FLOAT` at 24, stride 32;
* the pixel shader samples its texture unconditionally, so a 1x1 white immutable
  SRV and a linear clamp sampler are mandatory -- without them every draw is
  invisible;
* alpha blend `SRC_ALPHA`/`INV_SRC_ALPHA`, `CULL_NONE`, depth disabled, one
  dynamic vertex buffer, one 96-byte constant buffer;
* `render()` takes `ObjectRegistry::snapshot()`, sorts by `zindex()`, uploads, and
  emits a single `Draw`.

The projection is stored column-major because that is how HLSL packs a cbuffer
matrix by default. Written row-major -- the obvious way -- every vertex collapses
onto one corner and the frame comes out empty; that was a real failure during this
work, not a hypothetical.

Proof -- `tools/selftest/frame_selftest.cpp` renders through a WARP device into an
offscreen 64x64 target and reads the pixels back:

```
control clear  : 0,255,0,255
objects=1 submitted=1 skipped=0 vertices=96 draw=1
centre=255,0,0,255 corner=0,0,0,0
RESULT=PASS
```

Limits, stated plainly: `Draw` is used, not `DrawIndexed` (there is no index
buffer); `Text`, `Image`, `Font` and `Shader` objects are counted in
`Stats::skipped` rather than drawn, because the glyph atlas and the image decoder
are not in the recovered image. Nothing yet creates a `FrameRenderer` from a live
swap chain -- that belongs to the Present hook, which this tree does not contain.

## 3. The descriptor table

`reconstructed/main.cpp` used to carry

```cpp
constexpr uint32_t kDescriptorCountRva = 0;  // FILL
```

An RVA into a section the linker is free to move is not a contract. The table is now
generated: `tools/make_payload.py` reads a payload DLL, encrypts its name with the
global stream cipher from `string_cipher.hpp` (terminator included, because the
loader stops on a decrypted zero) and its image with a per-payload seeded stream,
and emits `payloads.cpp`. `main.cpp` derives the RVAs from the blob addresses at run
time.

The manual loader was wrong in three ways that only showed up once something was
actually mapped. `PlaceSections` read its source from the destination base at file
offsets, so every section was copied from zeroes; it also re-allocated a region that
was already committed. And the image was protected read-only as a whole, which made
the payload fault on its first write to `.data`. Sections now copy from the source
buffer and take their protection from their characteristics.

Proof -- `reconstructed/build_stub.bat`, then run the stub:

```
payload: calling export PotassiumInit 0000000180001010
payload: export returned 0
STUB=0
marker: pid=12340 base=0000000180000000
```

`reconstructed/CMakeLists.txt` builds the same binary (`-DPOTASSIUM_PAYLOAD=<dll>`),
with the generator wired in as a custom command. The old file listed `src/main.cpp`
and three more paths that never existed, so the project could not configure.

## 4. One Luau script, end to end

`build\selftest.exe --script tools\scripts\smoke.luau` compiles a file with
`luau_compile`, loads it with `luau_load`, and runs it inside an environment created
by `potassium::executor::Registry` -- the same unit the DLL links.

```
  [console] script ran: identity	7	sum	5050
SCRIPT OK  tools\scripts\smoke.luau
```

The script exercises `getgenv` persistence, `getthreadidentity`, loop arithmetic and
`pcall` error propagation. The module itself exports nothing and its entry needs a
live client to attach to, so script execution is proven against the registry unit
rather than through a loaded `Potassium.dll`.

`build_selftest.bat` had to be repaired for this: it compiled Luau's Bytecode and
Common trees but not the VM, Ast or Compiler trees, so `lua_close`, `lua_newthread`
and `luau_compile` were undefined at link time and the harness had not been built in
a while. `build_dll.bat` now also compiles `src\render\frame.cpp`.

## Counts

Across `src/`, `include/` and `reconstructed/` (5,205 lines, 43 files):

| symbol | before | now |
|---|---|---|
| `IASetInputLayout` | 0 | 1 |
| `VSSetShader` | 0 | 1 |
| `PSSetShader` | 0 | 2 |
| `OMSetRenderTargets` | 0 | 1 |
| `CreateRemoteThread` | 0 | 7 |
| `VirtualAllocEx` | 0 | 6 |
| `WriteProcessMemory` | 0 | 6 |
| `NtCreateThreadEx` | 0 | 1 |
| `RobloxPlayerBeta` | 0 | 1 |
| `DrawIndexed` | 0 | 0 |

`DrawIndexed` stays at zero on purpose: there is no index buffer in the recovered
draw path, so the renderer submits an unindexed triangle list.
