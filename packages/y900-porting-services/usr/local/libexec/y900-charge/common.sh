#!/usr/bin/env bash
# Shared configuration, state and ownership helpers for y900-charge.
#
# Reuses the already validated R/bypass-power scripts:
#   y900-bypass      - read-only GET preflight + guarded inhibit write
#   release-owned.sh - token-gated write of "auto" and readback
# This file only adds ownership/state bookkeeping and bounded timer wiring.

COMMON_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

STATE_DIR=${Y900_CHARGE_STATE_DIR:-/run/y900-charge}
BEHAVIOUR=${BYPASS_BEHAVIOUR:-/sys/bus/auxiliary/devices/pmic_glink.power-supply.0/lenovo_charge_behaviour}
PROBE=${BYPASS_PROBE:-/sys/bus/auxiliary/devices/pmic_glink.power-supply.0/lenovo_probe}
USB_IDENTITY=$(dirname -- "$BEHAVIOUR")/lenovo_usb_identity
BAT=${BAT:-/sys/class/power_supply/qcom-battmgr-bat}
USB=${USB:-/sys/class/power_supply/qcom-battmgr-usb}
TYPEC=${Y900_CHARGE_TYPEC:-/sys/class/typec/port0}
PARTNER=$TYPEC-partner
UCSI=${Y900_CHARGE_UCSI:-/sys/class/power_supply/ucsi-source-psy-pmic_glink.ucsi.01}
USB_DEVICE='sys-class-power_supply-qcom\x2dbattmgr\x2dusb.device'
TIMEOUT=${BYPASS_TIMEOUT:-5}
ALLOW_NONROOT=${Y900_CHARGE_ALLOW_NONROOT:-0}
Y900_BYPASS=${Y900_CHARGE_Y900_BYPASS:-$COMMON_DIR/y900-bypass}
RELEASE_HELPER=${Y900_CHARGE_RELEASE_HELPER:-$COMMON_DIR/release-owned.sh}
SYSTEMD_RUN=${Y900_CHARGE_SYSTEMD_RUN:-systemd-run}
SYSTEMCTL=${Y900_CHARGE_SYSTEMCTL:-systemctl}
RELEASE_LOG=${Y900_CHARGE_RELEASE_LOG:-$STATE_DIR/release.log}

MIN_SEC=${Y900_CHARGE_MIN_SEC:-5}
MAX_SEC=${Y900_CHARGE_MAX_SEC:-900}
MIN_SOC=${Y900_CHARGE_MIN_SOC:-20}
MAX_TEMP=${Y900_CHARGE_MAX_TEMP_DC:-430}
MAX_HOLD_UA=${Y900_CHARGE_HOLD_LIMIT_UA:-150000}
MAX_HOLD_DISCHARGE_UA=${Y900_CHARGE_DISCHARGE_LIMIT_UA:-300000}
POLL_SEC=${Y900_CHARGE_POLL_SEC:-1}
# PPS full-charge renegotiation can recreate the Type-C partner and USB
# power-supply devices for 1-2 s.  The monitor keeps the hold across that
# transient and releases only after a continuous outage of this many seconds.
OFFLINE_GRACE_SEC=${Y900_CHARGE_OFFLINE_GRACE_SEC:-5}

if [[ $ALLOW_NONROOT == 1 ]]; then
    export BYPASS_ALLOW_NONROOT=${BYPASS_ALLOW_NONROOT:-1}
fi

log() { printf '%s y900-charge[%s]: %s\n' "$(date -Is)" "$$" "$*" >&2; }
die() { log "ERROR: $*"; exit 1; }

require_root() {
    [[ $ALLOW_NONROOT == 1 || $(id -u) == 0 ]] ||
        die 'run as root (the private charge attribute and systemd are root-only)'
}

bounded() { timeout -k 2 "$TIMEOUT" "$@"; }
read_attr() { bounded cat "$1" 2>/dev/null || echo '?'; }
is_int() { [[ ${1:-} =~ ^-?[0-9]+$ ]]; }

# /proc/uptime and CLOCK_BOOTTIME share an epoch, including time suspended.
# The absolute cutoff travels through the systemd instance, not its environment.
read_clock() {
    local up rest
    read -r up rest < /proc/uptime || return 1
    ticks=$((10#${up/./}))
}

start_pending() {
    [[ $1 =~ ^[1-9][0-9]{0,14}$ ]] && read_clock && (( ticks < $1 && $1 - ticks <= 250 ))
}

# Limit the last wait of a short request to the original hold deadline.
hold_sleep() {
    local interval=$1 end=$2 remaining limit fraction=${1#*.}00
    if (( !end )); then
        sleep "$interval"
        return
    fi
    read_clock || return 1
    remaining=$((end - ticks))
    (( remaining > 0 )) || return 1
    if [[ $interval != *.* ]]; then fraction=00; fi
    if (( remaining <= 10#${interval%%.*} * 100 + 10#${fraction:0:2} )); then
        printf -v limit '%d.%02d' "$((remaining / 100))" "$((remaining % 100))"
        sleep "$limit"
        return 1
    fi
    sleep "$interval"
}

# The device invocation changes on an offline -> online transition, not on
# routine power_supply change events. Inactive units can retain the old ID.
power_cycle() {
    local props k v state= cycle=
    props=$(bounded "$SYSTEMCTL" show -p ActiveState,InvocationID "$USB_DEVICE") || return 1
    while IFS='=' read -r k v; do
        case $k in
            ActiveState) state=$v ;;
            InvocationID) cycle=$v ;;
        esac
    done <<< "$props"
    [[ $state == active && $cycle =~ ^[0-9a-f]{32}$ ]] || return 1
    printf '%s' "$cycle"
}

offline_grace_ticks() {
    [[ $OFFLINE_GRACE_SEC =~ ^[1-9][0-9]*$ ]] || return 1
    printf '%d' "$((OFFLINE_GRACE_SEC * 100))"
}

same_inode() { # path1 path2
    local a b
    a=$(stat -Lc '%d:%i' -- "$1" 2>/dev/null) || return 1
    b=$(stat -Lc '%d:%i' -- "$2" 2>/dev/null) || return 1
    [[ $a == "$b" ]]
}

# FD 7 pins the original partner. Even if both power supplies remain
# online across a rapid replug, the new partner is a different object.
same_charger() {
    local need_ucsi=1
    same_inode "$PARTNER" /proc/self/fd/7 || return 1
    [[ $(<"$TYPEC/power_role") == *'[sink]'* ]] || return 1
    if load_adapter_raw && [[ $ADAPTER_RAW != 6 && $ADAPTER_RAW != 7 && $ADAPTER_RAW != 8 ]]; then
        # Raw non-PD charger classes (DCP/CDP/BrickID/HVDCP/QC/unknown) may
        # keep UCSI offline even while the USB power supply is online.
        need_ucsi=0
        [[ $(read_attr "$USB/online") == 1 ]] || return 1
    fi
    if (( need_ucsi )); then
        [[ $(read_attr "$UCSI/online") =~ ^[12]$ ]] || return 1
    fi
    [[ -n ${Y900_CHARGE_POWER_ID:-} && $(power_cycle) == "$Y900_CHARGE_POWER_ID" ]] || return 1
    same_inode "$PARTNER" /proc/self/fd/7
}

# Raw Lenovo adapter type (USB property 7) when the current driver exposes
# lenovo_usb_identity.  Read it live so a renegotiation or reclassification
# during a hold is noticed on the next tick.
load_adapter_raw() {
    local line
    line=$(read_attr "$USB_IDENTITY")
    [[ $line =~ adapter7=([0-9]+)[[:space:]]+real11=([0-9]+) ]] || return 1
    if [[ ${BASH_REMATCH[1]} != 0 ]]; then
        ADAPTER_RAW=${BASH_REMATCH[1]}
    else
        ADAPTER_RAW=${BASH_REMATCH[2]}
    fi
}

# Only a charger the firmware identifies as a dedicated source and that
# shows real power headroom may be bypassed.  Raw classes: 2 DCP, 3 CDP,
# 6 PD, 7 PD_DRP, 8 PD_PPS, 9 BrickID, 128..130 HVDCP/QC2/3/3.5.  PD/PPS
# keep the measured high-voltage rule so a fallback to 5 V ends the hold.
# Unknown (0) and Type-C (5) need a higher capability floor; SDP (1) and
# ACA (4) are rejected.  Without the identity attribute keep the same
# verified PD high-voltage rule.
adapter_allowed() { # vbus_uV current_uA input_limit_uA
    local v=$1 cur=$2 lim=$3 raw
    is_int "$v" && is_int "$cur" || return 1
    (( v > 0 && cur >= 0 )) || return 1
    if load_adapter_raw; then
        raw=$ADAPTER_RAW
        is_int "$lim" && (( lim > 0 )) || return 1
        case $raw in
            6|7|8)
                (( v >= 7000000 && lim >= 1000000 && v * lim >= 5000000000000 ))
                return ;;
            2|3|9|128|129|130)
                (( v >= 4500000 && lim >= 1000000 && v * lim >= 5000000000000 ))
                return ;;
            0|5)
                (( v >= 4500000 && lim >= 2000000 && v * lim >= 12000000000000 ))
                return ;;
            *)
                return 1 ;;
        esac
    fi
    [[ $(<"$TYPEC/power_operation_mode") == usb_power_delivery &&
       $(read_attr "$PARTNER/supports_usb_power_delivery") == yes ]] || return 1
    (( v >= 7000000 ))
}

charger_ready() {
    same_charger &&
        [[ $(read_attr "$USB/online") == 1 ]] &&
        adapter_allowed "$(read_attr "$USB/voltage_now")" \
            "$(read_attr "$USB/current_now")" \
            "$(read_attr "$USB/input_current_limit")"
}

bind_charger() {
    local ino
    [[ -d $PARTNER ]] && exec 7<"$PARTNER" || return 1
    ino=$(stat -Lc %i /proc/self/fd/7) || return 1
    # A queued request must still refer to the original power interval.
    # Only a direct CLI request may capture a fresh one here.
    if [[ -n ${1:-} ]]; then
        Y900_CHARGE_POWER_ID=${1#*-}
    else
        Y900_CHARGE_POWER_ID=$(power_cycle) || return 1
    fi
    export Y900_CHARGE_POWER_ID
    attachment=$ino-$Y900_CHARGE_POWER_ID
    [[ $attachment == "${1:-$attachment}" ]] && charger_ready
}

# The holder monitor may call this only during the offline grace window after
# a PPS renegotiation recreated the partner and USB power-supply devices.
# It keeps the same intent (the held property) but binds the new attachment;
# returns 0 once rebound; caller must still revalidate charger_ready for
# voltage/adapter eligibility before treating the supply as restored.
rebind_charger() {
    local ino cycle
    [[ -d $PARTNER ]] || return 1
    cycle=$(power_cycle) || return 1
    exec 7<&- || true
    exec 7<"$PARTNER" || return 1
    ino=$(stat -Lc %i /proc/self/fd/7) || return 1
    Y900_CHARGE_POWER_ID=$cycle
    export Y900_CHARGE_POWER_ID
    attachment=$ino-$Y900_CHARGE_POWER_ID
    return 0
}

validate_duration() {
    local s=${1:-}
    [[ $s == connected ]] && return 0
    [[ $s =~ ^[1-9][0-9]*$ ]] || return 1
    (( s >= MIN_SEC && s <= MAX_SEC )) || return 1
    return 0
}

state_init() {
    mkdir -p -- "$STATE_DIR" || die "cannot create $STATE_DIR"
    chmod 700 -- "$STATE_DIR" || die "cannot protect $STATE_DIR"
}

token_path() { printf '%s/hold-%s.token' "$STATE_DIR" "$1"; }
timer_unit_name() {
    local id=$1 suffix=${2:-}
    if [[ -n $suffix ]]; then
        printf 'y900-charge-expire-%s-%s' "$id" "$suffix"
    else
        printf 'y900-charge-expire-%s' "$id"
    fi
}

# Load the single owned-hold state file into ACTIVE_* variables.
# Returns 1 when absent or malformed; never interprets the file as shell.
load_active() {
    ACTIVE_ID=
    ACTIVE_UNIT=
    ACTIVE_PHASE=
    ACTIVE_DURATION=
    ACTIVE_STARTED=
    ACTIVE_DEADLINE=
    [[ -f "$STATE_DIR/active" ]] || return 1
    local k v
    while IFS='=' read -r k v; do
        case $k in
            id) ACTIVE_ID=$v ;;
            unit) ACTIVE_UNIT=$v ;;
            phase) ACTIVE_PHASE=$v ;;
            duration) ACTIVE_DURATION=$v ;;
            started) ACTIVE_STARTED=$v ;;
            deadline) ACTIVE_DEADLINE=$v ;;
        esac
    done < "$STATE_DIR/active"
    [[ $ACTIVE_ID =~ ^[0-9a-f]{32}$ ]] || return 1
    [[ -n $ACTIVE_UNIT && -n $ACTIVE_PHASE ]] || return 1
    return 0
}

write_active() { # id unit phase duration started deadline
    local id=$1 unit=$2 phase=$3 duration=$4 started=$5 deadline=$6
    local tmp="$STATE_DIR/.active.$$"
    (
        umask 077
        printf 'id=%s\nunit=%s\nphase=%s\nduration=%s\nstarted=%s\ndeadline=%s\n' \
            "$id" "$unit" "$phase" "$duration" "$started" "$deadline" > "$tmp"
        chmod 600 "$tmp"
        mv -f -- "$tmp" "$STATE_DIR/active"
    ) || { rm -f -- "$tmp"; return 1; }
}

cleanup_owned_state() { # id
    local id=$1
    if load_active && [[ $ACTIVE_ID == "$id" ]]; then
        rm -f -- "$STATE_DIR/active"
    fi
    rm -f -- "$(token_path "$id")"
}

# Arm an independent transient systemd timer. It invokes hold-release with
# the hold id; a timer left over from an old hold cannot match a newer id.
arm_expiry_timer() { # id seconds [suffix]
    local id=$1 secs=$2 suffix=${3:-} unit
    unit=$(timer_unit_name "$id" "$suffix")
    local -a args=(
        --unit="$unit"
        --collect
        --timer-property=AccuracySec=1s
        --on-active="${secs}s"
        /usr/bin/env
        "Y900_CHARGE_STATE_DIR=$STATE_DIR"
        "Y900_CHARGE_ALLOW_NONROOT=$ALLOW_NONROOT"
        "Y900_CHARGE_SYSTEMCTL=$SYSTEMCTL"
        "Y900_CHARGE_SYSTEMD_RUN=$SYSTEMD_RUN"
        "Y900_CHARGE_Y900_BYPASS=$Y900_BYPASS"
        "Y900_CHARGE_RELEASE_HELPER=$RELEASE_HELPER"
        "Y900_CHARGE_RELEASE_LOG=$RELEASE_LOG"
        "Y900_CHARGE_MIN_SEC=$MIN_SEC"
        "Y900_CHARGE_MAX_SEC=$MAX_SEC"
        "Y900_CHARGE_MIN_SOC=$MIN_SOC"
        "Y900_CHARGE_MAX_TEMP_DC=$MAX_TEMP"
        "Y900_CHARGE_HOLD_LIMIT_UA=$MAX_HOLD_UA"
        "Y900_CHARGE_DISCHARGE_LIMIT_UA=$MAX_HOLD_DISCHARGE_UA"
        "BYPASS_BEHAVIOUR=$BEHAVIOUR"
        "BYPASS_PROBE=$PROBE"
        "BYPASS_TIMEOUT=$TIMEOUT"
        "BYPASS_ALLOW_NONROOT=${BYPASS_ALLOW_NONROOT:-0}"
        "BAT=$BAT"
        "USB=$USB"
    )
    "$SYSTEMD_RUN" "${args[@]}" "$COMMON_DIR/hold-release" --id "$id"
}

disarm_expiry_timer() { # id [suffix]
    local id=$1 suffix=${2:-} unit
    unit=$(timer_unit_name "$id" "$suffix").timer
    bounded "$SYSTEMCTL" stop "$unit" >/dev/null 2>&1 || true
    bounded "$SYSTEMCTL" reset-failed "$unit" >/dev/null 2>&1 || true
}
