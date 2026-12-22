#!/bin/bash
# Install Y900 ambient brightness at user level.
# This script never writes brightness, starts the daemon, or enables dimming
# unless --enable is explicitly passed (and even then it only enables the
# unit for future graphical sessions, it does not start it).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
enable=0
systemctl_ok=1

for arg in "$@"; do
  case "$arg" in
    --enable) enable=1 ;;
    --no-systemctl) systemctl_ok=0 ;;
    -h|--help)
      cat <<'EOF'
Usage: ./install.sh [--enable] [--no-systemctl]
  --enable         enable tb522fu-ambient.service for future graphical
                   sessions (does not start the service)
  --no-systemctl   only copy files; skip systemctl --user daemon-reload/enable
EOF
      exit 0
      ;;
    *) echo "unknown option: $arg" >&2; exit 2 ;;
  esac
done

home=${HOME:?HOME must be set}
bindir=$home/.local/bin
libexec=$home/.local/libexec
config_home=${XDG_CONFIG_HOME:-$home/.config}
unitdir=$config_home/systemd/user
state_dir=$home/.local/state/y900-ambient

[[ -x /usr/bin/python3 ]] || { echo "/usr/bin/python3 not found" >&2; exit 1; }
if (( systemctl_ok )); then
  grep -qx board=lenovo-tb522fu /etc/y900-arch-root || exit 1
fi
/usr/bin/python3 -c 'import dbus; from gi.repository import GLib'
mkdir -p "$bindir" "$libexec" "$unitdir"

if [[ -e "$libexec/tb522fu-ambient" || -e "$unitdir/tb522fu-ambient.service" ]]; then
  mkdir -p "$state_dir"
  backup=$(mktemp -d "$state_dir/backup-XXXXXXXX")
  settings=$config_home/tb522fu-ambient/settings.json
  [[ ! -e "$settings" ]] || cp -a "$settings" "$backup/"
  [[ -e "$libexec/tb522fu-ambient" ]] && cp -a "$libexec/tb522fu-ambient" "$backup/"
  [[ -e "$unitdir/tb522fu-ambient.service" ]] && cp -a "$unitdir/tb522fu-ambient.service" "$backup/"
  echo "backup: $backup"
fi

install -m755 "$here/tb522fu-ambient" "$libexec/tb522fu-ambient"
ln -snf "$libexec/tb522fu-ambient" "$bindir/tb522fu-ambient"
install -m644 "$here/tb522fu-ambient.service" "$unitdir/tb522fu-ambient.service"

if [[ "$systemctl_ok" -eq 1 ]]; then
  systemctl --user daemon-reload
  if [[ "$enable" -eq 1 ]]; then
    systemctl --user enable tb522fu-ambient.service
    echo "enabled for future graphical sessions (not started)"
  fi
fi

cat <<EOF
installed:
  $libexec/tb522fu-ambient
  $bindir/tb522fu-ambient -> tb522fu-ambient
  $unitdir/tb522fu-ambient.service
use at the next graphical login or restart the user unit explicitly:
  systemctl --user restart tb522fu-ambient.service
  $bindir/tb522fu-ambient status
  $bindir/tb522fu-ambient configure --enabled on --interval 5 --curve soft
  $bindir/tb522fu-ambient pause
  $bindir/tb522fu-ambient resume
EOF
