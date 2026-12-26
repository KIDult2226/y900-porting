#!/bin/bash
# Route one Y900 sensor through IFE980 FD PIX -> VFE video node, or tear the
# dynamic links down. Used by the experimental ife980-fd-hw provider.
# Usage: fd_route.sh up <sc820acs|ov13b10|ov02b10> | down
set -u
MEDIA=/dev/media0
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

if [ "${1:-}" = "down" ]; then
    disable_route_links
    exit 0
fi
# Change only the VFE PIX source-pad geometry while keeping the active route.
# Usage: fd_route.sh fmt <sensor> <width> <height>
if [ "${1:-}" = "fmt" ]; then
    if [ $# -lt 4 ]; then
        echo "usage: $0 fmt <sc820acs|ov13b10|ov02b10> <width> <height>" >&2
        exit 2
    fi
    case "$2" in
        ov13b10) VFE_PIX="msm_vfe0_pix" ;;
        sc820acs) VFE_PIX="msm_vfe1_pix" ;;
        ov02b10) VFE_PIX="msm_vfe2_pix" ;;
        *) echo "unknown sensor $2" >&2; exit 2 ;;
    esac
    mfmt "\"$VFE_PIX\":1[fmt:YUYV8_1_5X8/${3}x${4}]" || exit 1
    exit 0
fi
if [ "${1:-}" != "up" ] || [ -z "${2:-}" ]; then
    echo "usage: $0 up <sc820acs|ov13b10|ov02b10> | fmt <sensor> <w> <h> | down" >&2
    exit 2
fi
SENSOR=$2
case "$SENSOR" in
    ov13b10)
        ENT_PREFIX="ov13b10"; PHY="msm_csiphy2"; CSID="msm_csid0"
        VFE_PIX="msm_vfe0_pix"; VFE_VIDEO="msm_vfe0_video3"
        IN_W=4208; IN_H=3120; OUT_W=1402; OUT_H=1040
        ;;
    sc820acs)
        ENT_PREFIX="sc820acs"; PHY="msm_csiphy3"; CSID="msm_csid1"
        VFE_PIX="msm_vfe1_pix"; VFE_VIDEO="msm_vfe1_video3"
        IN_W=3264; IN_H=2448; OUT_W=1632; OUT_H=1224
        ;;
    ov02b10)
        ENT_PREFIX="ov02b10"; PHY="msm_csiphy5"; CSID="msm_csid2"
        VFE_PIX="msm_vfe2_pix"; VFE_VIDEO="msm_vfe2_video3"
        IN_W=1600; IN_H=1200; OUT_W=800; OUT_H=600
        ;;
    *)
        echo "unknown sensor $SENSOR" >&2
        exit 2
        ;;
esac
disable_route_links
mlink "\"$PHY\":1 -> \"$CSID\":0[1]"
mlink "\"$CSID\":5 -> \"$VFE_PIX\":0[1]"
SENSOR_ENT=$(media-ctl -d "$MEDIA" -p | sed -nE "s/^- entity [0-9]+: ($ENT_PREFIX [0-9]+-[0-9a-f]+).*/\1/p" | head -1)
if [ -n "$SENSOR_ENT" ]; then
    mfmt "\"$SENSOR_ENT\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
fi
mfmt "\"$PHY\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$PHY\":1[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$CSID\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$VFE_PIX\":0[fmt:SBGGR10_1X10/${IN_W}x${IN_H}]"
mfmt "\"$VFE_PIX\":1[fmt:YUYV8_1_5X8/${OUT_W}x${OUT_H}]"
VIDEO_DEV=$(for f in /sys/class/video4linux/video*/name; do
    [ "$(cat "$f" 2>/dev/null)" = "$VFE_VIDEO" ] && echo "/dev/$(basename "$(dirname "$f")")" && break
done)
if [ -z "${VIDEO_DEV:-}" ]; then
    echo "cannot find video node $VFE_VIDEO" >&2
    disable_route_links
    exit 1
fi
echo "$VIDEO_DEV"
