# 当前发布与分发清单

所有 release 都链接回本 hub。完整复现流程见 [REPRODUCE.md](REPRODUCE.md)，两条线仓库见
[Y900.md](Y900.md) / [UNIVERSAL.md](UNIVERSAL.md)，打包与更新路径见
[PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。废弃、草稿、缺 `boot_b`/userspace 的不完整 release、带危险属主目录 userspace 的旧 `stylus` release 以及被取代的旧 release 已清理；当前只保留每线的规范当前 release。

## 当前分发源（2026-12-26；版本号以 Releases/latest 与 `stacks/desktop.json` 为准）

| 源 | 仓库 / 分支 | 内容 | 更新路径 |
|---|---|---|---|
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs) `main`（仅开发/参考机 staging；公开设备安装使用 `y900-porting` 公开 `y900-device-support-*` release 的预编译包，源码在公开 `packages/`，见 [PUBLIC-RELEASE-POLICY.md](PUBLIC-RELEASE-POLICY.md)） | `packages/` + `inventory.json` + GitHub release 预编译包;**Y900 绝不编译**，由 `sync_release_repo.py` 下载 release 预编译包到 `/srv/y900-local-repo`（保留 manual 包）并 `repo-add` 建索引;源码/模型输入在私有 prerelease `build-inputs`；硬件/服务包同步公开 `y900-porting/packages/` 与公开 release | `build-local.yml`(**仅 GitHub-hosted `ubuntu-24.04-arm` 原生 ALARM aarch64 容器**，无 cron，手动 dispatch 带 `release_tag`/`changelog`；正式 release 累积继承上一稳定 release 的未重建包，latest 以 Releases 为准);`update_upstream=true` 可选刷新元数据;板端 `y900-local-sync.path` 事件刷新;GUI Update all |
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) `main`（唯一发布分支，以 `stacks/desktop.json` 为 pin 源，不写死 commit）；latest 以 Releases 为准 | 双架构桌面栈；`Dux Shell` 含控制中心触摸选块/调尺寸、锁屏空白门控、双击熄屏与竖屏时钟、`dms.service` 忽略旧 `DMS_SHELL_DIR`、epoch=1 升级修复；release 含 aarch64 7 个 + x86_64 7 个包、`y900.db`、`stack.json`、`SHA256SUMS`（具体 commit pin 以 `stacks/desktop.json`/release `stack.json` 为准） | `build-all.yml` 手动 dispatch 后发布 GitHub Release；板端 `[y900]` 指向 `releases/latest/download`；`publish-pacman-repo.yml` 重建 `y900.db` |
| `y900-porting` | `main`（本仓库） | `flash/arch` 脚本/overlay/manifest、`gpt-part-info.py`、`board/self-update.sh`、配置模板；内核/boot_b/userspace 由 `board/self-update.sh` 从 `KIDult2226/linux` 最新合适 release 自动选择（不写死 tag） | 新安装按 [REPRODUCE.md](REPRODUCE.md) 2.1–2.9；板端自更新见 2.10（`--plan` 预览、`RELEASE_TAG` 可固定）；旧 `arch-kit-*` 已清理废弃 |
| [`linux`](https://github.com/KIDult2226/linux) | `y900/loom10`（默认分支，具体 head 随提交更新，不写死 commit；含相机、WoWLAN、手写笔/充电等主线修复） | 从 [Releases](https://github.com/KIDult2226/linux/releases) 选择最新且资产齐备的 portable release（`Image`/`modules.tar.gz`/DTB/`boot_b-*.img`/`y900-*userspace-*.tar.gz`/`SHA256SUMS`；具体 tag 与 userspace 文件名随发布变化，脚本自动选择）；SKU 通用（8+128/12+256/16+512）；详见 [REPRODUCE.md 2.10](REPRODUCE.md#210-板端自更新release-直装与回退)；板端待复验 | 发 release 用 GitHub-hosted `loom10-build.yml`（默认分支 `y900/loom10`，手动 `workflow_dispatch` 传 `release_tag` + `changelog`，自动产出完整资产与 changelog）；GitHub 无法编译时在工作站交叉编译，校验通过后直接用 `flash/arch/board/publish-host-kernel-release.sh` 发布完整 release；小步测试可本机交叉编译推板测试；板端用 portable `boot_b`，按 [REPRODUCE.md](REPRODUCE.md) 2.5–2.10 安装/更新；旧 release 仅历史 |

### 公开 release 二进制资产（其它 Y900 设备的主安装路径）

公开 release [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
除固件/runtime/模型 tar 外，还直接提供预编译 aarch64 pacman 包：
`braun`、`dux-camera`、`y900-fd-3a 0.1.9`（公开 release 预编译与 `packages/` 源码同版本；含 VFE dma-buf→EGL 预览与多 context 修复）、
`y900-porting-services 1.0.0-15`、`power-profiles-daemon 0.30-10`、
`y900-dolby-dap 1.0.0-4`、`y900-audio-firmware 1.0.0-1`、
`tb522fu-desktop-policy`、`dux-lenovo-extras`，以及 `tb522fu-camera-loom10.service`、
`install-y900-public-support.sh`、`safe_pacman_install.py`、`SHA256SUMS`。
源码/配方在公开仓库 `packages/`；`docs/REPRODUCE.md` 2.9.0 给出不依赖私有源的直装命令。
规则见 [`PUBLIC-RELEASE-POLICY.md`](PUBLIC-RELEASE-POLICY.md)（release 必须带二进制资产 + 中英双语 notes；
硬件资源不得只留私有仓库；Y900 绝不编译）。

## `[y900-local]` 代表性已发布包（开发/参考机 staging；公开安装已不再依赖）

| 包 | 当前仓库版本 | 更新/来源 |
|---|---|---|
| `kitty` | `0.51.1-4` | `KIDult2226/kitty` GitHub Release 资产；`update.type=github-release` 自动更新（改 tag/asset/hash/pkgrel） |
| `niri-screenshare` | `0.2.5-1` | `pantarune/niri-screenshare` tag 源码；`update.type=github-tag-archive` 自动更新 |
| `wemeet-bin` | `3.26.10.401-9` | 腾讯会议 ARM64 deb repack（含 niri 缩放/屏幕共享补丁）；版本升级需更新 `pkgver`/哈希/patch |
| `mark-shot-dux` | `0.2.9.r433.g2763594c-1` | `mark-shot` fork 缓存源码 + VAAPI H.264 补丁；更新缓存后手动重建 |
| `dux-gallery` | `0.1.2-1`（Y900 板端当前 0.1.1-1，v0.1.2 pending-board） | 公共 [`dux-gallery`](https://github.com/KIDult2226/dux-gallery) release `dux-wayland-v0.1.2`（x86_64/aarch64 双架构包 + 源码）；`[y900-local]` 由源码包 + 公开模型 release 构建（CP523 0.1.1 板端 14/14 PASS：QNN HTP 默认、HDR Auto/On/Off）；CP525 v0.1.2 主机 XDNA EP 修复；更新走 release/latest |
| `dux-camera` / `braun` | `0.1.0.r46.gcd138e8-1` / `2026.12.25.r26-1` | `dux-camera` 最新帧消费/异步特效/SHM 持久纹理/并行照片 develop/qcom-jenc；`braun` 为 `build: manual`，并行 develop/快速 AF/GPU demosaic；版本以 `[y900-local]` 最新累积 release 为准 |
| `gnome-clocks` | `51.0-10` | [`KIDult2226/gnome-clocks`](https://github.com/KIDult2226/gnome-clocks/tree/y900) fork `y900` 分支源码构建（节假日跳过 + RTC 唤醒） |
| `dux-plugin-transfer-shelf` | `1.0.0.r19.gdc5c344e-1` | GitHub `main` git source，手动 dispatch `build-local.yml` 构建 |
| `cmb-firmbank` / `denial-wine` / `denial-fex-wine` | `12.0.0.7-1` / `12.0.rc1-1` / `2612-1` | 本地缓存 repack；`cmb-firmbank` 需内核 `CONFIG_HIDRAW=y` |
| `wps-office-cn` / `todesk-bin` | `12.1.2.30327-2` / `5.2.5.0-3` | AUR/CDN 自动刷新（`update_wps`/`update_todesk`）；板端当前待更新:`wps 12.1.2.30327-1 -> 2`、`todesk 5.2.4.0-3 -> 5.2.5.0-3` |
| `power-profiles-daemon` | `0.30-10` | Y900/SCMI 补丁版本；已不再在 `tb522fu-desktop-policy` 的 `IgnorePkg` 中，后续可直接由 `[y900-local]` 更新 |
| `tb522fu-desktop-policy` | `20261225-1` | 提供 ABI/升级策略与 `/etc/pacman.d/tb522fu.conf`；移除 PPD 忽略规则；由 GitHub-hosted 构建 |
| `y900-porting-services` | `1.0.0-15` | 本地 helper 包；1.0.0-4 新增手写笔 UPower/udev 通知、`pen-charge-status` 与旧 NVT hwdb 清理，1.0.0-5 增加自适应 `y900-zram-setup`，1.0.0-6 增加按需 `y900-charge`/`y900-bypass-bar` 旁路后端、动态 active UID/socket 与 polkit/socket 安装，1.0.0-7 将自适应 ZRAM 调到 `MemTotal` 50%（上限 8GiB、下限 1GiB）；1.0.0-8 把 `zram-swap.service` 与 `90-y900-zram.conf` 纳入包并去掉 `Before=swap.target` 修复 systemd ordering cycle；1.0.0-10 移除非原厂阈值 helper/unit，保留手动协议感知旁路（PD/PD_DRP/PD_PPS 高压边界，DCP/CDP/BrickID，HVDCP/QC2/QC3/QC3.5，未知/Type-C 2A/12W，SDP/ACA 拒绝；无 identity 时 PD-only 回退）并只走原厂 `charging_enable` property 9 hold；具体版本以 `[y900-local]` 构建结果为准 |
| `y900-audio-firmware` | `1.0.0-1` | 公开仓库 `audio/firmware/TB522FU-skt-tplg.bin`（Y900/TB522FU 拓扑，SHA `c6bcf812…`）；`[y900-local]` 配方从公开 raw 源取件；`aw88461_acf.bin`/`sp-bank.bin`/`sp-re.bin` 同目录公开，设备系列说明见 [DEVICE-SPECIFIC-ASSETS.md](DEVICE-SPECIFIC-ASSETS.md) |
| `v4l2loopback-y900` | `0.15.4-2` | 预编译内核模块；内核更新后按同内核树重建（`manual`，需 `allow_manual=true`） |
| `niri-screenshare` / `dux-handwriting` / `dux-imefocus` | 已发布 | 本地/上游源码配方 |

完整包列表、类别与手工/自动边界见私有仓库 `inventory.json` 和 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。

## 其他 GitHub Release / 外部包

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [dux-gallery](https://github.com/KIDult2226/dux-gallery/releases/tag/dux-wayland-v0.1.2) | `dux-wayland-v0.1.2` | `dux-gallery-0.1.2-1-{aarch64,x86_64}.pkg.tar.zst`、源码包/`PKGBUILD`、`SHA256SUMS`；模型 release `dux-gallery-models-v1`（`dux-gallery-models.tar.zst`，SHA-256 `65243a95…`） | 通用触控相册（非 Dux 官方应用）：NPU→GPU→CPU 设备选择、按需 HDR、中英文 UI |
| [y900-porting device support](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226) | `y900-device-support-20261226` | 预编译 aarch64 pacman 包（`y900-porting-services`、`y900-fd-3a`、`dux-camera`、`braun`、`power-profiles-daemon`、`y900-dolby-dap`、`y900-audio-firmware`、`tb522fu-desktop-policy`、`dux-lenovo-extras`）+ 音频/CDSP 固件、NPU runtime、wowtype 源码/运行时、`tb522fu-camera-loom10.service`、`install-y900-public-support.sh`、`safe_pacman_install.py`、`SHA256SUMS`；Dux Gallery 模型不在此 release（见 [`dux-gallery` release `dux-gallery-models-v1`](https://github.com/KIDult2226/dux-gallery/releases/tag/dux-gallery-models-v1)） | Y900/TB522FU 硬件/服务公开二进制与固件；中英双语 notes；源码在 `packages/`；设备系列标注见 [DEVICE-SPECIFIC-ASSETS.md](DEVICE-SPECIFIC-ASSETS.md) 与 [PUBLIC-RELEASE-POLICY.md](PUBLIC-RELEASE-POLICY.md) |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705) | `v2.2.1+5705` | x86_64：`PiliPlus_linux_2.2.1+5705_amd64.{AppImage,deb,rpm,tar.gz}`；ARM64：`PiliPlus_linux_2.2.1+5705_arm64.{deb,tar.gz}` | Linux x86_64 + ARM64 双架构，纯 Wayland + 硬解 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`、`SHA256SUMS` | Wayland 触摸截图/钉图/OCR |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`、`SHA256SUMS` | Dux/Material 3 mpv 配置与面板 LUT/HDR |
| [media-kit](https://github.com/KIDult2226/media-kit/tree/linux-egl-fix) | git 分支 `linux-egl-fix`（PiliPlus 按 commit pin；旧源码快照 release `y900-20261218` 已清理） | git clone / 源码构建（在构建机，不在 Y900 编译） | Linux EGL 硬件渲染修复（库），被 PiliPlus pin |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | `Network-Indicator-y900-20261218-r2.tar.gz`、`SHA256SUMS`（旧 `y900-20261218` 已清理） | DMS 网络插件目录包；也可复制仓库 `main` 到 `~/.config/dms/plugins/` |
| DroidLoom（`droidloom-base/gapps/image/runtime`） | 上游 `denialwm/droidloom` release | 上游 Android 镜像/运行时 | 外部源；Y900 fork 的 `contrib/y900/` 与平台脚本见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md) |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 源码 `main` `4d91541` | 插件目录 + `install.sh --system` | 键盘 RGB、AW22127 灯环、PM8550 手电筒、原厂 AON 注视不息屏、电源策略补丁 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | 源码 `main` `dc5c344` | 插件目录（或 `[y900-local]` 包） | DMS 剪贴板浮动侧栏/中转站 |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | 源码 `main` `ef8c4b4` | 插件目录 | DMS 网络面板 Wi-Fi 二维码扫描 |
| [droidloom](https://github.com/KIDult2226/droidloom) | release `y900-inputflinger-20261224`、`y900-icon-mask-20261224`（PKGBUILD 直接 pin）；源码 `main` | `libinputflinger.so`/脚本与图标遮罩 APK；`contrib/y900/` | 这两组 release 被 `y900-local-pkgs` PKGBUILD 固定引用，保留；上游运行时按 install.sh 安装（不在 Y900 编译） |

## 安装与校验

- 其它 Y900 设备按 [REPRODUCE.md 2.9.0](REPRODUCE.md) 从公开 release 下载预编译包/固件/runtime 直装（`[y900-local]` 只是开发机可选 staging，不再必需）；校验 `SHA256SUMS` 后再安装；release notes 要求中英双语（见 [PUBLIC-RELEASE-POLICY.md](PUBLIC-RELEASE-POLICY.md)）。
- 内核/`boot_b`/用户态模板/companion 安装与更新统一见 [REPRODUCE.md](REPRODUCE.md) 2.5–2.10：从 release 拉取、校验 `SHA256SUMS`、备份 `boot_b`/companion、安装后回读 SHA-256；`boot_b` 为 portable root-id，8+128/12+256/16+512 通用；全量自更新自动安装 NPU/IRIS/相机/AON/PM3 companion。
- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)，尚未推送到 AUR；发布前直接用 `[y900]` 或 release 里的包。
- 最新合适内核 release 由 [Releases](https://github.com/KIDult2226/linux/releases) 按资产自动发现（`board/self-update.sh --plan`；当前规范 release 带 portable `boot_b`、安全 userspace、全部 companion 与 `SHA256SUMS`），后续新 release 优先由 GitHub-hosted `loom10-build.yml` 发布；GitHub 无法编译时工作站编译通过后用 `flash/arch/board/publish-host-kernel-release.sh` 发布同一契约的完整 release；旧不完整/废弃 release 已清理。发布/严格 root-id 构建见 [BUILD.md](BUILD.md)。
