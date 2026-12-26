# power-profiles-daemon (Y900 / TB522FU)

Local aarch64 recipe for `power-profiles-daemon 0.30-9` with the SCMI cpufreq
caps/governor support, TB522FU Adreno limits, balanced/power-saver thermal
control, balanced interactive boost and profile schedutil rate limits.

Source and patches are vendored in this directory; nothing is downloaded at
build time beyond normal toolchain dependencies. The reference board uses the
example shipped by `y900-porting`:

```sh
sudo pacman -S --needed power-profiles-daemon
sudo install -Dm644 \
  configs/y900/system/etc/power-profiles-daemon.conf.d/90-y900-power.conf.example \
  /etc/power-profiles-daemon.conf.d/90-y900-power.conf
sudo systemctl restart power-profiles-daemon
```

The example sets `PowerSaverMaxFrequency=40%`, and
`PowerSaverSchedutilRateLimitUs=100` / `BalancedSchedutilRateLimitUs=100`;
restart the daemon after changing it. Adjust the path to the
`y900-porting` checkout.

Status: `0.30-9`, 259/259 upstream tests passed and live profile switching
verified on the reference TB522FU (CP290). Do not replace it with the stock
`power-profiles-daemon` package unless you intentionally drop the Y900
cpufreq/thermal/boost patches; keep `IgnorePkg` in `/etc/pacman.d/tb522fu.conf`
as documented in `docs/REPRODUCE.md` when using an upstream repo that ships the
same package name (or prefer `[y900-local]` priority).
