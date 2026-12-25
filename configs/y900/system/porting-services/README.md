> **警告：以下命令只允许在本机工作站（非 Y900）执行，严禁在 Y900 平板上运行 `makepkg` 编译。** 正式包请走 GitHub-hosted `build-local.yml` 发布预编译 release 后在板端 `sync_release_repo.py` 同步安装。

# Y900 porting helper services package

> 正式且唯一的配方在私有仓库 `KIDult2226/y900-local-pkgs`
> `packages/y900-porting-services`（当前 `1.0.0-10`，含 `y900-charge`/`y900-bypass-bar`）。
> 1.0.0-10 移除原厂阈值 helper/unit，保留协议感知旁路并只走原厂
> `charging_enable` property 9 hold；完整 stock Lenovo 充电属性面与协议路线见
> [`docs/CHARGING.md`](../../../../docs/CHARGING.md)。
> 本目录是历史参考模板；更新请先改正式配方并通过 GitHub-hosted `build-local` 构建发布（Y900 绝不编译）。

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
- `usr/local/libexec/y900-zram-setup` (RAM-scaled ZRAM/min_free tuning helper for 8+128/12+256/16+512 and all Y900 SKUs)
- `.install` hook removes the obsolete `/etc/udev/hwdb.d/61-y900-nvt-pen.hwdb`

The package does not install/enable units automatically. On the tablet,
enable the units that should start with the graphical session and keep
`y900-lid-accept.service` disabled after its physical acceptance is complete.

Build on aarch64 with a UTF-8 locale:

```bash
LC_ALL=C.UTF-8 LANG=C.UTF-8 CARCH=aarch64 makepkg -d -f --nocheck
LC_ALL=C.UTF-8 sudo pacman -U --noconfirm y900-porting-services-<pkgver>-aarch64.pkg.tar.zst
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
