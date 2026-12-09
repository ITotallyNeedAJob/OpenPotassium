# The stub resolves its way into a process

An earlier pass over this tree concluded that `bin\Potassium.exe` could not inject,
because its import table holds no `OpenProcess`, no `VirtualAllocEx`, no
`WriteProcessMemory` and no `CreateRemoteThread`. That reasoning was wrong, and
this file is the correction.

A static import table only lists what the loader was linked against. This binary
imports **24** functions and resolves everything else by name at run time, which
is exactly the pattern a manual mapper uses. The negative evidence was not
evidence.

## What the stub actually does

Three functions carry the dynamic-import path, all in `.U[:]`:

| address | size | role |
|---|---|---|
| `0x14115F71F` | 152 B | decrypts a library name in place, then `LoadLibraryA` |
| `0x14115F7D2` | 1,466 B | walks a module export directory, binary-searching names |
| `0x14115F614` | 267 B | compares a **ciphertext** query against a plaintext table entry |

The comparison is the interesting one. The export table of `ntdll.dll` is
plaintext, but the query the stub holds is not: `sub_14115F614` decrypts the query
one byte at a time as it compares, so the name never exists in memory before it is
used. That is why IDA reports no cross-references to any recovered name, and why
walking the string pool from the code side finds nothing.

```c
for (size_t i = 0;; ++i) {
    uint8_t a = (uint8_t)encrypted[i] ^ key_byte(i);   // the query
    uint8_t b = (uint8_t)plain[i];                     // the table entry
    if (a != b) return false;
    if (a == 0) return true;
}
```

Note that the terminator is encrypted too: the loop stops when the *decrypted*
byte is zero, so a ciphertext blob ends with `key(n + 1)` rather than a bare zero.
Getting that wrong makes a correct cipher look like a broken comparator.

## The recovered surface

Sweeping the image with the verified cipher
(`out[i] = c[i] ^ ((ROL32(0x8CB073B8, i & 31) + i) & 0xFF)`, seeded at 0 for every
candidate offset, no alignment assumption) recovers 13,895 printable blobs. Among
them is a complete injection toolkit:

| offset in `Potassium.exe` | name | what it is for |
|---|---|---|
| `0x00864039` | `ZwCreateSection` | allocate the remote buffer as a section |
| `0x0086C963` | `ZwOpenSection` | reopen a section by name |
| `0x0024FE05` | `ZwMapViewOfSection` | map it into the target |
| `0x008768C6` | `ZwUnmapViewOfSection` | unmap on teardown |
| `0x008A29F4` | `ZwProtectVirtualMemory` | lift write protection off the mapping |
| `0x00258297` | `ZwReadVirtualMemory` | read the target |
| `0x008A3D66` | `ZwQueryVirtualMemory` | region discovery |
| `0x0027522C` | `ZwSetIoCompletion` | start a thread without `CreateThreadEx` |
| `0x002258D2` | `ZwSetInformationThread` | hide a thread from debuggers |
| `0x0023301C` | `ZwQueryInformationProcess` | parent / debug-object checks |
| `0x00869B40` | `ZwQueryInformationThread` | thread state |
| `0x0088EB7B` | `NtQuerySystemInformation` | process enumeration |
| `0x0089F94F` | `NtLoadDriver` | kernel component, if one ships |
| `0x0002169A` | `NtUnloadDriver` | teardown for the above |
| `0x0005C7AE` | `OpenProcess` | acquire the target handle |
| `0x002843D4` | `OpenThread` | thread hijack path |

Section-mapped injection plus an IO-completion thread start is a coherent
design: nothing here allocates or writes inside the target through
`VirtualAllocEx`/`WriteProcessMemory`, which is why the import table looked clean.

## The reconstruction

`reconstructed/resolver.cpp` implements all three functions. `find_export` takes
ciphertext, because that is what the original takes; passing it a plaintext name
is a silent failure, not a crash.

`reconstructed/resolver_selftest.cpp` resolves every name in the table above
through the reconstructed path -- encrypt, decrypt, export walk -- and checks each
address against `GetProcAddress`. It also checks that the cipher is an involution,
that a prefix and a longer name are both rejected, and that a miss returns null:

```
24 checks, 0 failures
```

```bat
g++ -std=c++17 -Wall -Wextra -O2 -I. resolver_selftest.cpp resolver.cpp
```

## What is still missing

The surface is recovered and the resolver is reproduced. What is **not** recovered
is the dispatcher: the code that holds these names as ciphertext and calls the
resolver with them is behind the control-flow obfuscation, and the pointers it
uses are built at run time, so neither an xref walk nor a RIP-relative scan finds
it. That is a decompile job in the IDB, not a string sweep.

Until it is recovered, the order of operations inside the stub -- which section
attributes, which thread start, which teardown order -- is inferred from the
API set rather than read from the code. `reconstructed/loader.cpp` maps a payload
into the *calling* process and is not this path.