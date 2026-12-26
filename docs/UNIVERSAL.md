# Universal 线：通用软件（可装到任何机器）

[返回 Hub](../README.md) · [Y900 线](Y900.md) · [子仓库索引](REPOS.md) · [复现教程](REPRODUCE.md)

> **非 Y900 设备 / 其它 harness 从当前主机接手？** 先读
> [`.agents/skills/universal-touch-desktop/SKILL.md`](../.agents/skills/universal-touch-desktop/SKILL.md)：
> 含 arm64/x86_64 的 release 核对、Arch 安装、源码编译顺序、触控交互配置、验证与回退；不涉及 Y900 内核/固件/刷机。

这条线是不绑定 Y900 硬件的软件修改：niri 与 Smithay 的触摸/HDR/合成器改动、Dux Shell /
Dux Files / 共享 QML / 运行时、Dux 插件、quickshell、应用与打包。所有仓库的集成分支统一
为 `main`（`desktop-env-forks/stacks/desktop.json` 是当前 pin 源）。任何满足依赖的
Wayland 机器都可以从 release 装包或从源码编译，不需要 Y900 的内核、固件或设备树。

## 仓库与改动（2026-12-24 基线）

| 仓库 | 分支 / 提交 | 通用改动 | 装到其它机器 |
|---|---|---|---|
| [niri](https://github.com/KIDult2226/niri) | `main` `04c58655` | 触摸手势与触点归属、手势取消、OpenMorph/Genie 启动/关闭、原生最小化、整屏旋转与锁屏旋转动画、HDR 状态同步、10-bit SDR、text-input-v3 重触、触摸 DnD、`touch-resize-handles` 角抓柄、`scroll-column-left/right`、DSI handoff（仅 `lenovo,y900` 节点生效） | 依赖 [Smithay fork](https://github.com/KIDult2226/smithay)；直接 `cargo build --release`，或装 `niri-dux-touch` 包；非 Y900 可忽略 Y900 输出/手势配置 |
| [smithay](https://github.com/KIDult2226/smithay) | `main` `9d669a11` | 嵌套输出触控坐标归一化、截图旧帧防护、HDR 状态、text-input 几何/光标、`libdisplay-info 0.4` 支持 | 作为 niri 的依赖 pin，无独立可执行包 |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | `main` `cae001ca7`（release 包 `cae001ca7`） | Dock/托盘触控、启动动画、手势设置、锁屏（含 Gaze 可选 lane、竖屏时钟）、ICC/色温与逐输出 3D LUT、网络弹层、Fcitx5 候选、拼音排序、插件 capability 路由（`PluginService.invokeCapability`）、Wi-Fi QR 扫描 | `dux-shell-touch` 包或源码构建；DMS 插件宿主本身 |
| [dux-files](https://github.com/KIDult2226/dux-files) | `main` `4fd25ca` | 触摸/鼠标统一选择与滚动、无长按菜单、双指手势菜单、触摸选择栏、中文 689/689、QML CI、中转站拖拽/ghost | `dux-files-touch` 包或 `PKGBUILD.in` 构建 |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | `main` `bcbf973` | 共享 QML 文件浏览器统一触摸/鼠标/键盘选择、StateLayer 拖拽、Flickable 接管、中文补全 | `dux-qml-common-touch` 包 / 子模块 pin |
| [dux-qt-runtime](https://github.com/KIDult2226/dux-qt-runtime) | `main` `9de2683` | Dux 应用内嵌 Qt/Quickshell 运行时（`libdux-qt-runtime`），图标主题索引修复 | `dux-qt-runtime-git` 包 |
| [dux-zones](https://github.com/KIDult2226/dux-zones) | `main` `8c16a42` | niri 比例窗口分区、跨输出拖动预览、取消清理、指向门控、Dux 插件 | 复制到 `~/.config/dms/plugins/duxZones` 或装 `dux-plugin-zones` |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | `main` `e09d36d` | 停靠/悬浮键盘、分离数字行、拖拽缩放、5 页符号、Fcitx5 候选/翻页、WeTypeX Shift、实体键盘检测与被动保护盖识别、niri text-input 几何/trusted input | 装 `dux-plugin-virtualkeyboard` 或复制插件目录 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | `main` `dc5c344` | DMS 剪贴板浮动侧栏（中转站）：浏览/置顶/搜索、拖出/接收 MIME、贴边 peek/把手、弹层/瓦片 | `git clone` 到 `~/.config/dms/plugins/transferShelf`，启用插件 |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | `main` `ef8c4b4` | DMS 网络面板二维码扫描插件：共享内存 GPU 预览、Go 解码、Braun/通用相机回退 | 复制到 `~/.config/dms/plugins/wifiQRScanner`（需 DMS capability patch） |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator) | `main` | 进程网速卡片、排序按钮、1.2s 轮询、汉化、宽度模式 | 复制到 DMS plugins 或装对应插件包 |
| [quickshell](https://github.com/KIDult2226/quickshell) | `main` `0e8b6515` | 旧 ClavisShell 1.x 的 DMS 窗口预览异步缩放/纹理缓存（已合并 `dms-preview-local`） | 当前 Dux 2.x 栈使用上游 `quickshell-mirror/quickshell` `9b0f339b`，**不要**用本旧 fork 构建 |
| [mark-shot](https://github.com/KIDult2226/mark-shot) | `main` `3c553356` | Wayland 全触摸截图/钉图/OCR、快速拖拽、原生窗口/钉图、matugen/自定义主题；NPU OCR 分支为 Y900 可选 | release `dux-v0.2.9-3`（aarch64/x86_64）或源码构建 |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus) | `main` `71bf9cbf` | Linux x86_64/ARM64 构建、纯 Wayland 默认、媒体硬解、触摸亮度/音量、UI/CSD 修复（已合并 `linux-arm64`） | release `v2.2.1+5705`（含 amd64 AppImage/deb/rpm/tar.gz + arm64 deb/tar.gz） |
| [media-kit](https://github.com/KIDult2226/media-kit) | `main` `9703a21`（上游 + 文档）· `linux-egl-fix` `ef118a1` | 上游 main Linux 修复（#1275/#1288/#1290/#1292、`efd7256`）已合入/对齐到 PiliPlus `native` 基线的隔离 EGL direct-context 渲染分支 | 库补丁；PiliPlus ARM64 构建 pin `linux-egl-fix` |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | `main` `893aa56e` | Dux/Material 3 风格 OSD、触屏手势、歌词/音轨/字幕菜单；面板 LUT 为 Y900 可选 | release `y900-20261218` |
| [DroidLoom](https://github.com/KIDult2226/droidloom) | `main` `c7e183f` | 通用部分：cell `/dev/hw_random`、CSD 返回键/标题栏 hit-box、触摸路由隔离、10-bit 窗口格式、colour dataspace 测试、host HDR/color capability 上报 | 按上游 `denialwm/droidloom` 安装；Y900 product/identity 在 `contrib/y900` 与 supervisor 的条件分支 |
| [gnome-clocks](https://github.com/KIDult2226/gnome-clocks) | `y900` `8e806a4a5a` | 法定节假日跳过（内置国务院办公厅 2025–2027 表，可按年覆盖）；Y900 专有 s2idle RTC 唤醒 | 从 fork `y900` 分支源码构建；Y900 用 `[y900-local]` 包与 RTC 服务 |
| [xwayland-satellite](https://github.com/KIDult2226/xwayland-satellite) | `dnd-bridge` `074f36da6e` | X11→Wayland / Wayland→X11 XDND 拖放桥：完整握手、INCR 传输完成、取消清理与源释放、UTF-8 文本目标别名 | `cargo build --release --features systemd`（按上游依赖）；用于支持 rootless Xwayland 的 Wayland 合成器 |
| [dux-gallery](https://github.com/KIDult2226/dux-gallery) | `master` `c837ff9` · release `dux-wayland-v0.1.2` | 触控相册（Go 后端 + Qt6/QML 前端）；通用识图设备识别与选择（NPU→GPU→CPU，Qualcomm QNN/HTP、AMD XDNA、多 GPU DRM render node，运行时不可用诚实回退）；按需 HDR/PQ（Wayland 组合器/输出能力探测，Auto/On/Off）；双语中英文 UI；x86_64+aarch64 CI 发行 | 下载 release 中对应架构 `dux-gallery-*.pkg.tar.zst`；或源码包 `dux-gallery-source-*.tar.zst` 按 `packaging/PKGBUILD` 构建（非 Dux 官方应用）。Y900 实测 0.1.1 QNN HTP/HDR 通过（CP523） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | `main` `2f0a0e3` | 桌面栈 manifest、双架构 PKGBUILD 模板、GitHub Actions 构建、`y900.db` pacman 源、AUR 配方 | `aur/*` 配方或直接取 release 包；`stacks/desktop.json` 为 pin 源 |
| [linux](https://github.com/KIDult2226/linux) | `y900/loom10` `909331649` | 可 cherry-pick 的通用修复：Linux 7.4、Rust binder PID-ns freezer、ZRAM/UCLAMP/MGLRU/PROC_CHILDREN、EAS 容量权重思路；Y900 侧含相机、ath12k WoWLAN/s2idle 修复、手写笔与 SKU 通用 rootfs 检查；音频 `sp-bank.bin`/`sp-re.bin` 与相机服务开机等待修复已合入公开树 | 从对应 commit 取补丁；Y900 DT/驱动在 `y900/` 与 TB522FU commit（相机分支已合并） |

完整改动摘要与历史分支见 [REPOS.md](REPOS.md)；每个仓库 README 顶部也分列
**通用（Universal）** 与 **Y900 / 8E 专用** 两部分。

## 在其它机器上安装

### 1. Arch Linux（x86_64 或 aarch64）

最省事是用 [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) 的发布包或
当前 `main` 配方：

```bash
# 已发布的栈包（内含 niri/dux-shell/dux-files/dux-qml-common/dux-qt-runtime/quickshell/zones/vk）
# 从 https://github.com/KIDult2226/desktop-env-forks/releases 下载对应架构 .pkg.tar.zst
sudo pacman -U niri-dux-touch-*.pkg.tar.zst dux-shell-touch-*.pkg.tar.zst \
  dux-files-touch-*.pkg.tar.zst dux-qml-common-touch-*.pkg.tar.zst \
  dux-qt-runtime-git-*.pkg.tar.zst quickshell-git-*.pkg.tar.zst \
  dux-plugin-zones-*.pkg.tar.zst dux-plugin-virtualkeyboard-*.pkg.tar.zst
```

`[y900]` 的 `releases/latest/download` 跟随最新桌面栈 release（latest 以 Releases 为准，不写死 tag；当前按双架构发布，含 7 个桌面包与 `y900.db`）；旧 dated release 已清理废弃。**架构注意**：latest release 同时包含 aarch64 与 x86_64 各 7 个桌面包（由 GitHub-hosted `ubuntu-24.04`/`ubuntu-24.04-arm` 构建）。不要混装不同 tag 或不同架构的包；后续若某 release 缺当前架构，再按通用 skill 的源码/PKGBUILD 路线构建。需要改 pin 时用 `desktop-env-forks` 的手动 `workflow_dispatch`（`build-all.yml`，需自己 fork/有权限）或本地按 `packages/*/PKGBUILD.in` 构建；AUR-style 配方在 `aur/`。

### 2. 其它发行版 / 从源码

依赖：Rust + Cargo、Qt 6.7+（Arch 上测试 Qt 6.12）、Go、Wayland 协议开发包、
`libdisplay-info`、Meson/Ninja（Quickshell）、Fcitx5（虚拟键盘候选/中文）。推荐顺序：

1. 编译/安装 [smithay](https://github.com/KIDult2226/smithay) `main` `9d669a11`；
2. 用该 Smithay pin 编译 [niri](https://github.com/KIDult2226/niri) `main` `04c58655`；
3. 构建 [dux-qt-runtime](https://github.com/KIDult2226/dux-qt-runtime) `9de2683` 与上游
   [quickshell](https://github.com/quickshell-mirror/quickshell) `9b0f339b`；
4. 构建 [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) `cae001ca7`
   （Dux Shell）；准备 [dux-qml-common](https://github.com/KIDult2226/dux-qml-common)
   与 [dux-files](https://github.com/KIDult2226/dux-files) 的 submodule pin；
5. 安装 Dux 插件：`dux-zones`、`dux-virtualkeyboard`、`dux-transfer-shelf`
   （复制到 `~/.config/dms/plugins/<id>` 并在 Settings → Plugins 启用）、可选
   `Network-Indicator`、`dms-wifi-qr-scanner`；
6. 配置：niri 开启 `layout { touch-resize-handles }` 与所需触控手势；Dux 设置里配置
   触摸手势/虚拟键盘/锁屏，不要照搬 Y900 的 `DSI-1` 输出和 `tb522fu-*` 绑定。
   `configs/y900/niri/` 中只有 `cfg/no-kitty-ssd.kdl`、`dms/`、`blur.kdl`、`fcitx.kdl`
   这类通用片段可参考；含 Y900 路径/硬件名字的 binding 不要用。

## 验证建议

- niri / smithay：`cargo test`（niri 的 `niri-config`、`niri-ipc`、layout 测试会覆盖
  `scroll-column-*`、角抓柄与 DSI handoff 判定）；`niri validate` 校验配置。
- Dux 插件：QML/Node 单测，例如 `dux-virtualkeyboard/tests/*.test.mjs` 与
  `tests/tst_*.qml`、`dux-transfer-shelf/tests/transfer-logic.test.mjs`、
  `dux-files`/`dux-shell` 的 QML 测试。
- 实机外观和触控行为以各仓库 README 的截图/边界为准；通用线的通过不代表 Y900 硬件
  外设在其它机器上可用（硬件部分见 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)）。
