#!/usr/bin/env bash
# Install public Y900/TB522FU support assets from a downloaded release directory.
# No compilation on the tablet; packages are prebuilt aarch64 pacman archives.
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: sudo ./install-y900-public-support.sh [options]
  --assets-dir DIR   directory containing release assets (default: script dir)
  --enable-services  enable systemd services after installing packages/firmware
  --dry-run          print what would be installed; do not modify the system
  -h|--help          show this help

Assets expected (any subset may be present):
  *.pkg.tar.zst (prebuilt pacman packages)
  y900-cdsp-firmware.tar.zst, y900-audio-firmware.tar.zst, y900-npu-runtime.tar.zst
  tb522fu-camera-loom10.service
  SHA256SUMS
Scope: Lenovo Y900 13 (TB522FU, SM8750) only. Verify SHA256SUMS first if present.
EOF
}

assets_dir=
enable_services=0
dry_run=0
need_arg() { [[ $# -ge 2 && -n ${2-} ]] || { echo "missing value for $1" >&2; usage >&2; exit 2; }; }
while (($#)); do
  case $1 in
    --assets-dir) need_arg "$@"; assets_dir=$2; shift 2 ;;
    --enable-services) enable_services=1; shift ;;
    --dry-run) dry_run=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "unknown option: $1" >&2; usage >&2; exit 2 ;;
  esac
done

if [[ -z $assets_dir ]]; then
  assets_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
else
  assets_dir=$(CDPATH= cd -- "$assets_dir" && pwd)
fi

[[ $(uname -m) == aarch64 ]] || { echo "this release is aarch64 only" >&2; exit 2; }
if [[ -r /etc/tb522fu/board ]] && [[ $(tr -d '\n' < /etc/tb522fu/board) != lenovo-tb522fu ]]; then
  echo "board mismatch: expected lenovo-tb522fu" >&2; exit 2
fi
if (( ! dry_run )) && (( EUID != 0 )); then
  echo "run as root (sudo)" >&2; exit 1
fi

run() {
  if (( dry_run )); then printf '[dry-run]'; printf ' %q' "$@"; echo; else "$@"; fi
}

echo "== assets dir: $assets_dir =="
if [[ -f $assets_dir/SHA256SUMS ]]; then
  echo "== verify downloaded files against SHA256SUMS =="
  if (( dry_run )); then
    echo "[dry-run] sha256sum --ignore-missing -c SHA256SUMS"
  else
    (cd "$assets_dir" && sha256sum --ignore-missing -c SHA256SUMS)
  fi
fi

extract_fw() {
  local f=$1
  [[ -f $assets_dir/$f ]] || { echo "absent (skip): $f"; return 0; }
  echo "== extract $f -> / =="
  run tar --no-same-owner --no-overwrite-dir --zstd -xf "$assets_dir/$f" -C /
}

extract_fw y900-audio-firmware.tar.zst
extract_fw y900-cdsp-firmware.tar.zst
extract_fw y900-npu-runtime.tar.zst

if [[ -f $assets_dir/tb522fu-camera-loom10.service ]]; then
  echo "== install fixed camera service unit =="
  run install -Dm644 "$assets_dir/tb522fu-camera-loom10.service" \
    /etc/systemd/system/tb522fu-camera-loom10.service
fi

shopt -s nullglob
pkgs=("$assets_dir"/*.pkg.tar.zst)
if ((${#pkgs[@]})); then
  echo "== install ${#pkgs[@]} prebuilt pacman package(s) =="
  if (( dry_run )); then
    printf '[dry-run] pacman -U --noconfirm --needed'; printf ' %q' "${pkgs[@]}"; echo
  else
    if ! pacman -U --noconfirm --needed "${pkgs[@]}"; then
      echo "pacman -U failed. If it is an 'exists in filesystem' migration error, use:" >&2
      echo "  sudo python3 $assets_dir/safe_pacman_install.py <package-file>" >&2
      exit 1
    fi
  fi
else
  echo "no .pkg.tar.zst in $assets_dir"
fi

if (( enable_services )); then
  echo "== enable systemd units =="
  run systemctl daemon-reload
  for u in zram-swap.service tb522fu-camera-loom10.service \
           tb522fu-iris-loom10.service tb522fu-aon-cam.service \
           y900-camera-broker.service y900-bypass-bar.socket \
           power-profiles-daemon.service; do
    if [[ -f /usr/lib/systemd/system/$u || -f /etc/systemd/system/$u ]]; then
      run systemctl enable "$u" || true
    fi
  done
  run systemctl enable --now y900-bypass-bar.socket || true
  run systemctl try-restart power-profiles-daemon.service || true
fi

cat <<'EOF'
Done. Next (as the desktop user, not root):
  ./configs/y900/ambient/install.sh --enable    # from y900-porting repo checkout
  systemctl --user daemon-reload
  systemctl --user enable --now tb522fu-ambient.service  # after graphical login
Notes:
  - Reboot is needed for new kernel modules/DTB after a kernel release update.
  - NPU activation still requires the matching kernel NPU bundle and
    /usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/cdsp* (installed above).
  - Manual charge bypass: sudo y900-charge on connected / off. Auto full-charge
    hold is intentionally removed; firmware PPS root cause remains pending.
  - Gaze/HWKM is optional third-party; password login works without it.
EOF
