#!/usr/bin/bash
# Restore the user-level StockDAX files captured by deploy-stockdax.sh.
set -euo pipefail
umask 077
backup=${1:?usage: rollback-stockdax.sh /path/to/backup-dir}
[[ -d "$backup" ]] || { echo "backup directory not found: $backup" >&2; exit 2; }
root=$HOME/.local/lib/y900-stockdax
unit_dir=$HOME/.config/systemd/user
bin_dir=$HOME/.local/bin
if command -v systemctl >/dev/null 2>&1; then
    systemctl --user disable --now y900-stockdax.service >/dev/null 2>&1 || true
fi
rm -f "$unit_dir/y900-stockdax.service" "$bin_dir/y900-stockdax-switch"
rm -rf "$root"
if [[ -d "$backup/lib" ]]; then cp -a "$backup/lib" "$root"; fi
if [[ -f "$backup/y900-stockdax.service" ]]; then install -m644 "$backup/y900-stockdax.service" "$unit_dir/y900-stockdax.service"; fi
if [[ -f "$backup/y900-stockdax-switch" ]]; then install -m755 "$backup/y900-stockdax-switch" "$bin_dir/y900-stockdax-switch"; fi
if command -v systemctl >/dev/null 2>&1; then
    systemctl --user daemon-reload >/dev/null 2>&1 || true
fi
echo "STOCKDAX_ROLLED_BACK backup=$backup"
echo "y900-studio2 was not modified; re-enable it manually if needed."
