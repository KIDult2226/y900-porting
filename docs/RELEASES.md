# 当前发布与分发清单

所有 release 都链接回本 hub。完整复现流程见 [REPRODUCE.md](REPRODUCE.md)，两条线仓库见
[Y900.md](Y900.md) / [UNIVERSAL.md](UNIVERSAL.md)，打包与更新路径见
[PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。历史 release 保留在各仓库 Releases 页面。

## 当前分发源（2026-12-24）

| 源 | 仓库 / 分支 | 内容 | 更新路径 |
|---|---|---|---|
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs) `main`（当前含相机合并、GitHub release 修复/校验、`y900-porting-services`、`power-profiles-daemon 0.30-9` 配方；具体提交以远端 main 为准） | `packages/` + `inventory.json`;Y900 ARM64 runner 原生构建 `repo-add --remove` 到 `/srv/y900-local-repo`;含 `cmb-firmbank`/`denial-wine`、`dux-camera`/`braun`、GitHub release/tag 自动更新(kitty/niri-screenshare)、`scripts/validate_inventory.py` | `build-local.yml`(每日 schedule + 手动 dispatch,concurrency 串行);`scripts/update_upstream.py` 自动更新 WPS/ToDesk/GitHub release/tag,失败跳过;板端 `y900-local-sync.path` 事件刷新;GUI Update all |
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) `main` `1adc18e`；发布分支 `release/tablet-ux-20261223` `d55d957`；最新 release `desktop-2026.12.23.1` | 双架构桌面栈；`stacks/desktop.json` pin：niri `04c58655`、Dux Shell `c9266aa4`（main；release `desktop-2026.12.23.1` 仍为 `433abc6a`，待重建）、qml-common `bcbf973`、dux-files `4fd25ca`、qt-runtime `9de2683`、Quickshell `9b0f339b`、Zones `8c16a42`、虚拟键盘 `e09d36d3`；release 含 aarch64 7 个 + x86_64 7 个包、`y900.db`、`stack.json`、`SHA256SUMS` | `build-all.yml` 手动 dispatch 后发布 GitHub Release；板端 `[y900]` 指向 `releases/latest/download`；`publish-pacman-repo.yml` 重建 `y900.db` |
| `y900-porting` | `main`（本仓库） | `flash/arch` 脚本/overlay/manifest、`gpt-part-info.py`、`board/self-update.sh`、配置模板；内核/boot_b/userspace 由 `board/self-update.sh` 从 `KIDult2226/linux` 最新合适 release 自动选择（不写死 tag） | 新安装按 [REPRODUCE.md](REPRODUCE.md) 2.1–2.9；板端自更新见 2.10（`--plan` 预览、`RELEASE_TAG` 可固定）；旧 `arch-kit-*` 仅历史回退 |
| [`linux`](https://github.com/KIDult2226/linux) | `y900/loom10` head `e2539e91c`（相机 + ath12k WoWLAN/resume 修复 + 原生手写笔分辨率/CPS8601 充电/UPower） | 从 [Releases](https://github.com/KIDult2226/linux/releases) 选择最新且资产齐备的 portable release（`Image`/`modules.tar.gz`/DTB/`boot_b-*.img`/`y900-*userspace-*.tar.gz`/`SHA256SUMS`；具体 tag 与 userspace 文件名随发布变化，脚本自动选择）；SKU 通用（8+128/12+256/16+512）；详见 [REPRODUCE.md 2.10](REPRODUCE.md#210-板端自更新release-直装与回退)；板端待复验 | 本机 `y900/build-kernel.sh` 构建后上传；fork 仓库 Actions 被禁用；板端/新装用 portable `boot_b`，按 [REPRODUCE.md](REPRODUCE.md) 2.5–2.10 安装/更新；旧 release 仅历史 |

## `[y900-local]` 代表性已发布包（板端 `/srv/y900-local-repo`，2026-12-24 只读核查）

| 包 | 当前仓库版本 | 更新/来源 |
|---|---|---|
| `kitty` | `0.51.1-4` | `KIDult2226/kitty` GitHub Release 资产；`update.type=github-release` 自动更新（改 tag/asset/hash/pkgrel） |
| `niri-screenshare` | `0.2.5-1` | `pantarune/niri-screenshare` tag 源码；`update.type=github-tag-archive` 自动更新 |
| `wemeet-bin` | `3.26.10.401-9` | 腾讯会议 ARM64 deb repack（含 niri 缩放/屏幕共享补丁）；版本升级需更新 `pkgver`/哈希/patch |
| `mark-shot-dux` | `0.2.9.r433.g2763594c-1` | `mark-shot` fork 缓存源码 + VAAPI H.264 补丁；更新缓存后手动重建 |
| `dux-gallery` | `0.0.0.r20.g2c2e1a33-1` | 本地源码/model 缓存；按 `packages/dux-gallery/BUILD.md` 刷新 |
| `dux-camera` / `braun` | `0.1.0.r29.g1df5c1e-1` / `2026.12.23.r19-1`（相机分支已合入 `y900-local-pkgs` main，内核相机分支仍由相机 session 推进） | 改源码后刷新缓存/`pkgver`；`braun` 为 `build: manual` |
| `gnome-clocks` | `51.0-10` | 本地 fork 源码缓存（节假日跳过 + RTC 唤醒） |
| `dux-plugin-transfer-shelf` | `1.0.0.r19.gdc5c344e-1` | GitHub `main` git source，每日调度重建 |
| `cmb-firmbank` / `denial-wine` / `denial-fex-wine` | `12.0.0.7-1` / `12.0.rc1-1` / `2612-1` | 本地缓存 repack；`cmb-firmbank` 需内核 `CONFIG_HIDRAW=y` |
| `wps-office-cn` / `todesk-bin` | `12.1.2.30327-2` / `5.2.5.0-3` | AUR/CDN 自动刷新（`update_wps`/`update_todesk`）；板端当前待更新:`wps 12.1.2.30327-1 -> 2`、`todesk 5.2.4.0-3 -> 5.2.5.0-3` |
| `y900-porting-services` | `1.0.0-7`（当前） | 本地 helper 包；1.0.0-4 新增手写笔 UPower/udev 通知、`pen-charge-status` 与旧 NVT hwdb 清理，1.0.0-5 增加自适应 `y900-zram-setup`，1.0.0-6 增加按需 `y900-charge`/`y900-bypass-bar` 旁路后端、动态 active UID/socket 与 polkit/socket 安装，1.0.0-7 将自适应 ZRAM 调到 `MemTotal` 50%（上限 8GiB、下限 1GiB）避免微信/QQ 与后台应用用尽 4G swap；具体版本以 `[y900-local]` 构建结果为准 |
| `v4l2loopback-y900` | `0.15.4-2` | 预编译内核模块；内核更新后按同内核树重建（`manual`，需 `allow_manual=true`） |
| `niri-screenshare` / `dux-handwriting` / `dux-imefocus` | 已发布 | 本地/上游源码配方 |

完整包列表、类别与手工/自动边界见私有仓库 `inventory.json` 和 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。

## 其他 GitHub Release / 外部包

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) | `v2.2.1+5705-arm64`（tag 为历史名） | x86_64：`PiliPlus_linux_2.2.1+5705_amd64.{AppImage,deb,rpm,tar.gz}`；ARM64：`PiliPlus_linux_2.2.1+5705_arm64.{deb,tar.gz}` | Linux x86_64 + ARM64 双架构，纯 Wayland + 硬解 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`、`SHA256SUMS` | Wayland 触摸截图/钉图/OCR |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`、`SHA256SUMS` | Dux/Material 3 mpv 配置与面板 LUT/HDR |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218`；当前 `main` `9703a21`、`linux-egl-fix` `ef118a1` | `media-kit-linux-egl-fix-20261218.tar.gz`、`SHA256SUMS` | Linux EGL 硬件渲染修复（库）；release 为旧分支快照 |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | 源码快照 | Dux 插件；当前 `main` 可复制到 plugins |
| DroidLoom（`droidloom-base/gapps/image/runtime`） | 上游 `denialwm/droidloom` release | 上游 Android 镜像/运行时 | 外部源；Y900 fork 的 `contrib/y900/` 与平台脚本见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md) |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 源码 `main` `4d91541` | 插件目录 + `install.sh --system` | 键盘 RGB、AW22127 灯环、PM8550 手电筒、原厂 AON 注视不息屏、电源策略补丁 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | 源码 `main` `dc5c344` | 插件目录（或 `[y900-local]` 包） | DMS 剪贴板浮动侧栏/中转站 |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | 源码 `main` `ef8c4b4` | 插件目录 | DMS 网络面板 Wi-Fi 二维码扫描 |
| [droidloom](https://github.com/KIDult2226/droidloom) | 源码 `main` `c7e183f` | 源码 + `contrib/y900/` | 无 fork release；按上游 install.sh 装运行时；memory-pressure 阈值按 MemTotal 自适应 |

## 安装与校验

- 配置两个源；`pacman -Syu` 或 GUI Update all。`[y900]` 与 `[y900-local]` 均未签名（`SigLevel = Optional TrustAll`），release 资产先核对 `SHA256SUMS`。
- 内核/`boot_b`/用户态模板/companion 安装与更新统一见 [REPRODUCE.md](REPRODUCE.md) 2.5–2.10：从 release 拉取、校验 `SHA256SUMS`、备份 `boot_b`/companion、安装后回读 SHA-256；`boot_b` 为 portable root-id，8+128/12+256/16+512 通用；全量自更新自动安装 NPU/IRIS/相机/AON/PM3 companion。
- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)，尚未推送到 AUR；发布前直接用 `[y900]` 或 release 里的包。
- 最新合适内核 release 由 [Releases](https://github.com/KIDult2226/linux/releases) 按资产自动发现（`board/self-update.sh --plan`；portable `boot_b`/userspace/companion，具体 tag 随发布变化），历史 release 由仓库 Releases 页面追溯；旧 `arch-kit-*` 的 boot_b 仅作历史首启回退。发布/严格 root-id 构建见 [BUILD.md](BUILD.md)。
