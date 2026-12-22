#!/usr/bin/env bash
# Toggle the focused tiled column between full working width and niri's
# remembered width. Ordinary tiled columns use niri's native column-state
# toggle in one atomic action; width resolution, gaps, remembered width,
# near-full tolerance and maximized state stay in niri.
set -u

state=$(niri msg --json focused-window 2>/dev/null) || exit $?
[[ -n $state && $state != null ]] || exit 0
out=$(niri msg --json focused-output 2>/dev/null) || exit $?

read -r id is_floating tile_w tile_h out_w out_h < <(
    python3 -c '
import json, sys
w = json.loads(sys.argv[1]) or {}
o = json.loads(sys.argv[2]) or {}
layout = w.get("layout") or {}
logical = o.get("logical") or {}
tile_size = layout.get("tile_size") or [0, 0]
print(w.get("id", 0), int(bool(w.get("is_floating"))),
      tile_size[0], tile_size[1], logical.get("width", 0), logical.get("height", 0))
' "$state" "$out"
)
[[ -n ${id-} ]] || exit 0

# Floating windows keep the original behavior: ordinary floating windows are
# untouched (maximize-column is a no-op), while a floating window covering the
# output within niri's 20 px tolerance is resized to half width.
if (( is_floating )); then
    if python3 -c 'import sys; tile, out = map(float, sys.argv[1:]); raise SystemExit(0 if tile >= out - 20 else 1)' "$tile_w" "$out_w"; then
        niri msg action set-window-width --id "$id" "50%"
    else
        niri msg action maximize-column
    fi
    exit $?
fi

# Real fullscreen stays fullscreen; only its underlying column becomes half
# width, so leaving fullscreen later restores half width like the original
# script.
if python3 -c 'import sys; tw, th, ow, oh = map(float, sys.argv[1:]); raise SystemExit(0 if tw >= ow - 1 and th >= oh - 1 else 1)' "$tile_w" "$tile_h" "$out_w" "$out_h"; then
    niri msg action set-window-width --id "$id" "50%"
    exit $?
fi

# Ordinary tiled column: one native niri action handles normal/custom full
# width, remembered-width restore, near-full fixed columns and titlebar/CSD
# shared maximized state atomically.
niri msg action maximize-column
exit $?
