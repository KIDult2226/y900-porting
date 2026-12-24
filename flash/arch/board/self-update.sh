#!/usr/bin/env bash
# Board-side self update (all Y900 SKUs, 8+128/12+256/16+512): pull y900-loom10-20261224-universal from GitHub,
# verify SHA-256, install modules/DTB/Image/userspace, flash boot_b and
# verify by readback. Run as root on the Y900 tablet (it needs internet).
#
# Usage: sudo bash flash/arch/board/self-update.sh [--reboot]
set -euo pipefail

RELEASE_TAG=${RELEASE_TAG:-y900-loom10-20261224-universal}
REPO=${REPO:-KIDult2226/linux}
BASE="https://github.com/${REPO}/releases/download/${RELEASE_TAG}"
ROOTFS_BOOT=/dev/disk/by-partlabel/boot_b
BK=/var/lib/tb522fu/self-update-${RELEASE_TAG}
WORK="$BK/download"
KREL=7.4.0-rc7-tb522fu-loom10
REBOOT=0

if [[ ${1:-} == --reboot ]]; then REBOOT=1; fi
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
for c in curl sha256sum tar dd depmod; do
    command -v "$c" >/dev/null || { echo "missing tool: $c" >&2; exit 1; }
done

install -d -m 700 "$BK" "$WORK"
echo "download dir: $WORK"
cd "$WORK"
curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/SHA256SUMS"
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb \
         boot_b-y900-loom10-20261224-universal.img \
         y900-userspace-20261224.tar.gz; do
    echo "downloading $f"
    curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/$f"
done
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb \
         boot_b-y900-loom10-20261224-universal.img \
         y900-userspace-20261224.tar.gz; do
    grep -Eq "  (\\./)?$f\$" SHA256SUMS || { echo "missing checksum entry: $f" >&2; exit 1; }
done
sha256sum --strict --check <(grep -E ' (\./)?(Image|modules\.tar\.gz|sm8750-lenovo-y900-acm\.dtb|boot_b-y900-loom10-20261224-universal\.img|y900-userspace-20261224\.tar\.gz)$' SHA256SUMS)

echo "backing up current state to $BK"
if [[ ! -f $BK/boot_b.old.img ]]; then
    dd if="$ROOTFS_BOOT" of="$BK/boot_b.old.img" bs=4M iflag=direct status=none
fi
if [[ -f /boot/Image ]]; then cp -a /boot/Image "$BK/Image.old"; fi
if [[ -f /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb ]]; then
    cp -a /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb "$BK/sm8750-lenovo-y900-acm.dtb.old"
fi
if [[ ! -f $BK/modules-old.tar.gz ]]; then
    tar -czf "$BK/modules-old.tar.gz" -C / "usr/lib/modules/$KREL" || true
fi
if [[ ! -f $BK/userspace-old.tar.gz ]]; then
    tar -czf "$BK/userspace-old.tar.gz" -C / \
        etc/modprobe.d/90-y900-ath12k.conf \
        etc/udev/rules.d/90-tb522fu-stylus-notify.rules \
        etc/udev/hwdb.d/61-y900-nvt-pen.hwdb \
        etc/sysctl.d/90-y900-zram.conf \
        etc/systemd/system/zram-swap.service \
        usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable \
        usr/local/libexec/tb522fu-stylus-notify \
        usr/local/libexec/y900-zram-setup \
        usr/local/libexec/droidloom-memory-pressure \
        usr/local/bin/pen-charge-status 2>/dev/null || true
fi
(cd "$BK" && sha256sum boot_b.old.img Image.old sm8750-lenovo-y900-acm.dtb.old modules-old.tar.gz 2>/dev/null >SHA256SUMS.backup || true)

echo "installing modules and DTB"
tar -xzf modules.tar.gz -C /
depmod -a "$KREL" || true
install -d -m 755 /boot/dtbs/qcom
install -m 644 sm8750-lenovo-y900-acm.dtb /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb
install -m 644 Image /boot/Image

echo "installing userspace stylus/ath12k/memory templates"
tar -xzf y900-userspace-20261224.tar.gz -C /
chmod 644 /etc/modprobe.d/90-y900-ath12k.conf /etc/udev/rules.d/90-tb522fu-stylus-notify.rules \
        /etc/sysctl.d/90-y900-zram.conf /etc/systemd/system/zram-swap.service
chmod 755 /usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable \
        /usr/local/libexec/tb522fu-stylus-notify /usr/local/bin/pen-charge-status \
        /usr/local/libexec/y900-zram-setup /usr/local/libexec/droidloom-memory-pressure
rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
systemd-hwdb update >/dev/null 2>&1 || true
udevadm control --reload-rules >/dev/null 2>&1 || true
systemctl daemon-reload >/dev/null 2>&1 || true
systemctl enable zram-swap.service >/dev/null 2>&1 || true
systemctl try-restart droidloom-memory-pressure.service >/dev/null 2>&1 || true

echo "flashing boot_b"
BOOT_IMG=boot_b-y900-loom10-20261224-universal.img
want=$(sha256sum "$BOOT_IMG" | awk '{print $1}')
dd if="$BOOT_IMG" of="$ROOTFS_BOOT" bs=4M oflag=direct conv=fsync status=none
got=$(dd if="$ROOTFS_BOOT" bs=4M iflag=direct status=none | sha256sum | awk '{print $1}')
if [[ $want != "$got" ]]; then
    echo "boot_b readback mismatch: want=$want got=$got; restoring backup" >&2
    dd if="$BK/boot_b.old.img" of="$ROOTFS_BOOT" bs=4M oflag=direct conv=fsync status=none
    exit 1
fi
printf 'boot_b=%s\nimage=%s\nmodules=%s\ndtb=%s\n' \
    "$want" "$(sha256sum Image | awk '{print $1}')" \
    "$(sha256sum modules.tar.gz | awk '{print $1}')" \
    "$(sha256sum sm8750-lenovo-y900-acm.dtb | awk '{print $1}')" \
    | tee "$BK/INSTALLED"

echo
echo "SELF-UPDATE STAGED AND VERIFIED"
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
