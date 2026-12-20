# 子仓库与修改索引

账号：[`KIDult2226`](https://github.com/KIDult2226)  
规则：每个子仓库 README 顶部都列出 **通用（Universal）** 与 **Y900 / 8E（SM8750）专用** 修改，并链接到本 hub 和当前 release。2026-12-21 的最短路径与本地文件说明见 [REPRODUCE.md](REPRODUCE.md)；下表的 `linux` 分支与发布已更新到最新。

## 索引表

| 仓库 | 上游 / 类型 | 活跃分支 / 提交 | 通用修改 | Y900 / 8E 专用修改 | Release |
|---|---|---|---|---|---|
| [droidloom](https://github.com/KIDult2226/droidloom) | fork `denialwm/droidloom` | `main` (`9678fad`) | cell `/dev/hw_random` 给 prng_seeder;CSD 返回键/标题栏 hit-box 修复;触摸路由隔离;10-bit 窗口格式偏好;colour dataspace 测试 | Y900 tablet 身份/product/400 dpi/Activity Embedding/Mesa submit-thread props;平行视界(Settings/微信,分栏触摸+可拖动 divider);QQ/微信平板登录;Monet bridge/timer 15s;idle-stop;route/tun;host PSI memory-pressure + THP madvise 服务;wrapper 校验;实机截图见 `contrib/y900/screenshots/` | CI `Shared Wayland protocols` 通过;上游 `ship.yml` 不在 fork 发布 release |
| [linux](https://github.com/KIDult2226/linux) | fork `torvalds/linux` | `y900/loom10` (`e2b20dd48b`) | Linux 7.4，Rust binder PID-ns freezer 修复，ZRAM/UCLAMP/MGLRU/PROC_CHILDREN，Oryon EAS 容量权重 | TB522FU DT/overlay、MSM Adreno A8xx、NT36536 面板/触控（含双击唤醒）、qcom_battmgr、音频 1023/aw88461-group、相机/IRIS/Gaze/SD/QUP、GPUCC/SMMU、NPU CDSP 模块、键盘 RGB/灯环/闪光灯 | [y900-loom10-20261219-1023-gaze](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) |
| [niri](https://github.com/KIDult2226/niri) | fork `niri-wm/niri` | `integration/desktop` (`06e3a5b6`) / `touch-rebase` (`f96bc5ab`) | 触控手势、拖动取消、OpenMorph/Genie、窗口最小化、整屏旋转、HDR、text-input-v3 重触 | Y900 3× 3840×2560@120 双 DSI、触摸/笔/键盘一致输入、Dux 启动占位/launch hint、Y900 手势配置 | 旧 `y900-20261218` 保留;新包在 `desktop-2026.12.18.1`;fork Actions 被 GitHub 禁用 |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | fork `duxlabs-dev/dux-shell` | `integration/desktop` / `dux-local` (`cae7dd74`) | Dock/托盘触控、启动动画、手势设置、锁屏、ICC/色温、网络弹层、Fcitx5 候选 | 自动旋转（iio-sensor-proxy）、Y900 磁吸键盘检测、3× HiDPI/120Hz、Y900 背光/侧键/Gaze 锁屏集成 | [y900-20261218-r2](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218-r2)(源码;arm64 包见 desktop 栈) |
| [dux-files](https://github.com/KIDult2226/dux-files) | fork `duxlabs-dev/dux-files` | `integration/desktop` (`041fd627`) / `pr/touch-scroll` (`c98c4380`) | 触摸/鼠标统一选择与滚动、无长按菜单、双指菜单、触摸选择栏、中文、QML CI | Y900 触控拖拽/ghost/边缘中转站、3× HiDPI、Y900 Dux stack 集成 | [y900-20261218-r2](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218-r2) |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | fork `duxlabs-dev/dux-qml-common` | `integration/desktop` (`088cdf85`) / `pr/touch-scroll` (`6f5430aa`) | 共享 QML 文件浏览器统一触摸/鼠标/键盘选择、StateLayer 拖拽、Flickable 接管 | Y900 触摸合成鼠标/TouchPad 兼容、Dux Files/Shell 共用触摸修复 | [y900-20261218-r2](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218-r2) |
| [dux-zones](https://github.com/KIDult2226/dux-zones) | 自建插件 | `integration/desktop` (`3f5197e4`) | niri 比例窗口分区、跨输出拖动预览、取消清理、Dux 插件 | Y900 3× 触摸拖动、Dux Shell 集成 | 现有 `y900-20261218`;新包在 `desktop-2026.12.18.1` |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | 自建插件 | `integration/desktop` (`5674f038`) | 停靠/悬浮键盘、分离数字行、拖拽缩放、Fcitx5 候选、WeTypeX Shift、实体键盘检测 | Y900 磁吸键盘 `keyboard_online` 区分、3× 布局、键盘热插拔/触控手势 | 现有 `y900-20261218`;新包在 `desktop-2026.12.18.1` |
| [quickshell](https://github.com/KIDult2226/quickshell) | fork `StatIndet/quickshell` | `dms-preview-local` (`d74f6a50`) | DMS 窗口预览异步缩放/纹理缓存（legacy ClavisShell） | Y900 DMS 预览性能验证；当前 Dux 2.0 栈使用 rebased quickshell 包 | 现有 `y900-20261218`;新包在 `desktop-2026.12.18.1` |
| [smithay](https://github.com/KIDult2226/smithay) | fork `Smithay/smithay` | `integration/desktop` (`0e3caa63`) | 嵌套输出触控坐标修正、截图后旧帧读取防护、HDR 状态 | Y900 3× 嵌套/旋转/HDR 路径验证（作为 niri 依赖，无独立可执行包） | 现有 `y900-20261218`;`desktop-2026.12.18.1` 的 niri 使用新 pin |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator) | fork `gemb0-0/Network-Indicator` | `main` (`6a72f07f`) | 进程网速卡片、排序按钮、1.2s popout 轮询、汉化、宽度模式 | Y900 Dux 顶栏集成与实机验证 | [y900-20261218-r2](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218-r2) |
| [dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | 自建 Dux 插件 | `main` (`294baf6`) | Dux 插件框架、设置页、Control Center 瓦片、拼音排序补丁 | 键盘 RGB/灯效与速度、AW22127 灯环（颜色/亮度/充电与通知自动化）、PM8550 5 档手电筒、注视不息屏 | 源码（无独立 release） |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | 自建文档/构建仓库 | `main` (`452d0efd`) | 桌面栈 manifest、PKGBUILD、双架构构建 workflow、AUR 配方、集成记录 | Y900 arm64/x86 定制包（niri/dux-shell/dux-files/zones/vk/dux-qt-base/quickshell）与栈 bundle、3D LUT stack | [desktop-2026.12.19.3](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3) |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | 自建 | `main` (`893aa56`) | Dux/Material 3 风格 OSD、触屏手势、歌词/音轨/字幕菜单 | Y900 NT36536E 面板 LUT/HDR、`tb522fu.lua`、Y900 亮度/音量触控与实机验证 | 现有 `y900-20261218` |
| [mark-shot](https://github.com/KIDult2226/mark-shot) | fork `jswysnemc/mark-shot` | `dux-local` (`6625236c`) / `main` (`3c553356`) | Wayland 全触摸、快速拖拽、原生窗口/钉图、matugen/自定义主题 | Y900 3×/分数缩放拖拽性能、QNN HTP NPU OCR（多宽度 PP-OCRv5）、Dux/matugen 集成 | [dux-v0.2.9-3](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus) | fork `bggRGjQaUbCoE/PiliPlus` | `linux-arm64` (`80b0cd2e`) / `main` (`9bae0233`) | Linux arm64 构建、媒体硬件解码、触摸亮度/音量、UI/CSD 修复 | Y900 ARM64/Arch、默认纯 Wayland（XWayland 仅 `PILIPLUS_GDK_BACKEND=x11` opt-in）、Wayland EGL 硬解与 qcom-iris、3× 触摸 | [v2.2.1+5705-arm64](https://github.com/KIDult2226/PiliPlus/releases/tag/v2.2.1%2B5705-arm64) |
| [media-kit](https://github.com/KIDult2226/media-kit) | fork `bggRGjQaUbCoE/media-kit`（上游根 `media-kit/media-kit`） | `linux-egl-fix` (`147414cf`) | Linux GdkGLContext 硬件渲染恢复、EGL direct context/render 路径、VideoOutput 重构 | Y900 ARM64 上 PiliPlus 硬件视频验证（库，无独立可执行包） | 现有 `y900-20261218` |

## 说明

- 上表是 2026-12-18 上游 rebase 时的分支与提交基线；之后的新提交、release 与板端状态见 [REPRODUCE.md](REPRODUCE.md) 和 [RELEASES.md](RELEASES.md)。
- AUR-ready PKGBUILD + `.SRCINFO` 位于 `desktop-env-forks/aur/`；AUR 发布因无账号/SSH 仍阻断，Y900 直接用 `[y900]` pacman 源或 release 里的 `.pkg.tar.zst`，安装方式见 [PACMAN-REPO-Y900.md](PACMAN-REPO-Y900.md)。

## 分类口径

- **通用（Universal）**：不绑定具体设备、在任何符合依赖的 Linux/桌面环境也有价值的修复或功能（触控交互、合成器动画、Linux 内核通用修复、构建脚本）。
- **Y900 / 8E 专用**：绑定 `lenovo,y900` / `tb522fu` 设备树、SM8750/Adreno 830、NT36536E 面板与触控、Y900 磁吸键盘、Y900 传感器/音频/相机/NPU、ARM64 Arch 打包或 Y900 实机时序/功耗调校。

## 不纳入 Y900 hub 的仓库

账号下还与早期学习/其他项目相关的仓库（如 `AIDM-*`、`ChatGPT-Next-Web*`、`Quant_Strategy`、`iota-wiki`、`research`、`antigravity-masking-sidecar`、`svg-inline-proof`、`crossdesk-vaapi-build`、`omp-rdzh-build`、`DankLinux-Docs`、`strata`）未在 Y900 文档/运行栈中形成修改，故不作为 Y900 子仓库发布。若以后它们进入 Y900 日常链路，再补入本索引。
