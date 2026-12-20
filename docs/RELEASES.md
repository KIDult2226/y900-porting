# 当前发布清单

所有 release 都链接回本 hub。完整复现流程与配套文件见 [REPRODUCE.md](REPRODUCE.md)。

## 2026-12-21 最新

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [y900-porting](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261221) | `arch-kit-20261221` | `y900-arch-flash-kit-20261221.tar.gz`（`flash/arch` 脚本与 overlay）、`boot_b-y900-loom10-20261219-1023-gaze.img`、`SHA256SUMS` | 首启刷机套件与预构建 96 MiB `boot_b`；vendor 固件按 `flash/arch/firmware-manifest.tsv` 从自己的设备转储生成 |
| [linux](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) | `y900-loom10-20261219-1023-gaze` | `Image`（内嵌 initramfs，SHA-256 `2e75a052…`）、`Image.gz`、`modules.tar.gz`、`initramfs.cpio.gz`、DTB、`tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko`、`activate*`、`install-npu-bundle.sh`、`SHA256SUMS*` 等 | 1023 音频候选后的 loom10 发布；分支 head `e2b20dd48b` 另含 EAS 容量权重（板端 #39，后续提交走 Actions 构建） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3) | `desktop-2026.12.19.3` | 14 个 aarch64/x86_64 `.pkg.tar.zst`（`niri-dux-touch 26.04.r3249.g862eabef`、`dux-shell-touch 2.2.0.r6333.g02ce54e1`、`dux-files-touch r307.g73c4d390`、`dux-qt-base-git`、`quickshell-git`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard`）、`stack.json`、`SHA256SUMS`、`y900.db` | 桌面栈与 `[y900]` pacman 源；3D LUT 已并入 stack |

## 2026-12-18 上游 rebase 基线

2026-12-18 上游 rebase 后新增 release 使用 `y900-20261218-r2` / `desktop-2026.12.18.1` / `y900-loom10-20261218-hw`；历史 release 全部保留未覆盖。

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [linux](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261218-hw) | `y900-loom10-20261218-hw` | `Image`, `Image.gz`, `modules.tar.gz`, `initramfs.cpio.gz`, `sm8750-lenovo-y900-acm.dtb`, `Module.symvers`, `System.map`, `SHA256SUMS`, `tb522fu-cdsp-enable.ko`, `.note`, `cdsp-session.sh`, `fw.sha256`, `activate`, `activate.template`, `install-npu-bundle.sh` | 最新重编内核（`2e91635b`）：含键盘完整 RGB/灯效、AW22127 灯环、PM8550 torch、SD overlay 修复；旧 `y900-loom10-20261218` 保留 |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.18.1) | `desktop-2026.12.18.1` | 14 个 `.pkg.tar.zst`：`niri-dux-touch`, `dux-shell-touch`, `dux-files-touch`, `dux-qt-base-git`, `quickshell-git`, `dux-plugin-zones`, `dux-plugin-virtualkeyboard` × x86_64/aarch64 + `stack.json` + `SHA256SUMS` | Actions `50277996139` 全绿；rebase 后新桌面栈；AUR 配方 `aur/niri-dux-desktop-bin` 直接引用 |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | `dux-shell-touch-2.2.0-y900-20261218-r2-src.tar.gz`, `SHA256SUMS` | 源码快照；CI Pre-commit/QML/Go 全绿；arm64 包在 `desktop-2026.12.18.1` |
| [dux-files](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | `dux-files-touch-2.2.0-y900-20261218-r2-src.tar.gz`, `SHA256SUMS` | 源码快照；CI 全绿；arm64 包在 `desktop-2026.12.18.1` |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | `dux-qml-common-integration-desktop-20261218-r2.tar.gz`, `SHA256SUMS` | 共享 QML 源码快照（新子模块 tip `088cdf85`） |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) | `y900-20261218-r2` | `Network-Indicator-y900-20261218-r2.tar.gz`, `SHA256SUMS` | 插件源码快照 |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) | `v2.2.1+5705-arm64` | `PiliPlus_linux_2.2.1+5705_arm64.deb`, `PiliPlus_linux_2.2.1+5705_arm64.tar.gz` | 基于 rebase 后 `linux-arm64` `80b0cd2e` 的 arm64 构建；tag 指向 main tip 是仓库 release action 既有行为 |
| [niri](https://github.com/KIDult2226/niri/releases/tag/y900-20261218) | `y900-20261218` | 旧 arm64 包保留 | 新 rebase 分支 `integration/desktop` `06e3a5b6` 因 fork Actions 被禁用未单独再发；新 arm64 包见 `desktop-2026.12.18.1` |
| [smithay](https://github.com/KIDult2226/smithay/releases/tag/y900-20261218) | `y900-20261218` | 旧源码快照保留 | `integration/desktop` 已 rebase 至 `0e3caa63`；作为 niri 依赖 pin 进 desktop 栈 |
| [dux-zones](https://github.com/KIDult2226/dux-zones/releases/tag/y900-20261218) | `y900-20261218` | 旧包保留 | 自建插件未改；新包见 `desktop-2026.12.18.1` |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard/releases/tag/y900-20261218) | `y900-20261218` | 旧包保留 | 自建插件未改；新包见 `desktop-2026.12.18.1` |
| [quickshell](https://github.com/KIDult2226/quickshell/releases/tag/y900-20261218) | `y900-20261218` | 旧包保留 | 上游最新已包含；新包见 `desktop-2026.12.18.1` |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`, `SHA256SUMS` | 自建，无新改动 |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-{aarch64,x86_64}.tar.gz`, `SHA256SUMS` | 已基于最新上游，无新 release |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218` | `media-kit-linux-egl-fix-20261218.tar.gz`, `SHA256SUMS` | 已在最新 `native` 基线，无新 release |
| [droidloom](https://github.com/KIDult2226/droidloom) | — | 无 fork release | `main` `9678fad` 保留全部 Y900 修改；CI `Shared Wayland protocols` 通过；上游 `ship.yml` 只在 `denialwm/droidloom` 生效 |
| [y900-porting](https://github.com/KIDult2226/y900-porting) | — | 文档 hub | 本页与 [REBASE-20261218.md](REBASE-20261218.md) |

## AUR 状态

- AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)；已生成 `.SRCINFO`，component recipes `namcap` clean。
- 免费可提交名：`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`、`dux-qml-common-touch`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard`、`mark-shot-dux`、`niri-dux-desktop-bin`、`droidloom-runtime`；已被占用：`dux-qt-base-git`、`dux-qt-base`、`mark-shot`、`quickshell-git`。
- 当前**未能推送到 AUR**：本机无 AUR 账号/SSH key，且 AUR SSH 连接在 banner 前被关闭；HTTPS RPC 正常但 AUR git push 无法完成。详见 [REBASE-20261218.md](REBASE-20261218.md)。
- 在 AUR 发布前，Y900 可直接使用 `desktop-2026.12.18.1` release 的 `.pkg.tar.zst`（`pacman -U`）或本地 `yay -Bi aur/niri-dux-desktop-bin`；发布到 AUR 后改为 `yay -S niri-dux-desktop-bin`。

## 校验与安装

- 每个 release 的 `SHA256SUMS` 与该 release 资产同页；下载后先 `sha256sum -c SHA256SUMS`。
- Arch Linux ARM64 包使用 `sudo pacman -U <package>.pkg.tar.*`；`desktop-env-forks` 的 `desktop-2026.12.18.1` 为未签名 release，按需本地验签/校验 SHA256。
- 内核包按 [BUILD.md](BUILD.md) 使用 `loom9.img`/`select-kernel` 保留回退；NPU bundle 必须与内核 release 同步安装。
- 2026-12-18 rebase 的 old→new 提交、备份分支与 CI run 见 [REBASE-20261218.md](REBASE-20261218.md)。
