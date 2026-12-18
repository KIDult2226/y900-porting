#!/usr/bin/bash
# Install prebuilt StockDAX profile packs into the current user's home.
# Does not stop y900-studio2, start PipeWire, or change audio routes.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$(realpath "$0")")" && pwd)
pack=${1:-$here/../pack}
for n in landscape portrait game; do
    [[ -f "$pack/$n/stockdax.conf" && -f "$pack/$n/SHA256SUMS" ]] || {
        echo "missing profile pack: $pack/$n" >&2; exit 2; }
    (cd "$pack/$n" && sha256sum --strict -c SHA256SUMS >/dev/null)
done
root=$HOME/.local/lib/y900-stockdax
unit_dir=$HOME/.config/systemd/user
bin_dir=$HOME/.local/bin
state=${XDG_STATE_HOME:-$HOME/.local/state}/y900-stockdax
ts=$(date +%Y%m%d-%H%M%S)
backup=$state/backup-$ts
install -d -m700 "$backup"
[[ -e "$root" ]] && cp -a "$root" "$backup/lib"
[[ -e "$unit_dir/y900-stockdax.service" ]] && cp -a "$unit_dir/y900-stockdax.service" "$backup/"
[[ -e "$bin_dir/y900-stockdax-switch" ]] && cp -a "$bin_dir/y900-stockdax-switch" "$backup/"
install -d -m755 "$root" "$bin_dir" "$unit_dir"
for n in landscape portrait game; do
    rm -rf "$root/$n"
    cp -a "$pack/$n" "$root/$n"
done
ln -sfn landscape "$root/current"
install -m755 "$here/../pack/switch-stockdax-profile.sh" "$bin_dir/y900-stockdax-switch"
install -m644 "$here/../pack/y900-stockdax.service" "$unit_dir/y900-stockdax.service"
echo "STOCKDAX_STAGED backup=$backup"
echo "Files installed under $root; service not started; y900-studio2 untouched."
echo "Rollback: $here/rollback-stockdax.sh $backup"
