# 子仓库与修改索引

账号：[`KIDult2226`](https://github.com/KIDult2226)  
规则：每个子仓库 README 顶部都列出 **通用（Universal）** 与 **Y900 / 8E（SM8750）专用** 修改，并链接到本 hub 和当前 release。

## 索引表

| 仓库 | 上游 / 类型 | 活跃分支 / 提交 | 通用修改 | Y900 / 8E 专用修改 | Release |
|---|---|---|---|---|---|
| [droidloom](https://github.com/KIDult2226/droidloom) | fork `denialwm/droidloom` | `main` (`9678fad`) | cell `/dev/hw_random` 给 prng_seeder;CSD 返回键/标题栏 hit-box 修复;触摸路由隔离;10-bit 窗口格式偏好;colour dataspace 测试 | Y900 tablet 身份/product/400 dpi/Activity Embedding/Mesa submit-thread props;平行视界(Settings/微信,分栏触摸+可拖动 divider);QQ/微信平板登录;Monet bridge/timer 15s;idle-stop;route/tun;host PSI memory-pressure + THP madvise 服务;wrapper 校验;实机截图见 `contrib/y900/screenshots/` | — |
| [linux](https://github.com/KIDult2226/linux) | fork `torvalds/linux` | `y900/loom10` (`1ffc4d90`) | Linux 7.4，Rust binder PID-ns freezer 修复，ZRAM/UCLAMP/MGLRU/PROC_CHILDREN | TB522FU DT/overlay、MSM Adreno A8xx、NT36536 面板/触控、qcom_battmgr、音频/相机/SD/QUP、GPUCC/SMMU、NPU CDSP 模块 | [y900-loom10-20261218](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261218) |
| [niri](https://github.com/KIDult2226/niri) | fork `niri-wm/niri` | `integration/desktop` / `touch-rebase` | 触控手势、拖动取消、OpenMorph/Genie、窗口最小化、整屏旋转、HDR、text-input-v3 重触 | Y900 3× 3840×2560@120 双 DSI、触摸/笔/键盘一致输入、Dux 启动占位/launch hint、Y900 手势配置 | [y900-20261218](https://github.com/KIDult2226/niri/releases/tag/y900-20261218) |
| [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | fork `duxlabs-dev/dux-shell` | `integration/desktop` / `dux-local` | Dock/托盘触控、启动动画、手势设置、锁屏、ICC/色温、网络弹层、Fcitx5 候选 | 自动旋转（iio-sensor-proxy）、Y900 磁吸键盘检测、3× HiDPI/120Hz、Y900 背光/侧键/Gaze 锁屏集成 | [y900-20261218](https://github.com/KIDult2226/DankMaterialShell/releases/tag/y900-20261218) |
| [dux-files](https://github.com/KIDult2226/dux-files) | fork `duxlabs-dev/dux-files` | `integration/desktop` / `pr/touch-scroll` | 触摸/鼠标统一选择与滚动、无长按菜单、双指菜单、触摸选择栏、中文、QML CI | Y900 触控拖拽/ghost/边缘中转站、3× HiDPI、Y900 Dux stack 集成 | [y900-20261218](https://github.com/KIDult2226/dux-files/releases/tag/y900-20261218) |
| [dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | fork `duxlabs-dev/dux-qml-common` | `integration/desktop` / `pr/touch-scroll` | 共享 QML 文件浏览器统一触摸/鼠标/键盘选择、StateLayer 拖拽、Flickable 接管 | Y900 触摸合成鼠标/TouchPad 兼容、Dux Files/Shell 共用触摸修复 | [y900-20261218](https://github.com/KIDult2226/dux-qml-common/releases/tag/y900-20261218) |
| [dux-zones](https://github.com/KIDult2226/dux-zones) | 自建插件 | `integration/desktop` (`ef1a594`) | niri 比例窗口分区、跨输出拖动预览、取消清理、Dux 插件 | Y900 3× 触摸拖动、Dux Shell 集成 | [y900-20261218](https://github.com/KIDult2226/dux-zones/releases/tag/y900-20261218) |
| [dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard) | 自建插件 | `integration/desktop` (`5674f038`) | 停靠/悬浮键盘、分离数字行、拖拽缩放、Fcitx5 候选、WeTypeX Shift、实体键盘检测 | Y900 磁吸键盘 `keyboard_online` 区分、3× 布局、键盘热插拔/触控手势 | [y900-20261218](https://github.com/KIDult2226/dux-virtualkeyboard/releases/tag/y900-20261218) |
| [quickshell](https://github.com/KIDult2226/quickshell) | fork `StatIndet/quickshell` | `dms-preview-local` (`d74f6a5`) | DMS 窗口预览异步缩放/纹理缓存（legacy ClavisShell） | Y900 DMS 预览性能验证；当前 Dux 2.0 栈使用 `quickshell-mirror` 包 | [y900-20261218](https://github.com/KIDult2226/quickshell/releases/tag/y900-20261218) |
| [smithay](https://github.com/KIDult2226/smithay) | fork `Smithay/smithay` | `integration/desktop` (`d57eae74`) | 嵌套输出触控坐标修正、截图后旧帧读取防护、HDR 状态 | Y900 3× 嵌套/旋转/HDR 路径验证（作为 niri 依赖，无独立可执行包） | [y900-20261218](https://github.com/KIDult2226/smithay/releases/tag/y900-20261218) |
| [Network-Indicator](https://github.com/KIDult2226/Network-Indicator) | fork `gemb0-0/Network-Indicator` | `main` (`874f572f`) | 进程网速卡片、排序按钮、1.2s popout 轮询、汉化、宽度模式 | Y900 Dux 顶栏集成与实机验证 | [y900-20261218](https://github.com/KIDult2226/Network-Indicator/releases/tag/y900-20261218) |
| [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | 自建文档/构建仓库 | `main` | 桌面栈 manifest、PKGBUILD、双架构构建 workflow、集成记录 | Y900 arm64 定制包（`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`）与栈 bundle | [y900-20261218](https://github.com/KIDult2226/desktop-env-forks/releases/tag/y900-20261218) |
| [mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | 自建 | `main` | Dux/Material 3 风格 OSD、触屏手势、歌词/音轨/字幕菜单 | Y900 NT36536E 面板 LUT/HDR、`tb522fu.lua`、Y900 亮度/音量触控与实机验证 | [y900-20261218](https://github.com/KIDult2226/mpv-dux-y900/releases/tag/y900-20261218) |
| [mark-shot](https://github.com/KIDult2226/mark-shot) | fork `jswysnemc/mark-shot` | `dux-local` / `main` | Wayland 全触摸、快速拖拽、原生窗口/钉图、matugen/自定义主题 | Y900 3×/分数缩放拖拽性能、QNN HTP NPU OCR（多宽度 PP-OCRv5）、Dux/matugen 集成 | [dux-v0.2.9-3](https://github.com/KIDult2226/mark-shot/releases/tag/dux-v0.2.9-3) |
| [PiliPlus](https://github.com/KIDult2226/PiliPlus) | fork `bggRGjQaUbCoE/PiliPlus` | `linux-arm64` (`ff5cf96`) | Linux arm64 构建、媒体硬件解码、触摸亮度/音量、UI/CSD 修复 | Y900 ARM64/Arch、默认纯 Wayland（XWayland 仅 `PILIPLUS_GDK_BACKEND=x11` opt-in）、Wayland EGL 硬解与 qcom-iris、3× 触摸 | [y900-20261218](https://github.com/KIDult2226/PiliPlus/releases/tag/y900-20261218) |
| [media-kit](https://github.com/KIDult2226/media-kit) | fork `media-kit/media-kit` | `linux-egl-fix` (`147414c`) | Linux GdkGLContext 硬件渲染恢复、EGL direct context/render 路径、VideoOutput 重构 | Y900 ARM64 上 PiliPlus 硬件视频验证（库，无独立可执行包） | [y900-20261218](https://github.com/KIDult2226/media-kit/releases/tag/y900-20261218) |

## 分类口径

- **通用（Universal）**：不绑定具体设备、在任何符合依赖的 Linux/桌面环境也有价值的修复或功能（触控交互、合成器动画、Linux 内核通用修复、构建脚本）。
- **Y900 / 8E（SM8750）专用**：绑定 `lenovo,y900` / `tb522fu` 设备树、SM8750/Adreno 830、NT36536E 面板与触控、Y900 磁吸键盘、Y900 传感器/音频/相机/NPU、ARM64 Arch 打包或 Y900 实机时序/功耗调校。

## 不纳入 Y900 hub 的仓库

账号下还与早期学习/其他项目相关的仓库（如 `AIDM-*`、`ChatGPT-Next-Web*`、`Quant_Strategy`、`iota-wiki`、`research`、`antigravity-masking-sidecar`、`svg-inline-proof`、`crossdesk-vaapi-build`、`omp-rdzh-build`、`DankLinux-Docs`、`strata`）未在 Y900 文档/运行栈中形成修改，故不作为 Y900 子仓库发布。若以后它们进入 Y900 日常链路，再补入本索引。
