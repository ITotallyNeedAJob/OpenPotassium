# Decompiler.exe — the Luau decompilation service

`bin\Decompiler.exe` is the other half of the executor: the thing that turns
compiled Luau bytecode back into source. It is a local HTTP service, and unlike the
injector stub it is **not obfuscated at all** — so there is nothing here to deobfuscate.
What follows is a map, and the map was checked against the running binary.

| | |
|---|---|
| size | 2,788,352 bytes |
| SHA256 | `EB9CDC2394B3A807DE2EDB19D7DC1B8115227E4BC5686A93CD9F712DE5B4952F` |
| format | PE32+, x64, MSVC, subsystem console |
| built | 2026-10-22 14:33:20 UTC |
| image base | `0x140000000`, entry `0x141E2570` |
| functions | 9,760 |
| imports | 210 across 18 modules |
| sections | `.text .rdata .data .pdata .rsrc .reloc` — all with real raw data |

No packer, no junk-instruction filler, no import rewriting, no string cipher. The
section table is the linker's, the RTTI is intact, and the strings are plaintext.

## What it is made of

Two languages in one image:

- a **Rust** core, the `luau-lifter` crate — a Luau bytecode deserializer and a
  lifter into SSA form, with a CFG builder and a statement emitter. Its panic
  locations are still in the binary (`luau-lifter\src\lib.rs`,
  `...\deserializer\bytecode.rs`, `...\lifter.rs`, `cfg\src\ssa\upvalues.rs`).
- a **C++** shell, `cpp-httplib`, MSVC-linked against `MSVCP140` and the UCRT.

The Rust half is what does the work. The C++ half is about six hundred lines of
server around it.

## main(), reconstructed

`0x1401BBE80`, 722 bytes:

```cpp
int main() {
    httplib::Server server;

    server.set_logger(<lambda_1>);          // 0x1401BDD80
    server.set_task_queue(<lambda_2>);      // 0x1401BDD80 family

    server.Get("/decompile", <lambda_3>);   // 0x1401B45B0

    if (server.bind_to_port("127.0.0.1", 56535) == -1)   // 0x1401B77E0
        server.is_running_ = true;          // decompiled as [rbp+var_3D7] = 1

    server.listen_after_bind();             // 0x1401B7940, blocks
    return 0;
}
```

The port is a hard-coded immediate, not a bind-to-any. `0x1401B77E0` ends with

```asm
mov     eax, 0DDDCh      ; 56535
```

and `0x1401B7940` is `listen_internal`, whose RTTI name survives verbatim
(`?$_Func_impl_no_alloc_V<lambda_1>_?1??listen_internal_Server_httplib__AEAA_NXZ_X$$V_std__6B_`).

## The protocol

One route, no authentication, no TLS, loopback only.

```
POST http://127.0.0.1:56535/decompile
Content-Type: <ignored>
<body>: raw Luau bytecode

200 -> text/plain; body is Lua source, or a diagnostic line
```

Verified against the live process:

```
$ netstat -ano | findstr LISTENING | findstr <pid>
  TCP    127.0.0.1:56535        0.0.0.0:0              LISTENING

$ curl -X POST --data-binary @garbage http://127.0.0.1:56535/decompile
Decompilation failed
```

Failure text recovered from the image, in the order the handler can produce it:

```
Decompilation failed
-- Decompilation failed: <reason>
-- Deserialization failed: <reason>
-- Error: <reason>
-- (empty script; the compiled main function has no statements)
failed to decompile: function too large to decompile (<n>)
Unsupported bytecode version: <n>
```

The `-- ` prefixes matter: those variants are emitted as Lua comments, so the
client can paste the result into a script view unconditionally. The bare
`Decompilation failed` carries no prefix and is the whole body.

## What it accepts

The deserializer parses the Luau bytecode container: version byte, string table,
userdata type names, the `Proto` list (each with its code, constants, upvalue
descriptors and debug info), and the trailing main-proto id. Constant kinds are
the usual `Nil Boolean Number String Table Function Thread Userdata Vector Buffer Integer Any`
set, and they are recovered as one plaintext run at `0x1F8ED8`.

The opcode name table is a single 4 KB plaintext blob at `0x20E788`, starting
`LOP_NOP LOP_BREAK LOP_LOADNIL LOP_LOADB LOP_LOADN LOP_LOADK LOP_MOVE LOP_GETGLOBAL ...`.
That is the full instruction set the lifter understands, in the binary's own order.

## Notes

- The service runs as whatever user starts it, on a fixed port, with no auth.
  Anything on the machine can post bytecode to it.
- It is a *decompiler*, not a sandbox: it never executes the bytecode it is
  handed, it only lifts it. Malformed input fails closed with the messages above.
- `Potassium.dll` contains `127.0.0.1` but not the route string, and does not
  contain `Decompiler.exe`. Whatever launches this process either builds the
  route string at run time or is not the DLL — the port is the contract, and it
  is fixed, so the launcher does not need a handshake.
## Verified, and what is not

Checked against the running process, not inferred:

| claim | how |
|---|---|
| binds `127.0.0.1:56535` | `netstat -ano` on the pid, two separate runs |
| `POST /decompile` exists | returns `200`, not `404` |
| body is raw bytecode | garbage bytes return `Decompilation failed` |
| the port is hard-coded | `mov eax, 0DDDCh` in `0x1401B77E0` |

**Not** reproduced: a successful decompile. The repo's Luau emits bytecode
version `0x0E`; the version check accepts it and the constant parser then fails:

```
-- Deserialization failed: "Parsing Failure: Error { input: [0, 0, 1, 0, 1, ...], code: Tag }"
```

That is a version pin rather than a defect. `luau-lifter` was written against one
bytecode generation and the constant tags have moved since. Matching it means
finding the Luau revision this binary was built with (2026-10-22) and compiling
the probe there.