# 当前发布清单

所有 release 都链接回本 hub。新 tag 采用 `y900-20261218`（已有历史 tag 的 mark-shot/PiliPlus 链接其最新可用 release）；内核为 `y900-loom10-20261218`。

| 仓库 | Release | 资产 | 说明 |
|---|---|---|---|
| [linux](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261218) | `y900-loom10-20261218` | `Image`, `Image.gz`, `modules.tar.gz`, `initramfs.cpio.gz`, `sm8750-lenovo-y900-acm.dtb`, `Module.symvers`, `System.map`, `tb522fu-cdsp-enable.ko`, `.note`, `cdsp-session.sh`, `fw.sha256`, `activate`, `activate.template`, `install-npu-bundle.sh`, `SHA256SUMS` | `7.4.0-rc7-tb522fu-loom10`，Linux master `93204efc`，NPU 模块与 bundle |
| [niri](https://github.com/KIDult2226/niri/releases/tag/y900-20261218) | `y900-20261218` | `niri-dux-touch-26.04.r3226.g7cc02b16-11-aarch64.pkg.tar.xz`, `SHA256SUMS` | Y900 arm64 桌面合成器包 |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218) | `y900-20261218` | `dux-shell-touch-2.1.0.r6171.g9f7d6510-7.17-aarch64.pkg.tar.xz`, `SHA256SUMS` | Dux Shell 2.0 / Y900 arm64 包 |
| [dux-files](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218) | `y900-20261218` | `dux-files-touch-2.1.0.r272.g0df148cf-1-aarch64.pkg.tar.zst`, `SHA256SUMS` | Dux Files 触摸版 arm64 包 |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218) | `y900-20261218` | `dux-qml-common-integration-desktop-20261218.tar.gz`, `SHA256SUMS` | QML 共享库源码快照（由 Dux Shell/Files 使用） |
| [dux-zones](https://github.com/KIDult2226/dux-zones/releases/tag/y900-20261218) | `y900-20261218` | `dux-plugin-zones-0.0.0.r14.gef1a594a-1-aarch64.pkg.tar.zst`, `SHA256SUMS` | niri 窗口分区插件 |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard/releases/tag/y900-20261218) | `y900-20261218` | `dux-plugin-virtualkeyboard-0.0.0.r41.g5674f038-9-aarch64.pkg.tar.xz`, `SHA256SUMS` | 虚拟键盘插件 |
| [quickshell](https://github.com/KIDult2226/quickshell/releases/tag/y900-20261218) | `y900-20261218` | `quickshell-git-0.3.2.r11.g9b0f339b-1-aarch64.pkg.tar.zst`, `SHA256SUMS` | 当前桌面栈 quickshell arm64 包；fork 分支为 legacy ClavisShell |
| [smithay](https://github.com/KIDult2226/smithay/releases/tag/y900-20261218) | `y900-20261218` | `smithay-integration-desktop-20261218.tar.gz`, `SHA256SUMS` | niri 使用的库源码快照 |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218) | `y900-20261218` | `Network-Indicator-y900-20261218.tar.gz`, `SHA256SUMS` | DMS 插件归档（含进程网速/汉化） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks/releases/tag/y900-20261218) | `y900-20261218` | `desktop-env-stack-aarch64-20261218.tar.gz`, `SHA256SUMS` | 当前 Y900 aarch64 桌面栈总包（含 niri/dux-shell/dux-files/zones/vk/quickshell/dux-qt-base/xwayland + stack.json） |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) | `y900-20261218` | `mpv-dux-y900-20261218.tar.gz`, `SHA256SUMS` | 配置/脚本/LUT 归档（无编译二进制） |
| [mark-shot](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) | `dux-v0.2.9-3` | `mark-shot-dux-0.2.9-linux-aarch64.tar.gz`, `mark-shot-dux-0.2.9-linux-x86_64.tar.gz`, `SHA256SUMS` | 既有最新 Dux fork 包，含 Y900 NPU OCR 与触摸优化 |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus/releases/tag/y900-20261218) | `y900-20261218` | `PiliPlus_linux_2.2.1+5695-y900-arm64.tar.gz`, `SHA256SUMS` | 基于 v2.2.1+5695 的当前 arm64 运行时：默认纯 Wayland（`GDK_BACKEND=wayland`），Wayland EGL/direct-context 硬件视频，XWayland 仅 `PILIPLUS_GDK_BACKEND=x11` 可选回退，GTK header bar 修复；旧版 `.deb`/tar.gz 仍在 `v2.2.1+5695-arm64` |
| [media-kit](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) | `y900-20261218` | `media-kit-linux-egl-fix-20261218.tar.gz`, `SHA256SUMS` | PiliPlus 使用的库源码快照 |
| [chromium](https://github.com/KIDult2226/chromium/releases/tag/y900-20261218) | `y900-20261218` | `chromium-y900-build-kit-20261218.tar.gz`, `SHA256SUMS` | Chromium 159 ARM64 构建脚本/补丁/配置；完整二进制由独立长构建 workflow 生成，当前未附预编译二进制 |

## 校验与安装

- 每个 release 的 `SHA256SUMS` 与该 release 资产同页；下载后先 `sha256sum -c SHA256SUMS`。
- Arch Linux ARM64 包使用 `sudo pacman -U <package>.pkg.tar.*`；安装桌面栈前请先备份当前 niri/Dux 配置和回退包。
- 内核包按 [BUILD.md](BUILD.md) 使用 `loom9.img`/`select-kernel` 保留回退；NPU bundle 必须与内核 release 同步安装。
- 所有 fork/自建仓库 README 顶部均已加入 **Universal** 与 **Y900 / 8E 专用** 修改摘要，并链接本 hub 和对应 release。
