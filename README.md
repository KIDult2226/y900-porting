# Y900 / TB522FU Linux Porting Hub

联想 Y900 13" 平板（Lenovo TB522FU，Qualcomm SM8750 / Snapdragon 8 Elite，Adreno 830）的 Arch Linux ARM64 移植主页：刷入教程、硬件能力矩阵、各子仓库索引与编译发布导航。

代码、内核补丁和桌面包在各自子仓库；本仓库负责文档、索引和发布入口，每个子仓库的 README 顶部都写明 **通用（Universal）** 与 **Y900 / 8E 专用** 改动。

## 第一次来，按这个顺序看

1. **[最短路径复现教程](docs/REPRODUCE.md)** — 从原厂 Android 2.5.10.076 到可日用 Arch：刷入、硬件、软件（Y900 专用 / Universal）、文件清单和注意事项。主机不限系统：Windows 可用刷机匣/LTBox + WSL2，macOS 可用平台工具 + Docker/Lima/VM，Linux 直接跑脚本。
2. **[硬件能力矩阵](docs/HARDWARE-MATRIX.md)** — 每个模块的实测状态、已知边界与未通过项。
3. **[子仓库索引](docs/REPOS.md)** — 所有 Y900 相关的 fork / 自建仓库及其改动。
4. **[发布清单](docs/RELEASES.md)** — 可直接下载的 `boot_b`、内核、桌面包与应用包。

配套刷机脚本和配置在 [`flash/arch/`](flash/arch/)；预构建镜像在 release [`arch-kit-20261221`](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261221)。

![Y900 系统摘要 — Dux Shell 系统监视器（系统页）](assets/system-summary.png)

实机：Lenovo Y900 13"（TB522FU / SM8750）· Arch Linux ARM64 · niri 26.04 + Dux Shell 2.0 · 3840×2560 @120Hz 3× HiDPI · `7.4.0-rc7-tb522fu-loom10` · Mesa 27.0.0 · Quickshell 0.3.2。

## 当前状态（2026-12-21）

| 项目 | 状态 |
|---|---|
| 启动 | 解锁 BL；原厂 `boot_a` 留 Android；`boot_b` 跑 Linux；整个 `userdata` 为 ext4 根卷（441 GiB） |
| 内核 | `7.4.0-rc7-tb522fu-loom10`；[linux](https://github.com/KIDult2226/linux) 分支 `y900/loom10` head `e2b20dd48b`（含 Oryon EAS 容量权重）；公开发布 [`y900-loom10-20261219-1023-gaze`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) |
| NPU / 视频 | CDSP HTP 按需启用与撤权；IRIS H.264/HEVC/VP9/AV1 硬解；Gaze HWKM 驱动随内核构建 |
| 桌面 | niri `26.04.r3255` + Dux Shell `2.2.0.r6337` + Dux Files `r307` + Dux Zones / 虚拟键盘 / Quickshell；联想附加功能（键盘 RGB、灯环、手电筒） |
| 音频 | 六路 AW88461 上限 1023 + Awinic 监测回退；`y900-stockdax.service` landscape profile 运行中，Studio2 保留回退；EasyEffects STAX AutoEq 预设 |
| Android 应用 | DroidLoom（Android 17 cell）平板身份、Activity Embedding、微信分栏、Monet、App Freezer、内存压力策略 |
| 锁屏 | Gaze 前摄刷脸（仅 Dux 锁屏，HWKM 封存），首次登录仍用密码 |
| 待办 / 边界 | TPM、USB Host/DP、无线充电、触觉等仍阻塞或待验；NPU/IRIS/Gaze 模块要跟随每次内核更新 |

## 仓库结构

```text
.
├── README.md                 本页
├── docs/
│   ├── REPRODUCE.md          最短路径复现教程（刷入 / 硬件 / 软件）
│   ├── HARDWARE-MATRIX.md    硬件能力矩阵
│   ├── REPOS.md              子仓库与修改索引
│   ├── RELEASES.md           当前发布清单
│   ├── BUILD.md              内核、桌面栈构建与更新
│   ├── PACMAN-REPO-Y900.md   [y900] pacman 源使用
│   ├── DROIDLOOM-Y900.md     DroidLoom Y900 修改汇总
│   ├── DUX-LENOVO-EXTRAS.md  联想附加功能插件
│   └── ANDROID-HARDWARE-EVIDENCE.md  原厂硬件证据
├── flash/arch/               刷机套件（rootfs overlay、固件/镜像构建脚本、板端更新脚本）
├── audio/loom10-stock/       StockDAX 用户态源码、profile 与部署/回滚脚本
└── assets/                   截图
```

## 文档

- [最短路径复现教程](docs/REPRODUCE.md) — 前期准备、刷入步骤、硬件、软件（Y900 专用 / Universal）、注意事项、时间线
- [硬件能力矩阵](docs/HARDWARE-MATRIX.md) — 各硬件模块的实测状态、边界与重开条件
- [子仓库与修改索引](docs/REPOS.md) — 所有 Y900 相关仓库、通用与专用改动、发布链接
- [当前发布清单](docs/RELEASES.md) — 当前可用的内核/桌面/应用包
- [构建、内核更新与发布流程](docs/BUILD.md) — loom 内核、NPU bundle、桌面栈与 release 规范
- [Y900 免板端构建更新渠道](docs/PACMAN-REPO-Y900.md) — GitHub Actions 编译 + `y900.db` pacman 源，板上 `yay -S` 安装预编译包
- [DroidLoom Y900 修改汇总](docs/DROIDLOOM-Y900.md) — fork 源码改动、Monet、idle-stop、网络与内存压力策略
- [联想附加功能插件](docs/DUX-LENOVO-EXTRAS.md) — 键盘 RGB、AW22127 灯环、PM8550 手电筒
- [Android 原厂硬件证据](docs/ANDROID-HARDWARE-EVIDENCE.md) — 原厂 vendor_boot/DTB 中的键盘 RGB、闪光灯、灯环驱动与固件证据

## 发布与回退约定

- 内核每次更新必须同时构建 `tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko` 等模块并安装对应 NPU/IRIS bundle；详见 [docs/BUILD.md](docs/BUILD.md)。
- 板端保留上一版内核镜像，回退用 `/var/lib/tb522fu/boot-loom10/select-kernel`（脚本副本在 [`flash/arch/board/`](flash/arch/board/)）。
- 各子仓库 release 资产与 SHA-256 见各 release 页和 [docs/RELEASES.md](docs/RELEASES.md)。
- 厂商固件、原厂全量包与个人数据不随本仓库分发；用 `flash/arch/make-firmware-overlay.sh` 从自己的设备转储生成。

## 上游与参考（致谢）

以下仓库仅作为开发参考与来源说明，复现不需要克隆或编译它们；内核、桌面包、固件脚本和预构建镜像都在本仓库或对应 release 里。

- 内核：`torvalds/linux`（base `93204efc`）
- 同板参考：[yeyebbc/tb522fu-debian](https://github.com/yeyebbc/tb522fu-debian)、[oxygen-pure/TB522FU-UEFI](https://github.com/oxygen-pure/TB522FU-UEFI)、[arkylin/y900-linux](https://github.com/arkylin/y900-linux)
- 桌面上游：`niri-wm/niri`、`duxlabs-dev/dux-shell`、`duxlabs-dev/dux-files`、`duxlabs-dev/dux-qml-common`、`quickshell-mirror/quickshell`、`Smithay/smithay`、`gemb0-0/Network-Indicator`
- 应用上游：`bggRGjQaUbCoE/PiliPlus`、`media-kit/media-kit`、`jswysnemc/mark-shot`；浏览器使用 Thorium
