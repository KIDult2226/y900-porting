#!/usr/bin/env bash
# Host-side regression for y900-porting-services 1.0.0-11 PPS renegotiation.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
COMMON="$ROOT/usr/local/libexec/y900-charge/common.sh"
UNIT="$ROOT/etc/systemd/system/y900-charge-hold@.service"

fail() { echo "FAIL: $*" >&2; exit 1; }

# PPS renegotiation recreates these device nodes; BindsTo would stop the hold.
if grep -q '^BindsTo=' "$UNIT"; then
    fail "hold template must not BindsTo transient Type-C/USB devices"
fi
grep -q '^After=sys-class-typec-port0\\x2dpartner.device sys-class-power_supply-qcom\\x2dbattmgr\\x2dusb.device$' "$UNIT" ||
    fail "hold template lost weak After ordering"
grep -q '^ConditionPathExists=/sys/class/typec/port0-partner$' "$UNIT" ||
    fail "hold template lost start condition"
grep -q '^ConditionPathExists=/sys/bus/auxiliary/devices/pmic_glink.power-supply.0/lenovo_charge_behaviour$' "$UNIT" ||
    fail "hold template lost behaviour condition"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/typec" "$TMP/usb" "$TMP/ucsi" "$TMP/glink" "$TMP/bat"
PARTNER="$TMP/typec-partner"
mkdir "$PARTNER"

printf 'source [sink]\n' > "$TMP/typec/power_role"
printf '1\n' > "$TMP/usb/online"
printf '9000000\n' > "$TMP/usb/voltage_now"
printf '1500000\n' > "$TMP/usb/current_now"
printf '5000000\n' > "$TMP/usb/input_current_limit"
printf '1\n' > "$TMP/ucsi/online"
printf 'adapter7=8 real11=8\n' > "$TMP/glink/lenovo_usb_identity"
printf 'auto\n' > "$TMP/glink/lenovo_charge_behaviour"
printf 'ack auto input_suspend=0\n' > "$TMP/glink/lenovo_probe"

cat > "$TMP/systemctl" <<'SH'
#!/bin/sh
printf 'ActiveState=active\nInvocationID=%s\n' "$(cat "$FAKE_CYCLE")"
SH
chmod 755 "$TMP/systemctl"
printf 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n' > "$TMP/cycle"

export FAKE_CYCLE="$TMP/cycle"
export Y900_CHARGE_TYPEC="$TMP/typec"
export Y900_CHARGE_UCSI="$TMP/ucsi"
export USB="$TMP/usb"
export BAT="$TMP/bat"
export BYPASS_BEHAVIOUR="$TMP/glink/lenovo_charge_behaviour"
export BYPASS_PROBE="$TMP/glink/lenovo_probe"
export Y900_CHARGE_SYSTEMCTL="$TMP/systemctl"

# shellcheck source=/dev/null
. "$COMMON"

[[ $(offline_grace_ticks) == 500 ]] || fail "default grace must be 5 s (500 x 10ms ticks)"
saved_grace=$OFFLINE_GRACE_SEC
OFFLINE_GRACE_SEC=0
if offline_grace_ticks >/dev/null 2>&1; then
    fail "zero grace must be rejected"
fi
OFFLINE_GRACE_SEC=2
[[ $(offline_grace_ticks) == 200 ]] || fail "configured grace not reflected"
OFFLINE_GRACE_SEC=$saved_grace

ino1=$(stat -Lc %i "$PARTNER")
bind_charger "$ino1-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" ||
    fail "initial attachment bind failed"
same_charger || fail "initial same_charger failed"
charger_ready || fail "initial charger_ready failed"

# Simulate PPS renegotiation: new Type-C partner object + new USB InvocationID.
mv "$PARTNER" "$TMP/partner-old"
mkdir "$PARTNER"
printf 'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\n' > "$TMP/cycle"
ino2=$(stat -Lc %i "$PARTNER")
[[ $ino2 != "$ino1" ]] || fail "test did not create a new partner inode"
if same_charger; then fail "old FD/cycle must not match new attachment"; fi
if charger_ready; then fail "stale attachment must not be ready"; fi

rebind_charger || fail "rebind_charger failed for eligible new attachment"
[[ $Y900_CHARGE_POWER_ID == bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb ]] ||
    fail "rebind did not update power cycle"
[[ $attachment == "$ino2-bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb" ]] ||
    fail "rebind did not update attachment ($attachment)"
same_charger || fail "rebound same_charger failed"
charger_ready || fail "rebound charger_ready failed"

# Voltage fallback on the rebound attachment is still ineligible; online
# recovery with 9 V makes it ready again. Hold-run applies the time grace.
printf '5000000\n' > "$TMP/usb/voltage_now"
if charger_ready; then fail "5 V PD_PPS fallback must be ineligible"; fi
printf '9000000\n' > "$TMP/usb/voltage_now"
charger_ready || fail "9 V recovery should be ready"
printf '0\n' > "$TMP/usb/online"
if charger_ready; then fail "offline supply must not be ready"; fi

# Exercise the real reacquire entry: firmware reset to [auto] during a PPS
# transient, current within hold-run's 300 mA continuous-discharge limit.
printf '1\n' > "$TMP/usb/online"
printf '9000000\n' > "$TMP/usb/voltage_now"
printf '100\n' > "$TMP/bat/capacity"
printf '210\n' > "$TMP/bat/temp"
printf 'Full\n' > "$TMP/bat/status"
printf '200000\n' > "$TMP/bat/current_now"
printf '[auto] inhibit-charge\n' > "$BYPASS_BEHAVIOUR"
printf 'ack auto input_suspend=0\n' > "$BYPASS_PROBE"
mkdir -p "$TMP/state"
cat > "$TMP/state/active" <<'EOF'
id=0123456789abcdef0123456789abcdef
unit=y900-charge-hold@connected-test.service
phase=held
duration=0
started=1
deadline=0
EOF
# Reacquire must tolerate zero USB input current during the transient; the
# initial acquire still requires >0.
printf '0\n' > "$TMP/usb/current_now"
export Y900_CHARGE_STATE_DIR="$TMP/state"
export Y900_CHARGE_ALLOW_NONROOT=1
export BYPASS_ALLOW_NONROOT=1
# Fake sysfs formatter: the kernel write "inhibit-charge" reads back as
# "auto [inhibit-charge]" and updates lenovo_probe.
(
    i=0
    while (( i < 250 )); do
        if [[ -f $BYPASS_BEHAVIOUR && $(<"$BYPASS_BEHAVIOUR") == inhibit-charge ]]; then
            printf 'auto [inhibit-charge]\n' > "$BYPASS_BEHAVIOUR"
            printf 'ack inhibit-charge input_suspend=0\n' > "$BYPASS_PROBE"
        fi
        sleep 0.02
        i=$((i + 1))
    done
) &
formatter_pid=$!
set +e
bash "$ROOT/usr/local/libexec/y900-charge/y900-bypass" reacquire 20 0123456789abcdef0123456789abcdef
reacquire_rc=$?
set -e
kill "$formatter_pid" 2>/dev/null || true
wait "$formatter_pid" 2>/dev/null || true
(( reacquire_rc == 0 )) || fail "real y900-bypass reacquire failed"
grep -q 'auto \[inhibit-charge\]' "$BYPASS_BEHAVIOUR" ||
    fail "reacquire did not re-assert inhibit-charge"
grep -q 'ack inhibit-charge input_suspend=0' "$BYPASS_PROBE" ||
    fail "reacquire did not update probe readback"

# Quick integration check: real hold-run source has the grace loop and
# initial observe is best-effort rather than immediately releasing.
grep -q 'OFFLINE_GRACE_TICKS' "$ROOT/usr/local/libexec/y900-charge/hold-run" ||
    fail "hold-run does not implement offline grace"
grep -q 'supply_bad_since' "$ROOT/usr/local/libexec/y900-charge/hold-run" ||
    fail "hold-run does not track continuous supply outage"
grep -q 'rebind_charger' "$ROOT/usr/local/libexec/y900-charge/hold-run" ||
    fail "hold-run does not rebind new attachment"

echo "PASS: hold unit has no device BindsTo; grace and attachment rebind work"
