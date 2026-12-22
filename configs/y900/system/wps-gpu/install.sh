#!/bin/bash
# Install/refresh the Y900 WPS Skia GPU compatibility wrapper.
# Run as root on the tablet. Requires bubblewrap and wps-office-cn.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)

if (( EUID != 0 )); then
  echo "run as root: sudo $0" >&2
  exit 1
fi

for cmd in bwrap python3; do
  command -v "$cmd" >/dev/null 2>&1 || { echo "missing $cmd" >&2; exit 1; }
done

if ! pacman -Q wps-office-cn >/dev/null 2>&1; then
  echo "warning: wps-office-cn is not installed yet; the hook will apply on install" >&2
fi

install -Dm755 "$here/apply.py" /usr/local/share/wps-gpu-apply/apply.py
install -Dm644 "$here/wps-gpu.hook" /etc/pacman.d/hooks/wps-gpu.hook
python3 /usr/local/share/wps-gpu-apply/apply.py
