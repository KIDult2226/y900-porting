#!/usr/bin/env bash
# Compute the sha256sum line consumed by the kernel's mkinitramfs.py
# --root-id-file / Y900_ROOT_ID_FILE option.
#
# Usage: make-root-id.sh ROOTFS_IMG PARTUUID
#   ROOTFS_IMG  ext4 image written to userdata (e.g. /tmp/arch.img)
#   PARTUUID    PARTUUID of your userdata partition (on the tablet:
#               read from /sys/class/block/<userdata>/uevent; do not hardcode sda16)
#
# The output is one line: "<64-hex-sha256>  -".
set -euo pipefail
if [[ $# -ne 2 ]]; then
    echo "usage: $0 ROOTFS_IMG PARTUUID" >&2
    exit 2
fi
img=$1
part=${2,,}
[[ -f $img ]] || { echo "missing rootfs image: $img" >&2; exit 1; }
[[ $part =~ ^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$ ]] || {
    echo "PARTUUID must look like 00000000-0000-0000-0000-000000000000" >&2
    exit 2
}
command -v blkid >/dev/null || { echo "missing host tool: blkid" >&2; exit 1; }
uuid=$(blkid -p -o value -s UUID "$img")
[[ -n $uuid ]] || { echo "no ext4 UUID in $img" >&2; exit 1; }
# check-root prints the 16 superblock UUID bytes with hexdump ('%02x'), i.e.
# lowercase hex without dashes; normalize to the same representation.
uuid=${uuid//-/}
uuid=${uuid,,}
[[ $uuid =~ ^[0-9a-f]{32}$ ]] || { echo "unexpected ext4 UUID format: $uuid" >&2; exit 1; }
printf '%s %s\n' "$part" "$uuid" | sha256sum
