# The Luau drawing binding

There is no ImGui in this image, and there is no C++ UI toolkit either. The
whole user-facing API is a Luau namespace called `Drawing`, and it is a thin
dispatch layer over the ten D3D11 object classes in [`drawing.md`](drawing.md).
This is the layer scripts actually touch.

```lua
local circle = Drawing.new("Circle")
circle.Position = Vector2.new(100, 100)
circle.Radius = 24
circle.Color = Color3.fromRGB(255, 0, 0)
circle.Filled = true
circle.Visible = true
```

`Drawing.new` takes the short name and produces a userdata whose `__type` is
the long name. Both are checked, so `"Circle"` works and `"DrawingCircle"`
does not, even though the object reports the latter as its type.

| `Drawing.new` | `__type` | Chain |
|---------------|----------|-------|
| `"Font"`     | `DrawingFont`     | `0x180259B80` |
| `"Line"`     | `DrawingLine`     | `0x18025F4D0` |
| `"Circle"`   | `DrawingCircle`   | `0x180257BA0` |
| `"Square"`   | `DrawingSquare`   | `0x180258A40` |
| `"Text"`     | `DrawingText`     | `0x180259110` |
| `"Triangle"` | `DrawingTriangle` | `0x18025AF20` |
| `"Quad"`     | `DrawingQuad`     | `0x18025BE90` |
| `"Image"`    | `DrawingImage`    | `0x18025CDB0` |
| `"Shader"`   | `DrawingShader`   | `0x1802604E0` |

## How the names were recovered

Every property name in the binding is an inline XOR pair of 16-byte immediates.
Each comparison looks like this once the decompiler is done with it:

```c
v39.m128_u64[0] = 0x56B2A4B06845ED5FLL;
v39.m128_u64[1] = 0xC19569B95308CF9CuLL;
v43.m128_u64[0] = 0x56B2A4B01C3D880BLL;
v38[0]          = 0xC19569B95308CF9CuLL;
v43.m128_u64[1] = 0xC19569B95308CF9CuLL;
v39 = _mm_xor_ps(v39, v43);
if (sub_1803DB868(member, &v39) == 0) { /* this is "Text" */ }
```

XOR the two halves and the name falls out:

```
0x56B2A4B06845ED5F ^ 0x56B2A4B01C3D880B = 0x5400000000986554  ->  "Text"
0xC19569B95308CF9C ^ 0xC19569B95308CF9C = 0                  ->  terminator
```

Consecutive names differ in one or two bytes of the low half, which is why the
decompiled chain reads like a hairbrush -- it is a linear compare chain, one
decode per property, not a lookup table.

**The trap.** The base is split across three lines and two registers, and it is
not always the same value. The game and font paths use:

| Base high half | Where |
|----------------|-------|
| `0xC19569B95308CF9C` | most chains |
| `0xC19569CD306DA5FE` | first comparison in every chain (`DrawingObject`) |
| `0xC19569B92167A3F3` | the `Font` and `TextBounds` branches |

A decoder that assumes one seed decodes about three quarters of the names and
silently produces garbage for the rest. Taking each pair's own high half is the
whole fix.

## The property table

Every chain ends with the same tail, in this order: `Visible`, `ZIndex`,
`Remove`, `Destroy`, `__OBJECT_EXISTS`. The sentinel is not a property a
script can read -- it is the check the binding runs before dereferencing the
C++ object, so a stale reference to a removed object errors instead of
crashing.

| Class | Properties, in chain order |
|-------|----------------------------|
| `Circle` | Position, Radius, Color, Thickness, Filled, **NumSides**, Transparency |
| `Square` | Position, Size, Color, Thickness, Transparency, Filled |
| `Triangle` | PointA, PointB, PointC, Color, Thickness, Transparency, Filled |
| `Quad` | PointA, PointB, PointC, PointD, Color, Thickness, Transparency, Filled |
| `Image` | Data, Position, Color, Size, **Rounding**, Transparency |
| `Text` | Text, Position, Color, **Center**, **Outline**, **OutlineColor**, Size, Transparency, Font, **TextBounds** |
| `Font` | Text, Position, Color, OutlineColor, Center, Outline, Size, Transparency, Font, TextBounds |
| `Line` | Vertex, Pixel, Position, Size, Create, Set, Get |
| `Shader` | (registered; chain not decoded) |

Bold entries are the ones no C++ accessor in `drawing.md` accounts for, and the
ones that tell you what the class is for: `NumSides` sets circle tessellation,
`Rounding` is image corner radius, and `TextBounds` is a computed read-only
property -- the laid-out glyph rectangle, written by the renderer and read by
scripts.

`Color3` is the only colour type the binding exposes; there is no alpha channel
in it. Opacity is a separate `Transparency` float, 0 to 1, on every class.

## The namespace

`Drawing` is one of eleven `Vector2`/`Color3`-class namespaces registered by
`0x180261C10`:

```
Drawing.Fonts.UI        Drawing.Fonts.System
Drawing.Fonts.Plex      Drawing.Fonts.Monospace
```

Those four are the only font families. `Fonts.Plex` is IBM Plex, which is what
`Drawing.h` already defaults `TextType::font` to -- so the two halves of the
picture agree.

## What this closes

`docs/module-map.md` listed the object surface as missing bodies. It was worse
than that: the property names themselves were unknown, which meant nothing
above the vtable could be written. They are known now, and they are in
`include/DrawingBinding.h` and `data/drawing_binding.json`.

## What is still open

- The `Shader` chain. It is registered at `0x1802604E0` but its property
  comparisons are not in the decoded set -- likely because the class takes HLSL
  source as a property rather than geometry, so its chain is shaped differently.
- `Font` has a duplicated chain: `0x180259110` and `0x180259B80` both decode to
  near-identical Text/Font property lists in different orders. That is the get
  and set halves of the same object, not two classes.
- The C++ input layouts the shaders expect. `DrawingBinding.h` names the
  properties; the vertex format behind them is still open (see `drawing.md`).