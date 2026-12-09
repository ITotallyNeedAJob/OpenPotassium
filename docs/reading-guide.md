# Reconstruction road map

What each shipped unit answers, in the order a reader should walk them.

## Read in this order

1. `include/StringCodec.h` -- the XOR-`0xC4` `.rdata` pass and the inline-immediate decoder. Everything
   else assumes strings are already plain, so this is the first thing to understand about the image.
2. `docs/protection.md` -- what the packer actually did, and what it did not do.
3. `src/win/bootstrap.cpp` -- the entry point. Where the DLL starts, what it creates on disk, when the
   worker thread wakes.
4. `src/win/hwid.cpp` -- the identity fold. Four independent sources, one delimiter.
5. `src/executor/registry.cpp` -- the Luau environment. The largest unit.
6. `src/executor/guard.cpp` -- the purchase gate. The only place the client refuses to do what a script
   asked, and the only unit whose strings are all built on the stack.
7. `src/net/comms.cpp` and `src/net/socket.cpp` -- how the client talks out.
8. `src/crypto/session.cpp` -- how a request is signed. Four lines of shift arithmetic and a DES blob.
9. `src/render/drawing.cpp` -- how a script puts pixels on screen.
10. `src/win/platform.cpp` and `src/win/input.cpp` -- the Win32 glue: clipboard, shell, module bounds,
    the raw-input sink.

## Dependency shape

```text
bootstrap.cpp
  |-- hwid.cpp        (identity, folded once at start)
  |-- comms.cpp       (base URL, POST)
  |     |-- socket.cpp  (WebSocket transport)
  |     `-- session.cpp (request signature)
  |-- registry.cpp    (Luau state, API surface)
  |     |-- guard.cpp   (purchase gate on namecall)
  |     `-- drawing.cpp (objects a script creates)
  |-- platform.cpp    (clipboard, shell, module bounds)
  |-- input.cpp       (raw-input sink, keybinds)
  `-- StringCodec.h   (used by every unit that touches a recovered literal)
```

The arrow direction matters: `registry` never calls `comms`, and `drawing` never calls `hwid`. A script
that creates a `Drawing` object cannot reach the network through it, because the object registry holds
no transport handle.

`guard.cpp` is the one edge that runs the other way: the client calls into it, from the namecall
dispatch, before the script's request reaches Roblox.

## Where the hard parts are

### Identity is a fold, not a hash

`Collector` walks volume fingerprints, the computer name, `MachineGuid`, the physical drive serial, and the
BIOS product ID, then joins them with `'\0'`. It is not a hash. That matters: two machines that differ in
exactly one component produce fingerprints that differ in exactly one field, which is how a partial
replacement stays recognisable. A hash would erase that.

`src/win/hwid.cpp`, `Collector::fold`.

### Identity clamping is one-directional

`setthreadidentity` raises. It never lowers below the level the environment was created with. A script that
could drop its own identity would be able to shed a restriction the engine placed on it, so the raise is
the whole surface. The selftest asserts this in three checks: starts at requested, can be raised, cannot
be lowered.

`src/executor/registry.cpp`, `l_setthreadidentity`.

### One state, many environments

Luau objects never cross `lua_State` boundaries. A "shared global table" across two states is therefore
not expressible -- the table would have to be copied, and a copy is not shared. The client models this
the way Luau requires: one host state, and each environment is a coroutine thread of it with its own
identity field. That is what makes `getgenv()` return one table no matter who calls it.

The selftest asserts this directly: two environments, write in one, read in the other.

`src/executor/registry.cpp`, `Registry::create`.

### The global table is reachable by pseudo-index

Luau kept `LUA_GLOBALSINDEX` from Lua 5.1. `lua_setglobal` is a macro over `lua_setfield(L, LUA_GLOBALSINDEX, name)`, so
the registry slot can be pointed at the table that already holds `print`, `string`, `table`. No copy, no proxy
table, no metatable forwarding -- one assignment.

`src/executor/registry.cpp`, `Registry::bind_shared_globals`.

### Two shader families, two epochs

`vs_4_0`/`ps_4_0` and `vs_5_0`/`ps_5_0` are not interchangeable. The 4_0 path has no reflection; the 5_0
path binds constant buffers by name through `D3DReflect`. Both paths exist in the binary because the
renderer supports machines of different capability tiers.

`src/render/drawing.cpp`, `compile_immediate_shaders` and `compile_object_shaders`.

### The gate blocks by not calling through

`0x18029E470` does not return an error. It returns *without invoking the handler*, and writes a sentinel
into the pending result slot so the caller's frame unwinds with a value. That distinction is the whole
design: a refusal that raised would be catchable, and a script could distinguish "blocked" from "not
implemented". A silent no-op is indistinguishable from a client that does not support the call.

`src/executor/guard.cpp`, `PurchaseGate::dispatch`.

### A 56-bit seed, a 64-bit key, seven lost bits

The signing key is seven bytes. `expand_key` walks a window across them one bit at a time, which puts 56
bits into 8 bytes and discards the top seven -- `seed[0]`'s high bits have nowhere to land. It is not a
hash and it is not reversible, and the selftest pins the exact output rather than round-tripping,
because a round-trip would pass for any lossless permutation.

`src/crypto/session.cpp`, `expand_key`.

### Registering raw input is destructive

`RegisterRawInputDevices` replaces the registration for a usage page outright. The overlay wants
`RIDEV_INPUTSINK` so it still sees keys while the game has focus, but it cannot merge that into what the
host already registered. So it enumerates first, records the host's entries, then overwrites -- and
`restore_raw_input()` is what keeps the game from losing input when the overlay closes.

`src/win/input.cpp`, `refresh_raw_input`.

### The keybind arm is an event id, not a boolean

`dword_1804F6C18` holds the sequence number of the input event the capture was armed against, and the
widget is armed when that equals the *current* event id. The consequence is not obvious from the code:
the arm survives any number of frames in which no new input arrives, and is broken by the first one
that does. In practice the capture engages when the user stops moving the mouse after clicking, and a
moving cursor keeps pushing the arm forward instead of capturing.

That distinction is why `capture_key` takes an event id rather than a flag, and why four selftest checks
pin it -- a boolean implementation passes none of them.

`src/win/input.cpp`, `capture_key`.

## Mirrored structs, not reconstructed ones

`input.cpp` defines `Context`, `InputState`, `DeviceStore` and friends purely so the bodies can say
`ctx->cursor_locked` instead of `*(bool*)((char*)ctx + 0xBB)`. Every field is placed by an offset
recovered from the disassembly and pinned by a `static_assert(offsetof(...) == 0x…)`, so a wrong offset
is a compile error rather than a silent read of the wrong byte.

None of these structs is ever instantiated. The largest is 5 KB, which costs nothing as a cast target
and would be unacceptable as a local -- that is the whole reason the pattern works.

## Reading the decompile beside the source

`ida/decompiled/*.c` holds the Hex-Rays output for each reconstructed address. The file name is the
address lowercased without `0x`. When a reconstruction decision is unclear, the decompile is the ground
truth and the `.cpp` comment names the line it came from -- for example `v9[8]` at `+0x20` for the disk
serial offset.

Twenty-two decompiles are present; `ida/decompiled/_meta.json` records which address each file covers
and its size. Five of them are library bodies with no reconstruction of their own and are worth knowing
about so they are not mistaken for gaps: `0x18033C000` is libcurl's schannel backend, `0x180321A40` is
libcurl's dynamic `LoadLibraryExW` helper, `0x180321BF0` is `curl_global_init`, `0x1801FDEB0` is a
14 KB function the decompiler returned zero lines for, and `0x1802C46F0`'s two callees are allocator
helpers.

## Rebuilding

```bat
build_selftest.bat
```

Compiles Luau's VM, compiler, bytecode and common sources into `build/selftest/`, then compiles the
reconstructed units and `tools/selftest/main.cpp` against them under `/std:c++20 /W4 /permissive-`,
links `build/selftest.exe`, and the test binary prints `ALL PASS` when the contracts hold -- 74 checks
across the executor, the purchase gate, the key expansion, the keybind arm, the HWID fold, the object
registry, the module bootstrap, the module bounds, the clipboard, and the attach path arithmetic.

`build_check.bat` compiles a single unit without linking, for a fast syntax and warning pass.
`build_units.bat` compiles every unit one at a time so a failure names the file.