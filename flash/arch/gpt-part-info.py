#!/usr/bin/env python3
"""Print GPT partition geometry from a qdl-rs 4096-byte-sector GPT dump.

Usage: gpt-part-info.py GPT_DUMP PART_NAME
Output: PARTUUID, 4K start sector, 4K sector count, 512-byte start, bytes.
"""
import struct
import sys
import uuid
from pathlib import Path


def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: gpt-part-info.py GPT_DUMP PART_NAME")
    data = Path(sys.argv[1]).read_bytes()
    want = sys.argv[2]
    off = data.find(b"EFI PART")
    if off < 0:
        raise SystemExit("EFI PART header not found (expect qdl 4096B-sector GPT dump)")
    for i in range(128):
        e = data[off + 4096 + i * 128 : off + 4096 + (i + 1) * 128]
        if len(e) < 128 or e[:16] == b"\0" * 16:
            continue
        name = e[56:128].decode("utf-16le", "ignore").rstrip("\0")
        if name != want:
            continue
        first_lba, last_lba = struct.unpack_from("<QQ", e, 32)
        sectors = last_lba - first_lba + 1
        print(f"name={name}")
        print(f"partuuid={uuid.UUID(bytes_le=e[16:32])}")
        print(f"start_4k={first_lba}")
        print(f"sectors_4k={sectors}")
        print(f"start_512={first_lba * 8}")
        print(f"size_bytes={sectors * 4096}")
        return 0
    raise SystemExit(f"partition {want!r} not found")


if __name__ == "__main__":
    raise SystemExit(main())
