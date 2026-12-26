# Y900 实机配置说明

## niri

把 `niri/` 下的 `config.kdl`、`layout.kdl`、`animations.kdl`、`blur.kdl`、`fcitx.kdl`、
`dms-theme-sync.kdl`、`cfg/`、`dms/`、`clavis/`、`scripts/` 复制到 `~/.config/niri/`，
并替换 `config.kdl` 与 `cfg/gestures.kdl` 中的 `/home/USER` 为实际家目录：

```bash
cp -a ~/.config/niri ~/.config/niri.bak-$(date +%Y%m%d-%H%M%S)
cp -a configs/y900/niri/. ~/.config/niri/
sed -i "s#/home/USER#$HOME#g" ~/.config/niri/config.kdl ~/.config/niri/cfg/gestures.kdl
chmod +x ~/.config/niri/scripts/*
niri validate
```

要点：

- `cfg/y900-output.kdl` 是参考基线(3840×2560@120、scale 2.5、max-bpc 10、HDR auto);
  `config.kdl` 实际**不 include** 它,当前由 DMS 输出配置页生成 `dms/outputs.kdl`
  (设备名 `Lenovo Group Limited Y900 13 Unknown`,scale 3)。两者不要同时 include;
  以 DMS 保存的值为准,改完用 `niri msg outputs` 核对。
- `cfg/y900-grips.kdl` 开启 niri `touch-resize-handles` 角抓柄。
- `cfg/gestures.kdl` 由 DMS「设置 → 触摸手势」根据 `dms/touch-gestures.json` 生成;
  `niri-gesture` 由 `dux-shell-touch` 包安装到 `/usr/bin/niri-gesture`(模板已改为该路径)。
- `config.kdl` 末尾的电源键/音量键绑定调用
  `~/.local/libexec/tb522fu-media-key`、合盖调用 `tb522fu-power`,并触发
  `tb522fu-keyboard-rescan.service`;这些 helper/unit 来自
  [`dux-lenovo-extras`](https://github.com/KIDult2226/dux-lenovo-extras) 的 `power/` 与
  `configs/y900/system/etc/systemd/user/tb522fu-keyboard-rescan.service`。按
  `REPRODUCE.md` 2.8 安装 helper、合并 `power/niri-user-binds.kdl`(若不用本模板);Dux main `cae001ca7` 已内置 `panelBlanked`/tap-to-sleep/竖屏时钟，不再需要打旧的 `dux-core-*.patch`。`dux-shell-touch` 的 `dms.service` wrapper 会自动忽略旧 drop-in 留下的 `DMS_SHELL_DIR`（除非显式 `DMS_ALLOW_SHELL_OVERRIDE=1`），无需手工清理 `~/.config/systemd/user/dms.service.d/` 里的旧 QML 覆盖。`niri-rotate.service` 由 `niri-dux-touch`/桌面栈提供,用
  `systemctl --user enable --now niri-rotate.service` 启用(锁屏旋转依赖它)。
- `dms/binds.kdl` 依赖 `random-anime-wallpaper-dms`、`toggle-overview` 等可选脚本/命令;
  `random-anime-wallpaper-dms` 缺失不影响其它绑定,其它 helper 由桌面栈包提供。

## DMS（Dux Shell 2.x）

```bash
cp -a ~/.config/dms ~/.config/dms.bak-$(date +%Y%m%d-%H%M%S)
cp -a configs/y900/dms/. ~/.config/dms/
```

- `settings.json` 是完整的 Dux 设置基线（主题 dynamic、Dock、控制中心、锁屏、电源档位等），
  已把亮度滑块设备设为 `backlight:ktz8866-backlight`。若屏幕/设备不同，在设置页重新选一次即可。
- `plugin_settings.json` 是插件开关与参数模板；已删除个人 KDE Connect 设备 ID、DLNA 主机名/IP。
  依赖插件（在 Dux 设置 → 插件中安装/启用）：
  `lenovoExtras`、`lenovoKbdLight`、`lenovoRingLight`（[dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras)），
  `virtualKeyboard`（[dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard)），
  `duxZones`（[dux-zones](https://github.com/KIDult2226/dux-zones)），
  `transferShelf`（[dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf)），
  `networkIndicator`（[Network-Indicator](https://github.com/KIDult2226/Network-Indicator)），
  `dmsThemeSync`、`easyEffects`、`powerUsagePlugin`、`systemMonitorPlus`。
  插件本体放在 `~/.config/dms/plugins/<id>/`，不由本仓库分发第三方插件源码；
  例外：`plugins/powerUsagePlugin/` 是本仓库维护的 Y900 旁路供电 overlay，需先安装
  上游 `powerUsagePlugin` 再覆盖（见该目录 `README.md`），并提供
  `BypassController/BypassTarget` 与 `y900-bypass-bar` 联动。
  旁路后端、`y900-charge` 控制器、socket 与 polkit 规则由 `[y900-local]` 的
  `y900-porting-services` 1.0.0-15 提供；协议/充电路线见 [CHARGING.md](../../docs/CHARGING.md)；
  物理 PM5 验收后才写 `/etc/y900-bypass-pm5`。
- `touch-gestures.json` 是触摸手势配置（三指、边缘、长按、底边连续概览）。
- `monitors.json` 保存 3840×2560@120、scale 3、10-bit/HDR reference luminance 203。
- `icc.json` 只保存色温输出键；原厂/逐机 ICC 文件不放公开仓库。
- 逐机 3D LUT（`~/.config/dms/color-luts/*.cube`）是面板标定数据，按
  [HARDWARE-MATRIX](../../docs/HARDWARE-MATRIX.md) D7/CP268 的流程在自己的面板上生成或从私有备份恢复；
  设置页四档为 Off / sRGB / sRGB-PCC / P3 / P3-PCC。

## EasyEffects（STAX SPIRIT S3）

见 [`easyeffects/README.md`](easyeffects/README.md)。要点：内置扬声器在
`outputSinkBlocklist`，由 `y900-studio2` / `y900-stockdax` 处理；STAX 走 Easy Effects
并自动加载 `y900-stax-spirit-s3-autoeq`（−6.7 dB 预放 + 10 段 AutoEq）。autoload 文件名和
`device` 里的 MAC 需替换成自己的设备。

## 自动亮度（ambient）

```bash
# 需要 python3-dbus / python3-gi 与已在运行的 Dux Shell
./configs/y900/ambient/install.sh --enable
systemctl --user restart tb522fu-ambient.service
~/.local/bin/tb522fu-ambient status
```

脚本安装 `~/.local/libexec/tb522fu-ambient` 与 user unit；默认不主动改亮度，安全下限 12%，
手调亮度后进入 paused，`tb522fu-ambient resume` 恢复。只读的 `shadow` 模式可先观察采样。

## system 模板

| 模板 | 安装位置 | 说明 |
|---|---|---|
| `etc/systemd/system/tb522fu-aon-cam.service` | `/etc/systemd/system/` | 启动时 modprobe `camcc_sm8750 cambistmclkcc_sm8750 qcom_camss` 与 `tb522fu_aon_cam`；来自内核 `y900/aon-cam/` |
| `etc/udev/rules.d/70-tb522fu-aon-cam.rules` | `/etc/udev/rules.d/` | `/dev/tb522fu-aon-cam` `root:video 0660` |
| `etc/udev/rules.d/70-tb522fu-dma-heap.rules` | `/etc/udev/rules.d/` | `/dev/dma_heap/system` `root:render 0660`（libcamera/媒体编解码非 root 访问） |
| `etc/udev/rules.d/81-mojito-ssc-accel.rules` | `/etc/udev/rules.d/` | 标记 fastrpc SSC 加速度/接近传感器及 IMU 安装矩阵（配合 iio-sensor-proxy） |
| `etc/pacman.d/tb522fu.conf` | `/etc/pacman.d/tb522fu.conf`（`tb522fu-desktop-policy` 包拥有） | ABI/升级 IgnorePkg 策略；PPD 不再忽略，`[y900-local]` 直接更新 |
| `etc/udev/rules.d/90-y900-charge.rules` | `/etc/udev/rules.d/` | Type-C partner 与 `qcom-battmgr-usb` 的 systemd alias/online 生命周期；控制器/旁路后端由 `y900-porting-services` 提供 |
| `etc/power-profiles-daemon.conf.d/90-y900-power.conf.example` | `/etc/power-profiles-daemon.conf.d/90-y900-power.conf` | Y900 PPD 0.30-10 示例：power-saver 40% 上限与两档 schedutil rate limit（需 `power-profiles-daemon` 本地包） |
| `etc/systemd/user/tb522fu-gaze-awake.service` | `~/.config/systemd/user/`（或插件 `install.sh` 装到系统 user 目录） | 原厂 AON 注视不息屏 daemon；由 `dux-lenovo-extras` 提供 |
| `etc/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf` | `~/.config/systemd/user/dms.service.d/` | DMS 启动前等待 `org.bluez`（最多 30 s，超时仍继续） |
| `usr/local/libexec/y900-wait-bluez` | `~/.local/libexec/`（chmod 755；unit 的 `ExecStartPre=%h/.local/libexec/y900-wait-bluez`） | 上一项调用的等待脚本 |
| `etc/greetd/config.toml.example` | `/etc/greetd/config.toml` | Dux greeter 的 greetd 配置示例 |
| `etc/greetd/niri/config.kdl`、`etc/greetd/niri/dms.kdl` | `/etc/greetd/niri/` | 上面 `config.toml` 的 `-C /etc/greetd/niri/config.kdl` 实际引用的文件 |
| `etc/modprobe.d/90-tb522fu-bluetooth.conf.example` | `/etc/modprobe.d/90-tb522fu-bluetooth.conf`（root:root 0600） | 填自己的原厂蓝牙地址；让 `hci_qca` 首次 setup 即编程地址 |
| `etc/tb522fu-aon-gaze/settings.json.example` | `~/.config/tb522fu-aon-gaze/settings.json` | 注视释放延迟，默认 3.0 秒；Dux 插件设置页也会写这里 |
| `wps-gpu/install.sh` | `/usr/local/share/wps-gpu-apply/`、`/etc/pacman.d/hooks/wps-gpu.hook` | 强制 WPS 使用 Skia EGL GPU；WPS 更新后 hook 自动重打；含回滚和 `WPS_NO_GPU=1` |
| `wps-office-cn/PKGBUILD` | `/home/USER/.cache/y900-daily/apps/wps/` 或本地构建目录 | 官方 365 ARM64 `.deb` 的 aarch64 打包配方（不含 deb 二进制） |
| `porting-services/usr/` | `/usr/local/bin`、`/usr/local/libexec`、`/usr/lib/systemd/{system,user}` | Y900 移植 service 脚本 + unit 的统一本地 Arch 包源码（正式 `[y900-local]` 配方在 `y900-local-pkgs/packages/y900-porting-services`，当前 1.0.0-15；提供 `tb522fu-stylus-notify`、`pen-charge-status`、ath12k WoWLAN、`y900-charge` 与协议感知 `y900-bypass-bar` 旁路后端，以及 `zram-swap.service`/`90-y900-zram.conf`/`y900-zram-setup`；优先 `pacman -S y900-porting-services`） |
| `porting-services/etc/`、`porting-services/usr/lib/systemd/system-sleep/` | 由 `y900-porting-services` 包安装 | `ath12k.wowlan_enable=0`、system-sleep WoWLAN 兜底、`90-tb522fu-stylus-notify.rules` 与 `90-y900-charge.rules`；`pen-charge-status` 直接读取 `tb522fu_stylus` 与模块参数 |
| `dms/plugins/powerUsagePlugin/` | `~/.config/dms/plugins/powerUsagePlugin/`（先装上游插件后覆盖） | Y900 旁路供电 overlay（`BypassController`/`BypassTarget`/`PowerWidget`/`PowerService`/`ChargePulse`/`plugin.json`）；依赖 `y900-porting-services` 1.0.0-15 的 socket/polkit 后端和物理 PM5 验收标记 `/etc/y900-bypass-pm5` |
| `system/etc/systemd/system/zram-swap.service`、`system/etc/sysctl.d/90-y900-zram.conf`、`system/usr/local/libexec/y900-zram-setup` | `/etc/systemd/system/`、`/etc/sysctl.d/`、`/usr/local/libexec/`（`y900-porting-services` 1.0.0-15 包或 Release userspace tar） | **8+128 / 12+256 / 16+512 通用**：ZRAM 大小/`vm.min_free_kbytes` 按 `MemTotal` 自动缩放；DroidLoom memory-pressure 阈值也按 RAM 缩放 |
| `dux-handwriting/` | `/usr/libexec/dux-handwriting-service`（经 `dux-handwriting` 包安装） | 手写识别 D-Bus 服务，默认空闲 120 秒后退出释放约 42 MiB PSS |

```bash
# root
sudo install -Dm644 configs/y900/system/etc/tb522fu/board /etc/tb522fu/board
sudo install -Dm644 configs/y900/system/etc/pacman.d/tb522fu.conf /etc/pacman.d/tb522fu.conf
sudo install -Dm644 configs/y900/system/etc/y900-local-sync.conf /etc/y900-local-sync.conf
sudo install -Dm644 configs/y900/system/etc/systemd/system/y900-local-sync.path /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/systemd/system/y900-local-sync.service /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/systemd/system/tb522fu-aon-cam.service /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/70-tb522fu-aon-cam.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/70-tb522fu-dma-heap.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/81-mojito-ssc-accel.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/90-y900-charge.rules /etc/udev/rules.d/
sudo systemctl daemon-reload && sudo udevadm control --reload && sudo udevadm trigger
sudo systemctl enable --now y900-local-sync.path
# desktop user
install -Dm755 configs/y900/system/usr/local/libexec/y900-wait-bluez ~/.local/libexec/y900-wait-bluez
install -Dm644 configs/y900/system/etc/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf \
  ~/.config/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf
install -Dm644 configs/y900/system/etc/systemd/user/tb522fu-keyboard-rescan.service \
  ~/.config/systemd/user/tb522fu-keyboard-rescan.service
systemctl --user daemon-reload
# 可选：greetd + Dux greeter（先按 system/README.md 创建 greeter 用户）
sudo install -Dm644 configs/y900/system/etc/greetd/config.toml.example /etc/greetd/config.toml
sudo install -Dm644 configs/y900/system/etc/greetd/niri/config.kdl /etc/greetd/niri/config.kdl
sudo install -Dm644 configs/y900/system/etc/greetd/niri/dms.kdl /etc/greetd/niri/dms.kdl
```

AON 注视还需要内核 `y900/aon-cam` 构建出的 `tb522fu_aon_cam.ko`（见
[`docs/BUILD.md`](../../docs/BUILD.md)）和 `dux-lenovo-extras` 的 daemon；`attention apply 1 3`
或 Dux 设置页开关启用。

其它系统单元已经在各自源码仓库：`flash/arch/overlay`（rootfs 首启配置）、
`audio/loom10-stock/stockdax/pack/y900-stockdax.service`（StockDAX）、
`droidloom/contrib/y900/`（Monet/idle-stop/memory-pressure/THP、wrapper）、
`dux-lenovo-extras/power/`（侧键/合盖/锁屏熄屏）。
