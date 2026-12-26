# Y900 systemd / udev / modprobe 模板

这些文件是板端实际使用的 Y900 专用 system 配置，已脱敏（蓝牙地址用占位符）。
完整目的与安装命令见上一级 [`configs/y900/README.md`](../README.md) 的“system 模板”表。

- `etc/systemd/system/tb522fu-aon-cam.service`、`etc/udev/rules.d/70-tb522fu-aon-cam.rules`：
  原厂 AON 相机按需上电模块的服务与权限；模块本身由 [linux](https://github.com/KIDult2226/linux)
  `y900/aon-cam/` 构建。
- `etc/udev/rules.d/70-tb522fu-dma-heap.rules`、`81-mojito-ssc-accel.rules`、
  `90-y900-charge.rules`：非 root `/dev/dma_heap/system`、SSC 加速度/接近传感器标记与
  IMU 安装矩阵、Type-C/充电器 systemd alias 生命周期；对应 libcamera/VAAPI、
  iio-sensor-proxy 与 UPower/充电状态。
- `etc/greetd/niri/config.kdl`、`etc/greetd/niri/dms.kdl`：Dux greeter 的 niri 配置，
  被 `config.toml.example` 的 `-C /etc/greetd/niri/config.kdl` 引用。
- `etc/systemd/user/tb522fu-gaze-awake.service`：注视不息屏 daemon 的 user unit；
  daemon/安装由 [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) 提供。
- `etc/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf` + `usr/local/libexec/y900-wait-bluez`：
  DMS 启动前最多等 30 秒 `org.bluez`，超时照常启动（CP284）。
- `etc/modprobe.d/90-tb522fu-bluetooth.conf.example`：`hci_qca` `qca_bdaddr` 参数，
  需填原厂蓝牙地址并设为 `root:root 0600`（CP294）。
- `etc/modprobe.d/90-y900-ath12k.conf`：`options ath12k wowlan_enable=0`。Y900 的
  WCN7850/PEACH 固件在长时 s2idle + WoWLAN 后会 page fault/MHI SYS ERROR；禁用 WoWLAN
  让系统走普通 suspend/resume（需配套内核 `e2539e91c`（release universal 已包含）；见 [KNOWN-ISSUES.md](../../../docs/KNOWN-ISSUES.md)）。
- `usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable`：休眠前兜底清除运行时
  WoWLAN 配置（对旧模块/手动 `iw` 设置有效）。
- `etc/udev/rules.d/90-tb522fu-stylus-notify.rules`、
  `usr/local/libexec/tb522fu-stylus-notify`：离开/吸附/充电/满电的零常驻 udev→D-Bus
  通知；配合内核 `tb522fu_pen_charger` 的 `power_supply` (`tb522fu_stylus`) 使用，先关旧
  弹窗再发新通知，避免 DMS 吞掉过期 ID。
- `usr/local/bin/pen-charge-status`：直接读取 `/sys/class/power_supply/tb522fu_stylus` 与
  `/sys/module/tb522fu_pen_charger/parameters/`，不依赖 Python 守护进程。
- `usr/local/libexec/y900-zram-setup`、`etc/systemd/system/zram-swap.service`、
  `etc/sysctl.d/90-y900-zram.conf`：ZRAM 大小与 `vm.min_free_kbytes` 按 `MemTotal` 自适应
  （8+128、12+256 与 16+512 通用；当前 ZRAM 为 `MemTotal` 50%、上限 8GiB、下限 1GiB，旧固定 4G/64MB 配置不再使用）；DroidLoom memory-pressure 阈值同样按 RAM 缩放。
- 安装 `y900-porting-services` 1.0.0-15（或 Release userspace tar）会同时提供 `y900-zram-setup`。
- 安装 `y900-porting-services` 1.0.0-15 时会删除旧的
  `/etc/udev/hwdb.d/61-y900-nvt-pen.hwdb` 并刷新 `systemd-hwdb`(handwriting 分辨率
  已由 `nt36536.c` 原生上报)。
- `etc/tb522fu-aon-gaze/settings.json.example`：注视不息屏释放延迟示例。
- `etc/tb522fu/board`：内容 `lenovo-tb522fu`，服务/脚本的板型门禁文件，装到 `/etc/tb522fu/board`。
- `etc/greetd/config.toml.example`：可选 Dux greeter 登录页示例（需 greetd + dms-greeter，
  并先创建 `greeter` 系统用户/组；不用 greeter 时可直接 tty 登录运行 `niri-session`）。
- `etc/systemd/user/tb522fu-keyboard-rescan.service`：键盘保护盖开关切换时由 niri
  `switch-events` 触发，调用 `dms ipc call virtualKeyboard rescanKeyboards`。
- `etc/pacman.d/tb522fu.conf`：板端 `IgnorePkg` 保护清单，装到 `/etc/pacman.d/tb522fu.conf`
  并在 `/etc/pacman.conf` 的 `[options]` 加入 `Include = /etc/pacman.d/tb522fu.conf`。
- `etc/y900-local-sync.conf`、`etc/systemd/system/y900-local-sync.{path,service}`：
  `[y900-local]` 事件驱动 sync DB 刷新（inotify 监听 `y900-local.db.tar.gz`，只刷新本地源）。
- `wps-gpu/`：WPS Office Adreno Skia-EGL 强制开启脚本、pacman hook、回滚说明与
  参考实现；正式落地/更新走私有仓库 `KIDult2226/y900-local-pkgs` 的
  `packages/wps-office-cn`（pkgrel 2+ 内置 overlay，`build-local` 在 GitHub-hosted
  ALARM aarch64 容器构建并发布到 GitHub release（板端 `sync_release_repo.py` 同步到 `/srv/y900-local-repo`），CachyOS Package Installer 更新）。
  脚本通过 `bwrap` 私有 namespace 向 WPS 暴露假 DRM PCI ID（`1002:1900`），只给
  文档组件（`office6/{wps,et,wpp,wpspdf}`）注入 `-gfxhardware -forceskia`，融合宿主
  `wpsoffice /prometheus` 保持 Raster 以消除启动延迟；并缓存 `assocheck.sh`
  成功的 MIME/桌面关联检查，跳过每次组件启动的约 200 个 `gio/grep/awk` 子进程。
  需要 `wps-office-cn`、`bubblewrap`、`python`；本目录 `install.sh` 仅作应急修复。
- `etc/power-profiles-daemon.conf.d/90-y900-power.conf.example`：Y900
  `power-profiles-daemon` 0.30-10 示例（power-saver 40% 上限、schedutil rate limit
  100）；装到 `/etc/power-profiles-daemon.conf.d/90-y900-power.conf`，改后重启
  `power-profiles-daemon`。正式本地包配方在
  `y900-local-pkgs/packages/power-profiles-daemon`。
- `y900-porting-services` 1.0.0-15 还提供按需协议感知旁路控制器 `y900-charge` /
  `y900-charge-hold@.service` / `90-y900-charge.rules` 与 Dux `powerUsagePlugin`
  后端 `y900-bypass-bar` / `y900-bypass-bar.socket` / polkit policy；协议分类与安全边界见
  [CHARGING.md](../../../docs/CHARGING.md)。不会在开机或插电
  自动开启。`/etc/y900-bypass-pm5` 只能在物理 PM5 验收后手工生成（命令见
  `y900-local-pkgs/packages/y900-porting-services/README.md` 和
  `configs/y900/dms/plugins/powerUsagePlugin/README.md`）。
- `dms/plugins/powerUsagePlugin/`：Y900 旁路供电 overlay（`BypassController`、
  `BypassTarget`、`PowerWidget`、`PowerService`、`ChargePulse`、`plugin.json` 等），
  先安装上游 `powerUsagePlugin` 后覆盖到 `~/.config/dms/plugins/powerUsagePlugin/`；
  依赖 `polkit`、`inotify-tools` 与 `y900-porting-services` 的 root 后端。
- `dux-handwriting/`：Zinnia 手写识别 D-Bus 服务源码和配方；默认空闲 120 秒退出并卸载模型，
  下次 D-Bus 调用自动重启。
- `wps-office-cn/`：官方 WPS 365 ARM64 `.deb` 的历史参考副本（当前 `pkgrel=1`，**不是**最新配方）；
  唯一正式配方在私有 `KIDult2226/y900-local-pkgs` 的 `packages/wps-office-cn`（`pkgrel=2+`
  含 `wps-gpu` overlay，由 `[y900-local]` 构建发布）；不随仓库分发 `.deb` 二进制。
