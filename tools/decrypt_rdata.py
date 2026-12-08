#!/usr/bin/env python3
"""Flip the XOR mask off .rdata so the image parses.

The packer XORs the whole section with 0xC4 on disk. The import directory, the
IAT, the hint/name tables and every string live in that section, which is why an
untouched copy reads as filler in any PE viewer.
"""
import sys
import pefile


def main(source: str, destination: str) -> int:
    pe = pefile.PE(source, fast_load=True)
    section = next((s for s in pe.sections if s.Name.rstrip(b"\x00") == b".rdata"), None)
    if section is None:
        print("no .rdata section", file=sys.stderr)
        return 1

    data = bytearray(open(source, "rb").read())
    start = section.PointerToRawData
    size = section.SizeOfRawData
    for i in range(start, start + size):
        data[i] ^= 0xC4

    open(destination, "wb").write(bytes(data))

    check = pefile.PE(destination)
    check.parse_data_directories(
        directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]]
    )
    imports = [e for e in getattr(check, "DIRECTORY_ENTRY_IMPORT", [])]
    total = sum(len(e.imports) for e in imports)
    print(f"{len(imports)} modules, {total} imports -> {destination}")
    return 0 if total else 2


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        raise SystemExit(2)
    raise SystemExit(main(sys.argv[1], sys.argv[2]))
