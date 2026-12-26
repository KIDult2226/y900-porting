# Y900 charging and protocol-aware bypass route

This document records the adopted official Lenovo/Qualcomm charging route for
Y900 / TB522FU and the boundary between firmware, kernel and userspace.

## 1. Protocol source of truth: ADSP firmware

- USB PD / PPS / UFCS / QC2/QC3/QC3.5 negotiation and the Lenovo `lenovo_icm_pps`
  charge-pump policy live in the ADSP firmware (`pe_snk` / `dpm` / `lpm` /
  `lenovo_icm_pps` / `charger_detection`), not in the Linux kernel.
- The mainline kernel must not reimplement a PD/PPS state machine. It only
  transports the Lenovo/QTI PMIC-GLINK property namespace and exposes the
  stock charging attributes.
- Stock firmware remains authoritative for charger FV/ITERM, charge-control
  thresholds, JEITA and the full-charge/recharge policy.

## 2. Kernel default (mainline `y900/loom10`)

The complete stock Lenovo charging property surface is merged into the
mainline `y900/loom10` branch (`drivers/power/supply/qcom_battmgr.c`):

- `lenovo_usb_identity` (RO): raw `adapter7` / `real11` identities for
  protocol-aware userspace policy; raw adapter values are normalised in the
  battery/USB `usb_type` enum.
- `lenovo_settings` (RO): snapshot of `chg_ctrl_en/start/end`, maintenance/
  maintenance20, protection/_eu, recharge_setting, iterm and charger_fv.
- `lenovo_charging_enable` (root RW, property 9): stock `1 = charging
  enabled`, `0 = battery hold`; uses ownership/watchdog release logic.
- `lenovo_charge_control_en` (root RW, property 24): explicit stock
  `BATT_CHG_CTRL_EN` control; thresholds stay stock/manual.
- `lenovo_battery_maintenance` / `lenovo_battery_maintenance20` (root RW,
  boolean).
- `lenovo_battery_recharge` (root RW, 0..100, readback checked).
- `lenovo_protection_setting` / `lenovo_protection_setting_eu` (root RW, raw
  six-digit values, readback checked; board stock default 95100).
- `lenovo_input_suspend` (RO), `lenovo_probe` (RO), and `lenovo_charge_behaviour`
  (root RW, stock `[auto]` / `inhibit-charge` hold path).
- `charger_fv` / `iterm` remain read-only diagnostic values.

No custom charge-threshold helper or non-stock maintenance/recharge override
is installed by default. Userspace does not write thresholds or maintenance/
recharge values automatically.

## 3. Userspace: protocol-aware manual bypass

`y900-porting-services` (current `1.0.0-15`) provides `y900-charge`, the hold unit and the
`y900-bypass-bar` socket/polkit backend. Public source lives in
`packages/y900-porting-services/`; the prebuilt package is published in the public
`y900-device-support-*` release (private `KIDult2226/y900-local-pkgs` is staging only):

- Bypass uses the stock property-9 hold (`lenovo_charge_behaviour` /
  `lenovo_charging_enable`), with ownership and watchdog release.
- Eligibility is protocol/capability aware via `lenovo_usb_identity`:
  - `PD` / `PD_DRP` / `PD_PPS`: verified high-voltage boundary
  - `DCP` / `CDP` / `BrickID`: supported raw classes
  - `HVDCP` / `QC2` / `QC3` / `QC3.5`: supported at negotiated voltage
  - unknown / Type-C: requires 2 A and 12 W
  - `SDP` / `ACA`: rejected
  - no `lenovo_usb_identity`: legacy PD-only fallback
- `y900-porting-services` 1.0.0-14 lets the id-gated `y900-bypass reacquire`
  path tolerate transient `USB_CURRENT_NOW=0` during PPS renegotiation
  (fresh acquire remains strict `>0`), so a real hold can survive attachment
  rebind.
- Automatic full-charge bypass (`hold-auto` / `y900-charge-auto.service` /
  `/etc/y900-charge-auto.conf`) was added experimentally in 1.0.0-13/14 and
  **removed in 1.0.0-15 per user request**. There is no boot-time or
  Full-triggered automatic hold; only explicit manual `y900-charge on`/UI
  actions acquire the hold.
- The manual template still never starts at boot or on plug-in by itself;
  `/etc/y900-bypass-pm5` is created/refreshed only after physical PM5
  acceptance and must match the installed controller identity.

## 4. Current status

- CP516 captured the real Android-side event with `adsp_ulog` (boot 4079a65c):
  `Input Current Limiting status=1` -> `lenovo_charge_pdo_monitor: pdos
  changed` -> PE re-evaluates source caps and selects `selected_pos=6`
  PPS 5 V/5 A `bPPSSelected=1` -> `Request PDO position change From 2 to 6,
  bSinkPowerStandby=1` -> `USBIN Collapse at AICL 4100 mV`/UV interrupt ->
  BHM `charging sts=0x6, EnableChargeLimit=0, doneSts=0` -> `PM request PDO
  to 2 from 6` (9 V/3 A PDO#2 `bPPS=0`) -> recovery.  This occurred with
  `chg_ctrl_en=0`; `en-chg-lmt=0` alone does not prevent the standby path.
- Under matched high-load activity, `maintenance=0` did not eliminate the
  loop (`7` `<7V` dips = `6T+1U`, `2` USB drops in 900 s); restoring stock
  reproduced a `T` drop. Earlier zero-event runs were low-activity
  artifacts.
- The kernel default exposes the full stock property surface but does not
  rewrite ADSP firmware policy. The experimental full-charge automatic hold
  mitigation was removed in `1.0.0-15` per user request; only manual bypass
  remains. Firmware-level root-cause fix remains pending (see
  `ADSP-ROOT-CAUSE.md` and CP516).
- S7 is not closed until a real firmware-level fix is available; S7 remains
  partial.
- Non-PD bypass code exists, but physical non-PD PM5 acceptance is **pending**
  (no adapter/hardware validation yet).
