#!/usr/bin/env python3
"""Generate a small CONST zlib source instead of bin2c's 2 MiB mutable .data.

The executable is intentionally not committed to git: CI retrieves a pinned
signed KELF from the official PDIM HDD v1.2 release and verifies its SHA256.
This generator additionally verifies the exact decompressed CRC and length.
"""
import hashlib
from pathlib import Path
import sys
import zlib

EXPECTED_SIZE = 2026464
EXPECTED_CRC = 0x60A08352
EXPECTED_SHA = "b335a5010adc94635caf735b33229ce377f146f9c256974cc7fd2ebf38684b49"

def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit("usage: make_kelf_source.py <EXECUTE.ELF> <output.c>")
    raw = Path(sys.argv[1]).read_bytes()
    if (len(raw) != EXPECTED_SIZE or
        zlib.crc32(raw) != EXPECTED_CRC or
        hashlib.sha256(raw).hexdigest() != EXPECTED_SHA):
        raise SystemExit("ERROR: source KELF not byte-identical to PDIM official v1.2")
    packed = zlib.compress(raw, 9)
    if zlib.decompress(packed) != raw:
        raise SystemExit("ERROR: zlib roundtrip corruption")
    crc = zlib.crc32(packed)
    path = Path(sys.argv[2])
    path.parent.mkdir(parents=True, exist_ok=True)
    hexrows = [
        "  " + ", ".join(f"0x{x:02X}" for x in packed[i:i+16]) + ","
        for i in range(0, len(packed), 16)
    ]
    text = (
        "/* GENERATED, const .rodata. Original EXECUTE.ELF pinned to release 1.2. */\n"
        "#include <stdint.h>\n"
        "__attribute__((aligned(64))) const unsigned char execute_kelf_z[] = {\n"
        + "\n".join(hexrows)
        + "\n};\n"
        f"const unsigned int size_execute_kelf_z = {len(packed)}u;\n"
        f"const uint32_t crc_execute_kelf_z = 0x{crc:08X}u;\n"
    )
    path.write_text(text)
    print(f"PASS: official KELF {len(raw)} bytes CRC {EXPECTED_CRC:08X} "
          f"=> CONST zlib {len(packed)} bytes CRC {crc:08X}")

if __name__ == "__main__":
    main()
