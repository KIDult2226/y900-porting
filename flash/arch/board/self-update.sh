#!/usr/bin/env bash
# Board-side self update (all Y900 SKUs, 8+128/12+256/16+512):
# pull the newest KIDult2226/linux release that carries portable boot_b and
# userspace assets, verify SHA-256, install modules/DTB/Image/userspace, flash
# boot_b and verify by readback. Run as root on the Y900 tablet with internet.
#
# Usage: sudo bash flash/arch/board/self-update.sh [--reboot | --plan]
# Optional overrides:
#   RELEASE_TAG=<tag>   pin a specific release (default: newest suitable release)
#   REPO=<owner/repo>   kernel repository (default: KIDult2226/linux)
set -euo pipefail

REPO=${REPO:-KIDult2226/linux}
RELEASE_TAG=${RELEASE_TAG:-}
ROOTFS_BOOT=/dev/disk/by-partlabel/boot_b
REBOOT=0
PLAN_ONLY=0

for arg in "$@"; do
    case "$arg" in
        --reboot) REBOOT=1 ;;
        --plan) PLAN_ONLY=1 ;;
        *) echo "usage: sudo bash $0 [--reboot | --plan]" >&2; exit 64 ;;
    esac
done

if [[ -n $RELEASE_TAG && ! $RELEASE_TAG =~ ^[A-Za-z0-9._+-]+$ ]]; then
    echo "invalid RELEASE_TAG: $RELEASE_TAG" >&2
    exit 1
fi

for c in curl python3 sha256sum tar dd; do
    command -v "$c" >/dev/null || { echo "missing tool: $c" >&2; exit 1; }
done
if [[ $PLAN_ONLY != 1 ]]; then
    command -v depmod >/dev/null || { echo "missing tool: depmod" >&2; exit 1; }
fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/y900-self-update.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

API="https://api.github.com/repos/${REPO}/releases"
META_JSON="$TMP/release.json"
if [[ -n $RELEASE_TAG ]]; then
    curl -fLsS --retry 3 --connect-timeout 15 -H 'Accept: application/vnd.github+json' \
        "${API}/tags/${RELEASE_TAG}" -o "$META_JSON"
else
    curl -fLsS --retry 3 --connect-timeout 15 -H 'Accept: application/vnd.github+json' \
        "${API}?per_page=50" -o "$META_JSON"
fi

# Choose the newest release that actually carries the board self-update assets.
# "releases/latest" can point at a kernel-only release (no boot_b/userspace).
PLAN=$(python3 - "$META_JSON" "$RELEASE_TAG" <<'PY'
import json
import re
import sys

path, want = sys.argv[1], sys.argv[2]
with open(path, encoding="utf-8") as fh:
    data = json.load(fh)
releases = data if isinstance(data, list) else [data]
required = ("Image", "modules.tar.gz", "sm8750-lenovo-y900-acm.dtb", "SHA256SUMS")

for rel in releases:
    if not isinstance(rel, dict) or rel.get("draft"):
        continue
    tag = rel.get("tag_name", "")
    if not isinstance(tag, str) or not re.fullmatch(r"[A-Za-z0-9._+-]+", tag):
        continue
    if want and tag != want:
        continue
    assets = rel.get("assets") or []
    names = {a.get("name") for a in assets if isinstance(a, dict) and a.get("name")}
    if not all(n in names for n in required):
        continue
    boots = sorted(n for n in names if n.startswith("boot_b-") and n.endswith(".img"))
    users = sorted(
        n for n in names
        if re.fullmatch(r"y900-.*userspace-.*\.tar\.gz", n)
    )
    if not boots or not users:
        continue
    boot = f"boot_b-{tag}.img"
    if boot not in names:
        boots.sort(key=lambda n: ("universal" not in n, n))
        boot = boots[0]
    users.sort(key=lambda n: ("stylus" in n, n))
    print(f"{tag}\t{boot}\t{users[0]}")
    break
else:
    suffix = f" for tag {want}" if want else ""
    sys.exit(f"no suitable release with boot_b/userspace assets found in {path}{suffix}")
PY
)
IFS=$'\t' read -r release_tag boot_asset userspace_asset <<<"$PLAN"
[[ -n $release_tag && -n $boot_asset && -n $userspace_asset ]] || {
    echo "failed to resolve release plan" >&2
    exit 1
}
for f in "$boot_asset" "$userspace_asset"; do
    [[ $f =~ ^[A-Za-z0-9._+-]+$ ]] || { echo "unsafe asset name: $f" >&2; exit 1; }
done

echo "release: $REPO $release_tag"
echo "boot_b asset: $boot_asset"
echo "userspace asset: $userspace_asset"
if [[ $PLAN_ONLY == 1 ]]; then
    exit 0
fi

if [[ $EUID != 0 ]]; then
    echo "run as root: sudo bash $0 [--reboot]" >&2
    exit 1
fi
if [[ ! -f /etc/tb522fu/board || $(</etc/tb522fu/board) != lenovo-tb522fu ]]; then
    echo "refusing: /etc/tb522fu/board is not lenovo-tb522fu" >&2
    exit 1
fi
if [[ ! -b $ROOTFS_BOOT ]]; then
    echo "refusing: missing $ROOTFS_BOOT" >&2
    exit 1
fi
if [[ $(blockdev --getsize64 "$ROOTFS_BOOT") != 100663296 ]]; then
    echo "refusing: boot_b is not 96MiB" >&2
    exit 1
fi

BASE="https://github.com/${REPO}/releases/download/${release_tag}"
BK="/var/lib/tb522fu/self-update-${release_tag}"
WORK="$BK/download"
install -d -m 700 "$BK" "$WORK"
echo "download dir: $WORK"
cd "$WORK"
curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/SHA256SUMS"
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$boot_asset" "$userspace_asset"; do
    echo "downloading $f"
    curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/$f"
done
check_files=(Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$boot_asset" "$userspace_asset")
checksum_lines=()
for f in "${check_files[@]}"; do
    esc=${f//./\\.}
    line=$(grep -E "  (\\./)?${esc}\$" SHA256SUMS | head -n 1 || true)
    [[ -n $line ]] || { echo "missing checksum entry: $f" >&2; exit 1; }
    checksum_lines+=("$line")
done
printf '%s\n' "${checksum_lines[@]}" | sha256sum --strict --check -

KREL=$(tar -tzf modules.tar.gz | awk -F/ '
    { i = ($1 == "." ? 2 : 1) }
    $i == "usr" && $(i+1) == "lib" && $(i+2) == "modules" && $(i+3) != "" {
        print $(i+3); exit
    }')
[[ -n $KREL ]] || { echo "cannot determine kernel release from modules.tar.gz" >&2; exit 1; }

echo "backing up current state to $BK"
if [[ ! -f $BK/boot_b.old.img ]]; then
    dd if="$ROOTFS_BOOT" of="$BK/boot_b.old.img" bs=4M iflag=direct status=none
fi
if [[ -f /boot/Image ]]; then cp -a /boot/Image "$BK/Image.old"; fi
if [[ -f /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb ]]; then
    cp -a /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb "$BK/sm8750-lenovo-y900-acm.dtb.old"
fi
OLD_KREL=$(uname -r)
if [[ ! -f $BK/modules-old.tar.gz && -d /usr/lib/modules/$OLD_KREL ]]; then
    tar -czf "$BK/modules-old.tar.gz" -C / "usr/lib/modules/$OLD_KREL" || true
fi
if [[ ! -f $BK/userspace-old.tar.gz ]]; then
    old_users=(etc/modprobe.d/90-y900-ath12k.conf
        etc/udev/rules.d/90-tb522fu-stylus-notify.rules
        etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
        etc/sysctl.d/90-y900-zram.conf
        etc/systemd/system/zram-swap.service
        usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable
        usr/local/libexec/tb522fu-stylus-notify
        usr/local/libexec/y900-zram-setup
        usr/local/libexec/droidloom-memory-pressure
        usr/local/bin/pen-charge-status)
    existing=()
    for p in "${old_users[@]}"; do [[ -e /$p ]] && existing+=("$p"); done
    if ((${#existing[@]})); then
        tar -czf "$BK/userspace-old.tar.gz" -C / "${existing[@]}" 2>/dev/null || true
    else
        : > "$BK/userspace-old.tar.gz"
    fi
fi
(cd "$BK" && sha256sum boot_b.old.img Image.old sm8750-lenovo-y900-acm.dtb.old \
    modules-old.tar.gz userspace-old.tar.gz 2>/dev/null >SHA256SUMS.backup || true)

echo "installing modules (kernel release $KREL) and DTB"
tar -xzf modules.tar.gz -C /
depmod -a "$KREL"
install -d -m 755 /boot/dtbs/qcom
install -m 644 sm8750-lenovo-y900-acm.dtb /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb
install -m 644 Image /boot/Image

echo "installing userspace stylus/ath12k/memory templates"
tar -xzf "$userspace_asset" -C /
for f in /etc/modprobe.d/90-y900-ath12k.conf \
    /etc/udev/rules.d/90-tb522fu-stylus-notify.rules \
    /etc/sysctl.d/90-y900-zram.conf /etc/systemd/system/zram-swap.service; do
    [[ -e $f ]] && chmod 644 "$f"
done
for f in /usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable \
    /usr/local/libexec/tb522fu-stylus-notify /usr/local/bin/pen-charge-status \
    /usr/local/libexec/y900-zram-setup /usr/local/libexec/droidloom-memory-pressure; do
    [[ -e $f ]] && chmod 755 "$f"
done
rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
systemd-hwdb update >/dev/null 2>&1 || true
udevadm control --reload-rules >/dev/null 2>&1 || true
systemctl daemon-reload >/dev/null 2>&1 || true
systemctl enable zram-swap.service >/dev/null 2>&1 || true
systemctl try-restart droidloom-memory-pressure.service >/dev/null 2>&1 || true

echo "flashing boot_b"
want=$(sha256sum "$boot_asset" | awk '{print $1}')
dd if="$boot_asset" of="$ROOTFS_BOOT" bs=4M oflag=direct conv=fsync status=none
got=$(dd if="$ROOTFS_BOOT" bs=4M iflag=direct status=none | sha256sum | awk '{print $1}')
if [[ $want != "$got" ]]; then
    echo "boot_b readback mismatch: want=$want got=$got; restoring backup" >&2
    dd if="$BK/boot_b.old.img" of="$ROOTFS_BOOT" bs=4M oflag=direct conv=fsync status=none
    exit 1
fi
printf 'release=%s\nrepo=%s\nboot_b_asset=%s\nuserspace_asset=%s\nkernel_release=%s\n' \
    "$release_tag" "$REPO" "$boot_asset" "$userspace_asset" "$KREL" \
    | tee "$BK/INSTALLED"
printf 'boot_b=%s\nimage=%s\nmodules=%s\ndtb=%s\n' \
    "$want" "$(sha256sum Image | awk '{print $1}')" \
    "$(sha256sum modules.tar.gz | awk '{print $1}')" \
    "$(sha256sum sm8750-lenovo-y900-acm.dtb | awk '{print $1}')" \
    | tee -a "$BK/INSTALLED"

echo
echo "SELF-UPDATE STAGED AND VERIFIED"
echo "release: $REPO $release_tag"
echo "boot_b readback matches: $want"
echo "backup: $BK"
echo "Next: reboot the tablet (or re-run with --reboot), then verify:"
echo "  uname -r"
echo "  cat /sys/module/tb522fu_pen_charger/parameters/*"
echo "  cat /sys/class/power_supply/tb522fu_stylus/capacity"
echo "  pen-charge-status"
echo "after boot, confirm RAM-scaled adaptive zram (8/12/16GB), memory-pressure, stylus UPower and hall/CPS IRQs."
if [[ $REBOOT == 1 ]]; then
    echo "rebooting..."
    sync
    systemctl reboot
fi
