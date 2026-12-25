# powerUsagePlugin Y900 overlay

Complete runnable overlay for the Dux plugin `powerUsagePlugin` (upstream
[`Daniel-42-z/dms-power-usage`](https://github.com/Daniel-42-z/dms-power-usage),
base commit `cac8befec7f9b4e73bfde9f7552d10cb7c5b1828`). It is kept here because
the Y900 power popup adds the read-only bypass controller, its fixed-row
touch/switch loop and the charge snapshot integration.

## Files added/changed vs upstream

- `BypassController.qml`, `BypassTarget.qml`: pkexec-gated bypass action and
  safe focus/button-grab retirement across state changes.
- `PowerWidget.qml`, `PowerService.qml`, `ChargePulse.qml`, `plugin.json`:
  Y900 power display/popup wiring and `inotifywait` service-exit invalidation.
- `PowerSettings.qml`, `get-power-usage`: upstream files carried here so the
  directory is directly runnable.

The overlay expects the root backend from `y900-porting-services`:
`/usr/local/libexec/y900-bypass-bar`, `/usr/local/bin/y900-charge`,
`/usr/local/libexec/y900-charge/*`, `/etc/systemd/system/y900-bypass-bar.socket`,
`/etc/systemd/system/y900-charge-hold@.service`, udev rule
`/etc/udev/rules.d/90-y900-charge.rules` and polkit action
`/usr/share/polkit-1/actions/org.y900.charging.policy`. `pkexec` is provided
by `polkit`; the plugin's service-exit watch also needs `inotify-tools`
(`/usr/bin/inotifywait`).

## Install

Install upstream `powerUsagePlugin` from the Dux plugin store first, then
overlay these files and restart Dux:

```sh
cp -a ~/.config/dms/plugins/powerUsagePlugin ~/.config/dms/plugins/powerUsagePlugin.bak-$(date +%Y%m%d-%H%M%S)
mkdir -p ~/.config/dms/plugins/powerUsagePlugin
cp -a configs/y900/dms/plugins/powerUsagePlugin/. ~/.config/dms/plugins/powerUsagePlugin/
sudo systemctl enable --now y900-bypass-bar.socket
# Restart Dux (or `dms ipc call plugins reload` if supported).
```

Bypass switching remains locked until the root helper's version marker exists.
The marker is intentionally not installed automatically: after the physical
PM5 acceptance on a compatible TB522FU (see `docs/REPRODUCE.md` and
`y900-porting-services/README.md`), create it with:

```sh
sudo install -Dm644 /dev/null /etc/y900-bypass-pm5
sudo sh -c 'printf "lenovo-tb522fu:connected:%s\n" "$(/usr/local/libexec/y900-bypass-bar identity)" > /etc/y900-bypass-pm5'
sudo chmod 0644 /etc/y900-bypass-pm5
```

Without that marker the plugin still shows battery/power usage and reports
`locked` for bypass; this is deliberate, not a plugin failure. No personal
paths, UIDs or secrets are embedded in the overlay: the active seat0 user is
checked dynamically by the root helper and the read-only socket is usable by
local desktop clients.

The backend's eligibility is protocol-aware when the kernel exposes
`lenovo_usb_identity`: PD/PD_DRP/PD_PPS keep the measured ≥7 V rule, while
DCP/CDP/BrickID and HVDCP/QC2/3/3.5 use 5 V-class current/power floors and
unknown/Type-C require 2 A / 12 W; SDP and ACA are rejected. Older drivers
without the identity attribute keep the legacy PD-only rule. The bypass hold
uses stock `lenovo_charging_enable` property 9 (`charging_enable`), never
thresholds/maintenance/recharge.

The mainline `y900/loom10` kernel exposes the complete stock Lenovo charging
property surface: `lenovo_usb_identity`, `lenovo_settings`,
`lenovo_charge_control_en`, `lenovo_charging_enable`,
`lenovo_battery_maintenance`/`maintenance20`/`recharge`,
`lenovo_protection_setting`/`_eu`, `lenovo_input_suspend`, `lenovo_probe`
and `lenovo_charge_behaviour`. ADSP firmware remains authoritative for
PD/PPS/UFCS/QC and the full-charge policy; `charger_fv`/`iterm` are
read-only. `y900-porting-services` 1.0.0-10 removed the non-stock
threshold helper/unit and does not auto-write thresholds/maintenance/recharge.
The full-charge PPS renegotiation loop is not fixed yet (S7 partial); the
explicit `lenovo_charge_control_en=0` long test is paused.
