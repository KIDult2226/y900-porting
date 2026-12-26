# Y900 / TB522FU Linux Porting Hub

> **自建仓库 / self-built（无上游 fork）** — 维护者 [KIDult2226](https://github.com/KIDult2226)。
>
> **通用 / Universal**：双架构桌面软件复现 skill、发布/打包流程、配置模板与板端自更新工具。
>
> **Y900 / 8E (SM8750) 专用 / specific**：TB522FU 内核/设备树/固件、键盘/灯环/电源/相机/音频/AON 资料与刷机复现教程。

联想 Y900 13" 平板（Lenovo TB522FU，Qualcomm SM8750 / Snapdragon 8 Elite，Adreno 830）的 Arch Linux ARM64 移植主页：刷入教程、硬件能力矩阵、配置模板、各子仓库索引与编译发布导航。


## 快速开始（Release 优先，不编译）

- 现在默认走 Release，不需要编译内核/应用；从当前主机或另一台 harness 开始请先读 **[`.agents/skills/y900-porting/SKILL.md`](.agents/skills/y900-porting/SKILL.md)**（含主机/板端边界、两条路线、资产校验、SKU 约束、验收与回退）。
- **已有 Arch 系统的平板更新/修复** → 直接看 [REPRODUCE.md 2.10 板端自更新](docs/REPRODUCE.md#210-板端自更新release-直装与回退)。板端联网后由 `flash/arch/board/self-update.sh` 自动选择 `KIDult2226/linux` 最新完整 release（含 portable `boot_b`/userspace/companion；也可用 `RELEASE_TAG=<tag>` 固定），校验 SHA-256、备份、安装、回读核验 `boot_b`；不需要编译内核或应用。可复制 [BOARD-SELF-UPDATE-REQUEST.md](docs/BOARD-SELF-UPDATE-REQUEST.md) 给板端会话。
- **全新安装** → 按 [REPRODUCE.md](docs/REPRODUCE.md) 2.1–2.9。内核、`boot_b`、模块、DTB 用 Release 预编译资产；桌面栈用 `[y900]` Release 包；只需要从自己的原厂转储生成固件 overlay 与拼装 rootfs（`make-rootfs.sh`，不编译）。只有维护者改内核/发 Release 时才需要 [BUILD.md](docs/BUILD.md)。
- **8+128 / 12+256 / 16+512 通用**：`y900/check-root` 动态发现 `PARTNAME=userdata`，不再写死 `sda16`、起始扇区、userdata 大小或 PARTUUID；Release `boot_b` 使用 portable root-id；ZRAM 大小、`vm.min_free_kbytes` 与 DroidLoom memory-pressure 阈值按 `MemTotal` 自动缩放。参考 LBA/`441 GiB` 只作 16+512 示例，8+128 / 12+256 必须用自己的 GPT（`flash/arch/gpt-part-info.py`）和实际分区大小。

本仓库按**两条线**组织，互不混淆：

## 两条线

### 线 A · Y900 硬件 + Y900 专用软件

绑定 TB522FU / SM8750 的部分：内核、设备树、固件 overlay、板端服务、Y900 外设驱动与专用插件。

- **[docs/Y900.md](docs/Y900.md)** — Y900 线总览：硬件模块与 Y900 专用软件合并说明（内核/镜像、键盘/灯环/手电筒、音频、相机、Gaze/AON、DroidLoom Y900 运行时、系统单元）。
- **[docs/HARDWARE-MATRIX.md](docs/HARDWARE-MATRIX.md)** — 45 项硬件 + 跨组件逐项实测状态、边界与未通过项。
- **[docs/REPRODUCE.md](docs/REPRODUCE.md)** — 最短路径复现教程：从原厂 Android 2.5.10.076 刷入、建 rootfs/boot 镜像、更新内核到可日用系统。
- **[configs/y900/](configs/y900/)** — 实机脱敏配置模板：niri、Dux/DMS、EasyEffects、自动亮度 daemon、systemd/udev/modprobe。
- **[audio/firmware/](audio/firmware/README.md)** · **[firmware/npu/](firmware/npu/README.md)** · **[npu/](./npu/README.md)** · **[docs/DEVICE-SPECIFIC-ASSETS.md](docs/DEVICE-SPECIFIC-ASSETS.md)** — Y900/TB522FU 专用音频/ NPU 固件与运行时（已公开，不再只靠私有包）；设备系列标注见该文档。
- **[docs/DUX-LENOVO-EXTRAS.md](docs/DUX-LENOVO-EXTRAS.md)** · **[docs/DROIDLOOM-Y900.md](docs/DROIDLOOM-Y900.md)** · **[docs/ANDROID-HARDWARE-EVIDENCE.md](docs/ANDROID-HARDWARE-EVIDENCE.md)** · **[docs/REPRODUCE.md 2.10](docs/REPRODUCE.md#210-板端自更新release-直装与回退)** · **[docs/BUILD.md](docs/BUILD.md)** · **[docs/PACMAN-REPO-Y900.md](docs/PACMAN-REPO-Y900.md)** · **[docs/PACKAGING-STANDARD.md](docs/PACKAGING-STANDARD.md)** · **[docs/PACKAGING-MATRIX.md](docs/PACKAGING-MATRIX.md)** · **[docs/KNOWN-ISSUES.md](docs/KNOWN-ISSUES.md)** · **[docs/RELEASES.md](docs/RELEASES.md)**
- 仓库：[linux](https://github.com/KIDult2226/linux)（`y900/loom10`）、[dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras)、[droidloom](https://github.com/KIDult2226/droidloom)（Y900 部分）、[y900-porting](https://github.com/KIDult2226/y900-porting)（本仓库，含 `flash/arch/`、`packages/`、`audio/dolby-dap/` 与 `audio/loom10-stock/`）；私有 `y900-local-pkgs` 仅作开发 staging，公开设备安装不再依赖它。

### 线 B · Universal 通用软件

不绑定具体设备、任何满足依赖的 Linux / Wayland 桌面都可安装的软件修改（niri、Smithay、Dux Shell/Files、插件、应用补丁与打包）。

- **[docs/UNIVERSAL.md](docs/UNIVERSAL.md)** — 通用线索引与安装指南：每个仓库改了什么、`main` 分支、如何装到任意机器（x86_64 / aarch64）。
- **[packages/](packages/README.md)** — 公开的 Y900/TB522FU 硬件/服务包源码与配方（相机、音频、NPU、电源/PPD、手写笔、充电旁路等）；**可直接安装的预编译 pacman 包/固件/runtime 在任何 `y900-device-support-*` 公开 release 中**。
- **[docs/PUBLIC-RELEASE-POLICY.md](docs/PUBLIC-RELEASE-POLICY.md)** — 公开发布规则：release 必须带可直接安装的二进制资产、中英双语 notes、硬件资源不留在私有仓库、不在 Y900 编译。
- **[docs/REPOS.md](docs/REPOS.md)** — 两条线的完整仓库清单与改动摘要。
- **[desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks)** — 桌面栈 `stacks/desktop.json`、双架构 PKGBUILD、AUR 配方与 release 包。
- 新发布 forks：[gnome-clocks](https://github.com/KIDult2226/gnome-clocks)（`y900` 分支，法定节假日跳过 + s2idle RTC 唤醒）、[xwayland-satellite](https://github.com/KIDult2226/xwayland-satellite)（`dnd-bridge` 分支，X11↔Wayland XDND 拖放桥）。
- 独立应用：[dux-gallery](https://github.com/KIDult2226/dux-gallery)（非 Dux 官方应用，触控相册：NPU→GPU→CPU 识图设备选择、按需 HDR、中英文 UI；双架构 `x86_64`/`aarch64` release `dux-wayland-v0.1.2`）。
- 仓库：[niri](https://github.com/KIDult2226/niri)、[smithay](https://github.com/KIDult2226/smithay)、[DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell)、[dux-files](https://github.com/KIDult2226/dux-files)、[dux-qml-common](https://github.com/KIDult2226/dux-qml-common)、[dux-qt-runtime](https://github.com/KIDult2226/dux-qt-runtime)、[dux-zones](https://github.com/KIDult2226/dux-zones)、[dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard)、[dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf)、[dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner)、[Network-Indicator](https://github.com/KIDult2226/Network-Indicator)、[quickshell](https://github.com/KIDult2226/quickshell)、[mark-shot](https://github.com/KIDult2226/mark-shot)、[PiliPlus](https://github.com/KIDult2226/PiliPlus)、[media-kit](https://github.com/KIDult2226/media-kit)、[mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900)。

> 所有 fork / 自建仓库的集成分支统一为 `main`（唯一例外：linux 的 Y900 移植分支是 `y900/loom10`，上游 `master` 保留）。

## 第一次来，按这个顺序看

- 要做什么/从零流程由其他 harness 接手的统一入口见 **[`.agents/skills/y900-porting/SKILL.md`](.agents/skills/y900-porting/SKILL.md)**（从当前主机开始，先判定升级还是全新安装，再按 gate 执行与验收）。
- **已有 Arch 系统只想更新**：直接看 [docs/REPRODUCE.md 2.10](docs/REPRODUCE.md#210-板端自更新release-直装与回退) 与 [BOARD-SELF-UPDATE-REQUEST.md](docs/BOARD-SELF-UPDATE-REQUEST.md)，不需要看编译步骤。
- **在 Y900 上从原厂开始**：先读 [docs/REPRODUCE.md](docs/REPRODUCE.md)（Release 优先的刷入/桌面实际命令），再读 [docs/Y900.md](docs/Y900.md)（硬件与专用软件）和 [configs/y900/README.md](configs/y900/README.md)（配置模板）；查边界用 [docs/HARDWARE-MATRIX.md](docs/HARDWARE-MATRIX.md)；从零/更新两路总入口见 [`.agents/skills/y900-porting/SKILL.md`](.agents/skills/y900-porting/SKILL.md)。
- **只想在别的机器上装通用桌面包**：直接看 [`.agents/skills/universal-touch-desktop/SKILL.md`](.agents/skills/universal-touch-desktop/SKILL.md) 与 [docs/UNIVERSAL.md](docs/UNIVERSAL.md)；不要套用 Y900 的输出、键盘和电源配置，也不要安装 Y900 内核/固件/本地包。
- **找可下载产物**：看 [docs/RELEASES.md](docs/RELEASES.md)。

实机：Lenovo Y900 13"（TB522FU / SM8750）· Arch Linux ARM64 · niri 26.04 + Dux Shell 2.2 · 3840×2560 @120Hz 3× HiDPI · `7.4.0-rc7-tb522fu-loom10` · Mesa 27.0.0 · Quickshell 0.3.2。

![Y900 系统摘要 — Dux Shell 系统监视器（系统页）](assets/system-summary.png)

## 当前状态（2026-12-26）

| 项目 | 状态 |
|---|---|
| 启动 | 解锁 BL；原厂 `boot_a` 留 Android；`boot_b` 跑 Linux；整个 `userdata` ext4 根卷并首启扩满（512GB 参考机约 441 GiB；8+128/12+256 按实际 userdata 大小；portable `boot_b` 校验 `PARTNAME=userdata`/`arch` 标记，不再写死 16+512 几何） |
| 内核 | `7.4.0-rc7-tb522fu-loom10`；[linux](https://github.com/KIDult2226/linux) 分支 `y900/loom10` （最新提交以远端 `y900/loom10` 分支为准，含相机、ath12k WoWLAN/s2idle 修复、手写笔/CPS8601 充电、SKU 通用 rootfs 检查）；最新合适 release 由自更新脚本从 [Releases](https://github.com/KIDult2226/linux/releases) 按资产自动选择（portable `boot_b`、Image/modules/DTB、userspace tar 与 `SHA256SUMS`）；fork 已启用 Actions（GitHub-hosted `loom10-build.yml` 发版） |
| NPU / 视频 | CDSP HTP 按需启用与撤权；IRIS H.264/HEVC/VP9/AV1 硬解；Gaze HWKM 驱动、AON 相机模块随内核构建；CDSP 固件在 `firmware/npu/`、NPU helper/runtime 在 `npu/` 与公开 release `y900-device-support-20261226` |
| 内存 / 存储 SKU | ZRAM 大小/`vm.min_free_kbytes` 由 `y900-zram-setup` 按 RAM 缩放；DroidLoom memory-pressure 阈值按 `MemTotal` 缩放；`userdata`/`boot_b` LBA 从本机 GPT 解析；portable root-id 兼容 8+128、12+256 与 16+512 |
| 桌面（线 B） | 栈清单与最新 release 以 [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) 的 `stacks/desktop.json` 与 GitHub Releases 为准（latest 以 Releases 为准，不写死 tag；aarch64 + x86_64 双架构）；`[y900]` 消费 `releases/latest/download`，`build-all.yml` 手动触发 |
| Y900 定制 | 联想附加功能（键盘 RGB、灯环、手电筒、原厂 AON 注视不息屏）、自动亮度、电源策略、配置模板；硬件/服务预编译包直接从公开 `y900-device-support-*` release 安装（源码在 `packages/`），私有 `[y900-local]` 仅作开发 staging（见 [PACKAGING-MATRIX.md](docs/PACKAGING-MATRIX.md)） |
| 音频 | 六路 AW88461 上限 1023 + Awinic 监测回退；内核 `y900/audio`；公开音频固件/驱动输入在 `audio/firmware/` 与公开 release `y900-device-support-20261226`，`linux` 已直接纳入 `sp-bank.bin`/`sp-re.bin`；用户态原厂 Dolby DAP2 精确复刻 `y900-dolby-dap 1.0.0-4` 已落板（`y900-dolby.service` enabled，保留 `y900.internal.stockdax` 节点，源码 `audio/dolby-dap/`），StockDAX 源码在 `audio/loom10-stock/` 且 `y900-stockdax`/`y900-studio2` 保留回退；最终桌面登录听感待验收；EasyEffects STAX AutoEq 预设模板 |
| Android 应用 | [DroidLoom](https://github.com/KIDult2226/droidloom) `main` `c7e183f`（上游 release 67 基线）：平板身份、Activity Embedding、微信分栏、Monet、App Freezer、自适应内存压力策略（8+128/12+256/16+512）；UnifiedPush 由 phonewave-pushd 提供 |
| 锁屏 | Gaze 前摄刷脸（仅 Dux 锁屏，HWKM 封存），首次登录仍用密码；AON 眼动注视不息屏按需供电 |
| 待办 / 边界 | TPM、USB Host/DP、触觉等仍阻塞或待验；手写笔/CPS8601/ath12k 修复与 8+128/12+256/16+512 自适应配置待板端实机复核；音频/NPU 固件与 NPU helper/runtime 已公开（`audio/firmware/`、`firmware/npu/`、`npu/`、release `y900-device-support-20261226`）；其余（Dolby runtime、Gaze 包、逐机 3D LUT 等）仍按原厂/私有分发 |

## 仓库结构

```text
.
├── README.md                 本页
├── docs/
│   ├── Y900.md               线 A：Y900 硬件 + 专用软件（合并线）
│   ├── UNIVERSAL.md          线 B：通用软件线（可装到任意机器）
│   ├── REPRODUCE.md          最短路径复现教程（刷入 / 基础系统 / 内核 / 桌面 / 配置）
│   ├── HARDWARE-MATRIX.md    硬件能力矩阵
│   ├── REPOS.md              两条线的子仓库与修改索引
│   ├── RELEASES.md           当前发布清单
│   ├── BUILD.md              内核、桌面栈构建与更新
│   ├── PACMAN-REPO-Y900.md   [y900] / [y900-local] pacman 源使用与自动更新
│   ├── PACKAGING-STANDARD.md 新落地打包标准
│   ├── PACKAGING-MATRIX.md   各仓库/应用到包与更新路径矩阵
│   ├── DROIDLOOM-Y900.md     DroidLoom Y900 修改汇总
│   ├── DUX-LENOVO-EXTRAS.md  联想附加功能插件
│   └── ANDROID-HARDWARE-EVIDENCE.md  原厂硬件证据
├── configs/
│   ├── README.md             配置模板总览与脱敏说明
│   └── y900/                 实机模板：niri / dms / easyeffects / ambient / system
├── flash/arch/               刷机套件（rootfs overlay、固件/镜像构建脚本、板端更新脚本、root-id 助手）
├── audio/dolby-dap/          原厂 Dolby DAP2 精确复刻（LADSPA bridge / Bionic helper / service，私有 runtime 不入库）
├── audio/loom10-stock/       StockDAX 用户态源码、profile 与部署/回滚脚本（保留回退）
└── assets/                   截图
```

## 文档

- [Harness 移植技能/接手说明（Y900 专用）](.agents/skills/y900-porting/SKILL.md)
- [通用触摸屏桌面复现技能（非 Y900，arm64/x86_64）](.agents/skills/universal-touch-desktop/SKILL.md)
- [Y900 线：硬件 + 专用软件](docs/Y900.md)
- [Universal 线：通用软件](docs/UNIVERSAL.md)
- [最短路径复现教程（含 2.10 板端自更新）](docs/REPRODUCE.md)
- [给板端会话的自更新请求](docs/BOARD-SELF-UPDATE-REQUEST.md)
- [硬件能力矩阵](docs/HARDWARE-MATRIX.md)
- [全部子仓库与修改索引](docs/REPOS.md)
- [当前发布清单](docs/RELEASES.md)
- [构建、内核更新与发布流程](docs/BUILD.md)
- [Y900 pacman 源与自动更新渠道](docs/PACMAN-REPO-Y900.md)
- [Y900 打包标准](docs/PACKAGING-STANDARD.md)
- [打包矩阵与更新路径](docs/PACKAGING-MATRIX.md)
- [DroidLoom Y900 修改汇总](docs/DROIDLOOM-Y900.md)
- [联想附加功能插件](docs/DUX-LENOVO-EXTRAS.md)
- [Android 原厂硬件证据](docs/ANDROID-HARDWARE-EVIDENCE.md)
- [配置模板总览](configs/README.md)

## 发布与回退约定

- 内核每次更新必须同时构建 `tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko`、`tb522fu_aon_cam.ko` 等模块并安装对应 NPU/IRIS/AON bundle；详见 [docs/BUILD.md](docs/BUILD.md)。
- 板端自更新使用 `flash/arch/board/self-update.sh`；失败时从 `/var/lib/tb522fu/self-update-<tag>/boot_b.old.img` 恢复 `boot_b`（见 [REPRODUCE.md 2.10](docs/REPRODUCE.md#210-板端自更新release-直装与回退)）。旧的 `select-kernel`/`prepare-boot-loom10.sh` 已移除，不再依赖个人 guard/用户名或旧 loom9 路径。
- 各子仓库 release 资产与 SHA-256 见各 release 页和 [docs/RELEASES.md](docs/RELEASES.md)。
- 厂商固件、原厂全量包与个人数据不随本仓库分发；用 `flash/arch/make-firmware-overlay.sh` 从自己的设备转储生成。exact 配置模板见 `configs/y900/`。

## 上游与参考（致谢）

以下仓库仅作为开发参考与来源说明，复现不需要克隆或编译它们；内核、桌面包、固件脚本和预构建镜像都在本仓库或对应 release 里。

- 内核：`torvalds/linux`（base `93204efc`）
- 同板参考：[yeyebbc/tb522fu-debian](https://github.com/yeyebbc/tb522fu-debian)、[oxygen-pure/TB522FU-UEFI](https://github.com/oxygen-pure/TB522FU-UEFI)、[arkylin/y900-linux](https://github.com/arkylin/y900-linux)
- 桌面上游：`niri-wm/niri`、`duxlabs-dev/dux-shell`、`duxlabs-dev/dux-files`、`duxlabs-dev/dux-qml-common`、`quickshell-mirror/quickshell`、`Smithay/smithay`、`gemb0-0/Network-Indicator`
- 应用上游：`bggRGjQaUbCoE/PiliPlus`、`media-kit/media-kit`、`jswysnemc/mark-shot`、`denialwm/droidloom`、`denialwm/phonewave`；浏览器使用 Thorium
