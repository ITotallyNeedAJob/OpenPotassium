# The drawing layer

`DrawingAPI` and `ImmediateDrawingAPI` are not Dear ImGui. There is no ImGui
in this image -- not in the DLL, not in the stub, not in the 28 MB front-end.
A scan of every shipped binary for `ImGui`, `ImDrawList`, `ImFont`,
`ImGuiContext`, `GImGui`, `imgui_impl_dx11`, `imgui_impl_win32` and thirteen
more markers returns zero hits across all eighteen executables in the build
tree, in both the shipped and the `0xC4`-decrypted forms.

What is there is a hand-rolled D3D11 immediate-mode renderer: a shader pair
compiled at runtime (`vs_4_0`/`ps_4_0` for the immediate path, `vs_5_0`/`ps_5_0`
with `D3DReflect` for the object path), a vertex format described nowhere in
the image, and ten object classes whose upload slot rebuilds a vertex buffer
once and then flips a `built` flag at `+0x24`.

## How the types were recovered

**Step one, the descriptor scan.** `.rdata` is stored XOR `0xC4` (see
[`protection.md`](protection.md), L1). Decrypt it and 461 MSVC type
descriptors fall out, every one of them letter-shifted: `NsafqniHnumjwyjcy`
is `InvalidCharacter`. The shift is `+21` mod 26 on ASCII letters, which is
the same thing the docs call `-5` -- `-5` and `+21` are the same rotation.
Applying it recovers the whole RTTI corpus cleanly:

```
.?AVNsafqniHnumjwyjcy@HwduytUU@@   ->  .?VQInvalidCharacter@CryptoPP@@
.?AVWjlJchjuynts@bnswjl@@          ->  .?VQRegException@winreg@@
.?AVHtrunqjJwwtw@Qzfz@@            ->  .?VQCompileError@Luau@@
```

Seventeen of the 461 belong to the drawing family, and they name all ten
`DrawingAPI` classes plus six of the seven `ImmediateDrawingAPI` classes:

| Descriptor on disk | Recovered |
|--------------------|-----------|
| `.?AVGfxjYduj@IwfbnslFUN@@` | `.?VQBaseType@DrawingAPI@@` |
| `.?AVHnwhqjYduj@IwfbnslFUN@@` | `.?VQCircleType@DrawingAPI@@` |
| `.?AVXvzfwjYduj@IwfbnslFUN@@` | `.?VQSquareType@DrawingAPI@@` |
| `.?AVQnsjYduj@IwfbnslFUN@@` | `.?VQLineType@DrawingAPI@@` |
| `.?AVVzfiYduj@IwfbnslFUN@@` | `.?VQQuadType@DrawingAPI@@` |
| `.?AVYwnfslqjYduj@IwfbnslFUN@@` | `.?VQTriangleType@DrawingAPI@@` |
| `.?AVYjcyYduj@IwfbnslFUN@@` | `.?VQTextType@DrawingAPI@@` |
| `.?AVNrfljYduj@IwfbnslFUN@@` | `.?VQImageType@DrawingAPI@@` |
| `.?AVKtsyYduj@IwfbnslFUN@@` | `.?VQFontType@DrawingAPI@@` |
| `.?AVXmfijwYduj@IwfbnslFUN@@` | `.?VQShaderType@DrawingAPI@@` |

**Step two, the wall.** Names alone do not give you bodies. The obvious next
move -- walk `RTTICompleteObjectLocator` to the vtable -- does not work here,
and it took a while to establish why. Each descriptor is followed by its
`RTTITypeDescriptor::RareData`, but nothing in the image points *at* either
one. Not before the vtable, not after it, not in `.data`, and not after
applying all 12,234 `.reloc` entries and rescanning. The complete-object
locators were stripped at link time. RTTI survives as data with no edges.

**Step three, vtable identity.** So the vtables were found by shape instead.
Scan `.data` for runs of eight-byte values that point inside `.text` at a
real function start. Eighteen runs come back. Ten of them are thirteen slots
long, and those ten are the `DrawingAPI` family -- every other class in the
image has a different slot count.

| VTable | Slots | Notes |
|--------|-------|-------|
| `0x1804E44E0` | 13 | unique slots 1, 2, 4 |
| `0x1804E4560` | 13 | shares slots 0, 2-12 with `0x1804E45E0` |
| `0x1804E45E0` | 13 | differs from `0x1804E4560` only at slot 1 |
| `0x1804E4660` | 13 | identical to `0x1804E4560` |
| `0x1804E46E0` | 13 | differs from `0x1804E4560` only at slot 1 |
| `0x1804E47D0` | 13 | unique slots 1, 2, 4 |
| `0x1804E4850` | 13 | unique slots 0, 1, 2, 5 |
| `0x1804E48D0` | 13 | unique slots 0, 1, 2, 5 |
| `0x1804E4950` | 13 | unique slots 0, 1, 2, 3, 5, 6, 9, 12 |
| `0x1804E4A00` | 13 | unique slots 0-6, 9-11 |

The last row is the base class: its slots are the ones the other nine call
into. `0x1803163E0`, `0x1803164A0`, `0x180316480`, `0x180316390`,
`0x1803163C0` and `0x180316460` are the six shared accessors, and each of
them forwards through `*(object + 8)` -- the inner pointer -- to a slot at a
fixed offset in the inner vtable (`+48`, `+64`, `+72`, `+80`, `+96`, `+104`,
`+112`). Two of them return literal defaults when the inner pointer is null:
`56` and `55`, which are the default text and line heights.

## The slot layout

Ten vtables, thirteen slots, same order in every one:

| Slot | Meaning | Evidence |
|------|---------|----------|
| `[0]` | destructor | called from the removing destructor path |
| `[1]` | per-class upload | the only slot that differs between same-shape classes |
| `[2]` | set colour | writes `+0x10`-relative float quad, no allocation |
| `[3]` | set z-index | 7-byte body, single store |
| `[4]` | set visible | 68-byte body, clears the `built` flag |
| `[5]` | null-sub on most | 3-byte body, resolves to `nullsub_1` |
| `[6]-[10]` | shared accessors | delegate through `*(this+8)` |
| `[11]` | removal hook | 22-byte body, shared by all ten |
| `[12]` | registration hook | 25-byte body, shared by all ten |

That is the whole object model. `include/Drawing.h` had it right; what it
lacked was anything to link against.

## What is reconstructed

`src/render/drawing.cpp` now defines all 43 declared methods. The geometry
helpers are the ones every upload slot needs -- triangle fan for a filled
circle, expanded ring for an outline, quad expansion for a stroked rect, and
a normalised perpendicular for a line so a zero-length segment emits nothing
instead of NaNs.

Two deviations from the binary are deliberate and named:

- `ImmediateDrawingAPI` gained a `thickness` field on six classes. Only
  `LineType` had one declared, but the stroked rect, quad, triangle, circle
  and text paths all need a width. Leaving them at a hard-coded 1.0 would
  have been the easier write and the wrong one.
- `TextType::Append` emits a placeholder quad the size of the text run rather
  than glyph geometry. Glyph emission belongs to the font atlas, which is not
  reconstructed -- `FontType` exists but its atlas loader does not.

## Verification

`tools/selftest/drawing_link.cpp` instantiates all sixteen concrete types,
destroys them, and calls every virtual. It builds clean under
`-Wall -Wextra` with zero warnings and runs:

```
$ ./drawing_link.exe
verts=384 registry=0
```

384 vertices is the exact expected count from the test's geometry -- 6 for
the line, 6 for the rect outline, 24 for the quad, 18 for the triangle, 288
for a 48-segment ring, 24 for the text box. `registry=0` means every object
unlinked on destruction, which is the leak check.

## What is still missing

The input layouts. The shader compilers take an input-element description,
and that description is built inline in the 18.4 KB function at `0x18025D4C0`
without a symbol anywhere. Vertex position is `Vec3` per `Drawing.h`; the
rest of the format -- UVs, colour packing, the texture binding -- is not
recovered. Anything that actually draws needs that filled in.