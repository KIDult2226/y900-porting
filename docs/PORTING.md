# Y900 / TB522FU 移植过程总结

> 想从原厂 Android 直接复现到当前状态，看 [REPRODUCE.md](REPRODUCE.md)（刷入 / 硬件 / 软件最短路径）。本页只保留阶段脉络。

设备：Lenovo Legion Y900 13"（TB522FU，`lenovo,y900`，Qualcomm SM8750 / Snapdragon 8 Elite 8E，Adreno 830，13 GiB 可见内存，3840×2560 120 Hz BOE NT36536E 双 DSI 面板，Android/DroidLoom 与 Arch Linux ARM64 共存）。

完整逐项证据见 [archive/CHECKPOINT.md](archive/CHECKPOINT.md)、[archive/STATUS.md](archive/STATUS.md) 与 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)。本页给出阶段脉络。

## 1. 启动与内核（loom 系列）

- 起点为上游 Linux 7.3 浅基线 + 本地 Y900/loom 补丁集；使用 `tb522fu-debian` / `y900-linux` 等参考补齐 SM8750 平台基础。
- 设备树：`sm8750-lenovo-y900-acm.dts` 定义面板、触控、USB、SD、相机、音频等；启动槽为 UFS `boot_b`，保留旧 `loom9.img` 回退。
- 关键硬件补丁：
  - 面板：Novatek NT36536E 双 DSI，DSC/PPS、背光与 `keep_panel_on=1` 保电；CP244 起面板在 blank/suspend 下保持供电，解决真实 s2idle 恢复黑屏与 PPS 掉落。
  - 触控：NT36536 SPI 触控作为 panel follower，休眠/唤醒顺序由 panel enable/disable 驱动；ESD、固件更新、笔输入与触控中断在 loom9/loom10 上验证。
  - GPU：Adreno A8xx catalog、GPUCC/SMMU 初始化顺序、A8xx hardware clock gating 与 UBWC。
  - 音频：Q6APM/AudioReach、WCD/aw88461、APR；AudioReach 合并修复、DSP 拓扑与功放保护/扬声器调音在板端迭代。
  - 相机：CAMSS/CSIPHY、OV02B10 后副摄与 SC820ACS 前摄 overlay；panel/CCI/ISP 电源域休眠。
  - 电源与传感器：qcom_battmgr（含 SM8550 能量/功率属性）、UPower 就绪 drop-in、SSC/IIO 传感器、lpass 音频与热区。
  - NPU/CDSP：CDSP remoteproc 默认 disabled；一次性内核模块 `tb522fu-cdsp-enable.ko` 校验 DT/固件后临时启用 `remoteproc@32300000` 与 board-scoped `firmware-name`，重启撤销；FastRPC 非安全域 `nsp1000` 两轮 HTP matmul PASS。
- **loom10（Linux 7.4）**：
  - 合并到 Linux 7.4 master `d0d7679`，之后再同步到 `93204efc`（17 个 LoongArch 修复；上游 Makefile 仍 `7.4.0-rc7`）。
  - 修复合并冲突：AudioReach `audioreach_gpr_dest_domain`、Adreno A830 重复定义、A6xx/A7xx/A8xx catalog 结构、GMU `cx_link`、`adreno_is_x285_family`、CAMSS `msm_csiphy_subdev_init` 重复。
  - 启用 `CONFIG_RUST=y` + `CONFIG_ANDROID_BINDER_IPC_RUST=y`，修复 Rust binder 在私有 PID namespace 内的 freezer 查询：Android `use_freezer=true`。
  - 启用 ZRAM（LZ4）、UCLAMP、PROC_CHILDREN、MGLRU；板端启用 `zram-swap.service` 与 `90-y900-zram.conf`。
  - NPU 模块纳入 `y900/build-kernel.sh` 与 `prepare-boot`：每次内核更新同时产出/安装新内核对应的 `tb522fu-cdsp-enable.ko` 和 `npu-<tag>` bundle；通用 `activate` 按 `uname -r` 后缀分发。
- 当前发布：`7.4.0-rc7-tb522fu-loom10`（[linux release](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze)）；分支 head `e2b20dd48b` 另含 Oryon EAS 容量权重。

## 2. 显示、桌面与触控交互

- 合成器 **niri**：触摸手势补丁集、触摸流归属/取消、Genie/OpenMorph 开窗/关窗/最小化动画、Dock 启动原点/launch placeholder、整屏旋转、HDR 状态同步、text-input-v3 重触；`integration/desktop` 为当前集成分支。
- **Dux Shell（DankMaterialShell fork）**：Dock 触控/长按/拖动、托盘、启动占位与 niri 交接、自动旋转、手势设置、磁吸键盘检测、锁屏 Gaze、ICC/色温、网络弹层；当前包名 `dux-shell-touch`。
- **Dux Files / dux-qml-common**：统一触摸与鼠标选择模型、Flickable 滚动接管、触摸拖拽/ghost/边缘中转站、长按选择栏、双指菜单、中文界面、QML 回归测试。
- **Libraries/plugins**：Smithay 嵌套输出坐标与截图/HDR 修复；Dux Zones 分区；virtualKeyboard 分离数字行、Fcitx5、实体键盘检测；Quickshell DMS 预览分支（legacy ClavisShell）。
- **3× HiDPI**：逻辑 1280×853 / 3×、3840×2560@120；触摸、软键盘、Dock、窗口和旋转均按 3× 验收。

## 3. 电源、挂起、热控与内存

- 真实 s2idle / RTC 唤醒、电源键唤醒、长时绑定验收（见 [archive/POWER-SUSPEND.md](archive/POWER-SUSPEND.md)）；面板保电是当前 s2idle 余留功耗的主要来源。
- 熄屏耗电：亮屏约 561.6 mA / 2.53 W，DPMS Off/背光 0 约 287.8 mA / 1.30 W，停 DroidLoom 的 s2idle 约 230–250 mA（CP245/CP247，硬件/系统条件见档案）。
- PPD 0.30-8 Performance 90°C 热阶梯（Balanced 70°C），DMS 插电 Performance / 电池 Balanced；热区读取与长负载边界见矩阵。
- loom10 附加优化：ZRAM 4G LZ4（prio 100）、`vm.swappiness=120`、`vm.page-cluster=0`、`vm.min_free_kbytes=65536`、MGLRU `0x0003`、UCLAMP、THP `madvise`（`tb522fu-thp-madvise.service` 持久化，可回退）；DroidLoom 不设 `MemoryMax`，保留运行大型游戏的能力；另有 `droidloom-memory-pressure.service` 在宿主 PSI 压力下调用 Android `am kill-all` 回收安全后台（不设 cgroup 硬限，详见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md)）。
- App Freezer：Android `use_freezer=true`；重启/suspend 回归通过；NPU 服务重启后自动激活。

## 4. 桌面应用与非通用组件

- **mark-shot**：Dux 触摸版 fork，Wayland 全触摸、快速拖拽、matugen 调色、Y900 NPU OCR；已有 `dux-v0.2.9-*` arm64/x86_64 release。
- **PiliPlus / media-kit**：ARM64 Linux 构建与硬件视频（VA-API/EGL），触摸亮度/音量手势、XWayland/原生 Wayland 兼容；PiliPlus 已有 arm64 `.deb`/`.tar.gz` release。
- **mpv-dux-y900**：Y900 Dux/Material 3 mpv 配置、触屏 OSD/手势、HDR/逐机面板 LUT。
- **浏览器**：直接使用 Thorium。
- **Network-Indicator**：DMS 进程网速卡片、排序、汉化、固定宽度槽位。

## 5. 发布与后续要求

- 内核与 NPU **必须成对更新**：`y900/build-kernel.sh` 产出模块和 bundle 文件；`prepare-boot-loom10.sh` 写 boot 前调用 `install-npu-bundle.sh`，安装 `/var/lib/tb522fu/npu-<tag>` 与 `activate.<tag>`。
- 桌面栈通过 `desktop-env-forks` 的 manifest/stack 管理，arm64 包由 arm64 runner 构建；每个子 repo release 保留当前可用包。
- 仍需验收/后续项：NPU/IRIS/Gaze 模块随未来内核自动重建的持续检查、TPM（阻塞）、USB Host/DP、整机挂起长循环。双击唤醒已由固件 `0x13` + `y900` 面板触控服务实现（CP281）。浏览器使用 Thorium。
