#!/usr/bin/env bash
# Host-side integration for hold-run's PPS renegotiation grace and release.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
HOLD="$ROOT/usr/local/libexec/y900-charge/hold-run"
TMP=$(mktemp -d)
HOLD_PID=

cleanup() {
    if [[ -n ${HOLD_PID:-} ]] && kill -0 "$HOLD_PID" 2>/dev/null; then
        kill "$HOLD_PID" 2>/dev/null || true
        wait "$HOLD_PID" 2>/dev/null || true
    fi
    rm -rf "$TMP"
}
trap cleanup EXIT

mkdir -p "$TMP/typec" "$TMP/usb" "$TMP/ucsi" "$TMP/glink" "$TMP/bat" "$TMP/bin" "$TMP/state"
PARTNER="$TMP/typec-partner"
mkdir "$PARTNER"

printf 'source [sink]\n' > "$TMP/typec/power_role"
printf '1\n' > "$TMP/usb/online"
printf '9000000\n' > "$TMP/usb/voltage_now"
printf '1500000\n' > "$TMP/usb/current_now"
printf '5000000\n' > "$TMP/usb/input_current_limit"
printf '1\n' > "$TMP/ucsi/online"
printf 'adapter7=8 real11=8\n' > "$TMP/glink/lenovo_usb_identity"
printf 'auto [inhibit-charge]\n' > "$TMP/glink/lenovo_charge_behaviour"
printf 'ack inhibit-charge input_suspend=0\n' > "$TMP/glink/lenovo_probe"
printf '100\n' > "$TMP/bat/capacity"
printf '200\n' > "$TMP/bat/temp"
printf '0\n' > "$TMP/bat/current_now"
printf 'Full\n' > "$TMP/bat/status"
printf 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n' > "$TMP/cycle"

cat > "$TMP/bin/systemctl" <<'SH'
#!/bin/sh
if [ "$1" = show ] && printf '%s' "$*" | grep -q 'ActiveState,InvocationID'; then
    printf 'ActiveState=active\nInvocationID=%s\n' "$(cat "$FAKE_CYCLE")"
fi
exit 0
SH

cat > "$TMP/bin/y900-bypass" <<'SH'
#!/bin/sh
case "${1:-}" in
    probe)
        echo 'lenovo_charge_behaviour: auto [inhibit-charge] (rc=0)'
        echo 'lenovo_probe:           ack auto input_suspend=0'
        exit 0
        ;;
    acquire|reacquire)
        printf 'auto [inhibit-charge]\n' > "$BYPASS_BEHAVIOUR"
        printf 'ack inhibit-charge input_suspend=0\n' > "$BYPASS_PROBE"
        exit 0
        ;;
    observe)
        exit 0
        ;;
esac
exit 1
SH

cat > "$TMP/bin/release-owned" <<'SH'
#!/bin/sh
printf '[auto] inhibit-charge\n' > "$BYPASS_BEHAVIOUR"
printf 'ack auto input_suspend=0\n' > "$BYPASS_PROBE"
exit 0
SH
chmod 755 "$TMP/bin/systemctl" "$TMP/bin/y900-bypass" "$TMP/bin/release-owned"

export FAKE_CYCLE="$TMP/cycle"
export Y900_CHARGE_TYPEC="$TMP/typec"
export Y900_CHARGE_UCSI="$TMP/ucsi"
export USB="$TMP/usb"
export BAT="$TMP/bat"
export BYPASS_BEHAVIOUR="$TMP/glink/lenovo_charge_behaviour"
export BYPASS_PROBE="$TMP/glink/lenovo_probe"
export Y900_CHARGE_STATE_DIR="$TMP/state"
export Y900_CHARGE_ALLOW_NONROOT=1
export BYPASS_ALLOW_NONROOT=1
export Y900_CHARGE_Y900_BYPASS="$TMP/bin/y900-bypass"
export Y900_CHARGE_RELEASE_HELPER="$TMP/bin/release-owned"
export Y900_CHARGE_SYSTEMCTL="$TMP/bin/systemctl"
export Y900_CHARGE_RELEASE_LOG="$TMP/release.log"
export BYPASS_TIMEOUT=2
export Y900_CHARGE_POLL_SEC=0.2
# Use a shorter grace only for this host test; the default 5 s is checked
# by test_charge_renegotiation.sh.
export Y900_CHARGE_OFFLINE_GRACE_SEC=2

up=$(cut -d' ' -f1 /proc/uptime)
ticks=$((10#${up/./}))
cutoff=$((ticks + 230))
ino1=$(stat -Lc %i "$PARTNER")
cycle1=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
instance="connected-$ino1-$cycle1-$cutoff"

"$HOLD" "$instance" "y900-charge-hold@$instance.service" >"$TMP/hold.out" 2>&1 &
HOLD_PID=$!

# Wait until held state is published.
for _ in $(seq 1 50); do
    if [[ -f "$TMP/state/active" ]] && grep -q '^phase=held$' "$TMP/state/active"; then
        break
    fi
    if ! kill -0 "$HOLD_PID" 2>/dev/null; then
        cat "$TMP/hold.out" >&2
        echo 'FAIL: hold-run exited before held state' >&2
        exit 1
    fi
    sleep 0.1
done
grep -q '^phase=held$' "$TMP/state/active" || { cat "$TMP/hold.out" >&2; echo 'FAIL: no held state' >&2; exit 1; }

# PPS renegotiation: recreate partner + USB cycle, drop online briefly, and
# simulate firmware resetting charge_behaviour to [auto] during the transient.
printf '0\n' > "$TMP/usb/online"
printf '[auto] inhibit-charge\n' > "$TMP/glink/lenovo_charge_behaviour"
printf 'ack auto input_suspend=0\n' > "$TMP/glink/lenovo_probe"
mv "$PARTNER" "$TMP/partner-old"
mkdir "$PARTNER"
printf 'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\n' > "$TMP/cycle"
ino2=$(stat -Lc %i "$PARTNER")
[[ $ino2 != "$ino1" ]] || { echo 'FAIL: partner inode did not change' >&2; exit 1; }
sleep 0.8
printf '1\n' > "$TMP/usb/online"
printf '5700000\n' > "$TMP/usb/voltage_now"
sleep 0.5
printf '9000000\n' > "$TMP/usb/voltage_now"
sleep 1.5

if ! kill -0 "$HOLD_PID" 2>/dev/null; then
    cat "$TMP/hold.out" >&2
    echo 'FAIL: hold released during short PPS renegotiation' >&2
    exit 1
fi
grep -q '^phase=held$' "$TMP/state/active" || { cat "$TMP/hold.out" >&2; echo 'FAIL: held state lost after renegotiation' >&2; exit 1; }
grep -q 're-bound charger attachment' "$TMP/hold.out" || { cat "$TMP/hold.out" >&2; echo 'FAIL: hold did not rebind new attachment' >&2; exit 1; }
grep -q 're-asserted inhibit-charge' "$TMP/hold.out" || { cat "$TMP/hold.out" >&2; echo 'FAIL: hold did not re-assert inhibit-charge after firmware auto reset' >&2; exit 1; }
grep -q 'auto \[inhibit-charge\]' "$TMP/glink/lenovo_charge_behaviour" || { cat "$TMP/hold.out" >&2; echo 'FAIL: inhibit-charge not restored' >&2; exit 1; }

# Real unplug: continuous offline > grace must release and clean state.
printf '0\n' > "$TMP/usb/online"
for _ in $(seq 1 60); do
    if ! kill -0 "$HOLD_PID" 2>/dev/null; then break; fi
    sleep 0.1
done
if kill -0 "$HOLD_PID" 2>/dev/null; then
    cat "$TMP/hold.out" >&2
    echo 'FAIL: hold did not release after sustained offline' >&2
    exit 1
fi
wait "$HOLD_PID" || true
HOLD_PID=
grep -q '\[auto\]' "$TMP/glink/lenovo_charge_behaviour" || { cat "$TMP/hold.out" >&2; echo 'FAIL: behaviour not auto after release' >&2; exit 1; }
[[ ! -e "$TMP/state/active" ]] || { echo 'FAIL: active state left after release' >&2; exit 1; }
grep -q 'offline or ineligible' "$TMP/hold.out" || { cat "$TMP/hold.out" >&2; echo 'FAIL: release reason was not continuous outage' >&2; exit 1; }

echo 'PASS: hold-run survives 1-2s PPS renegotiation, rebinds attachment, releases after sustained outage'
