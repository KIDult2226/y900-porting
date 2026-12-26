#!/bin/sh
# Release only the hold exposed by the driver's private interface.
# Used by the independent watchdog / ExecStopPost; never loads or unloads
# a module.  The driver itself refuses to release a hold it does not own.
set -u

DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BEH=${BYPASS_BEHAVIOUR:-/sys/bus/auxiliary/devices/pmic_glink.power-supply.0/lenovo_charge_behaviour}
PROBE=${BYPASS_PROBE:-/sys/bus/auxiliary/devices/pmic_glink.power-supply.0/lenovo_probe}
T=${BYPASS_TIMEOUT:-5}
LOG=${BYPASS_RELEASE_LOG:-$DIR/release.log}
TOKEN=${BYPASS_RELEASE_TOKEN:-}

bounded() { timeout -k 2 "$T" "$@"; }
log() { printf '%s %s\n' "$(date -Is)" "$*" >>"$LOG"; }

if [ -z "$TOKEN" ] || [ ! -e "$TOKEN" ]; then
    log "no release token (${TOKEN:-unset}); refusing"
    exit 0
fi

mode=$(bounded cat "$BEH" 2>/dev/null) || mode='?'
probe=$(bounded cat "$PROBE" 2>/dev/null) || probe='?'

case $mode in
    *"[auto]"*)
        log "mode=${mode:-?}; nothing to release"
        exit 0
        ;;
    *"[inhibit-charge]"*) ;;
    *) log 'cannot read back the owned hold'; exit 1 ;;
esac

case $probe in
    "ack inhibit-charge input_suspend=0") ;;
    *)
        log "mode=${mode} probe=${probe:-?}; refusing release"
        exit 1
        ;;
esac

if ! bounded sh -c 'printf "%s\n" "$1" > "$2"' sh auto "$BEH"; then
    log "mode=${mode} release write failed"
    exit 1
fi

i=0
while [ "$i" -lt 20 ]; do
    now=$(bounded cat "$BEH" 2>/dev/null) || now='?'
    case $now in
        *"[auto]"*|auto)
            log "released: mode=${now}"
            exit 0
            ;;
    esac
    sleep 0.1
    i=$((i + 1))
done

log "release readback failed: ${now:-?}"
exit 1
