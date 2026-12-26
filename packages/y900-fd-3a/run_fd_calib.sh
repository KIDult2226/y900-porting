#!/bin/bash
# Board-side route + 3A capture for Y900's three cameras through IFE980 FD.
# Usage: run_fd_calib.sh <sc820acs|ov13b10|ov02b10>
set -u
SENSOR=${1:-sc820acs}
OUT=${OUT:-/tmp/fd-calib-$SENSOR}

param_state() {
    cat "/sys/module/$1/parameters/$2" 2>/dev/null || true
}
# Modules may not be loaded yet on a fresh boot (their modprobe.d options are
# applied at load time); try loading before checking the opt-in values.
[ -e /sys/module/qcom_camss/parameters/ife980_fd ] || modprobe qcom_camss 2>/dev/null || true
case "$(param_state qcom_camss ife980_fd)" in
    Y|y|1) ;;
    *)
        echo "error: qcom_camss.ife980_fd is not enabled (current='$(param_state qcom_camss ife980_fd)')." >&2
        echo "The merged mainline keeps the experimental IFE980 FD frontend opt-in." >&2
        echo "Enable with /etc/modprobe.d/90-y900-camera-fd.conf (options qcom_camss ife980_fd=1) and reboot, or boot with qcom_camss.ife980_fd=1." >&2
        exit 1
        ;;
esac
if [ "$SENSOR" = "ov13b10" ]; then
    # Y900 rear-main is normally bound by tb522fu_rear_capture, which always
    # reports the stock SBGGR10 phase (the in-tree ov13b10 module is not
    # loaded). Only require ov13b10.y900_bggr when that driver is in use.
    [ -e /sys/module/tb522fu_rear_capture ] || modprobe tb522fu_rear_capture 2>/dev/null || true
    if [ ! -e /sys/module/tb522fu_rear_capture ]; then
        [ -e /sys/module/ov13b10/parameters/y900_bggr ] || modprobe ov13b10 2>/dev/null || true
        case "$(param_state ov13b10 y900_bggr)" in
            Y|y|1) ;;
            *)
                echo "error: neither tb522fu_rear_capture nor ov13b10.y900_bggr=1 is active (current='$(param_state ov13b10 y900_bggr)')." >&2
                echo "IFE980 FD expects the Y900 stock BGGR phase: add options ov13b10 y900_bggr=1 to /etc/modprobe.d/90-y900-camera-fd.conf and reboot." >&2
                exit 1
                ;;
        esac
    fi
fi
if [ -z "${TOOL:-}" ]; then
    TOOL=$(command -v ife980-fd-3a || true)
fi
if [ -z "${TOOL:-}" ] || [ ! -x "$TOOL" ]; then
    echo "ife980-fd-3a not found; install the y900-fd-3a package or set TOOL=/path/to/ife980-fd-3a" >&2
    exit 1
fi
MEDIA=/dev/media0
ROTATE_DEFAULT=0

case "$SENSOR" in
    ov13b10)
        # Y900's rear-main media entity is provided by tb522fu_rear_capture
        # (vendor TXD full-res mode only): 4208x3120 is the only mode it
        # enumerates. Asking for 2104x1560 leaves sensor/PHY mismatched and
        # makes STREAMON fail with EPIPE(-32).
        ENT_PREFIX="ov13b10"; PHY="msm_csiphy2"; CSID="msm_csid0"; CSID_IDX=0
        VFE_PIX="msm_vfe0_pix"; VFE_VIDEO="msm_vfe0_video3"
        IN_W=${IN_W:-4208}; IN_H=${IN_H:-3120}
        OUT_W=${OUT_W:-1402}; OUT_H=${OUT_H:-1040}
        ;;
    sc820acs)
        ENT_PREFIX="sc820acs"; PHY="msm_csiphy3"; CSID="msm_csid1"; CSID_IDX=1
        VFE_PIX="msm_vfe1_pix"; VFE_VIDEO="msm_vfe1_video3"
        IN_W=${IN_W:-3264}; IN_H=${IN_H:-2448}
        OUT_W=${OUT_W:-1632}; OUT_H=${OUT_H:-1224}
        ;;
    ov02b10)
        ENT_PREFIX="ov02b10"; PHY="msm_csiphy5"; CSID="msm_csid2"; CSID_IDX=2
        VFE_PIX="msm_vfe2_pix"; VFE_VIDEO="msm_vfe2_video3"
        IN_W=${IN_W:-1600}; IN_H=${IN_H:-1200}
        OUT_W=${OUT_W:-800}; OUT_H=${OUT_H:-600}
        # OV02B10 is mounted upside down (Braun config and uint YUYV previews).
        ROTATE_DEFAULT=180
        ;;
    *)
        echo "usage: $0 <sc820acs|ov13b10|ov02b10>" >&2
        exit 2
        ;;
esac

mkdir -p "$OUT"
TOOL_LOCAL=${TOOL_LOCAL:-$OUT/ife980_fd_3a}
[ -x "$TOOL_LOCAL" ] || TOOL_LOCAL="$TOOL"
[ -x "$TOOL_LOCAL" ] || { echo "missing tool $TOOL_LOCAL" >&2; exit 1; }

mlink() { media-ctl -d "$MEDIA" -l "$1" >/dev/null 2>&1 || true; }
mfmt()  { media-ctl -d "$MEDIA" --set-v4l2 "$1"; }

disable_route_links() {
    local phy csid vfe
    for phy in msm_csiphy2 msm_csiphy3 msm_csiphy5; do
        for csid in 0 1 2 3 4; do
            mlink "\"$phy\":1 -> \"msm_csid$csid\":0[0]"
        done
    done
    for csid in 0 1 2; do
        mlink "\"msm_csid$csid\":5 -> \"msm_vfe${csid}_pix\":0[0]"
        for vfe in 0 1 2 3 4; do
            mlink "\"msm_csid$csid\":1 -> \"msm_vfe${vfe}_rdi0\":0[0]"
        done
    done
}

cleanup_links() {
    # Restore the boot/default media graph: no CSIPHY->CSID or CSID->VFE links
    # left enabled (Braun re-enables its own route when it opens a camera).
    disable_route_links
}
trap cleanup_links EXIT

disable_route_links
mlink "\"$PHY\":1 -> \"$CSID\":0[1]"
mlink "\"$CSID\":5 -> \"$VFE_PIX\":0[1]"

SENSOR_ENT=$(media-ctl -d "$MEDIA" -p | sed -nE "s/^- entity [0-9]+: ($ENT_PREFIX [0-9]+-[0-9a-f]+).*/\1/p" | head -1)
if [ -z "$SENSOR_ENT" ]; then
    echo "warn: sensor $ENT_PREFIX not found in media graph" >&2
else
    mfmt "\"$SENSOR_ENT\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
fi
mfmt "\"$PHY\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$PHY\":1[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$CSID\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$VFE_PIX\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$VFE_PIX\":1[fmt:YUYV8_1_5X8/${OUT_W}x${OUT_H}]"
media-ctl -d "$MEDIA" -p > "$OUT/media-$SENSOR.txt"

VIDEO_DEV=$(for f in /sys/class/video4linux/video*/name; do
    [ "$(cat "$f" 2>/dev/null)" = "$VFE_VIDEO" ] && echo "/dev/$(basename "$(dirname "$f")")" && break
done)
if [ -z "${VIDEO_DEV:-}" ]; then
    echo "cannot find video node $VFE_VIDEO" >&2
    exit 1
fi

echo "=== $SENSOR route: $SENSOR_ENT -> $PHY -> $CSID -> $VFE_PIX -> $VFE_VIDEO ($VIDEO_DEV) in=${IN_W}x${IN_H} out=${OUT_W}x${OUT_H} ==="
if [ "${RUN_BASELINE:-0}" = "1" ]; then
    "$TOOL_LOCAL" --sensor "$SENSOR" --baseline --frames "${BASELINE_FRAMES:-20}" \
        --video "$VIDEO_DEV" --out-size "${OUT_W}x${OUT_H}" \
        --out "$OUT/baseline.nv12" > "$OUT/baseline.log" 2>&1
    echo "baseline_rc=$?"
    tail -4 "$OUT/baseline.log"
fi

EXTRA=()
[ -n "${FOCUS_POS:-}" ] && EXTRA+=(--focus-pos "$FOCUS_POS")
[ -n "${Y_TARGET:-}" ] && EXTRA+=(--y-target "$Y_TARGET")
[ "${NO_LSC:-0}" = "1" ] && EXTRA+=(--no-lsc)
[ "${NO_AWB:-0}" = "1" ] && EXTRA+=(--no-awb)
[ "${NO_AE:-0}" = "1" ] && EXTRA+=(--no-ae)
[ "${NO_CALIB:-0}" = "1" ] && EXTRA+=(--no-calib)
[ -n "${MAX_EXP_MS:-}" ] && EXTRA+=(--max-exp-ms "$MAX_EXP_MS")
[ -n "${LIFT:-}" ] && EXTRA+=(--lift "$LIFT")
[ -n "${CONTRAST:-}" ] && EXTRA+=(--contrast "$CONTRAST")
[ -n "${ABF:-}" ] && EXTRA+=(--abf "$ABF")
[ -n "${ROTATE:-$ROTATE_DEFAULT}" ] && EXTRA+=(--rotate "${ROTATE:-$ROTATE_DEFAULT}")
[ "${AF:-0}" = "1" ] && EXTRA+=(--af)
NFRAMES=${FRAMES:-90}
if [ "${AF:-0}" = "1" ] && [ -z "${FRAMES:-}" ]; then
    NFRAMES=130   # settle(12) + coarse(13x3) + fine(11x3) + AE reconverge
fi

"$TOOL_LOCAL" --sensor "$SENSOR" --frames "$NFRAMES" \
    --video "$VIDEO_DEV" --out-size "${OUT_W}x${OUT_H}" \
    --out "$OUT/$SENSOR.nv12" --snapshots "$OUT/snap" \
    "${EXTRA[@]}" > "$OUT/run.log" 2>&1
RC=$?
echo "calibrated_rc=$RC"
cat "$OUT/run.log"
cleanup_links
media-ctl -d "$MEDIA" -p > "$OUT/media-after-cleanup.txt" 2>/dev/null || true
ls -l "$OUT"
exit "$RC"
