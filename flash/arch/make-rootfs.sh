#!/usr/bin/env bash
# Build the ext4 Arch Linux ARM root filesystem image for TB522FU.
#
# Usage: make-rootfs.sh BASE_TARBALL OVERLAY_DIR FIRMWARE_OVERLAY_DIR OUTPUT_IMG [SIZE]
#   BASE_TARBALL          ArchLinuxARM-aarch64-latest.tar.gz
#   OVERLAY_DIR           flash/arch/overlay from this repo
#   FIRMWARE_OVERLAY_DIR  output of make-firmware-overlay.sh ("-" to skip;
#                         without firmware GPU/audio/Wi-Fi/BT/touch will not load)
#   OUTPUT_IMG            e.g. arch.img (ext4 label "arch", 32GiB by default)
#   SIZE                  default 32G; userdata is resized on-device afterwards
#
# The image is written to your device's userdata partition and grown to the
# full partition with resize2fs on first boot.  userdata start/size differs
# between SKUs (e.g. 16+512 vs 12+256); derive the write offset from the
# tablet's own LUN0 GPT instead of copying the reference number.  Optional
# USERDATA_START / USERDATA_START_4K are recorded in /etc/y900-arch-root for
# diagnostics; initramfs checks only board/root marker lines.
set -euo pipefail

base=${1:?usage: $0 BASE_TARBALL OVERLAY_DIR FIRMWARE_OVERLAY_DIR OUTPUT_IMG [SIZE]}
overlay=${2:?usage: $0 BASE_TARBALL OVERLAY_DIR FIRMWARE_OVERLAY_DIR OUTPUT_IMG [SIZE]}
fw=${3:?usage: $0 BASE_TARBALL OVERLAY_DIR FIRMWARE_OVERLAY_DIR OUTPUT_IMG [SIZE]}
out=${4:?usage: $0 BASE_TARBALL OVERLAY_DIR FIRMWARE_OVERLAY_DIR OUTPUT_IMG [SIZE]}
size=${5:-32G}

for c in fakeroot mke2fs debugfs openssl blkid sha256sum; do
    command -v "$c" >/dev/null || { echo "missing host tool: $c" >&2; exit 1; }
done
[[ -f $base ]] || { echo "missing base tarball: $base" >&2; exit 1; }
[[ -d $overlay ]] || { echo "missing overlay directory: $overlay" >&2; exit 1; }
if [[ $fw != - ]]; then
    [[ -d $fw ]] || { echo "missing firmware overlay: $fw" >&2; exit 1; }
else
    echo "warning: no firmware overlay; hardware blocks will not load" >&2
fi

marker=$'board=lenovo-tb522fu\nroot=arch'
if [[ -n ${USERDATA_START:-} ]]; then
    marker+=$'\n'"userdata-start=${USERDATA_START}"
fi
if [[ -n ${USERDATA_START_4K:-} ]]; then
    marker+=$'\n'"userdata-start-4k=${USERDATA_START_4K}"
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/merged"

export base overlay fw work marker
fakeroot bash -c '
set -euo pipefail
tar -xzf "$base" -C "$work/merged" --numeric-owner --same-owner
cp -a "$overlay"/. "$work/merged"/
if [[ $fw != - ]]; then cp -a "$fw"/. "$work/merged"/; fi
mkdir -p "$work/merged/usr/lib/modules" "$work/merged/etc"
# First-boot root password is "arch"; change it right after login.
hash=$(openssl passwd -6 -salt y900 arch)
awk -F: -v h="$hash" "BEGIN{OFS=\":\"} \$1==\"root\"{\$2=h} {print}" \
    "$work/merged/etc/shadow" > "$work/shadow.new"
chmod 600 "$work/shadow.new"
mv "$work/shadow.new" "$work/merged/etc/shadow"
printf "%s\n" "$marker" > "$work/merged/etc/y900-arch-root"
tar --numeric-owner -czf "$work/rootfs.tar.gz" -C "$work/merged" .
'

rm -f "$out"
truncate -s "$size" "$out"
mke2fs -q -t ext4 -L arch -d "$work/rootfs.tar.gz" "$out"

[[ $(blkid -p -o value -s LABEL "$out") == arch ]] || { echo "ext4 label is not arch" >&2; exit 1; }
[[ $(debugfs -R 'cat /etc/y900-arch-root' "$out" 2>/dev/null) == "$marker" ]] \
    || { echo "root marker mismatch" >&2; exit 1; }
for p in /etc/shadow /etc/fstab /usr/bin/pacman /etc/y900-arch-root; do
    debugfs -R "stat $p" "$out" >/dev/null 2>&1 || { echo "missing rootfs path: $p" >&2; exit 1; }
done

echo "rootfs image: $out ($(stat -c %s "$out") bytes, label arch)"
sha256sum "$out"
