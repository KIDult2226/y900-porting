#!/bin/bash
# Board-side switching stability smoke test for all three cameras over IFE980 FD.
# Runs front -> rear main -> rear sub -> front sequentially with fresh processes,
# so each step verifies sensor/CSID/VFE release and re-acquisition.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
if [ -z "${TOOL_LOCAL:-}" ]; then
    if [ -x /usr/bin/ife980-fd-3a ]; then
        TOOL_LOCAL=/usr/bin/ife980-fd-3a
    else
        TOOL_LOCAL="$HERE/ife980_fd_3a"
    fi
fi
RUNNER=${RUN_FD_CALIB:-$HERE/run_fd_calib.sh}
OUT_ROOT=${OUT_ROOT:-/tmp/fd-multicam-smoke}
FRAMES=${FRAMES:-20}
export TOOL_LOCAL

rm -rf "$OUT_ROOT"
mkdir -p "$OUT_ROOT"
overall=0

run_one() {
    local tag=$1 sensor=$2 extra=$3
    local out="$OUT_ROOT/$tag-$sensor"
    local log="$OUT_ROOT/$tag-$sensor.log"
    echo "== [$tag] $sensor =="
    # shellcheck disable=SC2086
    if ! env OUT="$out" FRAMES="$FRAMES" $extra timeout 30 bash "$RUNNER" "$sensor" >"$log" 2>&1; then
        echo "FAIL $tag $sensor rc=$? (see $log)"
        tail -20 "$log" || true
        overall=1
        return
    fi
    if ! grep -q 'FINAL .*saved_final=1' "$log"; then
        echo "FAIL $tag $sensor: no saved_final=1"
        tail -20 "$log" || true
        overall=1
        return
    fi
    local nv="$out/${sensor}.nv12"
    if [ ! -s "$nv" ]; then
        echo "FAIL $tag $sensor: missing $nv"
        overall=1
        return
    fi
    local size
    size=$(stat -c %s "$nv")
    local stats
    stats=$(grep 'FINAL ' "$log" | tail -1)
    local med="$out/media-after-cleanup.txt"
    if [ ! -s "$med" ]; then
        echo "FAIL $tag $sensor: missing $med"
        overall=1
        return
    fi
    if grep -qE '\[ENABLED\]' "$med"; then
        echo "FAIL $tag $sensor: dynamic media links left enabled:"
        grep -E '\[ENABLED\]' "$med" | head -10
        overall=1
        return
    fi
    echo "PASS $tag $sensor size=$size $stats (links clean)"
}

run_one front1 sc820acs ""
run_one rear_main ov13b10 "AF=1 Y_TARGET=2000 CONTRAST=1.0 ABF=16"
run_one rear_sub ov02b10 "Y_TARGET=2000 CONTRAST=1.0 ABF=16"
run_one front2 sc820acs ""

echo "== services =="
for s in braun y900-camera-broker tb522fu-camera-loom10; do
    printf '%s=%s\n' "$s" "$(systemctl is-active "$s" 2>/dev/null)"
done
echo "== result: $([ "$overall" = 0 ] && echo PASS || echo FAIL) (logs under $OUT_ROOT) =="
exit "$overall"
