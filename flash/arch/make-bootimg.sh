#!/usr/bin/env bash
# Build a 96MiB boot_b image for TB522FU from the stock boot_b backup and a
# Y900 loom10 kernel release Image (Image already embeds initramfs).
#
# Usage: make-bootimg.sh STOCK_BOOT_B IMAGE OUTPUT_IMG
#   STOCK_BOOT_B  original boot_b partition image from EDL backup
#                 (edl-backup/lun4/boot_b, 100663296 bytes)
#   IMAGE         Image from KIDult2226/linux y900-loom10 release
#   OUTPUT_IMG    e.g. boot_b-y900-loom10.img (100663296 bytes)
#
# Keeps the stock AVB metadata footer and the empty stock ramdisk; only the
# kernel payload changes. Works on an unlocked bootloader (verifiedbootstate
# orange); the retained metadata is not a signature over the new kernel.
set -euo pipefail

stock=${1:?usage: $0 STOCK_BOOT_B IMAGE OUTPUT_IMG}
image=${2:?usage: $0 STOCK_BOOT_B IMAGE OUTPUT_IMG}
out=${3:?usage: $0 STOCK_BOOT_B IMAGE OUTPUT_IMG}

for c in avbtool unpack_bootimg mkbootimg python3 sha256sum; do
    command -v "$c" >/dev/null || { echo "missing host tool: $c" >&2; exit 1; }
done
[[ -f $stock ]] || { echo "missing stock boot_b: $stock" >&2; exit 1; }
[[ -f $image ]] || { echo "missing kernel Image: $image" >&2; exit 1; }
[[ $(stat -c %s "$stock") == 100663296 ]] || { echo "stock boot_b is not 96MiB" >&2; exit 1; }

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/old" "$tmp/new"

avbtool extract_vbmeta_image --image "$stock" --output "$tmp/original.avb" >/dev/null
meta_sha=$(sha256sum "$tmp/original.avb" | cut -d' ' -f1)
if [[ $meta_sha != c82349c74bf0fc503a68a91473f32553edb6f7cbd083b956cedfc89346aff3bf ]]; then
    echo "warning: stock AVB metadata differs from the 2.5.10.076 reference ($meta_sha)" >&2
fi
unpack_bootimg --boot_img "$stock" --out "$tmp/old" --format mkbootimg >/dev/null

mkbootimg --header_version 4 --kernel "$image" --ramdisk "$tmp/old/ramdisk" \
    --cmdline '' --output "$tmp/boot.img"
avbtool append_vbmeta_image --image "$tmp/boot.img" --partition_size 100663296 \
    --vbmeta_image "$tmp/original.avb" >/dev/null

unpack_bootimg --boot_img "$tmp/boot.img" --out "$tmp/new" --format mkbootimg >/dev/null
cmp "$image" "$tmp/new/kernel"
cmp "$tmp/old/ramdisk" "$tmp/new/ramdisk"
avbtool extract_vbmeta_image --image "$tmp/boot.img" --output "$tmp/new.avb" >/dev/null
cmp "$tmp/original.avb" "$tmp/new.avb"

python3 - "$tmp/boot.img" "$image" <<'PY'
import struct, sys
from pathlib import Path
p = Path(sys.argv[1])
img = Path(sys.argv[2])
n = img.stat().st_size
d = p.read_bytes()
assert len(d) == 100663296 and d[:8] == b'ANDROID!'
assert struct.unpack_from('<I', d, 8)[0] == n
assert d[4096 + 56:4096 + 60] == b'ARMd'
f = p.open('rb')
f.seek(-64, 2)
magic, major, minor, size, pos, length = struct.unpack('>4sIIQQQ28x', f.read())
assert (magic, major, minor) == (b'AVBf', 1, 0)
assert pos == size == 4096 + ((n + 4095) // 4096) * 4096 and length == 2368
PY

cp "$tmp/boot.img" "$out"
echo "boot image: $out (100663296 bytes, kernel payload $(stat -c %s "$image") bytes)"
sha256sum "$out" "$image"
