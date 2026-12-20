# Y900 / TB522FU Linux Porting Hub

联想 Y900 13" 平板（Lenovo TB522FU，Qualcomm SM8750 / Snapdragon 8 Elite 8E，Adreno 830）的 Linux 移植文档、硬件矩阵、子仓库索引与编译发布导航。

本仓库只做 **文档 / 索引 / 发布导航**；代码与安装包保留在各子仓库，每个子仓库的 README 顶部都汇总了该 fork 的通用修改与 Y900 / 8E 设备专用修改。

> **最短路径复现教程（2026-12-21）：[docs/REPRODUCE.md](docs/REPRODUCE.md)** — 从原厂 Android 2.5.10.076 到可日用 Arch 的刷入、硬件与软件步骤；配套脚本与配置在 [`flash/arch/`](flash/arch/)，预构建镜像与套件在 release `arch-kit-20261221`。

## 系统摘要截图

![Y900 系统摘要 — Dux Shell 系统监视器（系统页）](assets/system-summary.png)

实机：Lenovo Y900 13"（TB522FU / SM8750）· Arch Linux ARM64 · **niri 26.04** + **Dux Shell 2.0** · **3840×2560 @120Hz 3× HiDPI** · **`7.4.0-rc7-tb522fu-loom10`** · Mesa 27.0.0 · DMS 2.2-beta / Quickshell 0.3.2（Dux 系统监视器「系统」页实拍）。

> 各子仓库 README 已提供 **总览截图**、**一眼看懂有什么改变** 对照表，以及对应特殊功能的 **GIF 演示**。

## 当前状态

| 项目 | 当前版本 / 状态 |
|---|---|
| 内核 | **`7.4.0-rc7-tb522fu-loom10`**（Linux 7.4 + Y900/loom10 patchset；分支 head `e2b20dd48b` 含 Oryon EAS 容量权重，板端 #39） |
| 内核源码 | [`KIDult2226/linux`](https://github.com/KIDult2226/linux) 分支 `y900/loom10`（`e2b20dd48b`，2026-12-20） |
| 内核发布 | [`y900-loom10-20261219-1023-gaze`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze)（Image、modules、initramfs、DTB、NPU/IRIS/Gaze 模块与脚本）；旧 `y900-loom10-20261218-hw` 保留 |
| NPU / CDSP | `tb522fu-cdsp-enable.ko` 随每次内核构建；`tb522fu-npu-ready@kidult226` active，`y900-npu run` 两轮 PASS；IRIS 硬解与 Gaze 模块同内核构建 |
| App Freezer / 墓碑 | Rust binder PID namespace 修复生效：Android `use_freezer=true`，`cached_apps_freezer=enabled` |
| 内存/调度 | ZRAM 4G LZ4（`zram-swap.service`）、MGLRU `0x0003`、UCLAMP、`vm.swappiness=120`、`vm.page-cluster=0`、`vm.min_free_kbytes=65536`；EAS 容量权重 `836/1024`；PPD `0.30-9` 三档；DroidLoom 不设 MemoryMax（按需运行大型游戏） |
| 电源/显示 | s2idle / RTC 唤醒、面板 `keep_panel_on=1`、120 Hz 双 DSI、双击唤醒（固件 `0x13`）；THP `madvise` 由 `tb522fu-thp-madvise.service` 持久化 |
| 桌面 | niri `26.04.r3255` + Dux Shell `2.2.0.r6337` + Dux Files `r307` + Dux Zones + 虚拟键盘 + Quickshell 栈；联想附加功能（键盘 RGB/灯环/手电筒） |
| 音频 | 六路 AW88461 上限 1023 + Awinic 监测回退；`y900-stockdax.service` landscape profile 当前启用，Studio2 保留回退；EasyEffects STAX AutoEq 预设 |
| 应用 | mark-shot（Dux fork）、PiliPlus ARM64、mpv-dux-y900、SPlayer-Next 1.2.1；浏览器直接使用 Thorium；DroidLoom（Android 17 cell） |
| 待办/边界 | NPU/IRIS/Gaze 模块需随每次内核更新同步；TPM、USB Host/DP、无线充电、触觉等仍阻塞/待验；详见矩阵 |

> 最新内核 `y900/loom10` 已包含 Linux master `93204efc`（17 个 LoongArch 修复；上游 Makefile 仍为 `7.4.0-rc7`）。详细证据见 [docs/archive/CHECKPOINT.md](docs/archive/CHECKPOINT.md)。

## 文档

- [**最短路径复现教程**](docs/REPRODUCE.md) — 刷入、硬件、软件（Y900 专用 / Universal）、前期准备、文件清单、坑与时间线
- [硬件能力矩阵](docs/HARDWARE-MATRIX.md) — 各硬件模块的实测状态、边界与重开条件
- [Android 原厂硬件证据](docs/ANDROID-HARDWARE-EVIDENCE.md) — 原厂 vendor_boot/DTB 中的键盘 RGB、后置闪光灯、AW22xxx 灯环驱动与固件证据
- [DroidLoom Y900 修改汇总](docs/DROIDLOOM-Y900.md) — fork 源码改动、Monet/idle-stop/network 配套、skiavk 渲染崩溃根因与修复
- [2026-12-18 上游 rebase / Actions / AUR 汇总](docs/REBASE-20261218.md) - 所有仓库 old->new、CI、release 与 AUR 配方/阻断
- [Y900 免板端构建更新渠道](docs/PACMAN-REPO-Y900.md) - GitHub Actions 编译发布 Release + `y900.db` pacman 仓库,板上 `yay -S` 直接装预编译包
- [移植过程与阶段总结](docs/PORTING.md) — 从引导、显示/触控、电源、音频、相机、NPU 到桌面的移植脉络
- [子仓库与修改索引](docs/REPOS.md) — 所有 Y900 相关 fork/自建仓库、通用与 Y900/8E 专用修改、发布链接
- [构建、内核更新与发布流程](docs/BUILD.md) — loom 内核、NPU bundle、desktop stack、release 规范
- [发布清单](docs/RELEASES.md) — 各子仓库当前可用编译包
- 原始记录归档：
  - [CP 检查点全文](docs/archive/CHECKPOINT.md)
  - [当前进度摘要](docs/archive/STATUS.md)
  - [待机与唤醒](docs/archive/POWER-SUSPEND.md)
  - [虚拟键盘](docs/archive/VIRTUAL-KEYBOARD.md)
  - [图库](docs/archive/GALLERY.md)
  - [排查发现](docs/archive/FINDINGS.md)
  - [待办清单](docs/archive/TODO.md)

## 子仓库索引

| 子仓库 | 上游 / 类型 | 主要范围 | 当前发布 |
|---|---|---|---|
| [linux](https://github.com/KIDult2226/linux) | fork `torvalds/linux` | Y900/loom10 内核、NPU/IRIS/Gaze 模块随内核构建、ZRAM/MGLRU/UCLAMP/EAS、Rust binder | [y900-loom10-20261219-1023-gaze](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) |
| [niri](https://github.com/KIDult2226/niri) | fork `niri-wm/niri` | 触摸手势、OpenMorph/Genie 动画、旋转、HDR、启动占位 | [y900-20261218](https://github.com/KIDult2226/niri/releases/tag/y900-20261218)（新包在 desktop 栈 release） |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | fork `duxlabs-dev/dux-shell` | Dux Shell：Dock/托盘触摸、启动动画、转屏、ICC、锁屏 | [y900-20261218-r2](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218-r2) |
| [dux-files](https://github.com/KIDult2226/dux-files) | fork `duxlabs-dev/dux-files` | 触摸文件浏览器、拖拽、选择栏、中文、QML CI | [y900-20261218-r2](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218-r2) |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | fork `duxlabs-dev/dux-qml-common` | 共享 QML 触摸/鼠标统一选择与滚动 | [y900-20261218-r2](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218-r2) |
| [dux-zones](https://github.com/KIDult2226/dux-zones) | 自建插件 | niri 窗口分区、跨屏拖动、取消清理 | [y900-20261218](https://github.com/KIDult2226/dux-zones/releases/tag/y900-20261218) |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | 自建插件 | 分离键盘、Fcitx5、磁吸键盘识别、重触唤起 | [y900-20261218](https://github.com/KIDult2226/dux-virtualkeyboard/releases/tag/y900-20261218) |
| [quickshell](https://github.com/KIDult2226/quickshell) | fork `StatIndet/quickshell` | DMS 窗口预览异步缩放（legacy ClavisShell） | [y900-20261218](https://github.com/KIDult2226/quickshell/releases/tag/y900-20261218) |
| [smithay](https://github.com/KIDult2226/smithay) | fork `Smithay/smithay` | 嵌套输出触控坐标、HDR/截图状态修复 | [y900-20261218](https://github.com/KIDult2226/smithay/releases/tag/y900-20261218) |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator) | fork `gemb0-0/Network-Indicator` | DMS 网速插件：进程网速、排序、汉化、宽度模式 | [y900-20261218-r2](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 自建 Dux 插件 | 键盘 RGB/灯效、AW22127 灯环自动化、PM8550 手电筒、注视不息屏、拼音排序 | 源码（`main` `294baf6`） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | 自建文档/构建仓库 | 桌面栈 manifest、PKGBUILD、arm64/x86 构建流程、`y900.db` 仓库 | [desktop-2026.12.19.3](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3)（AUR 配方同步） |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | 自建 | Y900 mpv Dux/Material 3 触屏 OSD、手势、面板 LUT/HDR | [y900-20261218](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) |
| [mark-shot](https://github.com/KIDult2226/mark-shot) | fork `jswysnemc/mark-shot` | Wayland 触摸、快速拖拽、matugen、Y900 NPU OCR | [dux-v0.2.9-3](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus) | fork `bggRGjQaUbCoE/PiliPlus` | ARM64 Linux 构建、默认纯 Wayland、Wayland EGL 硬件视频、触摸 UI | [v2.2.1+5705-arm64](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) |
| [media-kit](https://github.com/KIDult2226/media-kit) | fork `media-kit/media-kit` | Linux GdkGLContext/EGL 硬件渲染修复 | [y900-20261218](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) |

> 每个子仓库 README 顶部均以 **通用（Universal）** / **Y900 / 8E 专用** 两栏汇总该 fork 的修改，并链接到本页与对应 release。发布资产可能是 Arch ARM64 包、二进制归档、插件包或源码构建包（库/配置仓库没有独立可执行文件时）。

## 上游与参考

- 内核：`torvalds/linux`（base `93204efc930bd7e1d6c4ac323e77b7d1bd856023`）
- 同板参考：`yeyebbc/tb522fu-debian`、`oxygen-pure/TB522FU-UEFI`、`arkylin/y900-linux`
- 桌面上游：`niri-wm/niri`、`duxlabs-dev/dux-shell`、`duxlabs-dev/dux-files`、`duxlabs-dev/dux-qml-common`、`quickshell-mirror/quickshell`、`Smithay/smithay`、`gemb0-0/Network-Indicator`
- 应用上游：`mpv` / `mpv_thumbnail_script` 等、`bggRGjQaUbCoE/PiliPlus`、`media-kit/media-kit`、`jswysnemc/mark-shot`；浏览器直接使用 Thorium

## 发布与回退约定

- 内核每次更新必须同时构建 `y900/npu/tb522fu-cdsp-enable.ko`，把模块和 NPU bundle 文件加入 kernel artifact，并在写新 boot 镜像前运行 `install-npu-bundle.sh` 安装到 `/var/lib/tb522fu/npu-<tag>`；详见 [docs/BUILD.md](docs/BUILD.md)。
- Y900 当前 boot 槽保留 `loom9.img` 作为回退；内核回退使用 `/var/lib/tb522fu/boot-loom10/select-kernel loom9 install ...`。
- 子仓库 release 的资产名与 SHA-256 可在各 release 页和 [docs/RELEASES.md](docs/RELEASES.md) 查看。
