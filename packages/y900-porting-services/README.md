# Y900 porting helper services package

Unifies the Y900 porting Python service scripts and their systemd units into
one local aarch64 package (`y900-porting-services`).

## Included

- `usr/local/libexec/tb522fu-keyboard-light` + system unit
- `usr/local/libexec/tb522fu-sd-mount` + user unit
- `usr/local/bin/y900-sound` + `y900-cinema.service`
- `usr/local/libexec/tb522fu-sidekeys` + user unit
- `usr/local/libexec/y900-lid-accept` + user unit
- `usr/local/libexec/tb522fu-gaze-awake` + user unit
- `etc/modprobe.d/90-y900-ath12k.conf` (`options ath12k wowlan_enable=0`;
  workaround for WCN7850/PEACH firmware crash after long s2idle with WoWLAN)
- `usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable` (clears any
  runtime WoWLAN config before suspend; defense in depth for older modules)
- `usr/local/libexec/tb522fu-stylus-notify` + `etc/udev/rules.d/90-tb522fu-stylus-notify.rules`
  (zero-daemon UPower/udev stylus attach/charge/full/remove notifications)
- `usr/local/bin/pen-charge-status` (reads the native `tb522fu_stylus` power_supply
  and `/sys/module/tb522fu_pen_charger/parameters/` directly)
- `usr/local/libexec/y900-zram-setup` (RAM-scaled ZRAM/min_free tuning helper for 8+128/12+256/16+512 and all Y900 SKUs; 50% of MemTotal, cap 8 GiB, floor 1 GiB)
- `usr/local/bin/y900-charge`, `usr/local/libexec/y900-charge/{common.sh,hold-run,hold-release,release-owned.sh,y900-bypass}`,
  `etc/systemd/system/y900-charge-hold@.service`,
  `etc/udev/rules.d/90-y900-charge.rules`:
  on-demand manual charge hold controller.
  The manual hold template is static and is never enabled at boot or on
  plug-in; only a verified charging connection can be held.  A short PPS
  full-charge renegotiation (1-2 s) is tolerated: `y900-charge-hold@.service`
  no longer has device `BindsTo` dependencies, and `hold-run` keeps the hold
  across the transient, rebinding the new Type-C partner/USB supply
  attachment, and releases only after the supply stays offline or ineligible
  for a continuous `Y900_CHARGE_OFFLINE_GRACE_SEC` (default 5 s).  If the
  firmware resets `charge_behaviour` to `[auto]` during that PPS transient,
  `hold-run` re-asserts `inhibit-charge` once the supply is eligible again
  (via the id-gated `y900-bypass reacquire` path); reacquire tolerates a
  momentary zero USB input current during that transient while fresh
  acquisition stays strict; a steady-state external
  `[auto]` release still stops the hold.  An explicit stop/off request, a
  sustained outage, or an immediate safety trip (battery discharge/over-current/
  temperature/capacity floor) still releases the hold.
  When the kernel exposes `lenovo_usb_identity` (raw adapter/real-type
  properties), the controller accepts PD/PD_DRP/PD_PPS at the previously
  verified high-voltage boundary plus DCP/CDP/BrickID and HVDCP/QC2/QC3/QC3.5
  at 5 V or their negotiated voltage, provided the firmware reports at least
  1 A and 5 W capability.  Unknown and Type-C classes require 2 A and 12 W;
  SDP and ACA are rejected. Without the identity attribute it keeps the legacy
  PD-only ≥7 V rule.  The snapshot backend reports an active held unit as
  held across attachment renumbering so the UI can still turn it off.
- `usr/local/libexec/y900-bypass-bar`, `etc/systemd/system/y900-bypass-bar.socket`,
  `etc/systemd/system/y900-bypass-bar@.service`, `usr/share/polkit-1/actions/org.y900.charging.policy`:
  read-only charge snapshot socket + pkexec-gated on/off actions for the Dux
  `powerUsagePlugin`. The socket is read-only (mode 0666); actions require the
  active seat0 wayland desktop user (UID checked dynamically, not hardcoded).
  `post_install` enables `y900-bypass-bar.socket`. The charge template unit
  is static and never auto-enabled. Battery policy remains the stock firmware
  policy: this package never writes charge-control thresholds or non-stock
  maintenance/recharge values. Manual bypass uses only the same stock
  property-9 `inhibit-charge` hold. Snapshot eligibility uses the same adapter
  class/capability rules as the shell controller; without `lenovo_usb_identity`
  it reports only the legacy PD path. Raw non-PD adapter classes do not require
  UCSI online in the snapshot/controller; they still require the partner
  lifetime, USB power supply online, and installed-capability checks.
  The firmware has no separate Pump Express class; PE chargers that report
  DCP/CDP/HVDCP are accepted by those classes' capability floors.
  The kernel maintains the stock Lenovo property names/semantics as
  `lenovo_charging_enable` (stock `charging_enable`, property 9),
  `lenovo_input_suspend` (property 6 read-only), maintenance(10/11),
  protection_setting(14/15) and recharge_setting(16); bypass continues to use
  the stock property-9 hold (through `lenovo_charge_behaviour`) and never
  writes `input_suspend` or charge-control thresholds.
- `.install` hook removes the obsolete `/etc/udev/hwdb.d/61-y900-nvt-pen.hwdb`
  and reloads udev/systemd after installing the charge rule.

The `/etc/y900-bypass-pm5` marker is intentionally not created by the package.
The helper returns `locked` until that marker matches the installed controller
identity, so bypass cannot silently become available on an unverified image.
The identity hash covers `y900-charge`/`hold-run`/`hold-release`/`common.sh`,
the template unit and the udev rule; after installing a new package release
(with changed controller files) the old marker intentionally fails closed and
must be refreshed only after the required PM5 acceptance check.
After the physical PM5 acceptance on a compatible TB522FU, create it once with:

```sh
sudo sh -c 'printf "lenovo-tb522fu:connected:%s\n" "$(/usr/local/libexec/y900-bypass-bar identity)" > /etc/y900-bypass-pm5'
sudo chown root:root /etc/y900-bypass-pm5
sudo chmod 0644 /etc/y900-bypass-pm5
```

The Dux plugin overlay is in `y900-porting/configs/y900/dms/plugins/powerUsagePlugin/`
(base upstream `Daniel-42-z/dms-power-usage`); it needs `polkit` (`pkexec`) and
`inotify-tools` (`inotifywait`). The package depends on `python`, `glib2` and
`polkit`; `inotify-tools` is an optional dependency.

The remaining units are not enabled automatically. On the tablet, enable the units
that should start with the graphical session and keep `y900-lid-accept.service`
disabled after its physical acceptance is complete.

Build on aarch64 with a UTF-8 locale:

```bash
LC_ALL=C.UTF-8 LANG=C.UTF-8 CARCH=aarch64 makepkg -d -f --nocheck
LC_ALL=C.UTF-8 sudo pacman -U --noconfirm y900-porting-services-<pkgver>-aarch64.pkg.tar.zst
```

First migration from earlier manually installed `/usr/local/bin/y900-charge`,
`/usr/local/libexec/y900-charge/*`, `/usr/local/libexec/y900-bypass-bar`,
`/etc/systemd/system/y900-*` or `90-y900-charge.rules`: tell pacman to adopt
those unowned files once with `--overwrite` (subsequent updates are normal):

```bash
sudo pacman -U --noconfirm \
  --overwrite '/usr/local/bin/y900-charge' \
  --overwrite '/usr/local/libexec/y900-charge/*' \
  --overwrite '/usr/local/libexec/y900-bypass-bar' \
  --overwrite '/etc/systemd/system/y900-*' \
  --overwrite '/etc/udev/rules.d/90-y900-charge.rules' \
  --overwrite '/usr/share/polkit-1/actions/org.y900.charging.policy' \
  y900-porting-services-<pkgver>-aarch64.pkg.tar.zst
```

Compatibility symlinks from the previous home-local paths can point to the
packaged scripts:

```text
~/.local/bin/y900-sound -> /usr/local/bin/y900-sound
~/.local/libexec/tb522fu-sidekeys -> /usr/local/libexec/tb522fu-sidekeys
~/.local/libexec/y900-lid-accept -> /usr/local/libexec/y900-lid-accept
```

The helper files `~/.local/libexec/tb522fu-media-key` and
`~/.local/libexec/tb522fu-power` are intentionally left in place; the units
still validate their presence.
