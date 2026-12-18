#!/usr/bin/bash
# Select one of the prebuilt StockDAX tuning/profile packs (landscape, portrait, game).
set -euo pipefail
root=${Y900_STOCKDAX_ROOT:-$HOME/.local/lib/y900-stockdax}
name=${1:?usage: switch-stockdax-profile.sh landscape|portrait|game}
case $name in landscape|portrait|game) ;; *) echo "unknown profile: $name" >&2; exit 2;; esac
src=$root/$name
[[ -f $src/SHA256SUMS && -f $src/stockdax.conf ]]
(cd "$src" && sha256sum --strict -c SHA256SUMS)
tmp=$root/.current.$$
ln -sfn "$name" "$tmp"
mv -Tf "$tmp" "$root/current"
if command -v systemctl >/dev/null 2>&1; then
    systemctl --user try-restart y900-stockdax.service 2>/dev/null || true
fi
echo "StockDAX profile selected: $name"
