# 当前发布清单

所有 release 都链接回本 hub。完整复现流程见 [REPRODUCE.md](REPRODUCE.md)，两条线的仓库见
[Y900.md](Y900.md) / [UNIVERSAL.md](UNIVERSAL.md)。历史 release 保留在各仓库 Releases 页面。

## 当前版本（2026-12-22）

| 仓库 | Release / 分支 | 资产 | 用途 |
|---|---|---|---|
| [y900-porting](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261221) | `arch-kit-20261221` | `y900-arch-flash-kit-20261221.tar.gz`（`flash/arch` 脚本与 overlay）、`boot_b-y900-loom10-20261219-1023-gaze.img`、`SHA256SUMS` | 首启刷机套件与预构建 96 MiB `boot_b`；vendor 固件按 `flash/arch/firmware-manifest.tsv` 从自己的设备转储生成；最新配置模板/文档在主分支 `main`。**注意：该附件内 `flash/arch` 早于 2026-12-24 修正（Wi-Fi PEACH/BT `qca/`/UCM 1023/panel+SD 配置），复现请用 `main` 的 `flash/arch/`；附件内旧 `boot_b` 仍可用于首启** |
| [linux](https://github.com/KIDult2226/linux) | 分支 `y900/loom10` head `4f35b394b`；最近 release [`y900-loom10-20261219-1023-gaze`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) | 分支 CI artifact `loom10-kernel`：`Image`（内嵌 initramfs）、`Image.gz`、`modules.tar.gz`、`initramfs.cpio.gz`、DTB、`tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko`、`tb522fu_aon_cam.ko`、服务/daemon/规则、`activate*`、`install-npu-bundle.sh`、`SHA256SUMS`；旧 release 为 1023+Gaze 版本，不含 CP293/294/299–301 后续项 | loom10 内核；其他安装需用 `flash/arch/make-root-id.sh` + workflow `root_id` 生成自己的 root-id；详见 `docs/BUILD.md` |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3) | `desktop-2026.12.19.3`；`main` `49f89aa` | 14 个 aarch64/x86_64 `.pkg.tar.zst`：`niri-dux-touch 26.04.r3249.g862eabef`、`dux-shell-touch 2.2.0.r6333.g02ce54e1`、`dux-files-touch r307.g73c4d390`、`dux-qt-base-git`、`quickshell-git`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard`、`stack.json`、`SHA256SUMS`、`y900.db` | 桌面栈与 `[y900]` pacman 源；板上 `yay -S` 直接安装。`main` 49f89aa 已更新 Dux Shell 到 `8a010c8b` 等，需要最新包时手动 `workflow_dispatch`/本地构建 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | 源码 `main` `1b6a140` | 插件目录（复制到 `~/.config/dms/plugins/transferShelf`） | DMS 剪贴板浮动侧栏/中转站（通用线） |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | 源码 `main` `2c5fa56` | 插件目录（复制到 `~/.config/dms/plugins/wifiQRScanner`） | DMS 网络面板 Wi-Fi 二维码扫描（Dux Shell main 提供 capability） |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 源码 `main` `08dbebd` | 插件目录 + `install.sh --system` | 键盘 RGB、AW22127 灯环、PM8550 手电筒、原厂 AON 注视不息屏、电源策略补丁 |
| [droidloom](https://github.com/KIDult2226/droidloom) | 源码 `main` `dddf99d` | 源码 + `contrib/y900/` | 无 fork release；按上游 install.sh 装运行时，Y900 配对构建/脚本见 `contrib/y900/` |

## 其他可用包

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) | `v2.2.1+5705-arm64` | `PiliPlus_linux_2.2.1+5705_arm64.deb`、`.tar.gz` | ARM64 Linux 构建，纯 Wayland + 硬解 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`、`SHA256SUMS` | Wayland 触摸截图/钉图/OCR |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`、`SHA256SUMS` | Dux/Material 3 mpv 配置与面板 LUT/HDR |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218`；当前 `main` `9703a21`、`linux-egl-fix` `ef118a1` | `media-kit-linux-egl-fix-20261218.tar.gz`、`SHA256SUMS` | Linux EGL 硬件渲染修复（库）；release 为旧分支快照，最新分支已合入上游 Linux 修复 |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | 源码快照 | Dux 插件；当前 `main` 可复制到 plugins |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) / [dux-files](https://github.com/KIDult2226/dux-files) / [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) / [niri](https://github.com/KIDult2226/niri) / [smithay](https://github.com/KIDult2226/smithay) / [quickshell](https://github.com/KIDult2226/quickshell) / [dux-zones](https://github.com/KIDult2226/dux-zones) / [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | 源码 `main` | — | ARM 包以 desktop-env-forks 为准；各仓库 README 顶部有 Y900/通用摘要 |

## 安装与校验

- 先核对校验和：下载 `SHA256SUMS` 后 `sha256sum -c SHA256SUMS`。
- Arch Linux ARM64 包：`sudo pacman -U <package>.pkg.tar.*`；或配置 `[y900]` 仓库后
  `yay -S niri-dux-touch dux-shell-touch dux-files-touch dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard`
  （见 [PACMAN-REPO-Y900.md](PACMAN-REPO-Y900.md)）。旧 release 包名中的 `dux-qt-base-git` 与
  `dux-qt-runtime-git` 提供同一依赖。
- `desktop-env-forks` 的 release 包未签名（`SigLevel = Optional TrustAll`），按需先本地校验 SHA-256。
- 内核包按 [BUILD.md](BUILD.md)：board 上保留上一版 `boot_b` 备份；NPU/IRIS/Gaze/AON 模块必须与内核 release 同步安装；新安装需用自己的 root-id。

## AUR 状态

- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)，尚未推送到 AUR（缺账号/SSH）；发布前直接用 `[y900]` pacman 源或 release 里的 `.pkg.tar.zst`。
