# 当前发布清单

所有 release 都链接回本 hub。完整复现流程与配套文件见 [REPRODUCE.md](REPRODUCE.md)；历史 release 保留在各仓库的 Releases 页面。

## 当前版本（2026-12-21）

| 仓库 | Release | 资产 | 用途 |
|---|---|---|---|
| [y900-porting](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261221) | `arch-kit-20261221` | `y900-arch-flash-kit-20261221.tar.gz`（`flash/arch` 脚本与 overlay）、`boot_b-y900-loom10-20261219-1023-gaze.img`、`SHA256SUMS` | 首启刷机套件与预构建 96 MiB `boot_b`；vendor 固件按 `flash/arch/firmware-manifest.tsv` 从自己的设备转储生成 |
| [linux](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) | `y900-loom10-20261219-1023-gaze` | `Image`（内嵌 initramfs，SHA-256 `2e75a052…`）、`Image.gz`、`modules.tar.gz`、`initramfs.cpio.gz`、DTB、`tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko`、`activate*`、`install-npu-bundle.sh`、`SHA256SUMS*` 等 | loom10 内核；分支 head `e2b20dd48b` 另含 EAS 容量权重（板端 #39） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3) | `desktop-2026.12.19.3` | 14 个 aarch64/x86_64 `.pkg.tar.zst`：`niri-dux-touch 26.04.r3249.g862eabef`、`dux-shell-touch 2.2.0.r6333.g02ce54e1`、`dux-files-touch r307.g73c4d390`、`dux-qt-base-git`、`quickshell-git`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard`、`stack.json`、`SHA256SUMS`、`y900.db` | 桌面栈与 `[y900]` pacman 源；板上 `yay -S` 直接安装 |

## 其他可用包

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) | `v2.2.1+5705-arm64` | `PiliPlus_linux_2.2.1+5705_arm64.deb`、`.tar.gz` | ARM64 Linux 构建，纯 Wayland + 硬解 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`、`SHA256SUMS` | Wayland 触摸截图/钉图/OCR |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`、`SHA256SUMS` | Dux/Material 3 mpv 配置与面板 LUT/HDR |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218` | `media-kit-linux-egl-fix-20261218.tar.gz`、`SHA256SUMS` | Linux EGL 硬件渲染修复（库） |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | 源码快照 | Dux Shell fork；ARM 包在 `desktop-2026.12.19.3` |
| [dux-files](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218-r2) / [dux-qml-common](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218-r2) / [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | 源码快照 | ARM 包在 `desktop-2026.12.19.3` |
| [niri](https://github.com/KIDult2226/niri) / [smithay](https://github.com/KIDult2226/smithay) / [quickshell](https://github.com/KIDult2226/quickshell) / [dux-zones](https://github.com/KIDult2226/dux-zones) / [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | `y900-20261218` | 旧包/源码快照 | 新包在 `desktop-2026.12.19.3` |
| [droidloom](https://github.com/KIDult2226/droidloom) | — | 源码（`main` `9678fad`） | 无 fork release；Y900 运行时配套在 `contrib/y900/` |

## 安装与校验

- 先核对校验和：下载 `SHA256SUMS` 后 `sha256sum -c SHA256SUMS`。
- Arch Linux ARM64 包：`sudo pacman -U <package>.pkg.tar.*`；或配置 `[y900]` 仓库后 `yay -S niri-dux-touch dux-shell-touch dux-files-touch dux-qt-base-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard`（见 [PACMAN-REPO-Y900.md](PACMAN-REPO-Y900.md)）。
- `desktop-env-forks` 的 release 包未签名（`SigLevel = Optional TrustAll`），按需先本地校验 SHA-256。
- 内核包按 [BUILD.md](BUILD.md) 使用 `loom9.img` / `select-kernel` 保留回退；NPU/IRIS/Gaze 模块必须与内核 release 同步安装。

## AUR 状态

- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)，尚未推送到 AUR（缺账号/SSH）；发布前直接用 `[y900]` pacman 源或 release 里的 `.pkg.tar.zst`。
