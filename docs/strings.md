# Decoded string blobs

`data/strings_immediate_xor.json` holds 1,492 strings recovered from inline immediates, plus 66 joined
candidates, 615 class names, 25 Luau FFlag names, and 239 lowercase API names.

It was produced by the analysis pass that located each string's file offset range (`lo`/`hi`) in `.text`
and read the seed bytes at those offsets. That decoder is **not** shipped, because a
reimplementation did not reproduce the corpus:

- a `mov rax, imm64` scan over `.text` finds 13,753 candidates, and none of the simple transforms
  (XOR `0xC4`, subtract 5, add 5) decode them to ASCII;
- the encoded bytes at a known site (`consoledestroy`, file range 384675-384697) are `147d0b7a497107`
  and `66186a0e2c7107`, which XOR against the plaintext to `77126509261d62` and `027d197a5e1e7e` --
  a different key per byte, so this is a keystream, not a constant mask;
- recovering the keystream needs the generator, which is not in the twenty-two decompiles on hand.

Rather than ship a decoder that silently produces six strings where the corpus has 1,492, the tool is
absent and the corpus stands on its own. `tools/decrypt_rdata.py` **is** shipped and verified: it flips
`.rdata` and the result parses as 26 modules / 485 imports.

## What the corpus contains

| key | count | example |
|---|---|---|
| `strings` | 1,492 | `LeftArrow`, `PageDown` |
| `joined_candidates` | 66 | `consoledestroy`, `consoleinput` |
| `classes` | 615 | `Accessory`, `AccountSession` |
| `luau_flags` | 25 | `LuauBufferCage`, `LuauFastpcall` |
| `lower_api` | 239 | `alizer`, `a_except` |

Every record carries `lo` and `hi` file offsets into `.text`, so any entry can be re-derived by reading
that range directly.