#!/usr/bin/env bash
# Board-side self update (all Y900 SKUs, 8+128/12+256/16+512):
# pull the newest KIDult2226/linux release that carries portable boot_b,
# userspace and kernel companion assets; verify SHA-256, install modules/DTB/
# Image/userspace + NPU/IRIS/camera/AON/PM3 helpers, flash boot_b and verify
# by readback. Run as root on the Y900 tablet with internet.
#
# Usage: sudo bash flash/arch/board/self-update.sh [--reboot | --plan | --companions-only]
#   --plan             print the auto-selected release and assets; change nothing
#   --companions-only  install release userspace + NPU/IRIS/camera/AON helpers
#                      for the currently running kernel; do not touch boot_b
#   --reboot           reboot only after a successful full update
# Optional overrides:
#   RELEASE_TAG=<tag>   pin a specific release (default: newest suitable release)
#   REPO=<owner/repo>   kernel repository (default: KIDult2226/linux)
set -euo pipefail

REPO=${REPO:-KIDult2226/linux}
RELEASE_TAG=${RELEASE_TAG:-}
ROOTFS_BOOT=/dev/disk/by-partlabel/boot_b
REBOOT=0
PLAN_ONLY=0
COMPANIONS_ONLY=0

for arg in "$@"; do
    case "$arg" in
        --reboot) REBOOT=1 ;;
        --plan) PLAN_ONLY=1 ;;
        --companions-only) COMPANIONS_ONLY=1 ;;
        *) echo "usage: sudo bash $0 [--reboot | --plan | --companions-only]" >&2; exit 64 ;;
    esac
done
if [[ $PLAN_ONLY == 1 && $COMPANIONS_ONLY == 1 ]]; then
    echo "usage: --plan and --companions-only cannot be combined" >&2
    exit 64
fi
if [[ $REBOOT == 1 && $COMPANIONS_ONLY == 1 ]]; then
    echo "--reboot cannot be combined with --companions-only" >&2
    exit 64
fi

if [[ -n $RELEASE_TAG && ! $RELEASE_TAG =~ ^[A-Za-z0-9._+-]+$ ]]; then
    echo "invalid RELEASE_TAG: $RELEASE_TAG" >&2
    exit 1
fi

for c in curl python3 sha256sum tar; do
    command -v "$c" >/dev/null || { echo "missing tool: $c" >&2; exit 1; }
done
if [[ $PLAN_ONLY != 1 ]]; then
    command -v install >/dev/null || { echo "missing tool: install" >&2; exit 1; }
    if [[ $COMPANIONS_ONLY != 1 ]]; then
        for c in dd depmod blockdev; do
            command -v "$c" >/dev/null || { echo "missing tool: $c" >&2; exit 1; }
        done
    fi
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

# Choose the newest release that carries the complete portable board self-update
# contract. "releases/latest" can point at a kernel-only release (no boot_b or
# companion services), so select by assets instead of by version/date tag.
PLAN=$(python3 - "$META_JSON" "$RELEASE_TAG" <<'PY'
import json
import re
import sys

path, want = sys.argv[1], sys.argv[2]
with open(path, encoding="utf-8") as fh:
    data = json.load(fh)
releases = data if isinstance(data, list) else [data]
core = ("Image", "modules.tar.gz", "sm8750-lenovo-y900-acm.dtb", "SHA256SUMS")
# Optional Route D camera-ICP assets (newer kernel releases carry them;
# older releases remain selectable).
camera_icp_optional = (
    "60-persistent-v4l.rules",
    "90-y900-cam-icp.rules",
    "90-y900-cam-icp.conf",
    "y900-camera-icp-fw.tar.zst",
)
companion = (
    "activate",
    "activate.template",
    "install-npu-bundle.sh",
    "cdsp-session.sh",
    "fw.sha256",
    "tb522fu-cdsp-enable.ko",
    "tb522fu-cdsp-enable.note",
    "activate-iris.sh",
    "tb522fu-iris-loom10.service",
    "tb522fu-camera-loom10.service",
    "tb522fu-aon-cam.service",
    "70-tb522fu-aon-cam.rules",
    "tb522fu-gaze-awake",
    "y900-pm3-read-pon",
    "y900-pm3-pon.service",
)
required = core + companion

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
    extra = [n for n in camera_icp_optional if n in names]
    print("\t".join((tag, boot, users[0], *companion, *extra)))
    break
else:
    suffix = f" for tag {want}" if want else ""
    sys.exit(f"no suitable release with complete self-update assets found in {path}{suffix}")
PY
)
IFS=$'\t' read -r -a plan_fields <<<"$PLAN"
release_tag=${plan_fields[0]:-}
boot_asset=${plan_fields[1]:-}
userspace_asset=${plan_fields[2]:-}
companion_assets=("${plan_fields[@]:3}")
[[ -n $release_tag && -n $boot_asset && -n $userspace_asset && ${#companion_assets[@]} -gt 0 ]] || {
    echo "failed to resolve release plan" >&2
    exit 1
}
for f in "$boot_asset" "$userspace_asset" "${companion_assets[@]}"; do
    [[ $f =~ ^[A-Za-z0-9._+-]+$ ]] || { echo "unsafe asset name: $f" >&2; exit 1; }
done

echo "release: $REPO $release_tag"
echo "boot_b asset: $boot_asset"
echo "userspace asset: $userspace_asset"
printf 'companion assets: %s\n' "${companion_assets[*]}"
if [[ $PLAN_ONLY == 1 ]]; then
    exit 0
fi

if [[ $EUID != 0 ]]; then
    echo "run as root: sudo bash $0 [--reboot | --companions-only]" >&2
    exit 1
fi
if [[ ! -f /etc/tb522fu/board ]] || [[ $(</etc/tb522fu/board) != lenovo-tb522fu ]]; then
    echo "refusing: /etc/tb522fu/board is not lenovo-tb522fu" >&2
    exit 1
fi
if [[ $COMPANIONS_ONLY != 1 ]]; then
    if [[ ! -b $ROOTFS_BOOT ]]; then
        echo "refusing: missing $ROOTFS_BOOT" >&2
        exit 1
    fi
    if [[ $(blockdev --getsize64 "$ROOTFS_BOOT") != 100663296 ]]; then
        echo "refusing: boot_b is not 96MiB" >&2
        exit 1
    fi
fi

BASE="https://github.com/${REPO}/releases/download/${release_tag}"
BK="/var/lib/tb522fu/self-update-${release_tag}"
WORK="$BK/download"
install -d -m 700 "$BK" "$WORK"
echo "download dir: $WORK"
cd "$WORK"

download_assets=("${companion_assets[@]}" "$userspace_asset")
check_assets=("${companion_assets[@]}" "$userspace_asset" modules.tar.gz)
if [[ $COMPANIONS_ONLY != 1 ]]; then
    download_assets=(Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$boot_asset" "$userspace_asset" "${companion_assets[@]}")
    check_assets=(Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$boot_asset" "$userspace_asset" "${companion_assets[@]}")
else
    download_assets=(modules.tar.gz "${download_assets[@]}")
fi

echo "downloading release assets"
curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/SHA256SUMS"
for f in "${download_assets[@]}"; do
    echo "downloading $f"
    curl -fLsS --retry 3 --connect-timeout 15 -O "$BASE/$f"
done
checksum_lines=()
for f in "${check_assets[@]}"; do
    # Read all of SHA256SUMS: do not pipe into head/grep -q, which can close
    # early and make the producer fail under set -o pipefail (SIGPIPE).
    line=$(awk -v want="$f" '
        NF >= 2 {
            name = $2
            sub(/^\*/, "", name)
            sub(/^\.\//, "", name)
            if (name == want && !found) { print; found = 1 }
        }' SHA256SUMS)
    [[ -n $line ]] || { echo "missing checksum entry: $f" >&2; exit 1; }
    checksum_lines+=("$line")
done
printf '%s\n' "${checksum_lines[@]}" | sha256sum --strict --check -

# List the whole archive instead of exiting awk after the first match: an
# early exit sends SIGPIPE to tar and aborts the script via pipefail.
KREL=$(tar -tzf modules.tar.gz | awk -F/ '
    { i = ($1 == "." ? 2 : 1) }
    krel == "" && $i == "usr" && $(i+1) == "lib" && $(i+2) == "modules" && $(i+3) != "" {
        krel = $(i+3)
    }
    END { print krel }')
[[ -n $KREL ]] || { echo "cannot determine kernel release from modules.tar.gz" >&2; exit 1; }
if [[ $COMPANIONS_ONLY == 1 ]]; then
    RUNNING_KREL=$(uname -r)
    if [[ $KREL != "$RUNNING_KREL" ]]; then
        echo "refusing companions-only: release kernel $KREL != running kernel $RUNNING_KREL" >&2
        echo "run a full self-update or set RELEASE_TAG to the matching release" >&2
        exit 1
    fi
fi

echo "backing up current state to $BK"
OLD_KREL=$(uname -r)
if [[ $COMPANIONS_ONLY != 1 ]]; then
    if [[ ! -f $BK/boot_b.old.img ]]; then
        dd if="$ROOTFS_BOOT" of="$BK/boot_b.old.img" bs=4M iflag=direct status=none
    fi
    if [[ -f /boot/Image ]]; then cp -a /boot/Image "$BK/Image.old"; fi
    if [[ -f /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb ]]; then
        cp -a /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb "$BK/sm8750-lenovo-y900-acm.dtb.old"
    fi
    if [[ ! -f $BK/modules-old.tar.gz && -d /usr/lib/modules/$OLD_KREL ]]; then
        tar -czf "$BK/modules-old.tar.gz" -C / "usr/lib/modules/$OLD_KREL" || true
    fi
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
    for p in "${old_users[@]}"; do
        if [[ -e /$p ]]; then existing+=("$p"); fi
    done
    if ((${#existing[@]})); then
        tar -czf "$BK/userspace-old.tar.gz" -C / "${existing[@]}" 2>/dev/null || true
    else
        : > "$BK/userspace-old.tar.gz"
    fi
fi
if [[ ! -f $BK/companions-old.tar.gz ]]; then
    old_companions=(usr/local/libexec/y900-npu
        usr/local/lib/y900-npu
        usr/local/libexec/tb522fu-iris-activate
        usr/local/libexec/tb522fu-gaze-awake
        usr/local/libexec/y900-pm3-read-pon
        etc/systemd/system/tb522fu-aon-cam.service
        etc/systemd/system/y900-pm3-pon.service
        etc/udev/rules.d/70-tb522fu-aon-cam.rules
        etc/udev/rules.d/60-persistent-v4l.rules
        etc/udev/rules.d/90-y900-cam-icp.rules
        etc/modprobe.d/90-y900-cam-icp.conf
        usr/lib/firmware/qcom/sm8750/lenovo/tb522fu)
    existing=()
    for p in "${old_companions[@]}"; do
        if [[ -e /$p ]]; then existing+=("$p"); fi
    done
    # Globs must be expanded from /, not from $WORK (the current directory).
    for p in /etc/systemd/system/tb522fu-camera-*.service \
             /etc/systemd/system/tb522fu-iris-*.service \
             /var/lib/tb522fu/npu-*; do
        if [[ -e $p ]]; then existing+=("${p#/}"); fi
    done
    if ((${#existing[@]})); then
        tar -czf "$BK/companions-old.tar.gz" -C / "${existing[@]}" 2>/dev/null || true
    else
        : > "$BK/companions-old.tar.gz"
    fi
fi
( cd "$BK" && sha256sum boot_b.old.img Image.old sm8750-lenovo-y900-acm.dtb.old \
    modules-old.tar.gz userspace-old.tar.gz companions-old.tar.gz 2>/dev/null >SHA256SUMS.backup || true )

if [[ $COMPANIONS_ONLY != 1 ]]; then
    echo "installing modules (kernel release $KREL), DTB and Image"
    # Never restore archive uid/gid (old assets may be owned by uid 1001), and
    # never let directory entries overwrite /, /usr or /etc metadata.
    tar --no-same-owner --no-overwrite-dir -xzf modules.tar.gz -C /
    # Route D static DT no longer uses the dynamic overlay; remove a stale
    # module left by an earlier release so it cannot be auto-loaded.
    rm -f "/usr/lib/modules/$KREL/extra/cam_ovl.ko" \
        "/lib/modules/$KREL/extra/cam_ovl.ko"
    depmod -a "$KREL"
    install -d -m 755 /boot/dtbs/qcom
    install -m 644 sm8750-lenovo-y900-acm.dtb /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb
    install -m 644 Image /boot/Image
fi

echo "installing userspace stylus/ath12k/memory templates"
install_userspace_archive() {
    local archive=$1 root=${2:-} stage rel dst mode
    stage=$(mktemp -d "${TMP:-/tmp}/y900-userspace.XXXXXX")
    if ! tar --no-same-owner --no-overwrite-dir -xzf "$archive" -C "$stage"; then
        rm -rf "$stage"
        return 1
    fi
    if find "$stage" -mindepth 1 ! -type d ! -type f -print -quit | grep -q .; then
        echo "refusing userspace archive with non-regular entries" >&2
        rm -rf "$stage"
        return 1
    fi
    while IFS= read -r -d '' rel; do
        rel=${rel#./}
        case "$rel" in
            /*|..|../*|*/..|*/../*)
                echo "refusing unsafe userspace path: $rel" >&2
                rm -rf "$stage"
                return 1
                ;;
        esac
        dst="${root}/${rel}"
        if [[ -f $dst ]] && cmp -s -- "$stage/$rel" "$dst"; then
            continue
        fi
        mode=$(stat -c '%a' -- "$stage/$rel")
        install -Dm "$mode" -- "$stage/$rel" "$dst"
    done < <(cd "$stage" && find . -type f -print0)
    rm -rf "$stage"
}
install_userspace_archive "$userspace_asset"
for f in /etc/modprobe.d/90-y900-ath12k.conf \
    /etc/udev/rules.d/90-tb522fu-stylus-notify.rules \
    /etc/sysctl.d/90-y900-zram.conf /etc/systemd/system/zram-swap.service; do
    if [[ -e $f ]]; then chmod 644 "$f"; fi
done
for f in /usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable \
    /usr/local/libexec/tb522fu-stylus-notify /usr/local/bin/pen-charge-status \
    /usr/local/libexec/y900-zram-setup /usr/local/libexec/droidloom-memory-pressure; do
    if [[ -e $f ]]; then chmod 755 "$f"; fi
done
echo "installing Route D camera ICP udev/modprobe/firmware"
if [[ -f 60-persistent-v4l.rules ]]; then
    install -Dm644 60-persistent-v4l.rules /etc/udev/rules.d/60-persistent-v4l.rules
fi
if [[ -f 90-y900-cam-icp.rules ]]; then
    install -Dm644 90-y900-cam-icp.rules /etc/udev/rules.d/90-y900-cam-icp.rules
fi
if [[ -f 90-y900-cam-icp.conf ]]; then
    install -Dm644 90-y900-cam-icp.conf /etc/modprobe.d/90-y900-cam-icp.conf
fi
if [[ -f y900-camera-icp-fw.tar.zst ]]; then
    command -v zstd >/dev/null || { echo "missing tool: zstd (needed for camera firmware)" >&2; exit 1; }
    fw_prefix="usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/CAMERA_ICP"
    if tar --zstd -tf y900-camera-icp-fw.tar.zst | awk -v p="$fw_prefix" '
        BEGIN { bad = 0 }
        {
            n = $0
            if (n == "usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/") next
            if (n !~ /^usr\/lib\/firmware\/qcom\/sm8750\/lenovo\/tb522fu\/CAMERA_ICP\.[A-Za-z0-9._-]+$/) bad = 1
        }
        END { if (bad) exit 1 }'; then
        tar --zstd --no-same-owner --no-overwrite-dir -xf y900-camera-icp-fw.tar.zst -C /
    else
        echo "refusing camera firmware archive with unexpected paths" >&2
        exit 1
    fi
fi
if [[ -f /usr/lib/modules/$KREL/extra/cam_ovl.ko || -f /lib/modules/$KREL/extra/cam_ovl.ko ]]; then
    rm -f "/usr/lib/modules/$KREL/extra/cam_ovl.ko" "/lib/modules/$KREL/extra/cam_ovl.ko"
    depmod -a "$KREL"
fi
rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
systemd-hwdb update >/dev/null 2>&1 || true
udevadm control --reload-rules >/dev/null 2>&1 || true
systemctl daemon-reload >/dev/null 2>&1 || true
systemctl enable zram-swap.service >/dev/null 2>&1 || true
if [[ $COMPANIONS_ONLY != 1 ]]; then
    systemctl try-restart droidloom-memory-pressure.service >/dev/null 2>&1 || true
fi

echo "installing kernel companions (NPU bundle, IRIS/camera/AON/PM3 helpers)"
install -d -m 755 /usr/local/libexec/y900-npu /usr/local/lib/y900-npu
install -m 755 activate /usr/local/libexec/y900-npu/activate
install -m 644 activate.template /usr/local/libexec/y900-npu/activate.template
install -m 755 install-npu-bundle.sh /usr/local/libexec/y900-npu/install-npu-bundle.sh
bash /usr/local/libexec/y900-npu/install-npu-bundle.sh --release "$KREL" --dir "$WORK"
tag=${KREL##*-tb522fu-}
[[ -n $tag && -x /usr/local/libexec/y900-npu/activate.$tag ]] || {
    echo "NPU activate dispatcher missing for kernel $KREL" >&2
    exit 1
}
install -m 755 activate-iris.sh /usr/local/libexec/tb522fu-iris-activate
# Keep package-owned scripts untouched when the release asset is identical.
install_if_changed() {
    local src=$1 dst=$2 mode=$3
    if [[ -f $dst ]] && cmp -s -- "$src" "$dst"; then
        return 0
    fi
    install -m "$mode" "$src" "$dst"
}
install_if_changed tb522fu-gaze-awake /usr/local/libexec/tb522fu-gaze-awake 755
install_if_changed y900-pm3-read-pon /usr/local/libexec/y900-pm3-read-pon 755
install -d -m 755 /etc/systemd/system /etc/udev/rules.d
for f in tb522fu-aon-cam.service tb522fu-camera-loom10.service \
    tb522fu-iris-loom10.service y900-pm3-pon.service; do
    install_if_changed "$f" "/etc/systemd/system/$f" 644
done
install_if_changed 70-tb522fu-aon-cam.rules /etc/udev/rules.d/70-tb522fu-aon-cam.rules 644
systemctl daemon-reload
udevadm control --reload-rules >/dev/null 2>&1 || true
udevadm trigger --action=change --subsystem-match=misc --sysname-match=tb522fu-aon-cam >/dev/null 2>&1 || true
systemctl enable tb522fu-aon-cam.service tb522fu-camera-loom10.service \
    tb522fu-iris-loom10.service >/dev/null 2>&1 || {
    echo "warning: failed to enable camera/IRIS/AON services; check systemctl enable manually" >&2
}

if [[ $COMPANIONS_ONLY == 1 ]]; then
    printf 'release=%s\nrepo=%s\nkernel_release=%s\nuserspace_asset=%s\n' \
        "$release_tag" "$REPO" "$KREL" "$userspace_asset" \
        | tee "$BK/INSTALLED.companions"
    echo
    echo "COMPANIONS STAGED AND VERIFIED"
    echo "release: $REPO $release_tag"
    echo "kernel release: $KREL"
    echo "NPU dispatcher: /usr/local/libexec/y900-npu/activate.$tag"
    echo "backup: $BK"
    echo "After a reboot verify: tb522fu-camera-loom10.service, tb522fu-iris-loom10.service, tb522fu-aon-cam.service,"
    echo "  /usr/local/libexec/y900-npu/activate.$tag verify, tb522fu camera/IRIS/AON services."
    exit 0
fi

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
echo "  systemctl status tb522fu-camera-loom10.service tb522fu-iris-loom10.service tb522fu-aon-cam.service --no-pager"
echo "  /usr/local/libexec/y900-npu/activate.${KREL##*-tb522fu-} verify"
echo "after boot, confirm RAM-scaled adaptive zram (8/12/16GB), memory-pressure, stylus UPower and hall/CPS IRQs."
if [[ $REBOOT == 1 ]]; then
    echo "rebooting..."
    sync
    systemctl reboot
fi
