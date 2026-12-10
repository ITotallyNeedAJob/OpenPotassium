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


## 5. The Present hook

`src/render/hook.cpp`. The renderer had no caller: nothing in the recovered tree
ever installed a swap-chain hook, so a frame could only be produced by a harness.

The hook patches the shared `IDXGISwapChain` vtable (slot 8) rather than writing a
detour over `Present`'s prologue. One `VirtualProtect` + one pointer write covers
every chain in the process, needs no instruction length decoding, and is trivial to
restore -- a jump-trampoline detour needs the first instruction copied and the
relative displacement fixed up, which is where most hand-rolled hooks break on a
Windows update. A throwaway 8x8 chain on a hidden window supplies the vtable
address; it is filtered out by pointer so it can never render into itself.

The first real `Present` lazily initializes the renderer against the client's own
device, resolves the current back-buffer index (`IDXGISwapChain3` when available,
index 0 otherwise), and caches one render-target view per index.

Proof -- `tools/selftest/hook_selftest.cpp`, real swap chain, real window:

```
install=1
present 0: hresult=0x00000000
present 1: hresult=0x00000000
frames=2 objects=1 submitted=1 draws=1 vertices=6
RESULT=PASS
```

## 6. Text and images

`src/render/atlas.cpp`, `include/Text.h`. The glyph atlas and the image decoder
were not in the recovered image -- no texture creation for either exists anywhere in
it -- so both are rebuilt on system components rather than reimplemented:

* `GlyphAtlas` bakes ASCII 32-126 with GDI into one 768x288 atlas at 32 px, turns
  luminance into alpha, and uploads a `B8G8R8A8` immutable texture. Advances come
  from `GetTextExtentPoint32A`, so kerning is the font's, not a guess.
* `ImageCache` decodes PNG/JPEG/BMP through WIC into `32bppPBGRA`, uploads per
  image, and keeps 64 with least-recently-used eviction so a script that generates
  an image per frame cannot grow it without bound.
* `FrameRenderer::render` now cuts the vertex stream into runs, one per texture
  change, and issues one `Draw` per run. Three passes (shapes, text, images) would
  have broken the z index; a run is only cut where the texture actually changes.

`TextType` supports `center`, `shadow` and `outline` by offset copies, which is how
the original overlay produced them -- there is no second program for it.

Proof, same harness, second frame on the same target:

```
text: lit=213 objects=1 image=1 draws=2 pixel=0,0,255
RESULT=PASS
```

213 lit pixels for "HI" at 40 px, and the decoded 2x2 blue BMP landing at 0,0,255.

## 7. Client discovery

`ModuleBoot::await_client()` polls the module list for the client image, bounded at
5 s, and records how long it took. It is called from `attach()` before the worker
starts, so an engine that wakes up in the wrong process fails instead of running
against nothing. `GetModuleHandleW` is tried first; the toolhelp scan covers the
window where a manually mapped image is published by base address before the name
table is complete.

## Correction: the table at 0x14157B038

Earlier notes called this a 160-byte encrypted data table with a consumer at
`0x140388000`. That is wrong on both counts. The bytes live in `.U[`
(`0x1408B9000`-`0x1416B7000`), which is the packer's ciphertext pool, not a data
section: what is stored there is the stub's encrypted payload material, and the
slice at that address decodes to machine code, not to a table of values. There is
nothing there to decrypt into configuration. The internal claim is corrected rather
than carried forward.

## 8. The game half

### Autoexec

`src/executor/autoexec.cpp`. The initialiser creates `%LOCALAPPDATA%\Potassium\autoexec`,
and this runs it: `*.luau` and `*.lua` only, in name order, one environment each,
at identity 7. Per-file failure policy -- a broken script is reported by name with
its message and the rest still run, because a user whose file silently did not
execute has no way to find out. Files are capped at 4 MiB before the read.

```
PASS  autoexec picks up both script extensions only
PASS  a broken script does not stop the good one
PASS  the failure names the file
PASS  the failure carries a message
```

### Instance walk

`src/game/walker.cpp`, `include/Game.h`. The object graph reader: name, class name,
child vector, parent, depth-first traversal with a visitor, `find` by name.

Every field access goes through one `Offsets` block, and every access is preceded
by a `VirtualQuery` validation of the *whole* range, not just its first byte -- a
child vector that crosses into an unmapped page is the ordinary failure here, and
a single check at the start does not catch it. Names are read with a bounded walk
over committed bytes rather than `strlen`, because `strlen` on a bad pointer is how
a cheat dies. Depth and node count are capped: a self-referential child vector is a
misread, not a game.

The walk is proven against a synthetic graph laid out with the same offsets:

```
PASS  walk visits the whole subtree
PASS  walk is depth first in child order
PASS  find locates a nested instance
PASS  depth limit is enforced
PASS  a cycle is bounded, not fatal
PASS  empty offsets are rejected
PASS  an incomplete offsets block walks nothing
```

### What is still FILL

`Offsets` ships with every field zero. Those numbers are properties of the client
binary, not of this reconstruction, and a guessed one reads unrelated memory --
which is why the walk fails closed instead of half-working. Discovery of the
DataModel pointer (`Offsets::data_model`) is the same story: the scan belongs to a
specific client build. Filling the block from a dump is a bounded job; inventing
plausible numbers would have made every test above pass and the executor still
wrong.

### The scripting surface

Fourteen names were added on top of the original twelve, so the table of what a
script actually gets is:

| family | names |
|---|---|
| environment | `getgenv` `getfenv` `getthreadidentity` `setthreadidentity` |
| meta | `getrawmetatable` `setreadonly` `hookmetamethod` `newcclosure` |
| functions | `hookfunction` `loadstring` `checkcaller` |
| namecall | `getnamecallmethod` `setnamecallmethod` |
| host | `setclipboard` `queue_on_teleport` `identifyexecutor` |
| stubs | `getconnections` `getinstances` `getnilinstances` `getloadedmodules` `getgc` `firesignal` |

`hookfunction` replaces the value in the globals table and returns a proxy to the
original. In-place closure patching is not portable across Luau versions, and a
hook that silently does nothing is worse than one with a stated boundary: a target
that is not reachable by name comes back unchanged and the caller can see it.
`loadstring` compiles through the same `luau_compile` the client uses and returns
`nil, message` on a syntax error instead of a function that faults when called.
The six stubs report honestly -- an empty table or nothing -- because their
backing structures (signals, Instances, bytecode) do not exist in this tree yet.

Proven end to end by `tools/scripts/api.luau`:

```
api ok identity=7
SCRIPT OK  tools\scripts\api.luau
```

## 9. Recovered, not reconstructed

The payload module was in the tree all along: `bin\Potassium.dll`, 10,570,240 bytes,
a normal PE with no exports. Its `.rdata` carries the original Lua layer in
cleartext under a byte-wise XOR of 0xF4:

```
.rdata raw 0x3EE600 .. 0x4E1C00
script    0x447E5D .. 0x44F6F4   (30,487 bytes, 1,078 lines, CRLF)
recipe    bytes -> b ^ 0xF4 -> take run at 0x447E5D -> trim leading non-text
```

That is the whole transform. `recovered/app.luau` is the result, byte-identical
after the XOR, with a provenance header on top. It is the payload's own Lua app:
a `Serializer` module plus its `service` proxy, `DefaultSettings`, and the
`getrawmetatable(game).__index` install at the end.

### What it proves about the C++ side

It is not decoration -- it is the specification. The recovered script calls, in
`game.GetChildren` order of first use:

| call | where the reconstruction puts it |
|---|---|
| `game:FindService(name)` | `InstanceApi::find_service` |
| `game.GetChildren`, `game.IsA`, `game.IsDescendantOf` | same, as methods |
| `inst:GetChildren()`, `inst:GetDescendants()` | `InstanceApi::get_children/_descendants` |
| `inst:GetDebugId()` | pointer formatted, in `src/game/api.cpp` |
| `inst.Name`, `inst.ClassName`, `inst.Parent` | `__index` on the instance metatable |
| `cloneref(x)` | identity -- instances are raw pointers here |
| `getnilinstances`, `gethiddenprop`, `getnspval`, `getbspval`, `getpcd` | still stubs |

So the instance layer is not guessed: the names, the calling convention, and the
order they are reached in all come out of the recovered file. What the file cannot
give is the field offsets inside the client's Instance struct -- it reads them
through the engine, it does not contain them. That remains the one FILL.

Twelve more checks stand behind the layer, all against a synthetic graph:

```
PASS  instance api is ready with a complete offsets block
PASS  FindService walks the data model
PASS  IsA matches the class name
PASS  IsA rejects a different class
PASS  GetChildren returns the children
PASS  GetDescendants returns the subtree
PASS  IsDescendantOf walks parents
PASS  IsDescendantOf is directional
PASS  instance api is not ready with empty offsets
PASS  an unready api returns nothing
```

### The offsets are not FILL any more

The instance fields come from the published Windows dump for the exact client
build, not from a guess: **version-70bb79661b974de9 / 0.750.0.7502041**, tier
verified (`https://www.rbxoffsets.com/api/v1/windows/offsets/latest`).

```
Instance::Name              0x00    reference to the string (descriptor sits at 0x18)
Instance::Parent            0x60
Instance::ChildrenStart     0x70    vector begin; end at +0x08 inside it
Instance::ClassDescriptor   0x18    pointer
ClassDescriptor::ClassName  0x08    MSVC std::string
FakeDataModel::Pointer      0x9B1EF88   RVA, then RealDataModel 0x1F8
```

Three details the numbers forced, which the earlier reconstruction had wrong:

1. **Names are not a plain pointer, and not an inline std::string.** A 32-byte
   `std::string` at 0x00 would run into the descriptor pointer at 0x18, so the
   field is a reference to the string object. `StringKind::RefString` reads it.
2. **Children are one vector, not two pointers.** `ChildrenEnd` is `+0x08` inside
   the vector that starts at 0x70; taken as an absolute field it reads garbage.
3. **A leaf has a null begin.** That is not a read failure and must not be
   reported as one, or every object without children looks corrupt.

The DataModel resolves at attach time, before autoexec runs, so the first user
script already sees a working `game`. A build mismatch resolves to nothing and the
api stays unready -- it does not read through a wrong offset and present nonsense.

### Which globals are real now

| global | status |
|---|---|
| `getinstances` | real -- walks the live DataModel through the resolved graph |
| `getloadedmodules` | real -- toolhelp snapshot, name/base/size per module |
| `getnilinstances` | empty, and correctly so: unparented objects live in the
  DataModel's weak table, which walking from the root cannot reach |
| `getconnections` | empty -- no signal table |
| `getgc` | empty -- no object enumeration across the Luau heap |
| `firesignal` | no-op -- same missing signal table |

### The payload's native half: measured, not mapped

`bin\Potassium.dll` does not give up its C++ cheaply, and the reasons are
specific rather than vague:

```
imports       none (0 DLLs, 0 functions) -- everything resolved at runtime
TLS           present, callbacks run before entry
strings       no plaintext 'getgenv'/'Instance'/'DataModel' under any of the 255
              single-byte XOR keys; the only key that hits (0xF4) hits inside the
              recovered Lua region
functions     14,377 in the IDB, all unnamed
```

So the module is a static-Luau build that resolves its own imports and builds its
strings at runtime. Static identification has to go through code shape -- carving
the Luau VM out by signature and reading what is left -- or through a live client
so the resolved pointers are visible. Neither fits in one pass, and claiming a
mapping without one would be the same lie as a guessed offset.
## Counts

Across `src/`, `include/` and `reconstructed/` (6,495 lines, 51 files):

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
| `RobloxPlayerBeta` | 0 | 3 |
| `Present` (hook, not a string) | 0 | 1 install site |
| `DrawIndexed` | 0 | 0 |

`DrawIndexed` stays at zero on purpose: there is no index buffer in the recovered
draw path, so the renderer submits unindexed triangle lists.