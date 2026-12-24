# 当前发布与分发清单

所有 release 都链接回本 hub。完整复现流程见 [REPRODUCE.md](REPRODUCE.md)，两条线仓库见
[Y900.md](Y900.md) / [UNIVERSAL.md](UNIVERSAL.md)，打包与更新路径见
[PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。历史 release 保留在各仓库 Releases 页面。

## 当前分发源（2026-12-24）

| 源 | 仓库 / 分支 | 内容 | 更新路径 |
|---|---|---|---|
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs) `main` `ecadc76`(含相机分支合并 `456605d`、GitHub release 修复/校验、`y900-porting-services 1.0.0-4` WoWLAN+手写笔支持) | `packages/` + `inventory.json`;Y900 ARM64 runner 原生构建 `repo-add --remove` 到 `/srv/y900-local-repo`;含 `cmb-firmbank`/`denial-wine`、`dux-camera r29`/`braun r19`、GitHub release/tag 自动更新(kitty/niri-screenshare)、`scripts/validate_inventory.py` | `build-local.yml`(每日 schedule + 手动 dispatch,concurrency 串行);`scripts/update_upstream.py` 自动更新 WPS/ToDesk/GitHub release/tag,失败跳过;kitty 重建 workflow `51391250509` 已成功验证校验→更新→构建→repo-add;板端 `y900-local-sync.path` 事件刷新;GUI Update all |
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) `main` `c03ab8e`；发布分支 `release/tablet-ux-20261223` `bc91c94`；最新 release `desktop-2026.12.23.1` | 双架构桌面栈；`stacks/desktop.json` pin：niri `04c58655`、Dux Shell `433abc6a`、qml-common `bcbf973`、dux-files `4fd25ca`、qt-runtime `9de2683`、Quickshell `9b0f339b`、Zones `8c16a42`、虚拟键盘 `e09d36d3`；release 含 7 个 aarch64 包、`y900.db`、`stack.json`、`SHA256SUMS` | `build-all.yml` 手动 dispatch 后发布 GitHub Release；板端 `[y900]` 指向 `releases/latest/download`；`publish-pacman-repo.yml` 重建 `y900.db` |
| `y900-porting` | `main`（本仓库）；最新 release [`arch-kit-20261224`](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261224) | `flash/arch` 更新脚本/overlay/manifest → `y900-arch-flash-kit-20261224.tar.gz`（已更新 `make-root-id.sh` UUID 归一化修复，sha256 `98bd7154…`）；`boot_b-y900-loom10-20261224-camera.img`（参考 rootfs，sha256 `7824bab9…`）；`SHA256SUMS`；参考机已用该 boot_b 启动 `#86` | 新安装/复现用 `main` 与 `arch-kit-20261224`；`arch-kit-20261221` 仅作旧版无 root-check 的 boot_b 首启回退 |
| [`linux`](https://github.com/KIDult2226/linux) | `y900/loom10` head `4a16c234f`（相机 + ath12k WoWLAN/resume 修复 + 原生手写笔分辨率/CPS8601 充电/UPower） | 最新 release [`y900-loom10-20261224-stylus`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-stylus)（含 Image/initramfs、modules、DTB、NPU/IRIS/Gaze/AON/rear-capture、`SHA256SUMS`，另含 `boot_b-y900-loom10-20261224-stylus.img` 与 `y900-stylus-userspace-20261224.tar.gz`，供板端联网自更新）；详见 [BOARD-SELF-UPDATE.md](BOARD-SELF-UPDATE.md)；手写笔/`tb522fu_pen_charger` 与 WiFi 修复待板端更新复验 | 本机 `y900/build-kernel.sh` 构建后上传；fork 仓库 Actions 被禁用；新安装按 `flash/arch/make-root-id.sh` 生成自己的 root-id；旧 release `1023-gaze` 仅历史；ISSUE-1 见 [KNOWN-ISSUES.md](KNOWN-ISSUES.md) |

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
| `y900-porting-services` | `1.0.0-4` | 本地 helper 包；1.0.0-4 新增手写笔 UPower/udev 通知、`pen-charge-status` 与旧 NVT hwdb 清理，并保留 `ath12k.wowlan_enable=0` + system-sleep hook（板端当前装 1.0.0-2，1.0.0-4 待 runner 在线构建） |
| `v4l2loopback-y900` | `0.15.4-2` | 预编译内核模块；内核更新后按同内核树重建（`manual`，需 `allow_manual=true`） |
| `niri-screenshare` / `dux-handwriting` / `dux-imefocus` | 已发布 | 本地/上游源码配方 |

完整包列表、类别与手工/自动边界见私有仓库 `inventory.json` 和 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。

## 其他 GitHub Release / 外部包

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) | `v2.2.1+5705-arm64` | `PiliPlus_linux_2.2.1+5705_arm64.deb`、`.tar.gz` | ARM64 Linux，纯 Wayland + 硬解 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`、`SHA256SUMS` | Wayland 触摸截图/钉图/OCR |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`、`SHA256SUMS` | Dux/Material 3 mpv 配置与面板 LUT/HDR |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218`；当前 `main` `9703a21`、`linux-egl-fix` `ef118a1` | `media-kit-linux-egl-fix-20261218.tar.gz`、`SHA256SUMS` | Linux EGL 硬件渲染修复（库）；release 为旧分支快照 |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | 源码快照 | Dux 插件；当前 `main` 可复制到 plugins |
| DroidLoom（`droidloom-base/gapps/image/runtime`） | 上游 `denialwm/droidloom` release | 上游 Android 镜像/运行时 | 外部源；Y900 fork 的 `contrib/y900/` 与平台脚本见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md) |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 源码 `main` `4d91541` | 插件目录 + `install.sh --system` | 键盘 RGB、AW22127 灯环、PM8550 手电筒、原厂 AON 注视不息屏、电源策略补丁 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | 源码 `main` `dc5c344` | 插件目录（或 `[y900-local]` 包） | DMS 剪贴板浮动侧栏/中转站 |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | 源码 `main` `ef8c4b4` | 插件目录 | DMS 网络面板 Wi-Fi 二维码扫描 |
| [droidloom](https://github.com/KIDult2226/droidloom) | 源码 `main` `0b5a9d8` | 源码 + `contrib/y900/` | 无 fork release；按上游 install.sh 装运行时 |

## 安装与校验

- 配置两个源；`pacman -Syu` 或 GUI Update all。`[y900]` 与 `[y900-local]` 均未签名（`SigLevel = Optional TrustAll`），release 资产先核对 `SHA256SUMS`。
- 内核按 [BUILD.md](BUILD.md)：board 上保留上一版 `boot_b` 备份；NPU/IRIS/Gaze/AON 模块必须与内核 release 同步安装；新安装需用自己的 root-id。
- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)，尚未推送到 AUR；发布前直接用 `[y900]` 或 release 里的包。
- 最新 release 为 `arch-kit-20261224`、`y900-loom10-20261224-stylus`、`y900-loom10-20261224-wifi-fix` 与相机基线 `y900-loom10-20261224-camera`；`arch-kit-20261221` 仅保留 `boot_b-y900-loom10-20261219-1023-gaze.img` 作为旧 root-check 首启回退（其 `flash/arch` 脚本为 2026-12-21 旧版，不再用于复现）。新 `boot_b` 默认绑定参考机 rootfs，其他 rootfs 请在 `build-kernel.sh` 传 `Y900_ROOT_ID_FILE` 重建或用旧 boot_b 首启后升级。
