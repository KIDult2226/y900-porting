#!/usr/bin/env bash
# Build the Y900 release userspace tarball.
#
# Safety contract: the archive contains only regular files (no directory
# entries), all owned by 0:0, with explicit 0644/0755 modes. Extracting it as
# root can therefore never change owner or mode of /, /etc, /usr, etc.
#
# Usage: make-userspace-release.sh OUTPUT.tar.gz
# Env: DROIDLOOM_MEMORY_PRESSURE=/path/to/droidloom-memory-pressure
#      (default: ../droidloom/contrib/y900/memory-pressure/droidloom-memory-pressure
#       relative to this repository root)
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "usage: $0 OUTPUT.tar.gz" >&2
    exit 2
fi
out=$(realpath -m -- "$1")
mkdir -p "$(dirname "$out")"
repo=$(cd "$(dirname "$0")/../../.." && pwd)
droidloom=${DROIDLOOM_MEMORY_PRESSURE:-${DROIDLOOM_REPO:-"$repo/../droidloom"}/contrib/y900/memory-pressure/droidloom-memory-pressure}

stage=$(mktemp -d "${TMPDIR:-/tmp}/y900-userspace-release.XXXXXX")
trap 'rm -rf "$stage"' EXIT

put() {
    local src=$1 dst=$2 mode=$3
    [[ -f $src ]] || { echo "missing userspace source: $src" >&2; exit 1; }
    install -Dm"$mode" "$src" "$stage/$dst"
}

put "$repo/configs/y900/system/etc/modprobe.d/90-y900-ath12k.conf" \
    etc/modprobe.d/90-y900-ath12k.conf 644
put "$repo/configs/y900/system/etc/sysctl.d/90-y900-zram.conf" \
    etc/sysctl.d/90-y900-zram.conf 644
put "$repo/configs/y900/system/etc/systemd/system/zram-swap.service" \
    etc/systemd/system/zram-swap.service 644
put "$repo/configs/y900/system/etc/systemd/system/tb522fu-camera-loom10.service" \
    etc/systemd/system/tb522fu-camera-loom10.service 644
put "$repo/configs/y900/system/etc/udev/rules.d/90-tb522fu-stylus-notify.rules" \
    etc/udev/rules.d/90-tb522fu-stylus-notify.rules 644
put "$repo/configs/y900/system/usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable" \
    usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable 755
put "$repo/configs/y900/system/usr/local/bin/pen-charge-status" \
    usr/local/bin/pen-charge-status 755
put "$droidloom" \
    usr/local/libexec/droidloom-memory-pressure 755
put "$repo/configs/y900/system/usr/local/libexec/tb522fu-stylus-notify" \
    usr/local/libexec/tb522fu-stylus-notify 755
put "$repo/configs/y900/system/usr/local/libexec/y900-zram-setup" \
    usr/local/libexec/y900-zram-setup 755

list="$stage/.files"
(
    cd "$stage"
    find etc usr -type f -print | LC_ALL=C sort > "$list"
    # Files only (--no-recursion + no directory operands), root-owned, deterministic.
    tar --no-recursion --sort=name --owner=0 --group=0 --numeric-owner \
        --mtime=@0 -cf - -T "$list" | gzip -n > "$out"
)
rm -f "$stage/.files"
sha256sum "$out"
