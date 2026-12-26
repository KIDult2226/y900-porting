# Y900 / Universal 打包矩阵与更新路径

[返回 Hub](../README.md) · [打包标准](PACKAGING-STANDARD.md) · [复现教程](REPRODUCE.md) · [子仓库](REPOS.md)

这份矩阵把**每个仓库/应用**映射到实际分发路径，避免“源码在 repo、安装靠手工、更新靠记忆”的断层。
两条 pacman 源并存，职责不同：

| 源 | 仓库 | 配置 | 内容 |
|---|---|---|---|
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) Release（`releases/latest/download`） | 双架构桌面栈的 `y900.db` | 7 个栈包:niri-dux-touch / dux-shell-touch / dux-files-touch / dux-qt-runtime-git / quickshell-git / dux-plugin-zones / dux-plugin-virtualkeyboard |
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs)（**开发/参考机 staging**；公开设备安装用 `y900-porting` 的公开 `y900-device-support-*` release 中预编译二进制包；规则见 [PUBLIC-RELEASE-POLICY.md](PUBLIC-RELEASE-POLICY.md)） | 板端 `/srv/y900-local-repo`（可选），`sync_release_repo.py` 同步 + `y900-local-sync.path` 事件刷新 | 开发 staging；公开硬件/服务包源码在 `packages/`，预编译包在公开 release（**Y900 绝不编译**） |

> `y900-porting` 负责文档、配置模板、刷机套件与内核/固件；内核与刷机镜像不进 pacman。公开硬件/服务包的源码在 `packages/`，预编译包随公开 `y900-device-support-*` release 发布；`y900-local-pkgs` 的 `inventory.json` 仅作开发 staging 清单，不得作为公开教程的唯一来源。

## 1. 桌面栈（`[y900]`，`desktop-env-forks`）

`desktop-env-forks/stacks/desktop.json` 是唯一 pin 源；当前 `main` `2f0a0e3`（旧 `release/tablet-ux-20261223` 分支已清理），最新 release 资产含 aarch64 7 个 + x86_64 7 个包与 `y900.db`。

| 组件 | 源仓库 | 栈 pin（`stacks/desktop.json`） | 包名 | 更新方式 |
|---|---|---|---|---|
| niri | `KIDult2226/niri` | `1edef727` | `niri-dux-touch` | 改 pin/合并后手动 `build-all.yml`（`arch=both|arm64`，传 `release_tag`）或本地构建；板端 `pacman -Syu` 从 `[y900]` 拉最新 release |
| Dux Shell | `KIDult2226/DankMaterialShell` | `1bd3f236` | `dux-shell-touch` | 含多显示器抽屉/弹窗先聚焦触发输出、系统监视器延迟建页、window-minimize/popup 动效与自动亮度＋注视不息屏快速设置；下一次双架构 release 生效 |
| Dux Files | `KIDult2226/dux-files` | `e98b15ae` | `dux-files-touch` | 同上 |
| Dux qml-common | `KIDult2226/dux-qml-common` | `a04d0ec2` | 由 Dux Shell/Files 构建时嵌入 | 同上（随依赖包） |
| Dux Qt Runtime | `KIDult2226/dux-qt-runtime` | `8c96c388` | `dux-qt-runtime-git` | 同上 |
| Quickshell | `quickshell-mirror/quickshell` | `9b0f339b` | `quickshell-git` | 上游 pin；随桌面栈构建 |
| Dux Zones | `KIDult2226/dux-zones` | `8c16a423` | `dux-plugin-zones` | 同上 |
| Dux 虚拟键盘 | `KIDult2226/dux-virtualkeyboard` | `6284c072` | `dux-plugin-virtualkeyboard` | 含空格滑动移动光标；下一次双架构 release 生效 |
| VAAPI 驱动 | `radxa-pkg/qcom-va-driver` | `1.2.0` | `qcom-va-driver` | 源码配方在 `desktop-env-forks/aur/qcom-va-driver`，**不在 `[y900]` release**；按需从 AUR 配方构建/本地安装，`IgnorePkg` 保护本地 ABI |
| Greeter | `duxlabs-dev/dux-greeter` | 外部 | `dux-greeter-git` | 继续外部（`desktop-env-forks/aur/dux-greeter-git` 或上游包）；不在 `[y900]` release；见 `tb522fu.conf` IgnorePkg |

`build-all.yml` 仍为手动 `workflow_dispatch`（遵循“不擅自触发公开 fork CI”）；`publish-pacman-repo.yml` 可在已有 release 上重建 `y900.db`。板端 `[y900]` 的 `Server = .../releases/latest/download` 直接以最新 release 作为更新源。

## 2. 本地包（`[y900-local]`，`y900-local-pkgs`）

类别、`build` 与 `recipe` 定义见私有仓库 `inventory.json` 与 `STANDARD.md`。自动更新在 `build-local.yml` 的每日 schedule 或手动 dispatch 前执行 `scripts/update_upstream.py`，失败保留旧配方与旧包。

### 2.1 自动跟踪（已接入 `update` 元数据）

| 包 | 源 | 更新机制 | 备注 |
|---|---|---|---|
| `kitty` | `KIDult2226/kitty` GitHub Release | `update.type=github-release`，匹配 `y900-*` tag 与 `kitty-<ver>-y900.<n>.tar.xz` 源码资产（忽略 `.pkg.tar.*`） | 改 `_release_tag`/`_release_asset`/sha256、自动 bump pkgrel；缓存 `~/.cache/y900-daily/apps/kitty` |
| `niri-screenshare` | `pantarune/niri-screenshare` GitHub tag archive | `update.type=github-tag-archive`，匹配 `vX.Y.Z` | 原生 aarch64 构建；上游 release 预编译仅 x86_64 |
| `wps-office-cn` | AUR `wps-office-365` + WPS CDN ARM64 deb | `update_wps` 查 AUR RPC；版本不变不 clone | 含 `wps-gpu` overlay（pkgrel≥2） |
| `todesk-bin` | AUR `todesk-bin` + ToDesk ARM64 deb | `update_todesk` 查 AUR 版本、下载并算 SHA-256 | AUR 无 aarch64 时由本仓库 repack |
| `dux-plugin-transfer-shelf` | `KIDult2226/dux-transfer-shelf` main | git source；动态 `pkgver()`，手动 dispatch 构建 | GitHub-hosted 构建或本机工作站拉取 GitHub main |

### 2.2 需刷新本地缓存/手工触发的配方

这些配方已登记在 `inventory.json`。源码/模型输入先在工作站打包上传到私有 prerelease `build-inputs`（不编译），更新 `pkgver`/`pkgrel`/`sha256sums`/`inventory.json`，然后触发 GitHub-hosted `build-local.yml`（传 `release_tag`/`changelog`）；Y900 只运行 `sync_release_repo.py` 同步预编译包。仅平板缓存有输入或私有硬件产物的标 `build: "manual"`，不在 Y900 重编：

| 包 | 来源/状态 | 更新触发 | 说明 |
|---|---|---|---|
| `gnome-clocks` | [`KIDult2226/gnome-clocks`](https://github.com/KIDult2226/gnome-clocks/tree/y900) fork（`y900` 分支，源自 `GNOME/gnome-clocks` 51.0） | 刷新 `gnome-clocks-src.tar.zst` 缓存 | 法定节假日跳过 + RTC alarm 唤醒 |
| `dux-gallery` | [`KIDult2226/dux-gallery`](https://github.com/KIDult2226/dux-gallery/releases/tag/dux-wayland-v0.1.2) release `dux-wayland-v0.1.2`（`dux-gallery-source-0.1.2.tar.zst`，双架构 pacman 包同时发布）；模型归档在本仓库 release `dux-gallery-models-v1`（`dux-gallery-models.tar.zst`，SHA-256 `65243a95…`，不提交 git、不塞进 pacman 包） | y900-local 配方 pin release tag/asset 与源码 SHA-256；模型改从公开 `dux-gallery` release `dux-gallery-models-v1` 下载 | NPU→GPU→CPU 识图设备选择、按需 HDR、双语 README/截图；非官方 Dux 应用；Y900 QNN 模型目录由系统提供。CP523：`y900-local-2026-12-26.6` 已装 `dux-gallery 0.1.1-1`，板端 14/14 PASS |
| `dux-camera` | 本地 `dux-camera`（r29 已合并入 `y900-local-pkgs` main；相机 session 持续迭代时以 `origin/main` 为准） | 刷新 src 缓存并 bump pkgver | 私有原厂美颜库/许可证不随包分发 |
| `mark-shot-dux` | `KIDult2226/mark-shot` fork `fc501193` | 工作站更新 `build-inputs` 源包后 GitHub-hosted 构建 | VAAPI H.264/GIF/尺寸回退修复 |
| `cmb-firmbank` | `build: "manual"`；app tar 只在平板缓存 | 平板已有包保留不重编；重建须在工作站备好 tar 上传 `build-inputs` | 需内核 `CONFIG_HIDRAW=y`；无后台服务 |
| `dux-handwriting`、`dux-imefocus`、`y900-porting-services` | 配方目录内 vendored 源码/脚本 | 直接改配方目录并 bump pkgrel | `y900-porting-services` 含 SD 挂载/侧键/键盘灯等 helper |
| `v4l2loopback-y900` | 本地预编译模块（对应当前内核） | 内核更新后用同一内核树重建模块并更新配方 | `build: manual`，workflow 需 `allow_manual=true` |
| `tb522fu-camera-isp`、`braun`、`gaze-y900`、`gaze-y900-camera-gui`、`wowtype-npu` | 私有 ISP/Gaze/QNN 产物或本地 overlay | 相机/Gaze session 产出后刷新 | 不在公开仓库分发私有二进制；按 `BUILD.md` 本地构建 |

### 2.3 上游 release / 外部源

| 项目 | 分发方式 | 更新方式 |
|---|---|---|
| DroidLoom（`droidloom-base/gapps/image/runtime`） | 上游 `denialwm/droidloom` release 仓库（外部源，`inventory` 标 `upstream-release`/`external`） | 按上游 install.sh/仓库更新；升级后恢复 Y900 `cell.json` 覆盖与自定义 IME/AndroidX jar |
| Dux 插件（`dms-wifi-qr-scanner`、`Network-Indicator` 等） | 复制到 `~/.config/dms/plugins/`（`dux-transfer-shelf` 已有本地包；`dux-lenovo-extras` 用 `install.sh --system`） | 仓库 main 更新后复制；后续新包按 `[y900-local]` 标准补配方 |
| `PiliPlus`、`mpv-dux-y900` | 各自 GitHub Release 资产（`pacman -U`/解包配置）；`media-kit` 按 git commit pin | 从 Release 下载最新资产；`media-kit` 由 PiliPlus 构建机拉取 pin commit |
| AUR / 外部包 | AUR 源码包**禁止在 Y900 上用 `yay`/`makepkg` 编译**；仅装工作站/GitHub-hosted 编好的预编译 `.pkg.tar.zst`（`pacman -U`），或上游 aarch64 预编译包 | 在工作站/GitHub-hosted 构建后上传 release 或 `pacman -U`；禁止 x86_64-only 配方冒充 aarch64 |
| 内核 `linux`（`y900/loom10`）+ `y900-porting` 刷机套件 | GitHub-hosted `loom10-build.yml` 发布的完整 `linux` Release + 仓库 `flash/arch/`；不是 pacman 包 | 见 [BUILD.md](BUILD.md) / [REPRODUCE.md](REPRODUCE.md)；Y900 只刷入/自更新预编译产物 |
| `xwayland-satellite` DnD fork | [`KIDult2226/xwayland-satellite`](https://github.com/KIDult2226/xwayland-satellite) `dnd-bridge` 分支（fork `Supreeeme/xwayland-satellite`，源码构建，无 `[y900-local]` 包） | 需要时从 fork `dnd-bridge` 构建安装；上游 `Supreeeme/xwayland-satellite` main 保持跟踪 |

## 3. 板端标准安装顺序（复现本机）

1. 按 [REPRODUCE.md](REPRODUCE.md) 刷入、扩盘、联网、建用户；
2. `/etc/pacman.conf` 同时配置 `[y900]`（以上 `/releases/latest/download`）与 `[y900-local]`（`file:///srv/y900-local-repo`）；
3. 用 `pacman -S` 安装桌面栈 `[y900]` 包与官方仓库常用依赖（不跑 `yay`/`makepkg` 编译）；
4. 安装本地包（按需）：
   ```bash
   sudo pacman -Sy
   sudo pacman -S --needed kitty niri-screenshare wemeet-bin gnome-clocks \
     dux-gallery dux-camera mark-shot-dux dux-plugin-transfer-shelf \
     dux-handwriting dux-imefocus y900-porting-services \
     cmb-firmbank denial-wine denial-fex-wine wps-office-cn todesk-bin
   ```
   `y900-porting-services` 的版本以 `[y900-local]` 为准，不要再从 `configs/.../porting-services` 手工 `makepkg`；
5. 启用板端服务、`y900-local-sync.path`（安装脚本/包自带）与模板；验证：
   ```bash
   systemctl is-active y900-local-sync.path
   pacman -Sl y900-local
   pacman -Qu
   ```
6. 日常更新：先在维护者侧触发 GitHub-hosted 构建发布 release，Y900 运行 `sync_release_repo.py` 接收预编译包，再用 CachyOS Package Installer → Updates → **Update all**；不自动替用户升级，绝不在 Y900 编译。

## 4. 复核命令（维护者）

```bash
# 在维护者工作站检查（严禁在 Y900 上执行 build_local.py）
cd ~/Y900/repos/y900-local-pkgs
python3 scripts/validate_inventory.py
python3 -m py_compile scripts/build_local.py scripts/update_upstream.py scripts/sync_release_repo.py
# 正式构建走 GitHub-hosted Action（可在工作站用 --repo-dir /tmp/y900-repo 试编，build_local.py 在 Y900 上会直接拒绝）
gh workflow run build-local.yml -R KIDult2226/y900-local-pkgs -f package=kitty -f release_tag=""
# 板端 sync 日志与待更新
systemctl is-active y900-local-sync.path
pacman -Sl y900-local
pacman -Qu
```
更新脚本的离线验证用本地 mock HTTP 服务指向 `Y900_GITHUB_API=http://127.0.0.1:<port>`，调用 `update_github_recipes(inv)`；不要在真实 API 不可达时改配方。
