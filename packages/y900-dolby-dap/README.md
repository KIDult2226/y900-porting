# y900-dolby-dap

Y900 local package (pkgrel 4) for exact stock Android Dolby DAP2 processing on
Y900 internal speakers. Installs the glibc LADSPA bridge, Bionic helper and
vendor runtime closure, DMS profile parameter dumps, PipeWire filter-chain
config, launcher/switch scripts, and `y900-dolby.service`.

## Sources (local build inputs)

- `y900-dolby-dap-src-4b8b7960.tar.gz`: source snapshot of
  `KIDult2226/y900-porting` `audio/dolby-dap/` at commit `4b8b7960`
  (candidate branch merged to `main`; docs at `6ccdf27`/`a6ac1af`), staged on
  private `build-inputs`.
- `y900-dolby-runtime-20261225.tar.zst`: proprietary Y900 runtime inputs
  (Android linker64, prebuilt Bionic helper, `libswdapaidl.so` dependency
  closure, `landscape/portrait/game` DMS param dumps), staged on private
  `build-inputs`; extracted to `usr/` by makepkg.
- Recipe/build workflow: `build: auto` in `inventory.json`; keep
  `options=(!strip)` so the service's SHA256SUMS checks pass.

## Install / test notes

1. `sudo pacman -U y900-dolby-dap-1.0.0-4-aarch64.pkg.tar.zst` (or install from
   prerelease via `sync_release_repo.py --tag ...`).
2. Stop/disable `y900-stockdax.service` (and any old rotation watcher that
   restarts it) before starting `y900-dolby.service`; both create the same
   `y900.internal.stockdax` PipeWire nodes.
3. `systemctl --user enable --now y900-dolby.service`; verify active, no
   sandboxing issue, `pw-dump` shows `y900.internal.stockdax` +
   `y900.internal.stockdax.out`, and the helper process is running after first
   audio. `/usr/bin/y900-dolby-run` waits for the main PipeWire (`pw-cli info 0`)
   before starting the filter context.
4. Profile switch: `y900-dolby-switch landscape|portrait|game` (restarts
   service). Landscape and portrait vendor XML tuning are identical; game is
   distinct. The rotation wrapper `~/.local/bin/y900-niri-rotate-stockdax`
   prefers `y900-dolby.service` and falls back to StockDAX.
5. Rollback: `systemctl --user disable --now y900-dolby.service`, re-enable
   `y900-stockdax.service`, and restore
   `~/.local/share/y900-dolby/nirirotate-stockdax.rollback` to
   `~/.local/bin/y900-niri-rotate-stockdax`; uninstall package if desired.

## Status / pending acceptance

- Board pkgrel 4: manifest 47/47, native helper `apply_ok=80/apply_fail=0`,
  service nodes linked to HiFi Speaker, `pw-play` spawns helper, three-profile
  switches restart cleanly; offline LADSPA/SPA oracle parity (-126 dB residual,
  511-frame bridge delay + 512-frame DAP = 1023 frames).
- **Pending**: final desktop-login listening acceptance and rotation/profile
  linkage acceptance by the user; board is currently logged in with
  `y900-dolby.service` active and `y900-stockdax.service` disabled.
- Does not replace ADSP/VMAX speaker protection or dynamic calibration.

Do not run both services at once. Package install itself does not stop
StockDAX or auto-enable the new unit.
