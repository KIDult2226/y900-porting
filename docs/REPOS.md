# 子仓库与修改索引

账号：[`KIDult2226`](https://github.com/KIDult2226)  
规则：每个子仓库 README 顶部列出 **通用（Universal）** 与 **Y900 / 8E（SM8750）专用** 修改；
所有集成分支统一为 **`main`**（linux 例外：`y900/loom10`）；临时/备份/旧实验分支已清理，仅保留活跃发布分支。
当前基线：桌面栈以 `desktop-env-forks/stacks/desktop.json`（`main` `2f0a0e3`，唯一活跃发布分支；具体 pin 以文件和最新 release `stack.json` 为准）为准；各仓库本地 head 与打包映射见 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。相机内核分支已合并到公开 `linux/y900/loom10` 并推送；`dux-camera`/`braun` 应用侧继续按 `[y900-local]` 分发。

## 线 A · Y900 专用仓库

| 仓库 | 上游 / 类型 | 分支 / 提交 | 作用 |
|---|---|---|---|
| [linux](https://github.com/KIDult2226/linux) | fork `torvalds/linux` | `y900/loom10` (`909331649`) | Linux 7.4 + TB522FU DT/overlay、MSM Adreno A8xx、NT36536 面板/触控（双击唤醒）、qcom_battmgr、音频 1023/aw88461-group、相机 OV13B10/GT9772B/SC820ACS（已合并）、ath12k WoWLAN/s2idle 修复、原生手写笔分辨率/CPS8601 充电/UPower（已合并）、IRIS/Gaze/AON/SD/QUP、GPUCC/SMMU、NPU CDSP、键盘 RGB/灯环/闪光灯；构建脚本 `y900/build-kernel.sh`、initramfs 打包与 `y900/aon-cam/` |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 自建 Dux 插件 | `main` (`4d91541`) | 键盘 RGB/灯效/速度、AW22127 灯环（颜色/亮度/充电与通知自动化）、PM8550 5 档手电筒、原厂 AON 注视不息屏（开关/释放延迟/实时状态）、Dux 核心补丁（toggle-on-tap、tap-to-sleep、portrait-clock、pinyin-sort）、`power/` 电源策略 |
| [droidloom](https://github.com/KIDult2226/droidloom) | fork `denialwm/droidloom` | `main` (`c7e183f`) | 通用：hwrng、返回键/标题栏 hit-box、触摸路由、10-bit 格式；Y900 专用：tablet 身份/400 dpi/Activity Embedding、平行视界（Settings/微信）、QQ/微信平板登录、Monet bridge/timer 15s、idle-stop、route/tun、PSI memory-pressure、THP madvise、wrapper 校验；运行时配套在 `contrib/y900/` |
| [y900-porting](https://github.com/KIDult2226/y900-porting) | 自建 hub | `main` (本仓库) | 文档、硬件矩阵、配置模板 `configs/y900/`、`flash/arch/` 刷机套件、`audio/dolby-dap/` 原厂 DAP2 精确复刻源码、`audio/loom10-stock/` StockDAX 用户态源码（回退）、[新落地打包标准](PACKAGING-STANDARD.md) |
| `y900-local-pkgs`（私有） | 自建本地打包/更新仓库 | `main` | `inventory.json`、本地 PKGBUILD/补丁、GitHub-hosted `build-local.yml` 构建预编译 release、`[y900-local]` 预编译包同步（Y900 绝不编译）；所有 Y900 新应用落地的唯一来源 |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | 自建文档/构建仓库 | `main` (`2f0a0e3`) | 桌面栈 manifest、PKGBUILD、双架构构建 workflow、AUR 配方、`[y900]` pacman 源；`stacks/desktop.json` 为唯一 pin 源；`build-all.yml` 手动发布 release |

## 线 B · Universal 通用仓库

| 仓库 | 上游 / 类型 | 分支 / 提交 | 通用修改 |
|---|---|---|---|
| [niri](https://github.com/KIDult2226/niri) | fork `niri-wm/niri` | `main` (`cc1c407a`) | 触控手势/取消/触控 DnD、OpenMorph/Genie、最小化、整屏/锁屏旋转、HDR/10-bit SDR、text-input-v3 重触、角抓柄、`scroll-column-*`、popup 动画期间保持字形 1:1；DSI handoff 仅在 `lenovo,y900` 生效 |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | fork `duxlabs-dev/dux-shell` | `main` (`1bd3f236`) | Dux Shell 2.x：Dock/托盘触控、启动动画、手势、锁屏（Gaze 可选、竖屏时钟）、ICC/色温/3D LUT、网络弹层、Fcitx5 候选、拼音排序、Wi-Fi QR capability、多显示器抽屉键盘焦点修复 |
| [smithay](https://github.com/KIDult2226/smithay) | fork `Smithay/smithay` | `main` (`9d669a11`) | 嵌套输出触控坐标、截图旧帧防护、HDR 状态、text-input 几何、libdisplay-info 0.4 |
| [dux-files](https://github.com/KIDult2226/dux-files) | fork `duxlabs-dev/dux-files` | `main` (`e98b15ae`) | 触摸/鼠标统一选择与滚动、双指菜单、触摸选择栏、中文、QML CI、拖拽/ghost/中转站 |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | fork `duxlabs-dev/dux-qml-common` | `main` (`a04d0ec`) | 共享 QML 文件浏览器触摸/鼠标/键盘选择、StateLayer 拖拽、Flickable 接管、中文 |
| [dux-qt-runtime](https://github.com/KIDult2226/dux-qt-runtime) | fork `duxlabs-dev/dux-qt-runtime` | `main` (`8c96c388`) + `dux-gallery-hdr` (`f603945`) | Dux 应用内嵌 Quickshell 运行时、图标主题索引修复、HDR FP16 表面（gallery 分支） |
| [dux-zones](https://github.com/KIDult2226/dux-zones) | 自建 Dux 插件 | `main` (`8c16a42`) | niri 比例窗口分区、跨输出拖动预览、取消清理、指向门控 |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | 自建 Dux 插件 | `main` (`6284c07`) | 停靠/悬浮键盘、分离数字行、拖拽缩放、5 页、Fcitx5 候选、WeTypeX Shift、实体键盘/保护盖识别、niri text-input 几何、空格滑动移动光标 |
| [dux-transfer-shelf](https://github.com/KIDult2226/dux-transfer-shelf) | 自建 Dux 插件 | `main` (`dc5c344`) | DMS 剪贴板浮动侧栏/中转站：拖出/接收 MIME、贴边 peek/把手、弹层/瓦片、设置 |
| [dms-wifi-qr-scanner](https://github.com/KIDult2226/dms-wifi-qr-scanner) | 自建 Dux 插件 | `main` (`ef8c4b4`) | DMS 网络面板 Wi-Fi 二维码扫描：共享内存 GPU 预览、Go 解码、Braun/通用相机 |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator) | fork `gemb0-0/Network-Indicator` | `main` | 网速卡片、排序按钮、轮询、汉化、宽度模式 |
| [quickshell](https://github.com/KIDult2226/quickshell) | fork `StatIndet/quickshell` | `main` (`0e8b6515`) | 旧 ClavisShell 1.x DMS 预览异步缩放/纹理缓存（已合并 `dms-preview-local`；Dux 2.x 用上游 quickshell `9b0f339b`） |
| [mark-shot](https://github.com/KIDult2226/mark-shot) | fork `jswysnemc/mark-shot` | `main` (`3c553356`) | Wayland 全触摸截图/钉图/OCR、快速拖拽、matugen/自定义主题 |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus) | fork `bggRGjQaUbCoE/PiliPlus` | `main` (`71bf9cbf`) | Linux x86_64/ARM64 构建、纯 Wayland 默认、硬解、触摸手势、UI/CSD 修复（已合并 `linux-arm64`） |
| [media-kit](https://github.com/KIDult2226/media-kit) | fork `media-kit/media-kit` | `main` (`9703a21`) + `linux-egl-fix` (`ef118a1`) | `main` 跟踪上游并放 Y900 文档；`linux-egl-fix` 基于 PiliPlus `native`（`85f0a69`，保留 media_kit_video 1.2.5 Dart API）+ 隔离 EGL direct-context 渲染，已合入/对齐上游 main Linux 修复（#1275/#1288/#1290/#1292、`efd7256`），作 PiliPlus ARM64 构建 pin |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | 自建 | `main` (`893aa56e`) | Dux/Material 3 OSD、触控手势、歌词/音轨/字幕菜单（面板 LUT 为 Y900 可选） |
| [kitty](https://github.com/KIDult2226/kitty) | fork `kovidgoyal/kitty` | `y900/titlebar-tabs` (`4a8e41f`) + release `y900-20261223` | Y900 Wayland CSD 标题栏触控标签页；`[y900-local]` 包 `kitty`，GitHub release 自动更新 |
| [gnome-clocks](https://github.com/KIDult2226/gnome-clocks) | fork [`GNOME/gnome-clocks`](https://github.com/GNOME/gnome-clocks) | [`y900`](https://github.com/KIDult2226/gnome-clocks/tree/y900) (`8e806a4a5a`) | 法定节假日跳过 + s2idle RTC 唤醒；`[y900-local]` 包 `gnome-clocks`（由该 fork 源码构建） |
| [xwayland-satellite](https://github.com/KIDult2226/xwayland-satellite) | fork [`Supreeeme/xwayland-satellite`](https://github.com/Supreeeme/xwayland-satellite) | [`dnd-bridge`](https://github.com/KIDult2226/xwayland-satellite/tree/dnd-bridge) (`074f36da6e`) | X11↔Wayland XDND 拖放桥：W→X/X→W、INCR 完成、取消清理与源释放、UTF-8 文本目标别名；Y900 触摸桌面拖放路径使用，源码分支已发布 |
| `dux-camera`（本地树） | 自建 | `main` (`1df5c1e`) | 原生 Y900 相机(GPU 美颜/多摄/Iris 编码);内核相机分支已合入 `linux/y900/loom10` `5d909632b`;`[y900-local]` 包 `dux-camera`/`braun` |
| [dux-gallery](https://github.com/KIDult2226/dux-gallery) | 自建（非 Dux 官方应用，感谢 Dux Labs / dux-files / dux-edit 参考） | `master` (`c837ff9`) · release `dux-wayland-v0.1.2` | 触控相册、双语 UI、按需 HDR（Wayland `wp_color_manager_v1`+输出 HDR 能力探测）、通用识图设备识别与选择（NPU→GPU→CPU：QNN/HTP、AMD XDNA、多 GPU DRM、GPU EP/CPU 回退）；GitHub-hosted CI 双架构 `x86_64`/`aarch64` pacman 发行包；Y900 为 QNN NPU 模型与 3x HiDPI 目标设备。CP523：Y900 `[y900-local]` 0.1.1-1 已装，重启前后 14/14 PASS（QNN HTP 默认、HDR Auto/On/Off、真实面板 `hdr_active` + AB4H）；CP525：v0.1.2 XDNA/VitisAI EP runtime 修复（主机实测 INT8 CNN NPU 通，Vit 诚实回退；待 build-local） |

## 分类口径

- **通用（Universal）**：不绑定具体设备、在任何符合依赖的 Linux/桌面环境也有价值的修复或功能。
- **Y900 / 8E 专用**：绑定 `lenovo,y900` / `tb522fu` 设备树、SM8750/Adreno 830、NT36536E、Y900 磁吸键盘、Y900 传感器/音频/相机/NPU 或 Y900 实机时序/功耗调校。

## 不纳入 Y900 hub 的仓库

- `chromium` fork 已退役并删除（原 `KIDult2226/chromium` GitHub 仓库已删除，API/网页均 404；日用浏览器为 Thorium），不再作为 Y900 子仓库维护。
- 账号下与早期学习/其他项目相关的仓库（如 `AIDM-*`、`ChatGPT-Next-Web*`、`Quant_Strategy`、`iota-wiki`、`research`、`antigravity-masking-sidecar`、`svg-inline-proof`、`crossdesk-vaapi-build`、`omp-rdzh-build`、`DankLinux-Docs`、`strata`）未在 Y900 文档/运行栈中形成修改，故不作为 Y900 子仓库发布。
