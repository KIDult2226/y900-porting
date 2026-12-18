# Y900 / TB522FU — 验收清单与交接点

这里按时间保留各启动、试验和撤回记录，旧复选框不是当前待办。先读 `/home/kidult226/Y900/progress.md` 和 `TODO.md`，现状以同目录 `硬件能力矩阵.md` 为准。下文路径以 `private/build/tb522fu-loom7/` 为根；目录沿用旧名，不代表运行内核。INTEG 统一上机和回退，交付候选、收到任务或读到节点都不是实机通过。

## CP01 · 实机基线

- [x] 机型 `lenovo-tb522fu`，aarch64，`7.3.0-tb522fu-loom7`，日常 3840×2560@120、VRR 关。启动卡回归时 Dux `77bfa082`，niri 进程 `3c0eec7b` / 在盘 `5dd214da`。不要把包版本算作已生效。
- [x] 高频队列只作用于 Dux，`receipts/desktop/pacing/queue-live.log`。触摸滑动隔离测试 8.3 ms 级，非实屏稳定满帧宣称。niri 裁切优化 `6b89f1929f` 尚须随新包部署。

## CP02 · 前摄（CamxBinaryDecode / FrontCamPort / INTEG）

- [x] C1 原厂 slot1 与后副摄正对照：`front-camera/camx-decode/sensormod-facts.json`。GC08A3 `31:03f0→08a3`，SC820ACS `36:3107→d154`；这是候选不是逐机识别。基础 DT 中 CCI0 禁用，只有 `ov02b10 4-003c`。
- [x] C2 已交叉核对原厂 CamX 和 `dtbo_b[51]`：CCI0 M1、MCLK1 24 MHz、GPIO15 低有效、CSIPHY3 四线。PM8010n L3 采用上游可表示且符合模组范围的 1.8 V；不向上取整到 2 V。`front-id/{dtbo-51.dtb,front.dtso,build.log}`。
- [x] C3 本机定址 `6-0036` 读取 `0x3107` 得 `0xd154`，确认 SC820ACS；无其他设备探测。读后卸载识别驱动，3 路 LDO、MCLK1 计数 0，4 脚释放，两路 CCI、ISP 挂起。`front-id/{bus,chip-id,idle}.log`。当前总线覆盖只活到本次关机，不热拆；识别不是录像或 V4L2 枚举。
- [x] C4a 临时驱动单独绑定：`front-live/probe.log` 记录 `c10eacf6` 识别 `sc820acs 6-0036`，PHY3 随后绑定。待机时三路 LDO **use=0、open=1**（驱动保留句柄），MCLK1 计数 0；两路 CCI、PHY、ISP suspended，Titan off。没有为此开流或替换启动项。
- [x] C4 当前启动：37 个 CAMSS 节点无人占用、模块引用归零后添加 port3。V4L2、libcamera、PipeWire 与 Braun 均枚举前后两镜头。前摄 RAW10 8 帧 → 前摄预览 12 帧 → 后副摄预览 8 帧 → 前摄 RAW10 8 帧，连续无缺帧。12 条 ISP 带宽请求均归零，双 CCI、双 PHY、ISP 挂起，三路供电 use=0、Titan off。`front-live/{rebind,list,dual1-proof}.log`。
- [x] C4b `tb522fu-front.service` 在启动 `8f7d1e78` 先于 `tb522fu-camera.service` 绑定。`front-live/{boot-install,post70-rest}.log`，后摄依旧可用。仅一轮实机启动，不等于多次冷启动或永久 DT。撤销：禁用该单元后正常重启，勿热拆。
- [x] C5a 平板无外网 Firefox 双端回环：两个摄像头可选，PipeWire 唯一运行的相机为 `front`，ISP active，640×480，VP8 解码 30 帧、丢帧 0，Opus 72 包；关闭后两路 CCI、两路 PHY、ISP 挂起，12 项带宽归零。`front-live/meet-base.{log,idle}`。未落盘图像/音频。不是公网会议测试。
- [x] C5b 当前版本 `c10eacf6`：两轮 Denial Camera 实测后副摄→前摄→后副摄，横竖切换时同样可切换，关窗 ISP/双 CCI 重入挂起。默认后摄按 facing 选，自拍镜像只在预览。`front-denial/proof/camera.log`、`front-live/qa-before.measure`（45 帧、31.50 fps，0 缺帧）。仅 RGB，未启用人脸登录或被动常开。
- [x] C5c QA 驱动 `9cb48126`、ISP 0.7.2-2：按原厂 coarse/fine 和曝光行数 ×32，`front-live/post70-{gain,rest}.log`：前摄 12 帧、后副摄 8 帧、前 RAW 8 帧均 0 断帧，12 项 ICC 回零。无逐机色彩标定。

## CP03 · 应用与桌面（板端独立座席）

- [x] TabletEdit：0.2.3-1 官方入口 1513 ms，中文文件名、预编辑、选字保存、MIME 实读正常；撤销临时限速 wrapper。`apps/dux-edit/`。
- [x] TabletGthumb：4.0.3-3，GTK 主题、按时间倒序、显示比例、透明底和 MIME 在板端核验。PNG、JPEG、WebP、AVIF、HEIF、JXL、TIFF、SVG、GIF 均能打开，BMP/ICO 不支持，未强设默认。`~/.cache/y900-daily/apps/gthumb/evidence/`。
- [x] TabletWps：`wps-office-cn 12.1.2.29183-1`，11051 文件无改动；文字、表格、演示、PDF 的中文空格文件路径正确，私有座席 xcb + fcitx5 插件实际载入。7 类 Office 默认入口同本机 `wps-office-prometheus.desktop`，PDF 仍是 Papers。`keyboard-ux/wps-mime.log`；原关联 `~/.local/state/y900-mime-wps.ZaYCSkM3/`。
- [ ] WPS 首次许可须由用户自行决定；未验证过许可后的实际文档编辑、中文提交或渲染，不迁移账号与密钥。
- [x] TabletRustDesk：`1.5.5-2` 私有资产将 Roboto 映射到思源黑体；「你好」与别名实显，包原件 129/129。上游 ARM64 强制英文界面。未迁移身份或远连。
- [x] TabletToDesk：`5.2.4.0-3`，XWayland 2×、`GDK_DPI_SCALE=1`、中文窗口、XIM 候选与选择通过。未验业务框；服务 disabled/inactive，未连接远端。`apps/todesk/`。
- [x] INTEG：板上 Papers、Ark、KCalc 隔离实窗、中文路径 PDF 和 ZIP 预览，7zip 校验、MIME 实读 PDF=Papers、zip/tar=Ark。`keyboard-ux/utilities.jpg` 和 `keyboard-ux/utilities/app.log`（日志头为更改前默认值）。无微信和 QQ。
- [x] DockHandoff / GenieOrigin / LaunchFrames：ARM Dux `a226402a`、niri `83e11951`，旧版快/慢启动遮挡 Dock 4/62 帧，候选 0。慢放触摸和鼠标 16/15 帧，抽屉、连点、失败恢复通过。`dock-frames/motion-scaled-60/` 常速、减弱、关闭动画 8 项通过，慢启动有图标静止等待，但不留大卡遮挡。`66462f44` + Smithay `d57eae74` 在矩形 2.5 倍补测触摸、开关、动画关闭 4 项通过（`dock-frames/rect66.log`）。
- [x] NiriMemory：Freedreno autotune fence 修复 0001 在单层 60fps 下 12.17→1.32 KiB/s，闲置 56 s 增量为 0，余量尚不能判为无界。`niri-memory/mesa4-post8f7d1e78/`：已重建安装 -4，GBM、surfaceless、Wayland EGL 与 Turnip 验证。原会话尚未重启，不算生产长测。
- [x] BuildSubset / INTEG：优先可信上游 ARM 包；定制栈锁 SHA，单包矩阵已验证；未授权不触发 GitHub Actions。

## CP04 · 硬件及功耗

- [x] OryonCapacity / INTEG：SCMI 6+2、两组 EM、8 核 capacity=1024，`sched_energy_aware` 读 0 字节。未套估算 836；禁用深 idle 不降尖峰。`oryon-capacity/trace/qa.MdnlqBJ3.log` 有外部线程抢占。`oryon-capacity/contention/` 同核 4 路构建 nice 19 比 nice 0 的 UI p95 从 3.20–3.93 ms 降至多数轮 0.062–0.182 ms；只调本批后台构包、不动全局温控与绑核。
- [ ] 扬声器（驱动 AdspModuleEvidence，实机 INTEG，唯一记录见 CP13）：音量、音质、五段动态、外接旁路、六路保护与回退仍未验收。软件处理不能称为厂商 SKT。
  - `02c9b1af` 五带均值内核的隔离音频图 64/64 通过，外接数字样本不变。生产 WirePlumber 与 EE 尚未切换，ACF monitor 的 1854 组对照仅为软件验证。
- [ ] PanelSignal / INTEG：10 bit 和面板映射要有实测，144 Hz 143.929 的短测不等于长稳；锁屏、亮屏和深睡按物理证据验收，不为测试中断桌面。
- [ ] Y900Features / INTEG：灯环、手电、键盘与注视分列；已有 SE8 ID 无应答记录，不重试无根据路径。
- [x] Y900Npu / INTEG：`npu/release-post8f7d1e78.log`，重启后按需启动 CDSP，HTP 两轮计算成功，收回设备访问后普通用户无法再打开。不常驻。

## CP05 · 平板软键盘（原会话 01a25893 / EditRetap / KeyboardSeat / INTEG）

工作树 `~/projects/dux-virtualkeyboard`，起点 `0b59d43e`，实机 `pinnedOnStartup=true, dockOnAutoShow=true, split, gap=17%, offset=-6%, keyHeight=115%, keyWidth=116%`。参考 Denial 的 OSK/输入焦点策略、Gboard 的双侧数字区、iPad 可拖动把手；保留 Dux 的主题和焦点约束。

- [x] K1 双侧数字 `12345 | 67890`，GTK 实收 `1234567890`；长按 `1` 输出 `!`。`keyboard-seat/results/land66/report.json`。
- [ ] K2 按下释放、弹收、布局切换及调整均有真实中间态；减弱动效与快速反向不留残影。
- [x] K3 `grip67` / `tap68`：2.5 倍矩形输出，释放 y362 落在 y359，触摸 -77/-90，鼠标 +90/+60；旋转与回程均能再拖动。
- [x] K4 `keyboard-seat/results/proof842-a`：触摸收起键后不自行弹回，触摸、鼠标、关闭动画中立即重触共 3 个 retap，原 GTK 窗口焦点变化 0；触键不误报。键盘设备连接、断开、手动唤起通过。实际盖板热插拔仍与合成设备列表分开。
- [x] K5 `keyboard-seat/results/grip67` 贴底末键 y962、常显 Dock 顶 y979、Dock 像素平均差 0.15，点击数字 `1` 到达 GTK。停靠时另验 `land66`。
- [ ] K6 `grip67` 同一 GTK 输入框触摸 WeTypeX 选中 `你好`、指针切英文输入 `ab`、触摸空格均成功，快速三次开关后残留图层 0。等待成品包和部署验证。

### 新证据

- 前摄：原厂 `dumpsys-media.camera.txt` 的 camera 1 是 FRONT，焦距 2.75900006 mm、3264×2448 BGGR，与已实读的 OFILM SC820ACS 吻合。CCI0 M0 空总线已先启用，M1 实际连前摄。
- 待验收的配套包：niri `83e11951`（48 定向测试、11 IPC + 1 文档测试），Dux `a226402a`（70 定向测试、2 QML 入口通过）。ARM 包已在板上构建并校验，未激活；`keyboard-ux/`。基线 `0b59d43e` 与候选键盘不混用。
- 首轮 `b46a7bbc`：K4 同一 GTK 窗口再次触碰成功，焦点激活变化 0，键盘本身不触发；K5 末键底 1122、Dock 顶 1155。K2 误判弹出方向，K3 四次落点均不在 grip 的 y725–764，K6 仅 `nihao `。已把落点、niri 沙箱配置报错和语言激活交回座席，续派 01a25893 优化拖动。

## CP06 · 复位后的数据保护和用户复核

- [x] 复位后 `c2fbb370`，硬件测试停止。`rescue.ftcPRKfY/` 下元数据、系统/用户归档、两项变动目录记录已在宿主机私有保存并核对 SHA。未备份可重建缓存，非逐块镜像。副本 `e2fsck -fp -E no_optimize_extents` 修正，`-fn` 通过。不等于实机已修。
- [x] 用户批准一次离线修复，`rescue.ftcPRKfY/{acm,after,health-post,installed-post,artifacts-post}.log`。内存 exitrd 已核对目标和卸载，journal 回放、3 处 i_blocks 修正，`-p`=1、`-fn` 五阶段=0。新启动 `8f7d1e78` 34 s SSH 返回，ext4 clean、errors_count=0、Greeter 校验和 pacman 数据库通过，已进入用户 Wayland。`/var/log/journal` 组由 tmpfiles 设为 systemd-journal，非文件内容损坏。未安装的 Mesa -4 三个包、触觉测试目录为空，禁止复用；触觉仍隔离，禁止重载。
- [x] 真实播放 Firefox→EasyEffects (EQ、压缩、限幅)→Speaker，PCM 48k/2ch，ADSP running；无五段 MBDRC。`rescue.ftcPRKfY/live-{effects,adsp,pw,cost}.log`，备份传完 `no-transfer.log` Firefox 75.92+56.69%，音频/媒体线程约单核 0.99%，GPU 客户端 46.89%，sda 忙 0.13%。
- [x] 原参数 EQ + 五段 MBDRC 数字对照：低、正常电平音乐各比 EasyEffects 低 14.99 和 10.65 LU。`speaker-level-ab/REPORT.md`、`speaker-route-lab/`。保留现用扬声器链路与外接旁路，未接入原厂 ADSP 整图或 SKT。
- [ ] 生产仍是 Dux `77bfa082`/niri `5dd214da`。用户实见 Dock 冷启动卡住、压住常显 Dock、触摸选中动画弱。候选须用迟启动、同应用直接启动及短触对照，不能以 `rect66` 冒充验收。

## CP07 · 实机恢复后

- [x] `8f7d1e78` 六颗 AW88461，I²C 2:34/35/36 对应 ch 0/2/4，3:34/35/36 对应 5/1/3，全部 DT 上限 767，ACF 散列 6cfebc68 与本机原厂一致。使用设备树而不是 ACPI。已确认静态调音，不代表 SKT 或动态保护执行。
- [x] -4 与回滚成品重新校验，NPU 撤权、双摄实帧和释放见 CP02–04；不使用复位前空包。
- [x] WeChatLoom：用户原 APK 校验 SHA-256 前缀 `60d653e1`，用 DroidLoom 实装 `com.tencent.mm` 8.0.81（3240）arm64，已生成入口。隔离座席确认 LoginSelectUI 有「仅在平板上使用」，不等于已经验证双端同登，未代登录。

## CP08 · 登录与输出

- [x] `auth-session/{pam-post,keyring-post,polkit-seat}.log`：本地密码登录解锁 GNOME login 密钥环，读写删除、Dux 图形授权及取消通过。保留原口令，不启用人脸。
- [ ] 同机 HDR：确认基线、校准文件、驱动候选和 niri 行为，先验 SDR 和回退，再验原生 PQ。未经实屏核实不记为已实现。
- [ ] 触觉禁用维持；同机公开资料未见振动，本机无独立装配证据，不以 DT/资源文件推断有马达。见 `features/ring-evidence/haptics/postmortem/motor-presence.md`。

## CP10 · 登录后的 Android 与桌面工具

- [x] `droidloom-port/daily/{play-activation,bridge-recovery-final,guest-resident74}.log`：旧 Android 数据树独立保留。已安装官方 GApps 和用户原签名微信；用户服务跟随 graphical-session.target，系统服务不自启，最后窗口关闭后 PID 不变、Android ready；受控重启后 dlproxy0/表 19751 恢复，GMS、商店和微信仍在。
- [x] `droidloom-port/daily/{guest-view74,secondary-active}.log`：读取本机 TB522FU、tablet，保持 400 dpi；8.0.81 的「同时在手机和平板上使用」和「仅在平板上使用」均有入口，随后看到 LoginAsExDeviceUI。未采集二维码、不代授权；未验证扫码后手机仍在线。
- [x] TabletNetwork：补回 `~/.config/clashtui/mihomo/templates` 及登录路径、桌面入口。真实 PTY 四种启动路径七页无 ENOENT，q 正常退出；系统 clashtui_mihomo.service active，未重启。
- [ ] `desktop-74/boot74.readonly`：boot_b 等于保留的 loom7，boot_a 仍为基线。板上已有非 HDR 旧版 loom8，禁止覆盖或套用别名；为新镜像独立构建 loom9。保持现有显示和用户会话。 

## CP13 · 未完成问题的归属与实机验收

以下按问题接续，历史分项只作证据。专项完成一次任务不等于设备已修复。未过项留在本节，用原会话交接执行结果和下一步，不再拆出同题报告。INTEG 负责板端变更、回退与最终确认。

- [ ] **扬声器音量和音质**：AdspModuleEvidence 接续原生 AudioReach；INTEG 操作实机。`receipts/cp13-{speaker-zero,mixer-gates,speaker-ee,audio-boot}.log`：loom7 上数字静音 48 kHz/2ch，经 EE 均衡、压缩、限幅至扬声器，六路 DAPM On、6×767/767；device40 实际仅 logger1、mfc1、tdm_rx1，未运行 MBDRC。无声测试不是电声验收。不得把固定增益或放宽功放上限当修复。
  1. `acdb-analysis/evidence/gsl-call-speaker-deepbuffer.txt:45-57,130-148`：原厂 0x401d 为 48 kHz/32-bit/FL FR，0x40e5 旁路，0x4017 的五段处理在末级 0x4174 的 8 槽复制**之前**。撤销先复制后压缩的旧候选。先确认独立 2 声道图、028/029/enable，再检验设备图和播放。绝不热卸生产模块。
  2. 开放条件：功放电流电压反馈、Awinic VMAX/动态保护、原厂前级与限制器分别验收；未确认时维持 767，不能把处理器端口视作原厂校准。核对单一动态级、外接旁路和回滚，再比较相同音源、音量、位置下的响度/失真和实际听感。
- [x] **微信故障复验**：`droidloom-port/daily/normal81-{article,post,close-demo}.log`、`normal82-end.log`。AppBrandUI01 和 MMWebViewUI 分别打开并退出到 LauncherUI，主进程 1720、实体 400 dpi、无新增 ANR。排除不了更长时间高内存压力下复发，未改登录。
- [x] **Dock / niri 独立座席**：详见 CP15 的 real80。已安装，正在使用的旧进程与包版本分开记录。
- [ ] **键盘**：KeyTrackingFrames，K2 动画中间帧和减弱模式、K6 真实输入与部署分开验收。
- [ ] **HDR**：HdrBootProof，先独立构建 loom9 与 ABI 配套，核对回退；仅实屏 PQ 与 SDR 对照可结案。前摄等随内核升级的依赖使用 `hdr-mojito/extra9/`，不重做既有硬件调查。
- [ ] **RustDesk**：RustDeskZhY900，板端简中和设置保留分别验证，身份及无人值守凭据不迁移。
- [ ] **其余验收**：INTEG 按 `HARDWARE-CHECKLIST.md` 第 7 节逐项接续；缺物理条件、验证未过和会话错误分开记录。触觉导致过复位，保持隔离，禁止重新上电试错。

### CP13d · 板端原生候选与用户态验收

- `receipts/cp13-{amp-native,native-apm}.log`：板端 loom7 私有构建 AW88461、q6apm、拓扑和静音探针通过，未加载。放大器和 APM 分别有 6、4 个引用。内置 ADSP 含目标模块，但当前 ASoC 图没有实例。修订 APM 图所有权和逐参数应答后才可更新候选。不能用本轮产物覆盖现用模块。
- `desktop-76.rRJVQgZY/tap76/summary.json`、`wedge77.log`：niri 24c6908d 与 Dux 8d8ce4b5，短/长按滑走、单独长按、迟到 app_id、6.5 秒启动通过。12 秒按图标锚点、过渡帧和文件通道联合验证通过；独立移除 hint 的反例被拒绝。四个短时启动仍有 283–666 ms 的动效空档，由 DockInputFix 接续。
- `keyboard-seat/results/use76`：GTK + WeTypeX 实收数字、中英文、标点，隐藏后重触、指针三连、焦点、Dock、快速开合等 10 项通过；独立座席，不等于 K2、部署通过。
- 微信系统与任务 400dpi，1528×906dp 时 LauncherUI 资源 776，AppBrandPluginUI 资源 400。`droidloom-port/daily/hang14-events.log`：发现页、小程序中心、XWeb 搜索成功进入，18:48:43 搜索页 ANR；同时内存 PSI full 57.55%、可用约 0.5 GiB，无法归因于单一渲染器。停止并行编译与录屏重载，分开验收；未清应用数据。

### CP14 · 逐项上板

- `droidloom-port/daily/hang15-WeUI.log` 记录 AppBrandUI01，低压时展开组件、文章和返回搜索页保持 PID 16471，非全部小程序通过。另测关于微信内的公开协议页。`desktop-78.G139VRCF/guest-stage.log` 为板端私有源码校验，不是部署证明。
- `AdspModuleEvidence` 只负责上述原生音频候选，INTEG 负责实机。旧 `cp13-native-apm` 的 pre-MFC 拓扑已弃用，不作为本次候选。旧 `KeyTrackingFrames` 继续 K2；2.5× resize 已过，弹收仍有 50–67 ms 状态。
- 优先保留当前登录和用户程序；不叠加录屏、Rust 编译和内核编译。`hdr-mojito/kbuild9/STATUS.txt`：vmlinux 链接已完成，模块未完成，禁止复用旧 Image。

### CP15 · 发布、实测和日常生效分开记录

- [x] 集成仓 `ff3b2245ed3654e33eed3007a223a56e9c13dee6` 已推；五仓 GitHub Actions 前后 ID 一致。公开 niri `6674ab08`，平板试验包 `24c6908d`，不混用版本标记。
- [x] `desktop-78.G139VRCF/real80/summary.json`：独立座席 Dux `19f9b9dd`，niri `24c6908d`，1536×1024、60 fps。12 项通过；30 ms 短触首次动效 100 ms、映射前末段静止 83 ms；6.5 秒、12 秒迟启动过渡帧 7、5；直接启动与 Dock 触摸、鼠标的矩形差值 0，预留 49。生产安装/激活另计。
- [x] `droidloom-port/daily/panel-{runtime79,narrow80,restore80}.log`：原有平板登录保留，无 wm override；系统与任务 400，微信 LauncherUI 自适应资源 585，宽窄往返无新增 ANR。原运行文件在板端 `/var/lib/tb522fu/guest79.al8MDb9E`。提交线程开关作用域为 Android 客户环境。
- [ ] 音频原负责人完成 FE 和设备图分离、逐参数应答及避免重复 prepare 的修改；主线实机验收仍开放。键盘 K2 控制 B、RustDesk 编译、HDR ABI 续编错峰。触觉禁止复试。

### CP16 · 当前板端窗口

- 桌面三件套已安装，见 `desktop-78.G139VRCF/pkg-activate81.log`。运行中的旧进程与安装版本分开。KeyTrackingFrames 负责唯一录屏，RustDesk 等空闲内存；HdrBootProof 接续 phase3 的 sd 目录缺失，没有开启新专项。
- 正常 loom7 模块 1093ef23、拓扑 87ab7a2b。历史 dist/ 不是生产。INTEG 负责受控实机验证，AdspModuleEvidence 核验候选；不能用 028/029 ACK 代替实际音量、电声及六路保护。

### CP17 · 任务归属和判据

- K2 继续交给 KeyTrackingFrames。`key-motion/results/km-normal-20261214-200532`：显示提交本身有约 50 ms 的空档，不以视频掉帧解释。K6 最终包待验。
- HdrBootProof 修订了 SD 复制及增量续跑脚本，主线接续板端。RustDeskZhY900 已准备简中后端，必须通过独立座席主界面、设置和显示页才可切换入口。重构建与录屏不并跑。
- 触觉试验已导致复位，属失败且禁试；不能通过重复加载获取绿色结果。

### CP18 · 原厂实物与验收分工

- [x] 原始调音不再缺失。`receipts/cp18-{lp,vendor}.log`：只读检查 super 的单段 vendor 及 vendor_dlkm（Android 15，incremental=76），ACDB 71ce31bc 和 ACF 6cfebc68 与已提取文件一致。`factory-audio-76/{SHA256SUMS,amp.sha256}`：两份 DAX XML、两份音量表和原厂 GPL 功放模块。未使用 ODM，临时 loop 和挂载均已撤回。原件只入私有目录。
- [x] 校正旧模型：0x4017 / 0x40cc 的 0x08001026=0 是显式旁路，非断言所有 Android 运行时都关闭。DAX speaker_landscape 的 20 点优化、低频 MBDRC、调节器与 Qualcomm 五段不是同一单元，竖屏 20 点均为零。分开验收，不能串两级动态冒充原厂。
- [ ] 音频实机及回退只由 INTEG 操作。原有三个交付件互不重合：AdspModuleEvidence 修声卡拓扑并显式写 0、1；AwTransport 验证真机厂商模块是否实际发送 VMAX；BandLevelAB 按原始 XML 验证静态近似的低频和动态余量。不得把源码编成、参数 ACK 或离线响度当作实机播放通过。
- [x] loom9 基础产物在 `desktop-78.G139VRCF/hdr-resume17.log` 完成，未写引导。原 HDR 负责人续编配套模块，热区升至 106.5°C 已冻结构建；键盘独占座席和 RustDesk 构建不并行。实际 niri 1131 映射旧 libgallium（deleted）；不可按磁盘版本销账。

### CP19 · 原生双声道参数与日常播放分开验收

- [x] `receipts/cp18-{control-verified,memory-graph-kmsg}.log`：同一 ADSP、独立 WR→PCM→MFC→MBDRC→PCM→RD，48 kHz FL/FR，原厂 028/029 加显式 026=0 和 1 都通过 PREPARE/CLOSE。没有 START、物理输出或样本。未更改生产内核或声卡图。
- [x] `receipts/cp19-{ee-original,speaker-live}.log`：查询用 Wayland 环境，主服务仍为 1177，内置自动加载 y900-speaker-balanced，fallback y900-flat；六路控制 767，采集第二次状态时流已暂停，功放全部 Off，ADSP running，ext4 错误 0。
- [ ] 实机响度、失真和原厂保护仍未通过。`speaker-level-ab/AO20-LANDSCAPE.md` 是原厂横屏优化点的静态拟合，不是 DAP，也不是提高音量的依据。继续由 INTEG 对照增益和保护，原工具负责人消除行数游标，不再增派重复调查。

### CP20 · RustDesk 与牵涉的实机验收

- RustDesk 14 项配置已核对，ARM64 Linux Flutter 强制回退英文；仅原负责人续编。验收条件是系统入口真实中文 UI、无方框并保留用户身份与硬解。不是改完 TOML 即通过。
- 键盘 `km-normal-20261214-203414`、`km-reduced-20261214-203502` 独立通过。`km-full-2036` 四项失败交原负责人；对照已过的 `keyboard-seat/results/use76` 排查隔离座席的 WeTypeX 未启动，固定数字行位置不能代表浮窗拖动结果。
- 新分工：旁路供电、原厂硬件差距、前后摄朝向、微信性能与横屏各一个负责人。PiliPlus 由 INTEG 接手，`piliplus-ux/` 对应 `1d599e36` 及 `3205ae01`，不在用户桌面做点击试验。

### CP21–24 · 用户前台、意外复位与根卷一致性

- 21:10:48 USB 离线，无关机命令记录。旁路供电探测的恢复日志不完整，不能排除我们的热换触发；不重复热换。当前电池模块已回到随内核版本。六路功放保留 767。其它专项不操作平板。
- 已核实 35 轮启动、8 次回放、2 轮 ext4 明确出错。`rescue23.7kvM4zZ5/` 的备份校验、串口离线自动修复与复核通过，启动 a330e94e 根卷 clean、0 错。原始故障不等于随后执行的这次计划重启。
- 现已进入用户桌面，Greeter 配置在原位，可读性已验证；下次启动验收实际外观。首要工作为早期启动顺序和磁吸配件区分。未验收的交互、驱动及播放项不以构建代替通过。

### CP25–28 · 重新开放分工、统一重启与生产验收

- 用户已交出平板日常前台，不再等待用户操作。INTEG 持有唯一重启权，按操作前后同一组设备和启动标识核对版本、日志、回退及各项实测；不使用后台独立座席作为交付证据。旧的访问冻结结束，电池驱动热换与触觉复试仍禁止。
- Dock 触摸无反馈重新开放，P0。DockInputFix 改产品，DockMeasureFix 独立测量，INTEG 采帧、部署、复验；按下与确认须独立于窗口、指针及等待环。
- KeyTrackingFrames 负责动画和拖动，INTEG 负责磁吸键盘识别；Y900WeChatUX 独占微信，Y900CameraLandscape 独占预览和成片，FirefoxHardwareMedia 负责 PiliPlus，RustDeskZhY900 负责简中。均以实际前台为准。
- HdrBootProof 续编前摄依赖，Y900BypassPower 改可撤销测试工具，INTEG 处理私有供电事务。AdspModuleEvidence 实做带外传输，AwTransport 对照原厂动态保护；未有实证前不得抬增益。逐项未验收，不因提交消息或编译通过而销账。

### CP29–30 · 合并启动验收

- 旧启动 a330e94e，loom7，sda16 错误 0；仅 INTEG 执行统一重启。板上三件套候选 niri `38b3042f`（四角调宽）、Dux `f94335ad`（Dock 触摸）、virtualKeyboard `ab433220`。构建不计安装，安装不计前台验收。
- `rootguard24/image-test.log`：ARM64 早期根卷识别和离线修复测试；`hdr-mojito/live30/image-prepare.log`：loom7 1a1858f0 和 loom9 f79b0a99 镜像对，boot_a 保持不动。新机型 EDID 不能继续依赖 Unknown 占位匹配；Greeter 用 DSI-1 的 SDR，桌面优先匹配 DSI-1 10-bit auto。
- 音频仍保留六路 767。控制图、动态保护、真实播放分别取证。旁路仅冷启动加载，禁止在用模块热切换。用户态电源测试之前先做 GET；触觉上一次导致复位，不重复加载。
- 统一重启后逐项取证：挂载前 fsck、图形与输入、摄像头/编解码器、实屏 Dock/窗口/键盘、原生 PQ/Ultra HDR/Firefox/DroidLoom。微信当前版本没有原生 ChattingUI 分栏配对，AOSP 双应用分屏不算微信内部双栏。

### CP31 · loom9 登录黑屏

- [x] a2174599：Greeter 正常交接，但 38b3042f 的临时 HDR 格式探测释放时关闭了活动 CRTC。内核 16.952s panel_disabling、17.276s 两个 DISPLAY_CLOCK_PARK；DroidLoom 在这之后才启动。用户报告背光亮、桌面声音在、屏幕无图。
- [x] 431e6469：仅替换 niri 为 59cc3a05，内核、Dux、EDID、10-bit 与 HDR auto 不变。5.468s 点屏，登录页 AR24，桌面 XR30；实机登录后 1 次 enable、0 次 disable、0 次 CLOCK_PARK，用户明确看到桌面。3840×2560@120、2.5x、根卷 offline e2fsck=0、microSD 已重新读写挂载。证据 hdr-mojito/handoff31.YUyBnoth/。
- [ ] 本次验证不覆盖关屏后重启双 DSI、深睡唤醒、PQ 实际亮度或更多应用；保持真实前台串行验收，不主动拆显示链。

### CP32–33 · PiliPlus 实播、供电与 SKT

- [x] `piliplus-ux/deploy/`：ARM64 runner 4f89f9f6 + media-kit 7e01bd48。原生桌面入口启动、播放、回首页重进及换片；实际进程打开 IRIS video15，ALSA 指针前进。桌面启动器显示 GtkHeaderBar，NVT 触摸最大化 762→1536、还原、最小化、按 ID 恢复、触摸关闭通过。误入 Dux 设置后，当前 touch-gestures.json 与事前 user23.tar.zst 的 JSON 等价，无需猜测修改。
- [x] `hdr-mojito/handoff31.YUyBnoth/`：movie-232130、232235、232429 为完整轮次。测试入口用独立用户目录、同一插件，在真实桌面用已下载的 3 个 B 站视频 7 路 DASH+AAC 及其它短片逐段测画面和进度，非全部由线上界面选码。AV1 11、HEVC 12、H.264 10、VP9 2 次均 vaapi-copy，H.264 High 10 两次软件回退。UHD 交替复测成功；movie-232254 被 210 秒服务时限打断，非 core，未计。steady32：稳态 8 段解码丢帧 0，60fps AV1/HEVC 显示丢帧分别 1/2，非零丢帧承诺。测试目录及专用进程已撤。
- [x] 旁路供电 inhibit-charge 后恢复 auto 和 Charging，六路音量仍为 767。
- [ ] `adax-oob32.log` / `audio-dma32.log`：独立 ADSP 图 OPEN、PCM、MFC 成功，11120B SKT 硬件参数未达 DSP。q6apm_oob_map 的 APR 设备无 coherent_dma_mask（kernel/dma/mapping.c:639），首次分配失败 -12，CLOSE=0、探针不驻留、功放全关、ADSP running、sda16 错误 0。暂停使用此版本；须按真实 PCM DMA 设备修正，禁止卸载运行中的 q6apm，不抬增益。尚未证明保护或实际播放。

### CP33–34 · 前台与 HDR

- [x] `hdr-mojito/seat33.R4czhe7a/`：Dux 0970c53c-2 激活，RustDesk 默认入口、简中设置、连接按钮与简繁选择已验。语言下拉仍有非 CJK 方块，分开跟踪。
- [x] mpv 独立参数，PQ 十阶、BT.2020 和同亮度 sRGB 色块全屏均接通 BT2020_RGB + ST2084，离开后清除；同条件 BT.709 全屏不触发。尚非屏幕测光结果。
- [ ] 59cc3a05 `hdr_active` 与 KMS 不一致，日常 mpv 仍硬套旧 LUT；两处修正后须同轮核对。H1 未见物料证据，空载试验已导致硬复位，不重复尝试。
- [x] CP34 日常 mpv：`seat33.R4czhe7a/default34.txt` 中同一 PID 全屏十级 PQ 灰阶→SDR→BT.2020/sRGB 色块，DSI-1 10 bpc，Colorspace 9→0→9，EOTF 2→空→2，窗口化与退出恢复 0，PQ 不加载旧 SDR LUT。SDR 截图在参考白上方截白；这些是信号链和回退实测，无面板测光、实屏高光与色准结论。
- [x] `photo-install34.log` / `photo34.txt`：板端原生解码六图与参考相符（含 ISO 21496-1），首张用注册的 HDR 图片查看器打开，f 切换、Esc/q 退出、gThumb 对照。6/6 进入 PQ 并退出还原；`~/.local/bin/hdrview` 可用，JPEG 默认仍为 gThumb。gThumb 对样图 XMP Item 报警但显示了 SDR 底图。
- [ ] 运行中仍为 59cc3a05，不能用其 hdr_active 判断物理输出。niri 7cc02b16 通过 32 项测试、x86_64 release、aarch64 makepkg 与用户配置，待实际登录复测。独立实拍：应用 30/300 ms、滑出取消已过，抽屉单帧跳出、关闭不回锚点，回收站及鼠标的放大区干扰待分离。

### CP35 · 431e6469 上的实机与下次启动候选

- [x] `hdr-mojito/seat35.aJGvgqRV/fx-daily35/`：Firefox 162.0-1 默认 profile 的 user.js 只增加 `gfx.color_management.hdr=true`，未强制，前一版保留为 user.js.cp35-before-hdr。私密窗口各开一条 AV1、VP9 的 10-bit PQ 和 H.264 SDR；两条 PQ 仅全屏时 cs9、EOTF 2、10 bpc，窗口化、退出与 SDR 对照均 cs0、无元数据。59cc3a05 的 IPC 仍为 false。PQ AVIF 未触发；Greg Benz 首次截图仅有背景和加载状态，不能按标题判通过。
- [x] `guest-fixed.full` / `guest-fixed.png` / `gainmap.log`：Android 17 软件读取 4080×3072 Display P3、gainmap ratioMax 6.305955；真实应用全屏，HWC `hdrTypes=[]`、`isHdr=false`、`hdrSdrRatio=1.0`，物理输出 cs0 且无 HDR 静态元数据。**明确未获得 Android HDR**。release 66 composer 无 HDR 能力声明，需 Android 17 Composer V5/Soong 与 10-bit 客户端目标；APK 或只改标志不能补上。
- [x] `apps/rustdesk/cp35-evidence/`：Roboto 400/500 与全部 Roboto 均未修复，所有文本别名合并后，简繁中文、乌克兰语、乌尔都语、泰米尔语、泰语不再成方框。粗体待恢复。`resident35.log` 和 `heap.log` 为 5682 秒时 niri 166820 KiB RSS、无 swap 的单点。
- [ ] 本次由 INTEG 统一重启，Dux fb9f1a4b 已激活，niri 7cc02b16、返回键 bdc5eb10、q6apm 333df95c 和 AW88461 a44e4419 仅先装盘。保留原厂 767。启动后要比对模块 Build ID；遥测只读、控制图配置成功都不等同于 SKT 已在日常播放中工作。

### CP36–38 · 同一启动 b259c0a4 的实测

- [x] 实际运行 `7.3.0-tb522fu-loom9`、`7cc02b16`、Dux `6165`、Mesa `27.0-devel -4`、键盘 `ab433220`。`touch-grips30/board-cp37` 九份实测通过，平铺和浮动四角调宽，双指及取消不改宽。`hdr-mojito/seat36.VsyhYAwx/platform*.log`：Wi-Fi 接通，BT powered，exfat rw uid=1001；深睡仍 masked，不能据此宣称成功。
- [x] `hdr-mojito/seat36.VsyhYAwx/cam38*.log`：loom9 真实 SC820ACS 前摄预览 → OV02B10 后副摄预览 → 前摄全尺寸 RAW10，各 32 帧、连续无跳序，29.99/31.58/31.42 fps。逐次双 CCI/双 PHY/ISP 挂起，末次 12 项 ICC 为 0，LDO/MCLK 归零、Titan off。只统计，不保存画面；不是后主摄、色彩校准或公网会议验收。
- [x] `seat35.aJGvgqRV/adsp36.log`：独立图成功送入 11120 B SKT 参数两轮，加载的 q6apm 和 AW88461 Build ID 与在盘一致。`amp36-play.log` 实际扬声器使用 EasyEffects，六路只读，未解除 767。
- [ ] 原厂 gain15 的 deep-buffer 和低延迟图均显式旁路五段，不能因存在五段参数认定音效已启用。样本级 SKT 对照仍受 GPR 关闭/回调生命周期阻断；保护算法和电声效果未验。
- [x] `hdr-mojito/cutover30/npu-manifest.sh` 修正双内核分发时校验的三个入口；`seat36.VsyhYAwx/npu38-retest.log` 证明已装件隔离切换、重复应用、字节级还原、拒绝损坏。当前 loom9 已实装，原清单备份 `/var/lib/tb522fu/cutover38.oYi85ZR0/before/`。`npu/release-b259c0a4.log`：模块、20 个固件、库、内核检查通过，真实非安全 CDSP `nsp1000` v79 F16×F32 两轮各核对 2048 个元素；撤权恢复 0600 root:root，普通用户复查码 14，两电源域 off、两服务 inactive。CDSP 仍在本次启动内已初始化，非卸载。
- [x] `seat36.VsyhYAwx/pili38-codecs.log`：真实日常入口 `/opt/PiliPlus/piliplus` 2.2.1+5695，libapp `c5dd1047`、runner `4f89f9f6`、media-kit `7e01bd48`，隔离空配置、未登录。43828 前台 av170001 播放 AVC→HEVC→AV1；返回首页再开 av455017605 1080P 播放 AVC→HEVC（当前菜单无 AV1）。5 次均为 vaapi-copy，IRIS `VIDIOC_G_FMT` 与画面或实际时间相符。主线另采 AV01/H264/HEVC 运行时间增量 9464/9872/14585 ms。`playerctl position` 不可靠。01:16:33 测试人员主动 SIGTERM，非崩溃；新空配置进程 55060 重进 av170001，AVC 硬解且画面变化。未证明原用户配置选项持久性，非 4K 或长稳承诺。

### CP39 · 真实前台追加复测，仍为 b259c0a4

- [x] `hdr-mojito/seat39.ct54416G/pili39{,-exit}.log`：新片源 BV1qPCFzQEBR（匿名 1080P）同一隔离 profile 完全重启两次（61966、64316），两次均默认 H.264→手动 AV1，均为 `vaapi-copy`，画面持续变化。`seat36.VsyhYAwx/iris38-011930.log` 实测第一轮 H264→AV01 的 IRIS 活跃增量 70938、13594 ms。合计 3 个不同在线片源、4 个进程、10 段选码或重进；全部在测试后主动结束，本次启动 core 0，无同期 IRIS fault 或 OOM 日志，不是长期不崩承诺。
- [x] DroidLoom `cd36be33`，活动 PID 65328。`seat36.VsyhYAwx/back-final37.log` Android 设置真实 task 3，12/12，通过鼠标与触摸单击、滑出、双指三种顺序取消后再点；均不改宽、未跳错任务。`back37-upgrade.log` 记录原版备份和回退。亮度对话框与公众号另计。
- [x] `seat39.ct54416G/daily39/report.log`：日常 Firefox 全屏 AV1 与 VP9 PQ 都切至 10 bpc、cs9、EOTF 2、niri HDR active，窗口/退出与 H.264 SDR 对照均为 cs0、无元数据。`gregbenz-shot-final.png` 的测试图显示 No HDR，网页明确标注不支持 Firefox；`greg.log` 的 pass 指页面已加载，不代表图片 HDR。`mpv39.txt` 全屏 PQ 同样切换，退出回到 SDR，PQ 片为软件解码。
- [x] CP40：实机 `dms39-input.log` 首开抽屉报 `onFrameSwapped`，已在下方 CP40–41 验收 6167 开合与中断。

### CP40–41 · 日常播放器与桌面，启动 b259c0a4

- [x] `hdr-mojito/seat41.Og6bCOeH/`：`pili-daily.log`、`player-{direct,maps,actual,transitions}.log`、`pili-after.log`。2.2.1+5695 的真实桌面入口、日常 HOME，无 XDG 覆盖。PID 103551 两个 Wayland 连接的服务端均为 niri 1558。公开片 BV1qPCFzQEBR 1080p，临时切 AVC → HEVC → AV1，均有 IRIS 实际输入格式、NV12 输出、活跃时间增长和视频区帧变化。标题栏正常退出，进程与窗口释放，IRIS suspended；本次启动该程序的 core 为 0，测试时段无对应内核 fault/OOM。未改持久解码偏好；4K 10-bit 是早前换源测例，不是本轮在线分辨率。
- [x] `stills41.log`：浏览器内的 Greg Benz 静态图仍是 SDR。保存原图后，已安装的 `~/.local/bin/hdrview` 解码 ISO JPEG 增益图，mpv gpu-next 显示原生 PQ AVIF；两者均有 BT.2020 + PQ 的 Wayland 请求、10 bpc、cs9、EOTF 2、IPC active。P3 SDR 对照与退出均无 HDR 元数据。不改默认关联，无面板测光结论。
- [x] `apps/rustdesk/cp36-evidence/`：Ubuntu 400/500 两个映射改用合并字族，其余字族和粗体保留。实机语言下拉和设置页验证通过。
- [x] `seat40.zV6UuKn1/open40/`：6166 消除加载错误，但仍短暂出现整框。`seat41.Og6bCOeH/first41/`：6167 `1f3798f9` 已核验在用二进制，首次开合帧中内容与轮廓一起从按钮展开、收回。110 ms 取消时未见中间展开帧，不算中途反向已通过。
- [x] Dux 6167：`reverse41/` 在 2.5× 下，195/250/300 ms 中断时逐帧可见回缩；`scale41/reversals.png` 2× 下按钮展开、收回、218 ms 中断反向与非 Dock 入口的居中动画。`scalePress41/` 实点抽屉和回收站有效，侧向滑出均未触发。上滑交还概览，结束后无残留窗口或概览，已还原 2.5×。录制器重复帧不作刷新率判据。RustDesk 默认入口首页安全顶栏复验在 `rd-title.png`。

### CP42 · 日常桌面串行与声音数据路径

- [ ] 微信由 Y900WeChatUX 专用窗口核验公开文章、主页及卡顿，不接触私聊；键盘由 KeyTrackingFrames 准备实机动效与输入测试，先交回上一个前台再切换。
- [ ] INTEG 验收 APR、q6apm 及 SKT：`hdr-mojito/seat42.U6OklKpV/`。已有 b259c0a4 在 9.95 秒出现一次 GET_SPF_STATE 超时，随后 57.7 秒的独立图配置成功，不能算 PCM 数据已处理。主机审查发现探针异常退出后可能仍有回调指向已卸载代码，退回修正，尚未进行样本实测。保留六路 767、原厂固件和日常拓扑。
- [x] `seat41.Og6bCOeH/main41` 13 组 Dock 录像按 PTS 透传、去重：13 组按下可见，切窗 2/2，侧滑取消 3/3；应用图标侧滑释放在外部不产生确认，符合预期。抽屉触摸按下的变化比鼠标弱。重复拷贝不作帧率或毫秒级触摸延迟结论。
- [x] `seat42.U6OklKpV/{stage,rehearsal,verified,unit}.log`：APR / q6apm 寿命修正和探针异常保留已复核；独立回退件已校验，挂载和销毁演练仅在私有命名空间。此时仍是 b259c0a4，未证明 PCM、原厂动态保护或扬声器听感。
- [x] `seat42.U6OklKpV/{guest-display,guest-settings,wl-sync,compile-pre}.log`：Android 唯一逻辑屏 0，日常 niri 不提供显式同步，跳过不经过的 syncobj 补丁。Android GPU 直方图 4950 是 ≥25 ms 的尾桶标签，并非实测耗时。微信主 dex 为 speed，6 个次级 dex 为 verify。

### CP43 · 67e6e264 仅本次启动的双模块试验

- [x] `hdr-mojito/seat42.U6OklKpV/{bootcheck,boot-history43,trial-sounddiag,greeter}.log`：离线 e2fsck=0、root-ready=1；APR ee37de28、q6apm ce2eec96、AW88461 6a407623 的内存和文件 Build ID 吻合。首次枚举早于声卡，后续已有 TB522FU。GET_SPF_STATE 约 5 秒超时在早前 loom7/9 也出现，不是此次引入。已撤下下次启动入口。
- [ ] `probe-{skt,mbdrc}.log`：SKT 11120 B 的 MAP/SET/UNMAP 和两图 START 成功，但 SKT 与 MBDRC 旁路的 WR/RD wait 均为零，未收到 PCM。STOP/UNMAP/双 CLOSE 成功，功放仍关闭，未改 767。AudioReach 官方 RD_DONE V2 为 56 B 且无 offset，当前主机头为 60 B；先看原始响应再定因，不能把参数 ACK 当成播放。
- [x] `compile-result.log`：重启前微信主 dex 与 6 个次级 dex（含 XWeb 与 Tinker）均已编译为 speed。需复核重启后状态、公开文章与实测帧时。
- [x] `cp43-{desktop.png,amp.log,dapm.log,android.log}`：登录实图 3840×2560 @120、2.5×、HDR auto，面板 enable 一次、两路 underrun 0。应用样本实际接 EasyEffects EQ→压缩→限幅→内放，PCM S16 48 kHz 双声道；六路 2 次 RUNNING 遥测后关断，errors/writes/faulted 全 0，仍为 767；这不是原厂保护。DroidLoom 登录后运行，路由经 dlproxy0，400 dpi、WebView 145 启用，6 个次级 dex 仍为 speed。

### CP44 · 67e6e264 数据回包与日常入口交叉核对

- [x] `hdr-mojito/seat44.O2RikXne/{media-backtraces.log,hw-matrix.json}`：旧崩溃栈分别见 libepoxy 初始化、Flutter；同媒体插件不同输入下 AV1 8 源 11 次、HEVC 10 源 12 次、AVC 7 源 10 次均有 IRIS、画面变化与 PTS 推进；AVC High 10 另 1 源 2 次软解，不能算入硬解。与上方 5695 日常菜单在线实播分开。未归因特定码流必崩。
- [x] `active-handoff-pre.log`：当前加载 APR ee37de28 + q6apm ce2eec96，仅本次启动。原件经私有挂载空间撤销 overlay 后比对一致；下个启动未 armed。`voice44.pcm` 为独立旁路探针，只有 INTEG 运行；`voice44` 为 SPF 候选，须在所有前台移交后才冷启。
- [ ] 微信公共文章和键盘正常/减弱动画仍分开独占前台；不为测试授予全相册或访问聊天。实际扬声器不加增益，当前实测只能说明六路启停。

### CP45 · 146d107d 真实 q6apm 客户端和短样本对照

- [x] `hdr-mojito/seat44.O2RikXne/{raw-first,effects-first}.log`：67e6e264 通过独立 GPR 端口得到正常 32/56 字节写读响应，4×192 B 原样返回；三图各有 8 个响应，stop、unmap、close 全部通过。五段启用样本与旁路相同；SKT 参数送达，前 4 ms 全零，比较返回 -EIO。不能证明音效。
- [x] `seat44.O2RikXne/{bootcheck,spf-prev,spf-boot,client-first}.log`：正常关机、根卷离线 e2fsck=0。单次启动 APR ee37de28、q6apm 7d5f3d23，4.907960 s 收到第一次 SPF 请求的 READY，不再出现原来的约 5 秒超时。客户端模块 d3efa610 走正常 `q6apm_read` / `q6apm_write_async`，WR/RD 掩码各 0xf，invalid=0，768 B 逐字节一致（39080c30），卸载成功；不经过功放。实图 `greeter.png`。
- [ ] 长样本、原厂调音及动态保护分开验收，硬件上限保留 767；试验后从普通启动核验回退。

### CP46 · 原厂音效实测与日常播放分开验收

- [x] `hdr-mojito/seat44.O2RikXne/test-*.{log,s16}`、`music-metrics.json`：146d107d，4×4 s 合成双电平立体声，48 kHz/16 位。每图 4000 个回调周期，0 无效，完整停图卸载。deep 与 lowlatency 的实测增量分别约 0.03/0.03 LU 和 2.05/1.78 LU；首个非零样本晚于旧 4 ms 测量。旁路及五段 enable=1 仍与输入逐字节相等。此为无扬声器内存图，不是声压或保护测试。
- [x] `hdr-mojito/seat46.DtIKXQTb/vk.json`：r38 `88613c78` 已装，退出动画 90 ms 时采样仍开启，260 ms 后至 1.5 s 稳定关闭，反向和重开正常。真应用触摸及鼠标输入通过；开启帧采样和完整收起仍待验。
- [ ] 功放不加增益，VMAX/CALI_RE 目标是 SP_RX，不是 SKT。需独立核对 IV、SP_TX→SP_RX、校准及板端动态保护。

### CP47 · 83ee79a5 内放调音试验及启动竞态

- [x] `hdr-mojito/seat46.DtIKXQTb/{bootcheck,restored-amp,stock-comb}.log`：451bce6f 普通启动从 146d107d 试挂恢复，两个模块与备份一致、实录放和原有桌面正常。后续 `seat47.OLhvs8rr/{rehearsal,select-rehearsal}.log`：隔离挂载、安装、回滚通过。
- [x] 83ee79a5 离线 fsck=0，APR ee37de28、q6apm 82c6aa27 首次 SPF READY。`seat47.OLhvs8rr/{sequence,drm-pre,ssc-first}.log`：Greeter 出图前误选 simpledrm 的 57856，MSM 后到，NoDevice、两个 CRTC 未激活。FastRPC 首次 attach 早于 SSC 公告，三个传感器标志都为 false。已分别接入 udev MSM card/render 设备等待和 QRTR 0x190 就绪等待。
- [x] `seat47.OLhvs8rr/firstframe/{greeter.png,trial-desktop.png,session.log,afterlogin.log,registry-recovered.log}`：同启动重新启动正常 Greeter、真实登录、3840×2560@120、10 bpc auto、两路 underrun 0；加速度、光感、接近均可用，方向 normal。屏幕为合成器截图，不等于外部目视。
- [x] `prepare.log`：PCM0 连续两次 PREPARED→关闭且不写音频，逐次下发 SKT。`firstframe/{trial-amp,trial-dapm,stereo,trial-comb,graph-trial,streams-tail,delta}.log`：六路 ON 时采样递增、停流全 OFF，767 不变，fault/error/write 0，麦克风两路响应。SKTune graph 40 iid 6103 共 12 组 MAP/SET/UNMAP 对应 11120 B，均成功。与 stock 的 18 个数字输出频点差 0.0 dB；麦克风两次均超底噪 15 dB 的 16 个频点变化中位数 −1.95 dB。收音未校准，非绝对声压、非听感提升或硬件保护证明。未连接外放设备。
- [ ] 下一普通启动复核就绪顺序、声卡与桌面。日常调音选择取决于实际幅频、相位、峰值和限幅；不以加载成功宣称修好小音量。

### CP48 · 纯数字对照、日用选择

- [x] `hdr-mojito/seat48.WEIbKIg3/bench/`：无物理端点，四图各 4000 周期，invalid 0。五段开启与旁路相同；deep 的幅度约不变，lowlatency 在 2 kHz 提升 4.74 dB、9 kHz 衰减 10.06 dB。低延迟不替代保护，保留 deep、原八槽表和六路 767。
- [x] `promote-rehearsal.log`：真实硬链接要求同挂载点。私有单挂载演练通过，拒绝在用模块当次替换并可撤回。日常安装须在下次 udev 前进行。
- [ ] 微信在 Android 截屏存在全黑区域，对照实际宿主独立窗口、公开文章和返回；键盘 K2/K6 再独占实测。

### CP49 · 五段归因与真实输出路由

- [x] `hdr-mojito/seat48.WEIbKIg3/cause.log`：拒绝错误的 ready 模块配对后，skt 的磁盘与在用 Build ID 都匹配。旁路、原 0x0e/双声道 0x06 掩码、不同开关顺序、原 0x4017 实例等 7 张图各 4000 周期无错，输出都逐字节等于输入，FNV 5ef305e8。已排除单改掩码、启用顺序或实例能恢复效果；未证明真实输入格式。正常拆除，六路仍关、767。
- [x] `seat48.WEIbKIg3/outlet-active.log`：在实际登录会话临时切到非内放数字输出，EE 自动切 y900-flat，970 Hz −36 dBFS 实测双声道 −36.00，功放 PCM 关闭。切回 y900-speaker-balanced、音量 1.00、bypass=2；首次脚本比较了 JSON 的空格，后续按配置名核实恢复。不是实体蓝牙或 USB 耳机验收。
- [ ] `wechat-ux/p0-webview/qr/cp49-*`：宿主首页 ROI 40.7、公众号 4.05，正文近黑。Vulkan 两次 -11 与开页同窗，disconnect 早 18 s，不能定为根因。niri 未发布 wp_alpha_modifier_v1，presenter 未开放直通，需用不同的合成路径做对照。

### CP50 · 原厂五段在 ADSP 实际生效的格式边界

- [x] `hdr-mojito/seat50.dQpzUZFp/format/board.log`：先比较 6 张图，只有 fmt16 改变 PCM；额外 PCM_CNV 后 MBDRC 实例为 0x6eb5。单改 enable 顺序、解包、MFC resampler 无效。随后以相同转换宽度、相同模块、相同五段参数，仅切换 enable 做成对复核。
- [x] `reads/{16,24,32}.log`：各 7 张私有图，每图 4000×192 B。独立 GPR 端口发 GET_CFG，配置后、开流前均返回 10（AR_ENOTREADY）。开流后 Q15/Q27 均读回 enable=1、576/48 B，哈希为 402a7853/662fef3a，与立体声掩码 0x06 的配置相符；Q31 仍为 10。AudioReach `mfc_api.h:245` 规定 24 位与 32 位均装在 32 位字，但分别为 Q27 与 Q31；`mbdrc_api.h:72` 只支持 Q15/Q27。
- [x] `width/{all-0,pairs,more-metrics}.log`：九组真实无物理端点的 ADSP 回传。关掉五段时三宽度均原样返回；开启时 Q31 改变 0 个样本，Q27 改变 329836 个，Q15 改变 277553 个。后两组互差至多 1 LSB，无触轨。相同频率梳从 −20 到 −1.5 dBFS，低频段额外衰减约 4.7 dB。原厂 gain15 的 deep/lowlatency 都主动旁路五段，不在内放叠加；这不是功放保护，也不是音量改善。

### CP51 · 首次日用启动与微信首帧

- [x] `hdr-mojito/seat50.dQpzUZFp/`：启动 0c36f999 离线 e2fsck=0，首次安装钩子触发一次并移除，APR ee37de28、snd-q6apm 82c6aa27 磁盘及实载相同，SPF 首次查询 4 ms。Greeter 及用户桌面截图通过；MSM 在 4.88s 初始化，SSC QMI、SUID、代理在 5.52/5.88/5.92s 依次就绪。DSI 3840×2560@120、10bpc、自动 SDR，双路 underrun 0。PCM 静默准备 2 次，六路功放实播时各 2 次 ON 和 OFF、遥测递增、故障与写入 0、保持 767。
- [ ] `feed-scene.log`、`feed-life.log`、`feed-ns.log`：完整 bootstrap 后首页正常，公众号流仍黑。顶层活动已绘制，输出仅含 VRI 和 SurfaceView 黑底，Flutter 内容层无可见帧；1.raster 报 Vulkan dequeueBuffer -11。需继续区分首帧和文章、验证正常启动与恢复诊断开关。

### CP52 · 无安装钩子的普通启动与前台对照

- [x] `hdr-mojito/seat52.WxzNMJTF`，f1f62ecd：普通重启、e2fsck=0、无安装钩子，APR ee37de28 / q6apm 82c6aa27 实载与在盘相同。SPF 第一次查询就绪。登录页、真实登录与用户桌面截图通过，3840×2560@120、10 bpc 自动 SDR；三类传感器可用。
- [x] `normal-amp.log` 六路各 2 次 ON / 2 次 OFF，767 不变，0 错误和写入；`normal-comb.log` 48 kHz 双声道 PCM0 播放 + PCM2 麦克风实录后均 closed，970 Hz 数字与收声分别 −9.5/−49.3 dBFS。保留内放 deep SKT 与 EE，非声压测量、非功放保护。d83d86cf 是在用 snd-q6apm 文件 SHA-256 前缀，82c6aa27 是同一文件的 GNU Build ID。
- [x] `seat51.7ahA9H1C`，已归还有限相册授权，五个权限及 flags 与测试前相同。开启提交线程后 1.raster 等待 drm_syncobj，gfxinfo 超时。HWUI 单独切到 Skia OpenGL，公众号正文均值仍为 1.82、内容层未合成。`seat52.WxzNMJTF/ordinary-guest.log` 已核验清除临时图形诊断属性。XWeb 反馈页可显示，不能替代公开文章。
- [x] `wx52-engine.log`、`first-feed52.log`：仅微信 Impeller 选择 GLES；Android framework 及 HWUI 仍为原生 Vulkan。宿主公众号正文区域均值从 CP49 的 4.05 恢复到 61.46，Flutter BLAST 有合成层。系统 WebView 145 已有，文章由微信的 XWeb 进程显示。
- [x] `seat52.WxzNMJTF/{guest-namespace,guest-build,overlay52,cell-activate}.log`：ARM64 构建、13 项图形相关测试通过。原 29 项中 namespace 单测在读 PID 时失败，loom9 未配置 PROC_CHILDREN。实际停机已核实旧 SF、init、unshare 全部退出。仅重启 Android，400 dpi、3840×2560、系统 WebView 145、GMS 和专用代理路由保留；EROFS 原有库全部同字节，兼容层只读叠挂。初版原件回退目录 `/var/lib/tb522fu/graphics52.gzre6Vdx`。待判定应用是否实际回退 GLES。
- [x] `aw-transport/vi-capture/boot-loom9/`、`seat52.WxzNMJTF/vi-{base-dt,overlay-built}.log`：确认在用六个功放、CPU、平台、引脚与时钟的 phandle，生成只在冷探测前允许挂接的板级输入候选。合并后与整板补丁语义差异 0（原板仅增加六节点、改 pinctrl-0）。AArch64 W=1 -Werror、loom9 vermagic 通过；未上板、未改引导、未写放大器。

### CP53 · 公众号复进、键盘漂移、功放采集

- [x] `hdr-mojito/seat52.WxzNMJTF`：首篇公开文章加载、滚动、返回、重进，杀掉微信进程后从日用入口重新进入公众号，第二篇公开新闻图文加载、滚动、再返回首页重进订阅流。PID 2340→4411，ANR 新增 0、崩溃 0，未改 400 dpi。`wx52-scroll.log` / `second52-scroll.log` 在两段滚动窗口的主进程 gfxinfo 分别 1/130 和 0/125 卡顿帧（P99 17/6 ms）。不等于 Flutter 全链 120 fps；冷启动至进流及热重入仍有长帧。`article52_reopened.png`、`secondstory52.png`、`second52_scroll.png` 可见正文及不同图片。
- [x] 键盘近全宽时 39 像素移动范围小于两侧各 24 的吸附距离，居中向上拖动释放后左偏 20。`9f7383a1` 按轴处理重叠吸附区，Node 拖动 18/18、Qt DragHandle 8/8。已装 `0.0.0.r39.g9f7383a1-1`，pacman 校验 43/43；回退包在板端 `~/.cache/y900-daily/vk-88613c78/`。待双轴及视觉回归。
- [x] VI 静态复核：基于有监控的 amp 模块 `0ca9d31a`，共享字段一致的拓扑 `b5d4ccea`，两条链路共用 12.288 MHz，播放和输入数据脚分开。候选四模块和 overlay 的未定义强符号都可在匹配的 `Module.symvers.loom9` 解析；主机及设备 `CONFIG_MODVERSIONS` 均未启用。尚未实测 VI，保留六路 767。
- [x] `seat52.WxzNMJTF/vk-9f7383a1/cp53.MwzesGkQ.json`：触屏向上移动 -172、鼠标 -170，均 Δx=0。旧脱离检查只判断上移至少 100；实际两者释放 y359 落在 y68，不能算通过。改为松开位置两轴均在 8 px 内。`573a052b` 使用按下时坐标及卡片实际边缘，18 Node、8 Qt 和 qmllint 通过，ARM 实构、Qkk 43/43，等前台回归。
- [x] `hdr-mojito/seat53.kFFQ0Egg`：cd1bc85c 一次启动启用 VI。离线 e2fsck=0，6 模块 Build ID 核对一致；GPIO122 / 124 分为输入和播放。`off-stats.log`：只采集时八路固定 −1；`dual-silent.log`：播放静音时八路全零。双向共享 12.288 MHz，引用 0→1→2→1→0；PCM2 关闭。六路遥测、关断、767 与路由恢复，未写动态保护。
- [x] `dual-tones2.log`、`dual-reverse.log`、`lr.log`：−42.14 dBFS，左700/右1100 Hz 及互换，另以 970 Hz 左右分时；PCM1 八个输出中 0/3/5 跟左，1/2/4 跟右，6/7 仅 0 或 −1。首次统计拼接少换行，未取其输出，已修复并重新取样。`reverse.s32` 与 `alternate.s32` 仅为合成测试时的非麦克风反馈。
- [ ] 反馈输出的码簇间距约 38384 而非 65536，诊断 FE 有 MFC，实际顺序异于播放偶左奇右。未证明按位透传，不能按两个 16 位值直接解释电压电流。未接入 SP_TX / SP_RX 和闭环保护，保留 767。

### CP54–55 · 键盘落点、原厂采集标签

- [x] `seat53.kFFQ0Egg/ordinary`：普通启动 001c4b0d 已恢复日常模块；`vk-573a052b/cp53.WuwPOr8I.json` 键盘 r40 触摸、鼠标脱离 (769,569)→(769,359)，均精准落在松手坐标；悬浮上移 170 横偏 0；高度 115→129；收起、重开、反向、分离输入及减弱动效通过。主机 285 秒断开后，板端已写出 50 PASS，2 FAIL，1 WARN（无 libinput CLI，使用 NVT/uinput）。常规收起和数字页只各 1 个可辨中间状态，未按通过算。
- [x] `hdr-mojito/seat55.iOpihZRE`：独立补丁 `aw-transport/vi-capture/patches/0009-ASoC-q6apm-preserve-vi-slot-labels.patch`。一次启动 98d61a6e，e2fsck=0，c9e5c24f 及其余模块实载通过。功放关断为 -1、播放静音为 0。`labels-post.log` 的图 41 和 1 均 30/31/32/33/34/36/37/38，`halfword-verdict.log` 的双音、互换及 970 Hz 分时恢复偶左奇右，两半字均跟随，最低隔离 41.78 dB。保留槽 6/7 仅 0/-1。等幅 20 个频点试验低半字较平，高半字 2–5 在 500–630 Hz 下降。分时开始两处有 12 帧半字幅值 ≥128，持续双音和扫频峰值 ≤31，不能把开头瞬态计作稳态。
- [ ] 以上是低电平采集，不是原厂保护：缺实测 SP_TX/RX 协作、物理单位和限幅响应。无校准或 VMAX 写入，维持六路 767；普通启动复核由 INTEG 执行。

### CP56–57 · 普通启动、键盘与独立保护图

- [x] `hdr-mojito/seat55.iOpihZRE/ordinary/`：已恢复日用启动。`calibration-readonly.log` 实机 persist 的 60 B 六路文件哈希与提取件一致；未改校准。`vk-5674f038/` 两架构构包，板端 `0.0.0.r41.g5674f038-1` 核验 44 文件无变更。前一版回退包为板端 `~/.cache/y900-daily/vk-573a052b/dux-plugin-virtualkeyboard-0.0.0.r40.g573a052b-1-aarch64.pkg.tar.xz`，可 `sudo pacman -U` 后重启用户 `dms`。
- [x] `vk-5674f038/cp53.cw1eb4dh.json` 和同名前缀截图：日常 seat0 编辑器 52 PASS，0 FAIL，1 WARN（未装 libinput CLI，NVT/uinput）。常规开关、分离、合并、数字页分别 8/6/11/6/10 个不同中间状态，减弱均 0。触点和鼠标脱离落点均为 (769,359)，上移横偏 0，缩放 115→129→115，立即关闭无残留。已回到原设置、无窗口。主机相关 Node 93、Qt 33、qmllint 通过。
- [x] `hdr-mojito/seat57.kOwczZmK/pair-initial.log`：无真实端点，双私有图携带原厂控制连接，OPEN、PREPARE、CLOSE 和卸载成功。创建及准备后均为 TX=0、RX=1；读 `0x10013d48` 4 B 均被 DSP 拒绝（status 2）。未 START，未写 SP 参数，无音频数据，不能推断保护生效。试验前后六路 OFF/767，ADSP running，PCM closed，ext4 错误 0。
- [x] CP58：`hdr-mojito/seat58.8jp84Bog/`，普通启动 a10c943b，两个私有实例按设备 ACDB 配置，SP_RX 收到 32712 B；准备后 TX=1、RX=1，读到六路限值，通道 4/5 的扩展帧校验正确。`0x10013d48` SET 成功但 GET 仍返回 2。无实体端点。

### CP59–60 · 区分原厂处理、反馈流和反馈内容

- [x] `hdr-mojito/seat59.do38SOIi/`，`adsp-module-inventory/sp-link/` 独立内存图。四组 48 kHz、8 槽、Q31，各 2000 周期，回调掩码分别 f0f、f0f、fff、fff；START/STOP/UNMAP/CLOSE 成功，六功放停用且 767、所有 PCM closed、ADSP running、ext4 0。修正 RD 回包宏名后 ARM64 W=1 -Werror 通过。未对齐时 cmp 第 35 字节不同；实测旁路有 384 帧（8 ms）延迟，对齐后差异 0，前后均为静音。
- [x] SP_RX 启用后确实处理了 PCM。不给 TX 数据和给零帧最早在第 24387 帧（从零计）出现差异，影响 0–5 槽。零帧与 CP55 双音原始反馈却是同一份 3072000 B 输出（SHA-256 `7a383412aaa40fda4f96f890cc7c553f307710991f7f5f120bb0342bbb625fed`）。准备后与运行中 VMAX 一致，0/1=`ffb4e687`，2–5=`ffe1ff41`。有 TX 流不代表响应了 VI 数值，VMAX 也不代表线圈实时状态。
- [x] CP60：`hdr-mojito/seat60.SLszhuvn/`。W=1 -Werror、vermagic、装卸及控制校验通过。私有图的 6 路 RE（来自 persist 校验过的原机 60 B，只读复用，不执行校准）在 4 组测试中首尾共 48 项完全匹配。无 TX 音频时 ST 为 −4096，提供 TX 帧时 ST 变为静态 RE。R0 始终 −12288、TE 为 25。模式 3–8 的输出 SHA-256 全同，包括实际 VI、两半各 ×256、仅改变槽 2 的高半字。不能把 ST 显示静态 RE 当作实测阻抗。
- [x] `2.s32` 与 `3.s32` 相减，在六路共同找到 1024 帧一周期、46.875 Hz、约 −40.17 dBFS 的导频。CP55 采集时无 SP_RX，不含此导频。传输脚本只认模式 1–4，因此 5–8 用板端 `sha256sum` 与逐轮日志和同内容模式 3 的本地主机副本对照。控制核验的首次 grep 混入 PCRE，改用直接匹配后确认两组控制都成功。
- [x] CP61：`hdr-mojito/seat61.QOvGxKOq` 私有图，五组各 6000 周期，六功放关闭。把实际 SP_RX 输出延迟 4 ms，按无量纲比例转为双半字，再给 SP_TX。低/高=0.4/0.8 时 0/1 的 ST 估计读回由 26750/27238 变为 17132/17169，交换后复原；2–5 仍为静态。所有输出仍同字节。此处 TE 的负数来自纯数字对照，不是平板温度。`9.s32` 里六槽导频均为 46.875 Hz，幅值 321.22/32768；0–1 的节目被显著滤除，2–5 仍为满幅节目。
- [x] CP62：`seat62.JYvx4ioX` / `seat62b.FueAAogS`。10 ms 滑窗移除 700/1100 Hz，保留导频，以低/高半字 0.5 做测试，六槽估计均改变，复测一致；只改通道 2 后只有通道 2 返回静态值。换成 1024 帧差分，全部回到静态 RE。相同比例在三种幅度、顺序倒置下跟随对应槽；0.42、0.56、0.60、0.64、0.72 未见动态响应。全部回送结果的 9216000 B PCM 仍与零帧对照同哈希。已证实时序和按槽估计响应，未证实保护限幅，所有估计限于数字输入。
- [x] CP63：`hdr-mojito/seat63.b7TRzR7E` 一次启动同 CP55，六路 767。46.875 Hz、256/32768、渐变 200 ms。左侧单独播放时只有 0/2/4 有信号，1/3/5/6/7 全零。`longpilot.s32` 6 秒 288000 帧，8 槽 32 位。三窗各 90 周期，六路低/高半字幅比约 0.595–0.720；低两位按 16 帧重复，不假设是物理单位。普通启动 `ordinary/` 92ca0a4b，e2fsck 0、日用模块哈希匹配，桌面截图可见、120 Hz、DroidLoom 和内放 balanced 恢复、SDCard 已挂载。
- [x] CP64：`hdr-mojito/seat64.Of1zn9CL` 10 次独立 ADSP 试验。原样导频回送（26）仍为静态校准值。只在数字输入端把两个半字同时乘 16 或 128（27/28），六槽 ST 变为 5.09/4.93/5.77/5.62/5.57/5.68，二者每槽仅相差 1–4 Q12 LSB。原样、缩放、交换、纯数字网格和零帧的 6 秒输出 SHA-256 均为 e503eab9…，无实测保护衰减。原始数据不等于原厂工作电平，负 Te 不是设备实温。所有试验 PCM closed、ADSP running、功放 OFF/767，未写 VMAX 或改校准。
- [x] CP65–66：`seat65.70YQEKGm`、`seat66.7mX9nvoI`。无硬件端点的 18 秒控制组，0–1 用 4/5 kHz，2–5 用 700/1100 Hz。单槽 45–50 跟随同一槽的六路合并对照，其他槽逐样本不变；保持组 43 的六路约 −20 dB，撤回组 44 最后一秒偏差 <0.01 dB。真实低电平 VI 原样仍未引发同样的动态响应，不能据此解禁物理增益。
- [x] CP67 `hdr-mojito/seat67.b8ES9UG3/`，一次引导 36e27164：播放图接原厂 SP_RX 和 32712 B bank；SD0 → SP_TX、IMCL 和本机 6 路工厂 RE；无用户 VI 采集口。只准备两轮；静音、双音、重开、Dux 下日常剪辑和 20 秒播放时 TX/RX=1。348 路次中 12 次初始 ST=−4096，336 次等于出厂 RE，未测到动态估计或保护，对照 CP66 的数字响应不能代替。六路 767，fault/error/write=0。`{media,steady}-aw.log`。
- [x] CP67b `outlet-paired.log`、`paired-comb.log`：虚拟外接数字端口保持 −36.00 dBFS、内放 PCM 关闭；回到原内放和 balanced。内置麦克风 970 Hz 为 −49.0 dBFS、THD2–6 −43.3 dBc，16 个可比频点中位数变化 −1.25 dB；非校准声压，未宣称更响。不在没有实物的情况下声称通过 USB 或蓝牙耳机实测。
- [x] `seat67.b8ES9UG3/ordinary/`：f5862ef5 普通启动还原原始模块 5 个与 SKT 固件，实载一致，VI overlay 及调试接口均不在。e2fsck=0。Greeter、Dux 真图、SDCard、120 Hz、传感器、DroidLoom 和日用六路播放通过。保留 767，未将无动态读数的试验版设为日用。

### CP68–70 · 区分低电平与反馈状态

- [x] `hdr-mojito/seat68.ZmLWLMdz/`：23 个无端点对照，原序实采导频两半字同乘 1–16，仅 4、8、12、16 能令 ST 更新，输出 PCM 相同；交换后 ×16 改变输出。不是单调的信号幅度门限。
- [x] `hdr-mojito/seat69.5VfOlHLC/`：20 轮独立内存图，原幅清高半字最低两位即可更新 ST，定幅恢复该两位又不更新，仅改变通道 2 对应位则其余五路逐样本不变。只改低半字不具备此效果，未给实体扬声器输入经过修改的反馈。
- [x] `hdr-mojito/seat70.BZyomV0S/`：4a920b59 临时模块 `84d7a3b9`，`{baseline,only2,all6,restore}.log` 同一双音，原样→仅槽 2 关闭 PSM→六槽关闭→原样。寄存器 48 次读回符合 0xc116/0x8116 与关断 0xc3ff，原音量未动。72 路次 ST 均等于出厂 RE、Te=25，不是实时估计。排除单独开关 PSM 足以恢复动态保护。
- [x] 普通启动 `875cddd9` 恢复，`seat70.BZyomV0S/ordinary/`。原模块和 SKT 校验、Greeter、Dux、内放与系统服务正常。

### CP71–73 · 真反馈与实机保护图

- [x] `hdr-mojito/seat71.WtO53UuR`：a57515b3 仅采集图，6×2 s + 7×6 s，48 kHz、8×32 bit、功放 767。只改 ch2 的 CFSEL 从 IVBT 切到 IV 后，仅该槽 16 帧标签规律消失。清 PSM 后电流半字幅度和对应标签均改变。未把非出厂格式送入实机播放图。`ordinary/` 88357145 已回到日常配置，5 模块与拓扑校验、两次准备、六路录放与桌面通过，e2fsck 0。
- [x] `hdr-mojito/seat72.Jb054IOi/*/mode-26.log`：7 份 6 秒原样反馈；不换序、不改位、不缩放。只有 `reference`（工厂 IVBT，关 PSM，46.875 Hz，峰值 1024/32768）六路 ST 从工厂 RE 变成 26593/26668/26627/26758/26744/27300 Q12。其它 6 组静态。每组收发掩码 fff、6000 周期、RE 核对 12/12。7 组 PCM SHA-256 同为 `e503eab9…`。无扬声器端点，不能据此认定真实保护限幅。
- [x] CP73 `hdr-mojito/seat73.OWtsVQsx/`（21029dbe）：实挂 SP_RX、SP_TX、原厂 IVBT 和设备 RE，保留 6×767。11 组 8s，每组 9 次六路 DSP 读取。46.875 Hz、1024/32768，暂关 PSM 时 2–5 响应；左侧仅 2/4、右侧仅 3/5、仅切槽 2 时只有 2 响应。65.625 Hz 也响应；93.75 Hz、静音、256/32768、原厂 PSM 同电平前后两组没有变化。纯音变化不能证明校准温度或保护。
- [x] `music-{a,b,c,d}-{stream,aw}.log`：真实 Dux 上以 PipeWire → EE 均衡/压缩/限幅 → Speaker 播放 [Outfoxing the Fox](https://github.com/mdn/webaudio-examples/blob/main/audio-basics/outfoxing.mp3)。36–52s 原厂 PSM → 暂关 → 原厂，65–77s 原厂。两段峰值均 −18.5 dBFS，A/B/A 输入哈希相同。123 组×6 路，先排除 29 路次初始化 −4096，0/1/2/3/4/5 的非静态 ST 分别 0/0/114/115/112/117。原厂省电策略也有持续反馈，不用常关。第一次 `music-default` 的路由采集失败、播放中断，已排除。`high-{a,b}`：4/5 kHz 双音，两组各 20 次六路观测，均未见非静态 ST。`high-final.log` 中 8 次启动、关断共 96 条寄存器回读，停流均为 0xc3ff。
- [ ] **不通过：六路物理动态保护和原厂声压。** 2–5 的真实估算成立，0/1 仍无动态证据；CP66 的六路限幅与恢复只在数字隔离图成立。Android HAL 有音量写入路径，但没有原厂播放中六路实际音量或寄存器快照。实机 0xc116 与静态 ACF 0xc016 相差 256 步，不等于实测 Android 响度差。CP50 五段只在 Q15/Q27 下有样本差异，已知 gain15 的 deep 与 LL 都旁路；CP67 的非内放数字路径有效，非耳机实物。本次不放开 767、不写 VMAX、不持久化 SP 试验模块。需要原厂播放读数与物理保护动作、恢复的独立验证，不能用 DSP 温度估算或增益试错代替。
- [x] `ordinary/`（1a956e4a）：撤回 VI 临时挂载和诊断接口。5 个原模块及 SKT 拓扑校验通过；e2fsck=0、ext4 错误 0。Greeter 和登录桌面均有图，3840×2560@120，双路 underrun=0。PCM 两次预备、6 路 OFF→ON→ON→OFF、balanced、DroidLoom、SDCard 正常。`final-runtime.log` 中 PiliPlus 启动器、runner、媒体插件、libapp 与 VA 驱动均匹配实测件。`media-journal-all.log`：从 CP41 冷启动开始保留的日志中没有该程序 core 或匹配 IRIS 错误。重启后只核对安装件，不把它重复计为播放。

### CP74 · 实体蓝牙接收端与内放旁路

- [x] `hdr-mojito/seat74.HaLOBedo/pair.qZN9yxXt/{send,receive}.log`，日用启动 `1a956e4a`。Y900 → 本机 A2DP aptX HD，经双端数字比对配对。连接时默认仍为内放；显式选蓝牙后自动切到 `y900-flat`，内放 PCM closed，活动图无 Speaker/EQ/compressor/limiter。默认应用发 970 Hz 左、1630 Hz 右，编码前两声道 −46.00 dBFS。两端传输 active，接收端从该蓝牙流直接读取 96000 帧，两个目标频点分别比同声道的另一测试音高 43.98 / 38.57 dB。
- [x] 断开蓝牙，**重设任何默认值前**已自动恢复 Speaker 和 `y900-speaker-balanced`。双端音量、输入/输出、可发现性和原配对集合验证一致。本次是电脑接收，非 USB、耳机声压、HFP 或睡眠测试。`pw-cat` 1.6.12 定帧采集结束走 sample_limit 分支，不设置仅播放才有的 drained；按自然退出、整帧数、空诊断及频谱判定，不计前几轮未走完整撤回的试验。

### CP75 · 扬声器实链、同电平对照与恢复

- [x] `hdr-mojito/seat75.qMfjYWrS/`，一次启动 `931cc5dc`。graph 40 在 deep SKTune 与原厂 SP 配对图前增加 Q15 转换和 `0x4017`。`inline1–4.log`、`treble1–4.log` 保持转换、SP、功放 575 和激励不变，五段按关→开→开→关切换。运行时 GET 确认开关、双声道掩码 0x6 及 600/1200/2400/4000 Hz。370/970/1570/2710/8930 Hz 在高输入段相对关态分别 −6.64/−3.64/−2.39/−2.59/−2.70 dB；6000、10910 Hz 差值小于重测波动。五个频区均有可重复的声学差异，不等于 Android 同格式、常开、听感提升或硬件保护。
- [x] `match1–4.log`、`step1–4.log`：只从 767 向下，6 个频点 64/128 步变化中位数 −6.07/−11.94 dB。256 步取四次信噪比均 ≥15 dB 的 1000、2710、6000 Hz，中位数 −24.20 dB。相对量由内置双麦测得，不是校准声压或 Android 运行时增益；未给功放加 24 dB。
- [x] `same-low.log`、`hf-{ab,pair,all,beat,nobass,rest}.log`：低频、高频和混合输入、原厂/局部/全通道 PSM 组合。84 次寄存器核对、462 个功放快照，错误和监视器写入均为 0。63 组实机反馈中各通道扣除初值的 ST 偏离次数 0/0/27/27/27/27。0、1 的静态读数不能单独证明没出声。
- [x] `recovery1–4.log`：五段关闭，6/7.14/10.9 kHz；以功放额外 −18 dB 补偿输入从 −20 到 −2 dBFS，前后各有低 12 dB 的短音。两档相较，高段中间 250 ms 额外压缩 2.80/2.89/2.89 dB，第三个低段差距回到 0.39 dB 以内。同期 ST 静态。这里只证明实际信号有动态响应，不能把它命名为热保护。
- [x] `lane{0..5}-{767,575}.log`：12 次逐路开流，实际读回另五路均为 `0xc3ff`，停流后 6×767。0/1 在 6 kHz、2–5 在 970 Hz 各有声学响应，最低 SNR 25.83 dB。0/1 的 6 kHz 峰段对前段归一后分别额外压缩 3.00/2.66 dB，第三个低段残差 −0.11/+0.06 dB。253 组六路 ST 仍静态。`one*` 预试不同步，未纳入。
- [x] `ordinary/normal{1..4}.log`：日用驱动、同一 PCM 哈希、同功放档、同双麦，ALSA 直接播放，SKTune 11120 B 成功，确认无 SP、无五段。额外压缩绝对值均 <0.08 dB；试验图对照日用图扣除前段后为 −2.78/−2.83/−2.94 dB，采样窗前后偏移 50 ms 方向不变。`ref*` 预试有一次同步未过，不计。证明两个图对峰段的处理不同，未证明差异由线圈反馈触发。
- [ ] **原厂保护验收不通过，不晋级。** 还缺原厂播放时各路 SYSCTRL2/混音器快照，以及在受控负载下、独立温度和电流电压量测对照的六路保护动作与恢复。真实低电平未验证热限幅；0、1 的动态阻抗也未证实。不能拿程序压缩、静态 ACF 或纯数字保护试验代替。当前 `/dev/sda16`（`userdata`）直接挂载为 Linux `/`；不要在本机切回原厂引导来取读数。
- [x] `ordinary/` 普通启动 `556fd978`：e2fsck=0、5 个在用模块与磁盘 Build ID 一致，拓扑哈希恢复、临时 VI 节点/钩子撤回。Greeter 与 Dux 截图正常，3840×2560@120，SDCard 挂载、Android ready。`daily54-amp.log` 中 48 kHz 实播通过 EasyEffects EQ→压缩→限幅至扬声器，六路分别 OFF→ON→ON→OFF，样本 31→32→33→36，无 fault/error/write，6×767。`final-runtime.log` 核对日用 PiliPlus 五项哈希全过；`media-journal-all.log` 自 CP41 起保留日志中该程序 core=0，未匹配 IRIS 错误。此启动不计额外播片次数。

### CP76 · 原厂写入来源、日用数字限幅、播放器复核

- [x] `hdr-mojito/seat76.OUIoRKMY/`，同一日用启动 `556fd978`。`geom.log` 旧 ODM 范围 393 块，现存 ext4 409 块；`superblock.log`、`linear.log` 显示 virtual A/B 的元数据 1 与现存布局相符。严格按逻辑顺序（system 6 段）建立独立只读映射，ext4 `ro,noload`，五个分区均正常撤回，未激活另一槽。`stock76b.log` 对应 4471 个原生/配置候选、363 个 APK 中 2032 个原生或音频 DEX 成员。HAL 和 PAL 哈希与样本一致。`hal-refs.log` 的 `set_all_aw_dev_volume` 只有导出、`.eh_frame_hdr` 和 `.eh_frame` 引用；其内部确实调用了 `pal_custom_mixer_ctl_set`，检查范围未找到调用外层方法的其他程序。无原厂播放音量读数，不能用静态点推得实际声压。
- [x] `live-links.log`、`ee-cfg.log`、`limiter1.log`：48 kHz 应用默认路由，6×511 降档。实测 EE 压缩器出口、限幅器出口及实际 Speaker monitor，未启用麦克风。低档对照不衰减；左/右/双侧 40 ms 脉冲最大驱动侧前后峰值分别为 +5.802→−1.509、+5.100→−1.500、+7.782→−1.509 dBFS（前级浮点）。限幅器出口与 Speaker monitor 的 56 个分窗峰值一致，单侧大信号同时压低另一侧。脉冲后 50–85 ms 前后级电平相同，650–710 ms 总链回到原低档。六路计数均有增长，无故障/写入，停流后恢复 6×767、原 profile 和原音量。以上是数字采样峰值和恢复，不是校准声压、模拟真峰值或音圈保护动作。
- [x] 从 `handoff31.YUyBnoth/movie-{232130,232235,232429}.log` 逐条复算，28 个不同文件，37 次成功，三种目标硬解共 33 次；High 10 AVC 两次软解后下一段分别恢复 HEVC、AV1 硬解；VP9 两次另计。在线 5695 实播见 CP38/39/41；本次未追加播放计数。`ordinary/` 五个实测安装件 SHA 匹配，CP41 以来保留日志 79004 条内核记录无匹配错误，PiliPlus core=0，桌面未锁、DMS 和 DroidLoom active、120 Hz、SDCard 挂载、0 ext4 错误、6 路下电。
- [ ] 原厂实际播放档位与六路物理动态保护仍未验收。0/1 具备声学输出，但未取得实时动态阻抗、受控保护触发及恢复证据。保留量产校准和日用上限，不把软件限幅当作放开增益的依据。

### CP77 · 2026-12-15，普通启动 556fd978，loom9

本节起 `E` = `hdr-mojito/seat77.c9nvoiUF/`。CP77–82 为同一启动的连续检查，不是六次冷启动。不同于 CP75 的 931cc5dc 试验图。

- Dux 6168 `9256e1ef`：边缘横向滚列保留焦点，手势和设置页简中核对，81 项定向测试及两入口 lint。`E/gestures04.png`、`E/settings02.png`、`E/dux-node.log`。用户已确认列滚动，勿再派 ColumnViewport。`E/cover-installed.log` 中策略 27 例通过、键盘有有效串口帧。未观察到真实合盖与掀盖。
- `E/iris-enc/enc2.log`、`enc2-summary.json`：video16 实际打开，H.264 High、HEVC Main 各 8 帧，256×192，Main10 不提供 EncSlice。`E/aba.log`：Firefox 音乐持续播放，可见/隐藏/恢复三段单核占用 93.43/14.05/107.87%，IRIS 活跃时间无增量。不要拿音乐播放作视频解码判据。
- `E/amp-touch-live.log`、`E/debian-tplg/checks.json`：出货拓扑与 m4 复建同为 87ab7a2b，日用 SKT 73042073，候选五段 eab8921b，勿互换证据。6×767。`E/touch-wdt/source-audit.txt`：实际 DT IRQ type 2 已是下降沿；WDT、checksum 策略仍是候选。`E/sleep/source-audit.txt`：同板三项 DPMS 补丁未在运行内核，不能据此开休眠。

### CP78 · 设置、推理和运动传感器

- `E/upgrade78.log`、`E/gaze-home79.png`、`E/gaze-settings78.png`、`E/gaze-advanced79.png`：Gaze 0.6.2-3 中文管理界面和授权后设置可见，限设置服务。`E/qnn-test3.log` 三个 ONNX 模型禁用 CPU 回退后 QNN 放置与合成输入对照通过；未验证真人准确率、低延迟、人脸模板封存或 PAM。
- `E/sensor78.log`：libssc 加速度和陀螺各 38 个样本，用户总线 `org.mojito.Sensors` 六轴有值，StepCount=0；未实走，不代替自动旋转物理复验。

### CP79 · Dux 6171 实装

- `E/desktop79/{build,install,activate}.log`：ARM64 9f7d6510，包哈希前缀 86b766b5；6170 包已核验作回退。35 个文件无修改，用户和 Greeter 配置通过。Dux 重新启动后可首开和关闭抽屉，Dock 首尾按下圆环完整。`E/first80.png`、`E/press80-pair.png`。不是整机重启，也不是动画或刷新率验收。

### CP80 · 帧时、按需计算与安全存储

- `E/drawer-6171-01.jsonl`：120 Hz、balanced；上/下滑各 59.3 次新帧/s，p95 18.82/19.13 ms；需分别定位合成器与客户端节拍。`E/npu80-install.log`、`E/npu80-cycle.log`：按用户单元安装并启用，启停 15/15、热态 5/5，重启单元后 132 ms，热调用 99/103 ms，结束 NSP 双域 off。未验跨冷启动。
- `E/htp-app/compare80.log`：stories15M Q4_0，HTP 真卸载 7/7，有非安全 CDSP 和 v79 skel 的打开证据。该组生成 HTP 918.86、CPU 3362.08 token/s，输出有数值分歧，不默认迁移其它应用。
- `E/ftpm80/live.log`：QTEE 5.2.0，qcom.tz.tpm 传输 0、服务结果 11、对象 0，QSEECOM 查询 −2；uefisecapp 对照也未得到对象。仅说明两条路径没有取得服务，不断言固件永远没有 TPM。已恢复原模块及 `/dev/tee0` 权限，ext4 错误 0。未注册 TPM、未封存、未修改认证策略。

### CP81 · DroidLoom，区分用户验收与新需求

- 用户确认微信 WebView 已正常加载。保留 CP52–53 兼容路径及 400 dpi。旧返回键通过功能测试，不代表满足左边缘对齐。原负责人续派有服务端 402 失败，不能把“已发送”算作接单或已实现。
- 当次只读检查：Android 定位开关 true、mode 3，GNSS AIDL、fused/gps/network/passive 名称在列；宿主 `droidloom-devices` 活动。未取得有效位置，不记录坐标。XDG 五目录与 Android 目录存在，未证实同一文件或双向分享。`resume82/droidloom/` 保留源码快照，非部署证明。

### CP82 · 「缩略图」身份与进度交接

- `556fd978`，UID 1001。`niri msg -j windows` 前台 id 24、PID 126948、`org.gnome.gthumb`；`/proc/126948/exe` 指向 `/usr/bin/gthumb`。`org.gnome.gthumb.desktop` 名称 `Thumbnails` / `缩略图`、`Exec=gthumb %U`，pacman 属主 `gthumb 4.0.3-3`，JPEG 默认同一条目。DSI-1 当时 HDR auto / inactive，未读取用户图片；这是身份核对，非新增 HDR 样图实验。
- `gthumb-hdr/` 已校验 GNOME gThumb 4.0.3 和 GTK 4.24.2 发布包校验和。板端仓库列出 vala 0.56.19-2 与 libultrahdr 2.0.2-1，未安装。先完成进度文档，尚未改应用或关联。`resume82/SHA256SUMS` 对应保留的三份采集脚本和 DroidLoom 核心源文件。下次接续见 `/home/kidult226/Y900/progress.md`。

### CP83 · 图库入口与原生查看器

- 从 CP82 的 `org.gnome.gthumb` 继续。原版 gThumb 4.0.3 的 JPEG 路径只显示 SDR 底图，HEIF 主动降为 8 bit；`E/loom81-gthumb` 用脚本转到独立查看器的验证不计 G5。飞牛导航与截图用作信息架构参考，不读取私有照片。
- 源码 `gthumb-hdr/gthumb-4.0.3` 新增日期、相册、人物和分类界面及 libuhdr 的异步 PQ 纹理。真板已安装仓库的 vala 0.56.19-2、libultrahdr 2.0.2-1、python-numpy 2.5.5-1 与所需 lapack。`cp85/gallery-deps.log`、`cp85/gthumb85-build.log`：ARM64 主程序启用 Ultra HDR、链接 libuhdr 与 sqlite3；未以编译代替窗口和面板验收。未覆盖发行版文件。

### CP84 · 推理准备

- `gallery/tools/clip_export.py` 以模型卡 MIT 的 TinyCLIP、固定 safetensors 校验值导出 1/4 张图、224×224、512 维 FP32，独立预生成 26 类语义向量。参见 `cp85/dispatch/GalleryLensAssets.worker.out`；主机公图对照不是板端结果。人物研究样本和认证服务分开，未经授权不扫描用户图片。
- `E/perf80.log` 旧板端合成输入：三模型 QNN 无 CPU 回退，默认建图合计 1010.764 ms、热态 p50 合计 5.140 ms；CPU 为 36.315／14.341 ms。不能以热态数字证明单张省电或登录可用。

### CP85 · 受阻项重新派工与实机取证

`P=cp85/`。启动仍 `556fd978`，loom9，根卷错误 0。主线独占设备，其他工作限定在主机各自目录。原 OpenCode 鉴权 401，另一路中断，均不作为交付。独立 OMP 交付在 `P/dispatch/*.worker.out`，五项 NAS 路由由实际工具记录确认，非仅接单文本。失败保留在受限目录。

- `first-live.log`、`hardware-state.log`、`board-contract.log`、`boot-links.log`：DSI 120 Hz，UID 1001，CDSP、Dux、DroidLoom 就绪，RTC 走时但年份 1970，系统 NTP 已同步。前摄 SC820ACS 和后副摄 OV02B10，未见第三颗传感器。
- `suspend/`、`touch/`：首读 pm_wakeup_irq 返回 ENODATA；只对无记录作区分，`suspend-after.log` 再读成功。RTC 和电源键 wakeup enabled，五个目标 masked，挂起计数均 0；板端候选 initramfs 归档摘要与原记录吻合，含 msm、panel、rtc、背光模块，早期规则文件 0。`touch-live.log` 120 Hz 四个 1.5 秒空闲窗口，双路欠载增量 0。没有实际触摸、模式切换或深睡尝试。
- `power/`、`power-live.log`、`privileged-live.log`：实载 qcom_battmgr 有 hold、release 和 shutdown，受限只读 GET 为 `[auto] inhibit-charge`、`ack auto input_suspend=0`；不热换模块，未切到禁充。历史稳定保持和过渡失败都保留，不以阈值文件推断当前启用充电上限。
- `protection/`、`mbdrc/`：0/1 功放温度码变化不等于音圈估计动态，2–5 有真实反馈。`mbdrc-live.log` 实机模块 82c6aa27、拓扑 73042073、当前空闲 6×767、无实验图和五段 GET。维持日用保护边界，不写增益或校准。
- `ring/`、`torch/`、`rear/`、`usb/`、`attention/`、`qtee/` 分别交付资源、温控、三摄配电、OTG、注视事件和服务发现的离线证据。`ring-live.log` 实载保留 28–29，SE8 禁用。`security-live.log` 无 TPM 枚举，QCOMTEE=m、TRUSTED_KEYS 未启用。不重试触觉复位、保留脚、QTEE 服务请求或热切换。
- `firefox/`、`guesthdr/` 离线工作不代表浏览器或 Android 已出 HDR。`E/loom81-share/` 与 `E/loom81-location/` 分别交付分享与按需定位补丁。`geoclue-live.log` 仅核对服务和 socket，不记录位置。
- WorkBuddy NAS 接手：CoverMcu85（I3/I4/I6、PM2）、SensorChannels85（X3/X5）、DrawerPacing85（UX7）、AmbientPolicy85（SN1）、FaceProvider85（AI2）。未取得新实物证据前不提升矩阵状态。后续以 `progress.md` 排序，由主线先用户态、后按单一变量决定重启；没有实物的笔继续延期。

### CP86 · 556fd978 / loom9 · 传感器、共享目录和图库实际推理

- `P=cp85/`。`P/cover-ambient86.log`：EVIOCGSW 与串口统计均开盖，SW_LID 唯一来源为 event5 的 Lenovo Yoga Tab Keyboard Switches，非 OCH1909；白灯 1/1。SSH 直接 ClaimLight 被拒；`P/ambient-shadow86-final.jsonl` 在图形用户单元里 4 次新读数 439–451 lux，亮度建议 90%，本轮只读。`P/ssc86-enum.json` 首个解析器将嵌套的标量当成列表，修复重测后 10 项属性，通过 1/512 查询确认 rgb、presence、offbody，sar 无 SUID。三次有界采样的 enable/disable 均有应答，1025 返回 packed 数据；仅见响应不足以推出各通道的含义。
- `P/loom-files86-onboard.log`：普通宿主用户与 Android shell uid 2000 在五对目录以随机新文件双向创建、读取、改名、覆盖和删除通过，未访问原文件。已落地的共享挂载不等于每个应用获授权，也不等于 ACTION_SEND 分享面板。使用 `P/files86.sh` 时须传为独立文件执行，不能让 adb 读走 bash 脚本的标准输入。
- `P/gallery-ort.log`、`P/compiled86.log`：编译并复用 HTP EPContext，禁止 CPU 回退。零输入 vision 单张建图 1109.266 → 152.938 ms；4 个模型均完成真实加载。`P/gallery-compare86.log` 中公开样本 CPU/HTP 1/4 张模式首项一致，最小余弦 0.99919。单张首结果 CPU 133、HTP 212 ms，热态中位 42.08、3.84 ms；四张首结果 323、260 ms，热态 164.37、14.85 ms。子进程峰值分别 94932/40040、118552/40516 KiB，不含 Python、DSP 和共享缓冲。电池正在充电，较短窗口内读数会滞后，不推算每张能耗。
- `P/gallery-onboard86.log`：平板 22 项目录回归通过。用公开照片实际验证无识别初次扫描、场景批量 4+1、无重复、同一人物两图与三张无人脸、拆分与撤销、移动和删除、增量单张、分别清除。未使用个人图片或认证模板。前台入口、后台监听和显示状态另验。

### CP91 · SEC1：QTEE → TPM 2.0 桥早期实机启动

- `R/cp91/qtee/`。沿用 loom9 7.3 缺少内核 `tee_client_object_invoke_func` 和 QTEE 服务枚举的事实，在隔离源码 `src/` 内接入原生对象接口。`tpm_qcom.c` 按 Qualcomm v5 使用 UID 81，真实服务返回版本、类型并通过 Linux TPM core 启动后才注册；无软件 TPM。原系统模块、引导镜像、TA、密钥和 PAM 均不改。
- 工厂包 205 个条目；双槽 tz 唯一 fTPM 字串均为 `InvokerIsFTPM`，不是已加载应用。官方 SM8750 公开包没有提供可确认的生产 TPM TA。`boot.log` 未见 EFI、ACPI TPM2、DT SML 或 TPM 事件日志；`qtee-inventory.log`（在 `cp91/`）显示 SCM 跳过未测试机型的 QSEECOM 自动枚举，但 CP80 直接查名也返回 −2。不要把跳过自动枚举当作唯一根因。
- `build.log`：Clang ARM64 `-Werror`、modpost 通过，未解析符号 0。`556fd978` 的正常模块 ID `20ff0aa9`；一次性启动 `ede1b29e` 实载 `6968ac66`，`tpm=Y`，3.840 秒 QTEE 5.2.0、3.872 秒 `transport=0 result=11 object=0`，与旧启动 12068 秒晚查一致。`-19` 是本地未注册状态，不是 TA 原始返回码。`started.log`、`post-boot.log`：无 TPM 设备，`/dev/tee0` 为 0600，gazed 活动且模板要求加密，无 PAM 集成。未进行封存、解封、认证或人脸录入。
- **重开条件**：厂商提供本 SKU 可用的已签名 TPM TA / 授权启动链，或发现经证实的新标准入口。先验 TA 身份、`/dev/tpmrm0`、能力及实际 PCR 来源，再用非生产样本验证跨启动解封和错误绑定拒绝。不能反复开相同对象、套用别板 TA 或放宽认证。

### CP92 · 日用音频、触控、NPU 与背光

- 下述路径相对 `R/cp91/`。`bd28a752`：`audio-trial/run4/verdict.txt` 为 ed4e4015 + eab8921b，同一启动 DSP GET 掩码 6、028/029 = 402a7853/662fef3a。四轮关开开关，370/970/1570/2710/6000 Hz 的关减开分别为 9.592/4.266/3.002/2.843/2.917 dB；重复差 0.118/0.247 dB。测量时 6×575，已恢复 6×767。这是五段确有作用，不是原厂保护或声压复原。`audio-trial/hi-fi.log` 切 off 再回 HiFi，默认、音量和静音保持，0x4017 与 SKTune 重开成功。
- `93dec1db`：`touch/restored-audio.json` 独立启动先回基线。`touch/modes.log` 实测 30/60/89.919/120/143.928 Hz，各两窗，下降沿、双 DSI 欠载增量均 0；这些窗口没有触摸 IRQ。`ssc-attention/board-touch.json` 实际连上 SSC，1、512 成功；camera_face_detect 不是 gaze，presence 也不等于注视。`daily/hold60.log` 旧充电门限混入 −245600 µA 过渡样本，自动撤回，`daily/release-after.log` 返回 auto。
- `5bed357c`：`return/started.log`、`daily/boot-pairs.log`、`daily/daily-snap.json`、`daily/idle-route.log`。只读绑定音频 ed4e4015、拓扑 eab8921b 和触控 c7e229d6；MBDRC 开、诊断 GET 关。播放建图、空闲关图，切换 HiFi 后再次 SET 成功。QTEE 已回 20ff0aa9。撤回：按 `daily/{audio,touch}/target` 定位本项板端目录，核对 `daily.conf` 与 `60-<项>-daily.conf` 为同一文件；在该目录以 root 执行 `bash once.sh deselect <项> "$(cat /proc/sys/kernel/random/boot_id)" <本目录 SHA256SUMS 的 SHA256>`，重启后核对基础模块；不热卸。
- `touch/npu-reboot.log` 与 `daily/npu.log`：两个启动各 5+15 条通过。非特权 HTP 运算、停用撤权（拒绝码 14）、重启单元后运算、空闲 nsp/nsp2 双域 off，安全节点保持 0600。并非拔电冷启。`ambient/real2.log`：自动 3391，手动 1489 后三次锁存，恢复自动 3391，退出回到 1158；`ambient/ordering.log` 为修复单元启动环后的 enabled/active。临时手动接管后用 `~/.local/bin/tb522fu-ambient resume` 恢复；退出自动模式用 `systemctl --user disable --now tb522fu-ambient.service`。下次图形登录另验启动顺序。

### CP93 · 交互、分享与安全服务

- `556fd978` 的回执在 `R/cp85/`。`edge86/evidence/seat-focus88.log`：桌面实际 presenter 088c1da0，Android 设置页，2.5 倍缩放，返回、移出、多指与鼠标 12/12。撤回见 `swapped88.log`。`location87/state90.log` 获有效、非模拟定位；`end90.log` 撤去精细和粗略权限、线程回到 0。`R/cp91/loom-bridge/board93.log` 在 `5bed357c` 复核 location87 服务与持久覆盖有效，未设静态位置。仅验证获授权的测试应用，不替其他应用授权。
- `gthumb89a-image.log`、`gthumb89a-toggle.log`、`gthumb89a-sdr.log`：测试版 gThumb + 私有 GTK，自动模式打开 Ultra HDR 实拍样本，窗口输出 SDR，聚焦全屏后 10 bpc、CS=9、EOTF=2；普通图全屏不激活，原地 HDR→SDR→HDR 和退窗恢复。没有面板光度读数；`pq86/window89` 为未上板的窗口候选。`motion88.log`、`rapid89.log`、`scroll90.log` 可复用前台进入分组、连续点击、滚动位置回归证据。保留图库低优先级，不把这几项当作横滑验收。
- `5bed357c`：`R/cp91/loom-bridge/entry93.log`、`android-to-linux.log`：桌面发送入口已安装，Android 分享到 Linux，取消未写入，保存后 3 PNG、3 TXT 字节一致。反向旧版 shell 写外部私有目录为 2000:1078、2770，应用无法读取清单；am start 零退出不代表选择器出现。需改为应用私有入站并核实回执和实际收件。
- `R/cp91/keyservice/findings.md`：原厂有 KeyMint HAL 线索，DroidLoom 实载 `keymint-service.nonsecure`，不是硬件 KeyMint。块层硬件包裹密钥不能替代 TPM 封存；当前 Gaze 需要 TSS。没有加载其他机型 TA，未降低认证策略。`daily/accept94/armed.log`：旧日志有 7 次背光归零与恢复，没有对应的盖状态和锁状态，已启动临时只读观察器，真实合开盖仍待验。

### CP94 · 5bed357c / loom9 · 限时供电、三摄、测温和分享

下述原始记录在 `R/cp91/daily/accept94/`。仅这一启动装载了后主摄读 ID 及补光灯 ADC；未写引导、校准或 EEPROM。

- `charge.log`、`power-session.log`：按需服务已装，`qcom_battmgr` 未热换。SDP、低背光、95% 电量，禁充过渡仍有 −302 mA；稳定窗 5 次净电流均 0，60 秒到期释放，GET `ack auto input_suspend=0`，临时定时器归零，自动亮度已恢复。不等于 PD、高负载或拔线已验，不常开。
- `c1-dt.log`、`c1-id.log`、`c1-classified.log`：5-0036，24 MHz，寄存器 0x300a 读 0x560d42，0x300b 低 16 位 0x0d42 匹配 TXD OV13B10；验证器输入要去掉内核设备前缀。结束时 MCLK 19.2 MHz、L8B/L10B/L11B/L16B use 均 0。尚未取帧或驱动 AF。
- `l2-once.log`：ADC 5 通道，PM8550 NTC 处理值 31.383°C（未做原厂标定），VPH 4.299327 V，电池 4.351 V。未开灯。`R/cp91/flash-safe/REPORT.md`：共享 switch2 不能推断路由；主线 torch 关掉硬件超时，且与原厂电流步长不同，缺自动关断证据。
- `R/cp85/share87/`：APK `9edcc575`、CLI `141fc51d`。旧版外部暂存改为应用私有入站。桌面入口只给有显式默认且已安装的类型增加推荐；`pair-installed.log` 验 Dux Files 54 个默认值和 mimeapps.list 均未改变，覆盖 18 个推荐类型。`entry-tests.log` 79 项，`companion-tests.log` 41+66+45 项。传输归档前的 adb 要用 `shell -n`，防止读走标准输入。
- `one-report.log`、`recv-final.log`、`limits-and-return.log`：从桌面文件入口和包装器到 Android 系统选择器，验收应用核验单图、纯文本、两文件加文本；1/2 条临时 URI 授权，关闭后 0。返回取消未新增接收记录。控制字节文本 65536 可启动选择器，65537 被拒。反向取消无新增，保存后累计 4 PNG + 4 TXT 全部逐字节一致。`run-as` 在容器不能 setegid，用验收 UI 和仅计数/布尔的收件记录复核。白名单 30 分钟到期，过期文件下次分享清理，不声称取消即时物理删除。
- `clean-final.log`、`empty.log`：已按样本摘要清理这次实验的旧、新暂存、回执及下载样本，卸载验收 APK，保留用户分享应用。撤回桌面入口：在用户 `~/.local/libexec/droidloom-share` 执行 `python3 desktop/install.py uninstall` 后 `update-desktop-database ~/.local/share/applications`；旧版 APK 与 CLI 在 `R/cp85/share87/dist/original/`，只能成对切换，旧版反向分享不可用。
- `display-rehearse.log`：`R/cp91/display-recovery/` 两个模块在平板私有挂载空间演练和撤出成功，原模块摘要未变。显示实载另记。`R/cp91/keymint-info/findings.md`：Denial 宿主 OneKeyMint 代理会先注册身份及按情况协商共享密钥，不作为无副作用硬件探针；没有改动认证后端。

### CP95 · 81d26ee2 / loom9 · 双 DSI、Greeter、背光与盖状态

`R/cp91/daily/display95/`。这是一次性启动，不作为长期启用或物理回显结论。

- `started.log`：实载 msm `c3a0a4c4`、panel `6333c211`、keep_panel_on=Y，原路径只读绑定。触控 `c7e229d6`、五段 `ed4e4015`、QTEE `20ff0aa9`。`handoff.log`：用户进入桌面，niri 120 Hz；`after-user.log`：自动亮度随登录启动并应用 81%，手调后暂停，后续实测 1241/4095 不被改回。
- `user3.log`、`user30.log`：空桌面 3 秒一次、30 秒三次；`greeter-light.log`：登录页 toggle→toggle、idle→resume→紧跟 toggle 两组，背光 1241→0→1241，DPMS 始终 On。`greeter3.log`、`greeter30.log`：另验控制器真停 3 秒和 30 秒，恢复 119.997/119.998 Hz。每轮 37 个 DRM 序列时间戳，双路欠载、触控坏帧和系统挂起计数均 0。`greeter-after30/greeter.png`、`long-after.png` 仅证实合成器内容，不能替代实屏确认，不启用深睡。`niri msg action quit` 的 IPC 返回 EOF，但 `greet-return.log` 证实前台是新的 greeter，未重复退出。
- `observer-installed.log`：主机默认 Python 无 dbus，改用板端 `/usr/bin/python3`，34 项通过。`E/cover/y900-lid-accept.service` 安装为用户单元并启用，图形登录后订阅实际 blank 日志，最多 12 小时，随会话停止。成功时把盖状态、Dux 安全锁、logind 锁、关屏前亮度及掀盖恢复写入 `~/.local/state/y900-lid-accept/receipts/`；不会代替用户开盖、解锁或改亮度。`pre-leave.log` 只有开盖态，未验实际合开。撤回：`systemctl --user disable --now y900-lid-accept.service`。显示试验入口已消费，重启自动撤回两个显示模块及 keep_panel_on 参数。

### CP96 · 后主摄第一次成像与三摄共存

记录在 `R/cp91/daily/capture96/`，构建入口 `R/cp91/rear-capture/build.sh`，均为 loom9。一次性试验入口在执行前删除，不在线卸载设备树。

- `484474d0`：`first.log`、`link-state.log`。单个 overlay 虽然能读到主摄，但 PHY2 的 ISP supplier 一直 dormant，CAMSS 也 deferred，服务超时。`e098795f` 通过 `return1-state.log` 验证自动撤回、恢复前副双摄，且 CP95 的显示驱动已回到 msm `48456390`、面板 `8e725791`。取消演练残留的私有 once.conf 已改为取消时同步撤去，`v2/boot/stage.log` 验晚加载拒绝和重新布置。
- `cc569e7e`：复用前摄的两段加载顺序，先绑定 TXD OV13B10 及 PHY2，再发布 ISP port 2。`v2/verify.log` 447 项；`v2/boot/startup.log`、`idle.log` 实载 dt `3161b869`、sensor `152b263b`、link `4e541c19`。`first.log` 4208×3120 GRBG RAW10 每帧 16423680 字节，8 帧连续、另 8 帧摘要各异且非纯色，摘要管道有一次约 64 ms 间隔，未保存图像。`streams.log` UID 1001 顺序切前摄、后副摄、前 RAW、主 RAW、主摄预览各 32 帧，均无跳号，主 RAW 31.18 fps。每次两路 CCI、ISP、三路 PHY 回挂起，7 路相机供电 use、12 项 ISP 互连投票均 0，MCLK2 回 19.2 MHz，Titan 关。不是多摄同时流。
- 此次为一次性驱动；主摄有画面，但 `tb522fu-camera-isp 0.7.2-2` 没有主摄 helper，且新顺序把同为 `@36` 的后主摄排到前摄之前。下一步按完整 CCI 路径选择、补 Q7 增益、横屏、重开和日用，另验 AF 和图像质量。
- `R/cp91/qtee-parity/verify-parity.log` 与 `findings.md`：14 项离线复核，驱动与高通 TPM v5 的 UID、操作、输入输出顺序一致。结果 11 没有公开的 IClientEnv.open 专用解释，不当作确定拒绝或缺失。仍按 CP91 重开条件，不用其他设备的 TA。

### CP97 · 三摄日用启动、回退与合盖观察器

证据 `R/cp91/daily/accept97/`。`isp-build.log`：板上构建私有 `tb522fu-camera-isp 0.7.2-3`，Q7 128–1984，黑电平 4096（RAW10 64），前摄和副摄 Q4 未改变。`isp-install.log` / `profile-target` 保存旧版及主摄两份配置摘要。`cc569e7e` 首次实拍横屏后撤掉临时三摄，`dual.log`、`dual-braun.log`：旧双摄和新 ISP 可拍，明确要求三摄时正确报缺少主摄。摄像头不能用 `@36` 或 `ac7b000` 区分前后，必须区分 CCI bus 0 和 1。

- `controls/`：`verify.log` 448 项；把 V4L2 挂起时设置的控制量在写完模式表后、开流前重放。`9807f8d0` `replay.log` 验 VBLANK 3272 和 76，各 16 张 RAW 无跳号，15.62 / 31.11 fps，退出恢复 76。`streams.log`、`braun.log` 前后切换通过。`select-daily.log` 检查基础服务和模块散列，选择、撤回、再选择，单次入口和日用入口互斥。
- `7e0bfe29` 正常启动，无试验标记。`daily.log`、`match-daily.log`：60-rear-daily.conf 预加载返回 0，实载 dt `3161b869`、sensor `f8bb5fc2`、link `4e541c19`。`daily-raw.log`：主 RAW、前、后副、后主预览各 32 帧无跳号，31.18/31.49/31.66/31.23 fps。`daily-braun.log`：三摄照片 4208×3120、3264×2448、1600×1200，预览与照片对照仅前摄镜像，无 EXIF 旋转。`daily-idle.log`：三 PHY、双 CCI、ISP 归挂起，七电源、12 带宽投票归零，Titan off。不是同步流，不等于自动对焦或逐机色彩验收。
- 撤回驱动：按 `controls/target` 定位板端目录，以 root 执行 `bash daily-camera.sh deselect`、`systemctl daemon-reload`，重启后核实仅双摄。不要热卸 overlay。`boot-pairs.log` 与 `daily-snap.json` 同时核对五段开启、六路 767、触控日用、旁路释放；`seat/session92.log` 经 Greeter 回到 120 Hz、VRR 关。
- `seat/session-initial.log`：观察器虽 enabled，但图形目标默认给它加了相反的顺序边，登录时 systemd 为解除环删除了该作业。`seat/lid-order.log` 按自动亮度服务的方式显式排在 graphical-session.target 与 DMS 之后，`systemd-analyze --user verify`、实际依赖和启动通过。`seat/lid-live.log` 已订阅，只有开盖状态，不是合盖试验。

### CP98 · 会议路由与切镜 · 7e0bfe29

`R/cp91/daily/accept97/meeting-link/`：`tb522fu-camera-isp 0.7.2-6` 将前摄在内置相机中排首，重新申请时恢复 CAMSS 链路。`metadata-landscape.log`：三路 640×480，PipeWire transform=0。`denial-pre.log`、`ff8.log`、`denial8.log`、`ff9.log`：Denial 后主→前→后主真实触控拍照，Firefox 在独立配置的本机回环中选择前摄、接麦克风、再按设备 ID 重开；末轮 PHY3 + CCI0 bus 1，640×480 VP8 解码 101/62 帧，Opus 212/138 包。`handoff.log` 未见链路设置失败。此版尚未校色，也不证明自拍成片镜像。

### CP99 · 双簇容量与 EM · 7e0bfe29

`R/cp91/daily/accept97/performance/`：`factory-vs-loom9.log` 中原厂 FDT 6×1792 和 2×1894，loom9 未带权重。`domains99.log`：debugfs 两组 EM 各 16 档，SCMI 暴露 16 / 14 档，最高分别 3532800 / 4089600 kHz。EM 的 4320000 不是本机可用的调频档位。8 核均报 capacity 1024，EAS sysctl 无读数，不能宣称已用 EAS。`relink1.log`：按本机权重重链接 Image `49286eff`、DTB `0be1bbc2`，检查嵌入 DT 和 initramfs，通过构建但未刷写；不与相机驱动试验混跑。

### CP100 · 平衡模式 SoC 热点 · 7e0bfe29

`R/cp91/balanced-thermal/`：`power-profiles-daemon 0.30-5` 板端构包，34 项通过。`install.log` 实载与安装二进制哈希一致，开机服务启用。仅在本机板型与 balanced 下按 47 路 SoC 热区最大值每 125 ms 控制两簇 CPU / GPU，低温也限峰，51°C 起收紧，66°C 请求最低档，回落留 4°C 滞回逐级恢复。既不替换显示温度也不移除内核过热保护。读数失败保守限频。

- `load1.log` 每 50 ms 另行采样，稳定段、Prime 单核 3 秒、八核 5 秒、八核 + GPU 6 秒、恢复段峰值分别 64.1、61.7、61.4、62.1、58.8°C；短测，不承诺任意负载或环境下无过冲。`switches.log`：停止服务恢复 3532800 / 4089600 kHz、1100 MHz，切节能、性能、平衡后仍为平衡。回退包为 `install.log` 所列板端 `arm-ppd/power4` 的 0.30-4，回退会撤销此温控。

### CP101 · 三摄色彩与镜像、自动亮度反馈

- `R/cp91/camera-color/`：`install.log` 实装 `braun 2026.12.06.r15-2`、`tb522fu-camera-isp 0.7.2-7`。`isp/verify.log` 三组各 6 个白平衡点、8 组校色矩阵；未做逐机阴影标定。`raw-live1.log` 与 `raw-trial.log` 将预览、照片、libcamera 分别和同相机 RAW 绿像素比对，前摄镜像相关系数 0.9670、0.9637、0.9918，后两摄保持正向。主摄旧排列下照片偏紫（`live1.log`），本次按 BGGR 读回，照片 RGB 均值 50.08/44.14/42.36，非色卡准确度。`9bbbf1d5` 的 `driver/select-daily.log` 已选择下次日用配置，未计另一次重启验收。`ff-live1.log` 会议首次方向未通过，`seat-current.log` 当前缩放 3.0，旧版验收脚本固定 2.5，另验。
- **SN1** 用户确认自动亮度已生效。板端 `~/.local/libexec/tb522fu-ambient` 与 `R/cp85/ambient/tb522fu-ambient` 同版 `01678c4a`。当前合并更新 350 ms，自动写入间隔至少 1 s，死区 2 个百分点，对数映射 12%–100%，1000 lux 封顶；手动接管后 `tb522fu-ambient resume` 恢复。`shadow --interval` 仅观察，不改自动写入。**UX8 低优先级，按用户要求只列待办**；不改现有服务、参数和桌面。

### CP102 · 六路外放、硬件密钥试验与顶栏旁路待办 · 9bbbf1d5

- **PM5 → UX9**：本次只登记。CP94 仅验 SDP 低负载 60 秒和到期释放。本次供电端口的 UCSI 报 PD，但电池管理器报 SDP，不能据此算作 PD 带载通过。先以实物确认 PD 协商、持续带载旁路、拔线和重启恢复正常充电。全部通过后再给 Dux 顶栏加独立按钮，单击直接开启、再按关闭，状态以服务和硬件回读为准；不默认开启，不在重启或重新插线后自动续开。
- **A1 / A3**：`R/cp91/speaker102/lanes8.log` 在 639 档逐一隔离六路，0/1 测 8930 Hz、2–5 测 970 Hz，麦克风相对静段同频余量最低 20.09 dB。`lanes7.log` 第五路在更低测试档未过 15 dB 门限，保留失败记录。`compare7.log` 同输入按平衡、短释放、短释放、平衡对照，内放输出监视器峰值均 −1.5 dBFS；低频脉冲后短释放组中高频恢复更快，不能当作校准声压或六路音圈保护。两轮均已恢复平衡预设和 6×767；功放温度码与音圈温度分开计。
- **SEC1**：`R/cp91/keymint102/caps-live.log` 有 SPSS 启动能力和 ICE 包裹密钥调用，Keymaster 查询 −2，无 TPM 节点。`hwseal-live.log` 通过高通 SCM / HWKM 生成包裹密钥，由内核派生密钥对随机样本作 AES-GCM；同次启动解封正确，错密钥及篡改标签被拒，模块已卸载，UFS 未切换加密。不是 TPM、PCR 绑定或 Gaze 验收，不改 PAM。

### CP103 · Gaze：先密码登录，后仅供 Dux 锁屏

`R/cp91/gaze103/`。`9bbbf1d5` 实装 `gaze-y900 0.6.2-4`。`native-test.log`：PAM 96、服务 190、GUI 26 项通过；另有 `session-test.c` 验初建竞争、错误口令、篡改、截断、缺失和租约结束。`first-gui.png` 是用户登录后管理页，不是解锁证明。`lock-offline.log`：停止 gazed 后 Dux 保持安全锁定，人脸通道拒绝、不增加密码失败计数，密码解锁成功；`first-ready.log` 未录入时同样拒绝。没有录入、替代或保存任何真实身份模板。

- 只有本地 `seat0` 账户通过原 greetd 密码链才提交密钥。新增两处 `optional pam_gaze_session.so` 不是认证放行项。Argon2id + XChaCha20-Poly1305 包裹随机模板密钥，文件 root:0600，gazed 禁用交换和 core。模板明文不持久化；不等于防离线猜密码、可信启动或 TPM。**改登录口令前须规划重新封装或重新录入**，旧密钥不会自动改绑。sudo、SSH、冷登录均未加入刷脸。
- `07960f88` 的 `boot-previous.log` 用旧包清单比新安装件会产生差异；正确验证为旧清单对 `orig/`、新清单对安装件。`installed-mtree.log`、`R/cp91/display105/service-policy.log`：新版本 /usr 文件与 pacman mtree 相符，旧版 15 个文件对存档一致。`048e9e39` 重启后、每次注销及强杀桌面后均为 `password-session-locked`，口令登录后为 `password-session`。gazed 租约断开即结束，systemd 换 PID 是设计行为。密钥包摘要跨重启相同，未查看其内容。仅靠 `IsCameraAvailable` 不能说明成功取帧。
- `rollback-verify.log`、`R/cp91/display105/fallback-state.log`：板端 `/var/lib/tb522fu/gaze-pre103.Ol1G4z1c/` 保留 `greetd.orig`、`config.orig`、0.6.2-3 与 0.6.2-4 包。若须退回，核对当前 greetd 与 `greetd.new` 一致后先恢复原 PAM，停止 gazed，恢复旧包及对应原配置、重载 systemd 并启动；旧版仅设置模式，保留加密数据，绝不改明文。已验回退件，未实际降级。

### CP104 · 跨重启硬件包裹密钥，不是 TPM

`R/cp91/keymint102/crossboot/{generate,reopen}.log`：`9bbbf1d5` 的随机已知答案样本在 `07960f88` 通过高通 SCM/HWKM 重新准备、派生和 AES-GCM 解封。两个启动均拒绝错密钥和被改标签，ICE 版本 04000003。未改 UFS 加密、写密钥槽或触碰身份数据。试验模块卸载，taint 未变，ext4 错误 0，相关平台告警 0。仅证明本机随机样本跨正常重启；没有 TPM TA、PCR、开机完整性或防回滚保证，不作为 Gaze 后端。

### CP105 · 双向接管：桌面注销、登录页再登录与异常退出

证据 `R/cp91/display105/`。**实屏反例优先于截图**：`9bbbf1d5` 首次登录走临时 tty8；桌面注销后登录页截图正常但实屏黑，重新登录后实屏花屏。`route.log`、`fault-kernel.log`、`fault-kms.log`：旧协议每次开机只处理一次。4720.040、4780.352 秒两次 `panel_disabling`，每次两个 `DISPLAY_CLOCK_PARK` 和一次重新发 PPS。此时 DPU 状态和截图看似正常，不能据此宣称面板正常。`07960f88` 重启先恢复旧首登路径。未把同场的 PAM 测试、DroidLoom 或主题读权限当作面板断链原因。

- `niri-y900-dsi.patch` 基于 `7cc02b16`。只对 DT 精确匹配 `lenovo,y900`、有活动 `DSI-1` 的原子 DRM 设备，在 niri 退出时同步解除原会话平面，再暂停 DRM，避免 Smithay 析构时关断内屏。`integration/` 改为同一 tty1、每次启动都有独立可重建配置，恢复内置 Dux greeter，撤下单次 FIFO、tty8 和返回定时器入口。保留原 DRM 节点等待和背光规则；单独合并配置文件短时密集写入，避免三项 greeter ACL 的路径单元被限流停用。
- `tty-private.log`：`cargo test --frozen -p niri --lib backend::tty::tests` 14/14。第一次被无关 rust-analyzer 的 Cargo 缓存锁阻塞，以独立离线缓存锁运行，未终止其它项目。`build-arm.log`、`prepare.log`、`install.log`：平板原生 `makepkg`、两套 `niri validate`、连续两次 guard prepare、systemd 检查、安装包 17 文件核验通过。`niri-dux-touch 26.04.r3226.g7cc02b16-2` 二进制 `8b327b48`。未刷引导、未更换显示模块，未触发 CI。
- `048e9e39`，loom9，MSM `48456390`、面板 `8e725791`。`summary.json`、`desktop-4-timeline.log`、`release-state.log`：登录页 1 → 桌面 16 → 正常注销到 27 → 再登录 53 → SIGTERM 到 64 → 再登录 84 → 桌面 SIGKILL 到 92 → 登录页 SIGKILL，greetd 自动重启到 111 → 再登录 131。共 5 次登录页 XR24/2.5×、4 次桌面 XR30/3×，均 tty1、3840×2560@120。按 9 个状态各测 37 个 DRM 序列，119.995–120.017 Hz，最大间隔 8.336 ms。每个采样只在接管后打开 DRM，未跨切换持有 fd。全程 1 次开机点屏、1 次 PPS、每条 DSI 仅启动 1 次、0 关屏、0 时钟停放、双路欠载 0。正常及 TERM 共 6 次释放，强杀不经过析构，不混为同一条路径。
- 验收陷阱：`niri msg action quit -s` 会在回应前断管，**先看实际前台会话，不重复退出**。Dux IPC 可先于 Type=notify 就绪。强杀后旧 IPC 文件仍可能存在，不能用 glob 要求只有一个文件；按当前 UID、活 PID 和实际监听 socket 取证，见 `replacement-sockets.log`、`replacement-journal.log` 和 `seat.py`。本轮只证明合成与硬件扫描时序，用户实屏双向观察、实体合盖和长时睡眠仍待验。
- 回退：`fallback-state.log`。板端以 root 在 `/var/lib/tb522fu/boot-loom9/desktop/handoff105/` 执行 `sha256sum -c ROLLBACK.sha256`，还原 `previous/` 中的 `90-y900-handoff.conf` 和 `95-y900-handoff.hook` 至原 systemd greetd drop-in 与 pacman hooks，撤出新增 `y900-greeter-access.service.d/50-profile-bursts.conf`，用 `pacman -U` 安装清单指向的 `handoff34` 旧包，`systemctl daemon-reload` 后正常重启。旧 `y900-vt-trial` 仅保留作回退，退回后仅首登有保护，勿循环注销。校验了回退文件，未切回故障版。

### CP106 · 双向接管时的背光归属；上游 PHY 线索仅备查

- **D1 / PM2**：`048e9e39`，仍是 CP105 的 loom9 和 `niri-dux-touch 26.04.r3226.g7cc02b16-2`。`R/cp91/handoff106/`。上一会话可能在背光为 0 时退出，下一账户不能依赖它的运行目录。每次进入 greeter 以及启动桌面锁屏监视器时核对前台会话与盖状态；开盖且继承黑屏时恢复，已亮时保留亮度，合盖不点亮，不解锁、不切 DPMS。观察器同步更新校验摘要。`native.log` 板端 38 项、`local-tests.log` 主机 38 项、`observer-cases.log` 观察器 7 项通过。`gate-applied.log` 验 guard 及 greeter 实际生成的 KDL，`user-applied.log` 同桌面 131、同 niri PID，背光 1613 不变。仅重启用户侧两项监视器，未再注销或重启。CP105 九次会话不计作此次新增背光分支的实屏复测。
- **撤回本次背光改动**：板端 `/var/lib/tb522fu/boot-loom9/desktop/handoff106/previous/` 内按 `../before.sha256` 核验，恢复 `tb522fu-greeter-light`、`niri_overrides.kdl`、`original.sha256` 到 `/usr/local/libexec/`、`/etc/greetd/`、`/usr/local/lib/y900-handoff/`，再运行 `guard verify`。用户侧从 `~/.cache/y900-daily/cp106.3JiiI5FA/previous/` 成对恢复 `tb522fu-power` 和 `y900-lid-accept` 至 `~/.local/libexec/`，重启 `tb522fu-lock-idle`、`y900-lid-accept` 用户服务。回退件已核验，未回退。
- **DSI1 · P2 延后**：[lumag/msm ad98aa1f1119](https://gitlab.freedesktop.org/lumag/msm/-/commit/ad98aa1f1119e37a4795f5f9ce0c3e068c4947bc) 在 `dsi_7nm_phy_enable()` 首次使能 PHY 时补写 `PLL_SYSTEM_MUXES = 0xc0`，解决上游 Y700 Gen4（SM8750P、NT36536、双 DSI）有背光无图像的问题。下次更新 Y900 显示内核时先核对是否已有等效写入，再决定是否回移。与 CP105 的会话退出断链分开判断；未应用此提交，未改显示驱动。

### CP107 · Gaze 取流与当前口令会话 · 048e9e39

- `R/cp91/isp107/`：`install.log` 安装 `tb522fu-camera-isp 0.7.2-8`，31 个文件校验无差异；`80-tb522fu-camera.conf` 将 gazed 的 libcamera 指向板级 ISP。`installed.log` 与 `sandbox.log` 分别用已安装库及服务限制条件复测 `front_stream_and_reopen`，每次两轮各 8 帧 BGR 638×480，SC820ACS / PHY3，释放后可重开。沙箱下无法读家目录配置或写着色器缓存，不妨碍本次取帧。`installed-post.log` 三摄 helper 在位。
- `deployed-summary.log`：保留原 gazed PID 21182 与 `password-session` 租约，未重启它；当时未载入新库，另有消费者映射旧库。新会话的实际 gazed 加载、真人录入和解锁仍待验。`package-pre.log` 已核对上一版 `0.7.2-7` 包；回退时应同时撤出新增的服务环境片段，在下一次口令登录时切换，不强行终止有效租约。

### CP108 · 内放压缩恢复、切路与撤回 · 048e9e39

- `R/cp91/speaker108/`，loom9，EasyEffects 8.3.3-1。仅将两个内放自动加载项（空 profile 和 Internal speakers）改用 `y900-speaker-clear`。沿用原 EQ、阈值、压缩比和 −1.5 dBFS 限幅；释放 210 → 70 ms、保持 10 → 0 ms、补偿 10.5 → 9.5 dB。不改 ADSP 五段 MBDRC、内核、功放校准或 767 上限。
- `abba3.log`、`../speaker102/seat.py`：同一输入，六路在测试档 575，平衡/清晰/清晰/平衡。相对各自脉冲前电平，370 Hz 脉冲结束后 45–105 ms，板载麦克风测得 3840 Hz 平均压低量 5.69 → 2.23 dB，8930 Hz 为 5.45 → 2.88 dB；四轮输出监视器峰值均 −1.50 dBFS。这是短时恢复改善，不是声压提高、全音域校正或主观听感验收。
- `profile.py` 与 `seat.py` 校验通过。初版在 EasyEffects 主进程抢占实例前查询会超时，现先等待同 PID 的 PipeWire sink 和 meter。`select3.log`、`revert3.log`、`deploy3.log`：切到临时空输出自动选 `y900-flat`，回到内放分别恢复新、旧、新预设。只验路由，不充当本轮实物蓝牙或耳机测试。`daily-proof.log` 的压缩器文件当时仍为旧值，不能用它证明落盘。`persist3.log`、`persist-audio3.log`：再次干净重启 EasyEffects，回读 release=70、makeup=9.5，真实播放和麦克风回采通过，监视器峰值 −1.50 dBFS；停止后六路恢复 767、PCM closed、power=0，错误和故障计数均 0。未重启设备。
- **撤回已实测**：平板用户在内放空闲、音量与话筒均为 100% 且无录放时，在 `~/.cache/y900-daily/speaker108.koF2nkOG/` 执行 `python3 -B profile.py revert`。两项自动加载恢复 `y900-speaker-balanced`，重启效果器并验证切出切回；`select` 重选清晰。若缓存清理，脚本原件在 `R/cp91/speaker108/profile.py` 和 `R/cp91/speaker102/seat.py`，应放在同一目录。`profile.py` 不适用于手工改动过的预设。
- **A3 继续冻结**：0/1 两路高频缺动态阻抗和音圈温度的有效反馈。六路发声、芯片温度码、数字限幅和压缩恢复都不能代替校准 V/I、独立温度、保护触发与释放、原厂档位和声压对照。不得为补响度撤限。

### CP109 · 3× 帧率基线及 P0 → P2 实施顺序 · 048e9e39

- `niri-dux-touch 26.04.r3226.g7cc02b16-2`、`dux-shell-touch 2.1.0.r6171.g9f7d6510-2`，DSI-1 3840×2560，逻辑 1280×853、3×、VRR/HDR 关闭，平衡档 `power-profiles-daemon 0.30-5`，当时 GPU 上限 734 MHz。实测 DRM vblank 119.99 Hz。一次非触摸采样中，按首末 primary framebuffer 变化计，niri 工作区往返 47.0/46.5、概览开关 43.9/52.2、Dux 控制中心开关 48.3/94.0、抽屉开关 32.9/78.8 次新帧/秒。抽屉打开 19/21 个间隔跨三拍，关闭 32/42 个间隔仅一拍。含启停空隙；非手指滑动、非每窗口独立帧率。面板扫描正常，不证明触摸专属锁帧。
- **旧对照勿混用**：`E/drawer-6171-01.jsonl`、`E/trace02.{frames,jsonl}` 在 2.5×，约 240 Hz 为合成事件，不是 NT36536 采样率。`R/cp85/drawer/pace/niri-frame-pipeline.patch`、`R/cp91/drawer-gpu/niri-blur-cache.patch` 是独立候选，不算上机。后者不与改变模糊区域几何的 bbox 补丁直接叠加。P0 保留 CP105/106 的双向接管和背光行为。
- **P0 / UX7：同条件先量再改**。① 固定 3×、120 Hz、相同背景、特效、电源档与负载，区分实际手指、合成触摸、鼠标滚动和松手惯性，分测抽屉开关/上下滑、控制中心、工作区和概览。② niri 最多提前排一帧，验证 pending/queued 交接、空帧、提交失败、输出停用、锁屏和恢复；不靠忙轮询。③ 优化 Dux RenderControl、QtWayland 帧回调与 GPU fence 的重叠，保持缓冲区所有权和显式/隐式同步，不能跳过未完成的写入。每步单独 A/B，报告输入至呈现 p50/p95、每窗口 presented 和实际换帧、掉帧与连续重复帧；120 Hz 预算 8.33 ms，不能拿刷新率或动画 tick 作新帧。延迟恶化、画面撕裂/残帧、回调停摆或两半屏异常即撤本步。
- **P1 / UX10：降低重绘成本并保留热约束**。① 静态背景与重复区域复用模糊，底图、输出几何、缩放和滤镜变化正确失效。② 触摸或动画短时加速，结束、超时、切电源模式及锁屏均回落；不得越过热约束，不改平衡档 70°C 目标。③ 毛玻璃、阴影等效果独立低分辨率渲染，文字、图标、细边框、触摸反馈及最终输出保持原生。同步对照 GPU 忙时/帧、频率、热区最高值、功耗、帧间隔与静态画质，检查圆角、残影、缩放切换和空闲唤醒。
- **P2 / UX11：仅在动画超预算时降内部精度**。以帧时和滞回控制过渡层 3× ↔ 2×，不改应用布局、触摸坐标和面板模式。正常结束、手势取消、中途反向、减弱动画、切屏或锁屏后恢复原生。对照连续快滑、缩放、急停和静止末帧，检查文字清晰度、锐度跳变、显存和输入时延。P3 全桌面以 1280×853 渲染再放大不在实施范围。

### CP110 · 内放连续换轨与高音反馈复核 · 048e9e39

- `R/cp91/speaker108/app-reopen110.log`：loom9，CP108 清晰预设。mpv 通过 PipeWire 分别播放合成音乐和人声，每次 5 秒，测试流衰减 22 dB。两次各 7 段立体声链接均为 2 条，只有效果器输出直达内放。`ed4e4015` + `eab8921b`，两次硬件快照 `mbdrc1/skt/tdm_rx1=On`，无实验图，六路 767。各路采样 760 → 765，退出回到空闲。首测 `app-monitor110.log` 第二段用前段功放余电误判新流就绪；复测按新 PID 对应的运行节点和两条活动输出链等待，不改播放器或效果器。
- `vi-paired110.json`：CP71 八槽原始采集与 CP72 无物理输出的独立 DSP 回放按七种条件复核。只有 `reference`（连续 VI、1024/32768）六路 ST 均偏离 RE，0/1 为 26593/26668，RE 26750/27238。同幅普通模式和低幅连续模式均不成立。未校准的半字幅比与 ST 在该条件下接近，不是独立温度或电阻校准。CP77 的 3 kHz 高通及低电平导频解释了日用场景差异，不能由此认定可安全加大导频、取消功放节能或解限。
- 日用 A3 仍冻结：不改变驱动、保护、出厂数据、音量上限及系统路由。A5、A6 保持 CP108 已部署状态，回退仍按 CP108。下一项按 CP109 跑 3× 原生对照。

### CP111 · 3× 抽屉呈现与合成器排队 · 048e9e39

- `F` = `R/cp91/frame111/`。`measure.py` 在平板前台空桌面以 240 Hz 注入 NVT 单指事件（非真人），分别做往返慢滑、快甩与松手惯性、虚拟鼠标滚轮、IPC 开合。`stats.py`、`compare.py` 匹配拖动期间最活跃的全尺寸抽屉窗口，将呈现反馈时间去重，按同场景内间隔合并，另计 KMS 主帧缓冲变化。延迟从 Qt 收到的最近输入到呈现，不含触摸硬件及液晶响应。录屏另跑，不混入帧率。
- `first.pool`：3×、120 Hz、平衡，GPU 上限 734 MHz。`base112,base112b` 触摸 47.58 fps、单拍 9.6%、最长重复 5 拍、p50/p95 34.48/52.75 ms；`ahead112,ahead112b` 提前一帧后 KMS 63.29 → 105.33，但抽屉 44.14 fps、延迟 40.34/52.07 ms，niri GPU 忙时 48.3% → 70.5%，因此撤出 `NIRI_RENDER_AHEAD=1`。`tests-ahead.log` 16 过。`display105/` 三组 gate/seat 交接均约 120 Hz、两路 underrun 0，仍不能替代两半屏目检。

### CP112 · 模糊缓存与 Qt 同步对照

- `F/blur/` 打包 niri `7cc02b16-4`；`tests-render_helpers::background_effect::regression.log` 22 过。`lower113.log` 与 `lower113-*.png`：保持抽屉区域、切换下层红绿，抽屉内平均变化 10.31，切回差 0。此时 `NIRI_HALF_RES_LIVE_BLUR=1`、无提前排队；只变中间纹理，未更改输出比例。
- `F/pace113` 将回调、开始绘制至就绪、跨窗口合批等待分开记录。早提交只在所有 dma-buf 平面导入写 fence 后启用，失败回原异步等待，不把已失效的帧重交。`boost113.pool` ABBA，0/1/1/0：绘制至就绪中位 8.29 → 1.80 ms，回调等待 8.01 → 14.40 ms，合批 0.04 → 0.04 ms。实际触摸仅 54.73 → 55.59 fps，p95 35.63 → 37.87 ms。未将新库或早提交固化；`trace.sh` 每轮退出移除临时环境、重启日用 Dux。

### CP113 · 有时限的平衡档交互加速

- `F/thermal/pkg/`，平板 `power-profiles-daemon 0.30-6`，`ppd-new112.log` 255 过。只读触屏与触控板，47 区温控及 70°C 目标不变，50°C 以上退出提升。`first113-{expiry,lock,locked,after-expiry}.log`：CPU 两簇上限 1996.8/2438.4 → 2745.6/3072 MHz，GPU 734 → 900 MHz；松手约 800 ms 回落，锁屏取消、锁中不触发、解锁后可重新提升。不是持续锁频。
- 非活动 SSH 会话的切档请求被 polkit 拒绝，未改策略。`first113-profile.log` 通过有权限的服务接口复测，离开平衡档后旧提升清除，回平衡后 734 MHz；省电档的 GPU 上限实读 1100 MHz，**不是**验证省电档限频成功。长负载、整机供电与功耗另验。

### CP120 · Y900 原厂内放音色与切换 · 048e9e39

- `R/factory-audio-76/etc/dolby/dax-default.xml`（`dbbc298f`）的 `speaker_landscape`、`speaker_game` 各有 20 个左右相同的优化点。Android 原机 DAP 记录见 `R/stock-audio-fx/evidence/audio_flinger.speaker-dap.txt`。`R/cp91/speaker120/` 内 `generate.log`、`render.log`：媒体与游戏用各自的 48 kHz 最小相位卷积代替 CP108 的四个音色滤波，游戏另衰减 1.125 dB 对齐最高增益。沿用 115 Hz 高通、70 ms 释放、9.5 dB 补偿和 −1.5 dBFS 限幅。7 组短样本 × 3 档离线通过；常规音乐、人声片段媒体档相对清晰 −0.1、+0.1 LU，低电平音乐片段 −1.5 LU。没有复刻 DAP 的虚拟低音、动态调节及空间处理，未发现可单独开关的哈曼效果。
- `live2.log`、`cleanup.log`：loom9，EasyEffects 8.3.3-1，LSP 1.2.37-1，`ed4e4015` + `eab8921b`。清晰/游戏/媒体三次低电平双声道测试，内放数字监视器 20 点相对各自模型最大偏差 0.002/0.020/0.002 dB。媒体比清晰在 469/656/844/3000/9000 Hz 分别 −9.62/−9.44/−7.11/+3.80/−8.94 dB。七个 DSP 节点均 On→Off；六路 767，采样各 872→880，故障、错误、监测写入均零。未录麦克风，不是声学频响、声压或主观听感对比，A3 不变。
- 平板内放默认 `y900-speaker-media`，横屏曲线固定、无自动转向。内放下执行 `~/.local/bin/y900-sound clear` 可持久恢复 CP108，`media` 重选媒体，`game` 选游戏。已验证 clear 还原两个绑定的原始字节，备份 `~/.local/state/y900-fir.gkfu0JfR/before/`。外部空输出自动平直且拒绝切档，回内放、重启效果器均自动载入媒体。首次切回后在 PCM 释放前判定空闲失败，已回退；复测等实际 closed。测试输出已撤，内放与内麦均为原 100%，两个 PCM 已关闭。未重启设备，未重测实体耳机。

### CP114 · 不可见触点重绘 · 048e9e39

- `F/contacts113/integrated.patch` 为主线采用版（不是原始 `contacts.patch`）：保留原有输出焦点重绘，手势阈值以下只跟踪位置，达到阈值显示全部触点；抬起、取消、重用还在淡出的 slot 正确擦除。`tests-ui::touch_points::tests.log` 触点、排队、DRM 及模糊 29 过。`contacts113/worktree/build-contacts114.log`：原生 ARM 构包及两份配置验证通过。`contacts114-{gate,seat}.json` 两次接管约 120 Hz、两路欠载均 0，桌面 3× XR30。
- `F/boost113.pool` 对 `contact114.pool`，niri `7cc02b16-4`→`-5`、Dux `9f7d6510-2`、平衡 `0.30-6`、不排第二帧、相同 Qt 等待路径：慢滑 54.73 → 78.77 fps，单拍 6.2% → 49.4%，niri GPU 忙时 53.0% → 41.2%，p50/p95 27.84/35.63 → 26.25/34.57 ms，最长重复 3 → 4 拍，未满帧。`-5` 开启 fence 导入另测 80.23 fps、25.02/31.65 ms，滚轮 61.25 → 57.67 fps。隐藏触点修复保留，未全局替换 Qt。`-4` 包已校验，可在登录页撤回 `-5`。

### CP115 · Qt 局部重绘与同步候选 · 048e9e39

- `F/compare115.pool`：在输入时提前准备帧会把慢滑 p95 从 34.62 ms 拉到 48.62/52.18 ms，未采用。`F/compareTrim115.pool`：只把内容变化约束在实际矩形祖先的视口，不拿上一帧的 renderer scissor 当作本帧边界，慢滑 73.10 → 91.72 fps；只放宽裁剪面积阈值为 75% 时 72.27 fps，不能单独解释收益。
- `F/trim115/` 才是实测的 Qt 完整源码，`trim.patch` 仅为相对 pace113 的增量，不要把早期 `qt/qt.patch` 直接叠加。`trim115-build.log` 原生 aarch64 `dux-qt-base-git 0.4.77.r3.g5045e5a8-6`，SONAME `.so.0`；板端 `frame112/verified.sha256` 记录 -1 和 -6。`QS_EARLY_COMMIT_IMPLICIT_SYNC=1` 要求所有平面导入 WRITE fence，失败仍等信号；未提交的帧阻止重用与清理，失效帧不再重交。测试库只由每轮临时服务加载，不等于日用。

### CP116 · Dux 抽屉常驻、网格与开合 · 048e9e39

- `F/shell115/`：ARM 包内按顺序应用 `dock-timing`、`effects`、`tiles`、`resident`。网格按需加载徽标和预览，保留手势行；不常驻搜索、插件和 dmenu 内容。仅用户选择常驻的 full 抽屉预建，Dock 位置按同屏图标中心冻结，开合按 niri 对应节点取时长，反向只走剩余路程。快照包含阴影，交接同步解绑，避免 Loader 延迟销毁多遮一帧。键盘与 IPC 不继承上次 Dock 原点。
- `F/match116.pool`：在局部重绘基础上，慢滑不开早提交两轮 87.08/90.89，打开两轮 89.70/94.38 fps；仅凭单轮不能确定跨窗口合批策略，后续不启用 `QS_SYNC_READY_ONLY`。`F/eff115{b,c}.log` 的旧日志打印新状态但密度仍是上一帧；-5 已改为实际密度变化时记录，并按输出刷新率取预算，不能按旧日志判定 3× 恢复。

### CP117 · 原生 3× 的 Qt 组合对照 · 048e9e39

- `F/surface117-activation.log`、`full117-*.log`：Dux `9f7d6510-5`，69 项 Node 和 10+5+4+5 项 Qt 用例通过。`primary117.pool` 按 A/B/B/A 合并：-6 测试库关闭开关，和开启视口裁剪、宽 scissor、fence 导入对照，均无阴影或过渡降采样。慢滑 77.73 → 98.80 fps，单拍 47.4% → 82.0%，最长重复均 3 拍；Qt 输入至呈现 p50/p95 24.41/33.53 → 19.60/28.53 ms。快甩 76.94 → 105.94，惯性 80.79 → 107.67，滚轮 60.00 → 67.95 fps。慢滑 niri / Dux 忙时 44.4% / 18.8% → 46.1% / 22.3%，不是整机功耗。开窗含启停与等待，不能拿这项代替 Dock 开合观感。
- 同一输出 3840×2560、120 Hz、3×；`profile117{a,b}.frames` 对应拖动时抽屉整面重画占比 100% → 0%。真实触控长稳、两半屏目视与稳定满帧未验。

### CP118 · 开合与渲染精度分离 · 048e9e39

- `F/report118.quality`：同一 3× 区域 2730×2301，原生 / 局部重绘加同步 / 再加半分辨率阴影 / 再加动态采样。四轮均完成初始、滚动、恢复。各轮初始与恢复最大差 1；阴影开启后相对原生，整图 35108 像素最大通道差大于 3，正文区最大差 1。不能仅凭 `adapt118` 的静图证明动态采样触发，其 `.policy` 没有切换记录。
- `F/still118{touch,mouse}.{mkv,ring}`：日用库按压能渐入；触摸释放颜色采样在 824→928 ms 间缺中间帧。录制只看轨迹，不作为 fps。`fast118` 每次仅两张 Dock 新帧，虽慢滑快，不能把这组开关直接应用到全局。

### CP119 · 单项隔离 · 048e9e39

- `F/only{Sync,Clip,Wide}119.{frames,jsonl,policy}`：同一 Dux -5 和 Qt -6，开启过渡采样、关闭阴影降采样。仅开提前提交时，两轮每次只有两帧 Dock；仅开视口或宽裁剪时，按压 75 ms 内分别有连续帧，且 DSI-1 120 Hz 实测出现 2×→3×。三组释放仍有长停顿。不要把早提交与视口优化绑成同一选项。暂未改日用库和自启。

### CP121 · 保留媒体音色，提高轻声响度，虚拟低音独立可选 · 048e9e39

- 用户反馈 CP120 `media` 音色好，但比 Android 主观低约三成，未换算为 dB。实机音量原为 100%，两条内放绑定现为 `loud`。在内放上执行 `~/.local/bin/y900-sound media` 恢复原媒体，`loud` 提升轻声，`bass` 在响度档上加谐波；`clear`、`game` 保留。主机 `R/cp91/speaker121/build.py` 从冻结的 CP120 媒体预设派生两档，选择器仍在 `R/cp91/speaker120/y900-sound`。板端备份 `~/.local/state/y900-level.PYlw7rH1/before/`。
- 媒体的 20 点 FIR、115 Hz 高通和 −1.5 dBFS 限幅不变。压缩器阈值 −20→−22.5 dB、比值 2.5→5、补偿 9.5→15.5 dB、攻击 12→8 ms，释放仍 70 ms。0 dB 稳态检测点理论输出仍 −2.5 dB。`results2.log` 用 LSP、Calf、libebur128 离线对照 3 档：`loud` 比 `media` 低电平音乐/人声 +5.92/+3.56 LU，常规合成音乐/人声 +1.37/+0.76 LU，[MDN 音乐](https://github.com/mdn/webaudio-examples/blob/main/audio-basics/outfoxing.mp3) 36–41 秒 +2.42 LU。满幅 996 Hz −0.29 dB，不能把所有声音再抬 6 dB。首轮把采样峰值当真峰下界，修正为逐段过采样，三档左、右、双侧 40 ms 脉冲均 −1.504 dBTP。平均能量会增加，非声压或扬声器保护证明。
- 仅 `bass` 在卷积前用 35 Hz 高通、160 Hz Calf BassEnhancer 和 94 Hz 合成下沿近似原厂低频处理。Calf 共用输入和输出低通，不等价于 469 Hz 上沿及三路独立谐波控制。`install.log` 两包 ARM 仓库校验通过，calf 0.90.9-2、fluidsynth 2.6.3-1，未启用合成器服务。`run1.log`：64 Hz、−32 dBFS 输入时双声道 H2/H3/H4 相对基频 −14.3/−23.0/−43.6 dB，`loud` 均低于 −98 dB。是内放数字监视器读数，不是物理单元的失真。
- `run1.log`、`cleanup.log`：loom9，EasyEffects 8.3.3-1，`ed4e4015` + `eab8921b`。低电平 996 Hz 左、1556 Hz 右 `loud` 比 `media` 各 +6.00 dB。三档实链均 7/7 DSP 节点开启，MBDRC、11120 B SKTune 下发无错。六路开关全开、767，样本各 908→916，无故障、错误、监测写入。两个原绑定逐字节恢复通过；临时空输出自动平直、拒绝切响度和低音档，回内放恢复 `loud`。空闲七节点关闭，两 PCM closed；未开麦、重启、重测实体外设或与 Android 对测 SPL。
- `iv.log` 将本机出厂电阻原件与 CP110 的七个隔离回放条件重新对齐，仅 reference 六路 ST 偏离 RE。256 步静态衰减差约 24.08 dB，非 Android 运行时差值。高音 0/1 日用估计、同步校准反馈、独立温度与保护触发恢复仍缺证据，不调功放、导频、节能、校准或内核。

### CP122 · A3 六路反馈、原厂播放证据与同板上游 · 048e9e39

- `R/cp91/speaker122/readonly.log`：TB522FU、loom9，q6apm `ed4e4015`、AW `6a407623`。两 PCM closed、六路各 954 次采样，错误与监测写入为 0。仅核对 regmap 文件存在，未读取寄存器、未开流、未改板；沿用 CP121 `loud`、6×767 与限幅，无需回退。
- `upstream.log`、`codec-compare.log`：用 [tb522fu-debian](https://github.com/yeyebbc/tb522fu-debian/tree/main/patches) 的 0135 + 0137 无模糊匹配重建 `aw88461.c`，与 [TB522FU-UEFI](https://github.com/oxygen-pure/TB522FU-UEFI/tree/main/repro/audio) 公布件逐字节相同（`3a5cdff7`），`HiFi.conf` 同为 `bb88ba11`。Debian m4 重编与 Fedora 成品同为 `87ab7a2b`，构建报两项内核端点提示。两套 DT 均六路 767，48 kHz、8×32 TDM，MFC 以单位增益复制左右到偶/奇槽，未集成 SP 对或 Dolby DAP。日用 `eab8921b` 另有五段与 SKTune，不能反向用公开拓扑覆盖。[Y700 Gen4](https://github.com/GEEKiDoS/tb322fc-linux/tree/HEAD/rootfs/audio) 虽用同型号功放，但 UCM 950、两路 MI2S、独立流音量和另一份固件，不是六路参考值。
- `feedback.log`：按 SHA 对齐 CP71 实采、CP72 原样无端点回放与 CP61/68 数字输出，3.2 秒整周期 DFT 得 46.875 Hz 六槽均 321.223/32768（−40.17 dBFS），700/1100 Hz 高音相对中低音 −25.50/−17.63 dB。只有 7 组中的 reference（采集时无 SP 分频，连续 VI，1024/32768）六路 ST 偏离 RE，同幅保留 PSM 无变化。两个数字电平相差 10.07 dB，非门限或应补增益。CP73 实挂图音乐 123 组，剔除 29 个初始化值后通道 0–5 偏离次数 0/0/114/115/112/117。原厂 SP_RX 高音节目 3 kHz 高通、导频在滤后仍在；日用图没有 SP 对。不等同于高音没出声，不能用改导频或关 PSM 代替验收。
- `android-evidence.log`：Android `AUDIO_STREAM_MUSIC` 组 10 的 16 个内放曲线点与原厂 XML 一致，顶点 0 dB 是策略衰减，快照为 0/15，六个内放输出线程全待机。I/O 13 上 DAP 已启用、未挂起，活动轨 0；实现 UUID `9d4921da…` 与 `libswdapaidl.so` 对应（descriptor type 与配置不同），音乐监听器 `dlb_music_listener`。Music/Dynamic 静态内放均开虚拟低音、关普通低音增强，横屏有 20 段优化及调节、独立谐波及低频压缩，非运行档位。`libaudiocorehal.qti.so.log`、`libar-pal.so.log`：特定游戏路径 `pal_custom_set_volume` 传 `game_id2` 到 `0x08451033`，不是六路硬件音量。
- `amp-getters.log`：原厂 `aw882xx_volume_get` 只读缓存 `+0x270`，`algo_volume` 也非 SYSCTRL2；监视工作可按 `max(控制衰减, 监测衰减)` 另写功放，`hal_mon_work` 的 **GET** 可触发该工作。不要遍历全卡读值或批量读 `reg`。静态 ACF 低十位 22，CP73 Linux 实验 48 个活动读值均 278，关断 48 个均 1023；256 步约 24.08 dB 仅相对 ACF。A3 仍冻结：需另有可安全运行原厂的同型机或现成实播记录，同步核对音乐输出活动、音量、DAP 档位及六路实际 SYSCTRL2；并独立校准 V/I、音圈温度及保护触发恢复、测声压。勿把本机 Linux 根分区当可启动 Android 的 userdata。

### CP123 · 3× 视口裁剪与同步对照 · 048e9e39

- `F = R/cp91/frame111/`。`F/damage122/viewport.patch` 只信任几何更新有通知的 Qt 标准矩形裁剪，避免自定义裁剪与子项同时变化时漏掉旧位置。`F/qt123/checked-clips.log`：Qt 6.12.1 开关两档各 19 项通过；`fences.log` 验导入、非同步描述符及中途失败。ARM64 `dux-qt-base-git 0.4.77.r3.g5045e5a8-8` 已构包，实测阶段只在 Dux 临时服务加载；-1 与 -8 的包、所有权和校验记录见 `owner.log`。
- `F/ab123.pool`：同一平衡档、3840×2560、120 Hz、3×、niri `7cc02b16-5`、Dux -5 的 `view122` 测试界面和 Qt -8，关闭三项与同时开启视口裁剪、宽裁剪及提前提交按 A/B/B/A 比对。合成慢滑 78.30 → 92.18 fps，单拍 47.6% → 75.3%，输入至呈现 p50/p95 24.08/32.15 → 19.66/26.50 ms，惯性 76.32 → 89.64、快甩 73.33 → 93.75、滚轮 59.28 → 63.34 fps；开窗 44.73 → 51.0 fps。最长重复 3 → 4 拍，未稳定满帧，不代替真实手指。`F/timing123a.log` 中 Qt -7 启动时提前映射一次仍有约百毫秒间隙，未作为日用配置。

### CP124 · GTK 4 热刷新与动画偏好 · 048e9e39

- `F/shell122/{motion.patch,drawer124.log}`、`F/motion122/`：Dux `9f7d6510-6` 的 Matugen 在账号运行时目录对短暂切换加锁；发布外部无障碍变更前复核来源，不用旧值强制回写。核心和 QML 同包。定向 Go 和 race 通过；`unit124-*` 覆盖 98 项 Node、24 项 Qt、QML 静态检查和 shader 编译。`drawer124-active.log`：板上临时运行候选程序及 Qt -8，未切换 niri。
- `F/gsettings124.log`：运行中的 GTK 4.24.2 测试窗使用独立模板目录，真实桌面总线和 Dux 服务。系统两项偏好各双向切换，Dux IPC 与持久设置依次 true / false / true / false。减少动画、正常动画分别由独立进程执行 Matugen；观察到正反两次短脉冲，测试窗强调色 `#fd9d85` → `#a7c8ff` → `#a1d39a` 与 CSS 相符。两档确认期后及 6 秒后未反跳。原始偏好和强调色已恢复，日用 CSS 未改。

### CP125 · 顶栏亮度、会议前摄及 Gaze · 048e9e39

- `F/shell122/{ambient.patch,bar125.log}`：ARM64 Dux `9f7d6510-7` 同包保留 CP124，亮度详情只在内屏背光设备出现时加入设置。`R/cp91/bar123/` 下 `ready125.log`、`live125.log`、`manual125.log`、`resume125.log`、`after125.log`、`settings125.png`：在临时运行的同版 Dux 上通过触摸注入切换开关、1/5/10 秒最短写入间隔、标准/柔和曲线、暂停/恢复，逐次核对服务回读。手动滑动 2068→1117 后暂停，恢复后回到 2068；服务重启保留 5 秒、柔和及暂停状态。350 毫秒防抖未改。`ambient/{readiness,reconnect,policy}.log`：通知就绪后 socket 可立即用，断开可点按重连。服务备份在平板 `~/.local/state/y900-ambient/`；回退用 `ambient/rollback.sh` 配合对应备份。设置项已验，不能代替 SN1 光照标定或锁屏长稳。
- `R/cp91/cam123/{launcher-aba,localroute,apply125}.log`：Thorium 158 的标准入口在独立配置下关闭、开启、关闭 `WebRtcPipeWireCamera`，分别枚举 0、3、0 台。独立进程下真实前摄 SC820ACS / PHY3 的两轮本地 WebRTC VP8 640×480 各解码 60 帧，零丢帧；接收端相对采集端未多翻转，相对原始传感器水平镜像。停流后原生取流可接手。已用 `camera-flag apply` 新建平板用户的 `thorium-flags.conf`，下次正常启动生效，原进程未停，可用 `camera-flag rollback` 撤回。无 Firefox 安装，不计 Firefox 通过；实物文字方向、常用网站、长稳另验。
- `R/cp91/gaze123/{gui-install,entry-final,preview,service-stream,idle1}.log`：已装 `gaze-y900-camera-gui 0.6.2-5`，应用列表及 D-Bus 激活使用板级 ISP 和按设备路径区分的三摄；`/usr/bin/gaze-gui` 仍为原版。GUI 同代码 8 帧，受限服务同代码两轮各 8 帧 638×480 BGR，释放后挂起。主包 `0.6.2-4`、gazed 进程、口令会话、PAM 不变；未录入，不算真人或实载守护进程匹配。撤回时先用 `gaze-launcher stock` 切回原 GUI，再卸载独立 GUI 包。
- `gaze123/{auto,wrapper-run}.log`：生产自动检测仍因无支持的 accel 设备走 CPU。隔离 QNN/HTP 下用检测、识别、活体三个 Rust 接口和合成输入与 CPU 对照，初始化至首轮结束 1.132 秒；空图无检出，向量余弦 >0.99、活体输出绝对差 <0.05。未把这个结果当作真人精度、生产 HTP 或 PAM 通过。

### CP126 · PowerUsageMonitor 内置旁路供电 · 048e9e39

- 按最新要求替代 CP102 的独立部件计划。`R/cp91/bar123/power125/`：`old/` 保存原件，`new/` 的 `PowerWidget.qml` 和 `BypassController.qml` 装入平板 `~/.config/dms/plugins/powerUsagePlugin/`，沿用电量、功率、充电提醒和进程列表偏好。`power126-install.log`、`solo-uninstall.log`：已撤独立 `y900Bypass` 目录、顶栏项及设置；两套栏布局和原电源插件偏好与添加前相同。切回时恢复 `old/PowerWidget.qml`、撤同目录 `BypassController.qml`、重载 `powerUsagePlugin`；只有不再使用控制后端且没有持有时才用 `bypass/root/install.sh uninstall`。
- `first126.png`、`recheck126.png`、`first126.log`、`clicks126.log`、`close126.log`：平板 3×，合成触摸从现有功率数字打开，电源档位、温度和禁用原因可见。状态连接计数 12→13，点禁用开关和行均保持 13，重开后 14，关后无独占焦点。持有服务全程 inactive。`supply126.log`：端口 sink / usb_power_delivery，UCSI 报 PD 但电压 0；电池管理器报 SDP，4.976 V、1.441 A。控制读回 `[auto] inhibit-charge` 和 `ack auto input_suspend=0`，未写 PM5 验收记录，未启动旁路。
- `bar123/bypass/checks/policy.py` 通过，涵盖未验收、异常供电、持有、断线与到期；不等于实物带载。状态经仅平板用户可连接的只读 socket 按需获取，启停须由受限服务复核、交互授权；未通过 PM5 时不可用，不把旧的 SDP 试验计作 PD。

### CP127 · 日用顶栏与连接基线 · 048e9e39

- `R/cp91/bar123/power125/{prod127.png,ambient127.png}` 及 `R/cp91/pd126/{seat127-baseline.log,seat127.json}`：PowerUsageMonitor 和亮度设置沿用现有入口。电脑连接时即使端口标为 PD，也不能用来证明高压适配器已接入。
- `F/persist127-{install,activation}.log`：平板安装 Dux `9f7d6510-7` 和 Qt `5045e5a8-8`，两包文件核验无误，日用进程实际加载系统库、视口裁剪、宽裁剪、提前提交及预热。`F/focus126-session.log`、`focus126-idle.log`：同版候选开关十轮（含四次反向），独占层均释放，3.7 秒后两个 DRM 客户端各回收约 80 MiB，复开再关后继续回落；进程 PSS 未完全回到起点。`F/ux127attr.log`：两组冷开时 Dock 帧间隔仍达 91.67–100 ms，不能据此宣称无卡顿。

### CP128 · 实物 PD 首轮 · 048e9e39

- `P = R/cp91/pd126/`，loom9，切换 Wi-Fi SSH。`P/switch128.log` 记录换线，`adapter128.log` 和 `vendor-map.log` 对照：当前驱动读取属性 6，原厂适配器类型为 7。电脑 4.976 V 与高压充电器 9.924 V 均可出现 UCSI PD、battmgr SDP。未热换电池驱动，不能将上层修正写成内核已改。
- `P/hold128.log`：89% 时稳态五次 0 µA。60 秒内 12 次均为 0 µA，电量计数不变，输入 8.843–8.981 V、平均 4.93 W，短负载两点 6.70、6.18 W。到期恢复 `ack auto input_suspend=0`，随后 Charging、−6.273 A。不等同于验证了电池电路拓扑、重插或长时工作。

### CP129 · 只对当前充电器连接生效 · 048e9e39

- 平板 Dux `9f7d6510-7`。`P/pd-final129.tgz`：更新 `R/cp91/charge` 及 `bar123` 中的状态服务和原电源插件。状态经 UCSI 受电角色、PD、实际 VBUS ≥7 V、输入方向、温度和电量核实；不再只认 battmgr 标签。状态服务仅表示本版已验带载和到期，`/etc/y900-bypass-pm5` 不是开关记忆。活动本地桌面只授权固定启停，普通 SSH 直接授权被拒，见 `auth129.log`、`remote129.log`。
- 触摸请求、服务实例、写前检查和观察期绑定同一 Type-C partner；`BindsTo` 在设备离开时停止，规则不触发启动，重连后仍需手动点。`P/edge-final129.log`：99 项通过，包括无电、反向、5 V、检测及持有时在线值未变的快速重插、过期请求。`P/pd-final129-stage.log`、`bar123/power125/lint129.log`：校验包、规则、systemd、策略和 Qt 6 通过。`P/live-hold129.log`：新版本 60 秒到期恢复，电量 100%，单核短负载，不能替代 CP128 非满电实测。
- 插件重载仍缓存旧控制器，已重启一次 Dux 用户服务，未重启设备。`P/{fresh129,tapped129,active129,restored129}.png`、`confirmed129.log`、`returned129.log`：实机触摸注入打开、确认、倒计时、点行提前结束，自动充电回读与界面一致。板端旧版备份在 `P/pd-attach129.path` 所指目录的 `before/`。撤回时先 `y900-charge off`、核实 auto 和无持有，再撤本次授权、资格、设备规则，恢复备份的控制器、单元、插件文件并重载。
- `P/interrupt129.log`、`dropHeld129.log`：保留实物 PD、USB online=1 和同一 partner，仅临时切换该 partner 的 systemd 就绪状态，不解绑驱动。确认电流期间及 60 秒倒计时期间各试一次，服务均退出成功，`ack auto input_suspend=0`，无拥有记录；未就绪时开启请求拒绝（65），恢复就绪后仍为关闭，未自动续开。
- `P/{whileheld129,disabledHeld129,afterHeld129}.png`、`dis-touch129.log`：同一弹窗从剩余 59 秒切到不可用，点按仍不可用，重新就绪后显示 PD 已连接、开关关闭。`cleanup129.log`、`done-seat129.log`、`post-seat129.log`：临时规则已撤，无存留持有或失败单元，弹窗已关；只有只读 socket 监听，Dux 无重启。上述测试不替代物理断电、拔插或系统重启。

### CP130 · 内放日用档与六路保护边界 · 048e9e39

- `A = R/cp91/speaker130/`。loom9、EasyEffects 8.3.3。`A/{ready5,tablet5,idle5,status5}.log`：内放两条自动加载规则均选 `y900-speaker-daily`，保留 FIR、高通及 −1.5 dBFS 限幅。相对 loud，实机数字监视左 996 Hz、右 1556 Hz、双路 64 Hz 小信号均 +4.00 dB。未改默认设备，已暂停的流保留目标、音量、静音及暂停状态；无采集源连接，测试后两 PCM 关闭，六路 767，无监测写入和故障。可选 dynamic 的 64 Hz 二至四次谐波为 −3.14/−8.05/−11.05 dBc，已退出，不默认加载。
- `A/lab-233903.log`：隔离 EasyEffects 数字对照，音乐、人声、低电平音乐、低电平人声分别 +0.34、+1.24、+3.95、+1.48 LU；满幅 996 Hz 稳态 −0.11 dB。外放切平直及重启复现只在隔离环境验证。平板用 `~/.local/bin/y900-sound loud` 恢复上版（两个绑定文件逐字节复原），`media` 回原媒体，`daily` 切回本版。备份 `~/.local/state/y900-dynamic.DDf4dOW9/before`。
- `A/{ceiling,vi-validation,recovery-validation}.log`：900 上限仅离线对照，未部署。六路数字模型分别可从 −20 dB 恢复至约 0 dB，但 377 个实物同步反馈帧静态，日用 0/1 仍缺有效动态。数字增益不代表实测声压；不提高硬件上限、不宣称已恢复原厂保护。

### CP131 · 保持 PD 接入的正常重启 · 048e9e39 → 29c70cfa

- `P = R/cp91/pd126/`，loom9。`P/before131-{ui,fw}.log`、`R/cp91/display105/pm5-131/reconnect.log`、`P/prelogin131.log`：恢复自动充电后正常重启一次，线未拔，Wi-Fi SSH 在约 45 秒后恢复。新连接标识 57993，原值 155321。登录前 8.846 V、Charging、−2.246 A、`ack auto input_suspend=0`，无持有记录和服务启动，状态 socket 接入次数为 0。
- `P/seat-after131.log`、`postlogin131.log`、`fresh131.log`、`pass131.log`、`offAfterBoot131.png`、`stale131.log`：口令登录后首次打开原电源菜单只读状态，显示 PD 已连接、开关关闭。携带旧连接标识请求开启返回 65，硬件仍为 auto。`returned131.log`：菜单关闭，无独占层，Dux 和 DroidLoom 正常。未模拟断电、未在持有中重启，仍需实物拔插。
- `R/cp91/display105/pm5-131-{gate,seat}.json`：Greeter XR24 2.5× 与桌面 XR30 3× 均在 tty1，37 帧均约 120 Hz，双路欠载均为 0，未重关面板；不能代替光学确认。`P/service131.log`：gazed 以板级 ISP 库路径启动，登录前锁定，口令登录后加载 CPU 模型与会话；未录入且闲置时无相机映射，不证明真人刷脸。自动亮度恢复开启、5 秒、柔和；内放状态记录为 daily。

### CP132 · 旁路倒计时中正常重启 · 29c70cfa → 53df846d

- `P = R/cp91/pd126/`。loom9，niri `7cc02b16-5`，Dux `9f7d6510-7`，Qt `5045e5a8-8`。`P/{touched132,held132,reboot132}.log`、`visibleHeld132.png`：在原电源弹窗点按，约 28 秒后确认，五次稳态电流均为 0 µA，固件回读 inhibit-charge，界面剩 59 秒。在剩 53 秒时正常重启，充电器始终接入。
- `P/prelogin132.log`、`R/cp91/display105/pm5-132/reconnect.log`：旧单元关机时停止成功，Wi-Fi SSH 约 30 秒后恢复。登录前 partner 57993 → 57826，8.811 V、Charging、−2.286 A，`ack auto input_suspend=0`，无持有、无新启动，状态 socket 接入次数为 0。
- `P/{seat-after132,postlogin132,fresh132,returned132}.log`、`offAfterBoot132.png`：口令登录后首次打开 PowerUsageMonitor，开关关闭，状态 ready、无截止时间、无持有者，电量满、固件 auto。关闭菜单后无独占层，niri、Dux 正常。Greeter 2.5× → 桌面 3×，双路欠载 0。未改控制策略；实际带载拔线和快速重插仍需实物验证，不把重启或模拟设备离开计作拔线。

### CP133 · PM5 / UX9 实物事件观察 · 53df846d

- `P/observe133/{observe133.py,event-cases.log,dry.log,armed-status.log}`。在平板用户会话启动限时 12 小时只读观察，记录非合成 UDEV 的 Type-C partner 和供电状态、持有服务起停；只查状态，不发启停请求，不定时轮询。安装和开机策略未变。启动采样 8.879 V、连接 57826、ready、无截止时间。样例覆盖过期、采样跨连接、快速重连，不能计作实物拔线。
- 日志在板端 `~/.cache/y900-daily/frame111.UV1D696p/pm5-watch/observe.jsonl`。本次回读仍是同一连接、供电 8.900 V，无活动持有；未收到拔插证据。后续核对移除前是否仍在持有、移除与添加序号、新连接标识及新状态，区分仅重连和带载拔线。

### CP134 · UX6/7 抽屉冷开分段 · 53df846d

- `F = R/cp91/frame111/`。`F/shell133/drawer.patch` 和 `F/qt134/` 分别构成 Dux -8 及 Qt -9 试验包，`owner.log` 对照两对包的校验、权限和文件清单。`lane134-*`、`qt134/clip-tests.log`、`bounds133/geometry.log`：98 项 Node、24 项 Qt、两档裁剪、fence 和着色区域几何检查通过；几何节省不等于 GPU 时间。未安装到系统。
- `F/{joined134,separated134}.{frames,attr,quality}`：同一平衡档、120 Hz、3×、启动后空闲 7 秒，合成点按后初始与滚动重开图最大通道差 1。单线程组首绘 42.30 ms、紧随的 Dock 等同步 38.07 ms；分组后 Dock 等同步 0.07 ms，但抽屉首绘 79.50 ms（其中记录后至结束 77.93 ms），Dock 间隔分别 50 和 75 ms。两次各一轮，不据此宣称改善。分组把未首呈帧标作未参与合批，还会与异步等待 fence 后的丢弃判定冲突，排除 -9 分组版。临时覆盖已撤，日用仍为 -7/-8。
- `F/phase134/phase.out`：软件回调延迟不等同于服务端发送时间。`F/sys135.sys`：日用 Dux 的 `qs-render` 出现约 32.6、64.9、24.7 ms 的 `DRM_IOCTL_MSM_GEM_SUBMIT`；跟踪本身有开销，只用来定位调用，不计作帧率。继续区分内核提交与屏幕呈现。

### CP135 · UX6 首帧内存分配 · 53df846d

- `F/pin135.{perf,jsonl}`、`F/pin139.summary`：以首次按下为零点，前 400 ms 的 324 个 qs-render 内核栈样本中 322 个在 MSM 提交，317 个含 pin，233 个含 shmem；400–900 ms 和 1000–1500 ms 两段均无 shmem 样本。计数有包含关系，不是独立时长。`F/target135.attr` 首次透明帧绘制 14.13 ms，松手后下一次仍有 45.10 ms；暖开对应 1.74/0.69 ms。单帧预热不足。
- `F/qsh135-shmem.log`：全局 shmem 大页试验同时引发 compact_stall 74→578，未作为日用方案，已还原 `never`。不全局改内核分配策略。

### CP136 · UX7 回调与呈现 · 53df846d

- `F/budget136/summary.log`、`F/cadence138/cadence.log`：合成慢滑基线 92.18 fps，去掉首尾后 91.72。另取带观察器的 `roll136` 连续样本，前一间隔为单拍的 169 对都在上次提交前申请了下一帧。连续 1/1/2 拍的 62 组里，61 组服务端回调时间差扣足 1 ms 仍超两拍。不能把客户端提交完成当 DMA-BUF 可读，也不能把旁路回调当 Qt 私有回调。未据此启用提前排队。

### CP137 · PF3 省电档限频 · 53df846d

- `F/cap137/{check.log,pkg/0006-y900-power-saver-thermal.patch}`、`F/{ppd-save138,save138-ppd,save138-profile,p138-expiry}.log`：已装 power-profiles-daemon 0.30-7。实机性能档 GPU 上限 1100 MHz，省电档 734 MHz、触摸未升；平衡档低温触摸 CPU 上限 1.997/2.438→2.746/3.072 GHz，GPU 734→900 MHz，松手约 0.8 秒回落。已回到平衡档，仍按 47 个热区和 70°C 目标控制，不保证任何热点绝不超过 70°C。

### CP138 · UX6/7/11 预热回收和采样 · 53df846d

- `F/{shell138,qt138}`：ARM64 Dux -11、Qt -12 构包，`F/qt138/owner.log` 与日用 -7/-8 包文件名单、权限、属主一致。Dux 合入裁剪、网格和搜索会话修正。选用预热时最多保留两个同深度缓冲的 GL 目标，关窗 15 秒后释放。`F/{fast138,adapt138}.{attr,quality}`：启动约 7 秒时各一次，Dock 间隔均 50 ms；松手后新请求呈现 +39.46/+38.64 ms。此时尚在预热期，不代表过期后冷开。
- `F/sampling138/fixed.log`：主机 Qt 6.12.1 Vulkan 250 帧，42 帧低采样，异常空帧、纹理尺寸、参考 RGBA 偏差、空闲或抑制时回调、反向再降采样均 0。实板 `adapt138.policy` 和 `.quality`：开合过预算 3×→2×，静止及反向回 3×，滚动后重开与初态最大通道差 1。不降桌面分辨率。暖开间隔 58.4 ms 对照 33.4 ms，不能声称降采样能提速。
- `F/lease139.{focus,jsonl,log,policy}`：在候选包上前台 kitty 实收键验证滑出取消、Esc、早反向、重开后焦点归还，抽屉独占时两次未漏键。再开关 10 次含 4 次反向，关闭后无独占层；3.7 秒至 20.3 秒，两个 DRM 客户端常驻读数分别 264708→182788、536192→305960 KiB，PSS 382504→369747 KiB，过期后可重开再关。不加总共享显存。实测为前台合成触控，不替代手指长稳。

### CP139 · PM5 / UX9 按下到松手只认同一条线 · 53df846d

- `R/cp91/bar123/power125/{new,verify139}`：原 PowerUsageMonitor 的开关和整行共享同一手势生命周期。连接或操作变更即取消旧按压，同连接刷新不打断。`verify139/{vfs-lint,typed-grabs,final}.log`：Dux VFS 的 Qt 6 严格 lint 无警告，主机与 ARM64 各 31 项通过，含触摸、鼠标、键盘、未见中间离线直接换连接、同连接刷新、到期、重试、取消和重新点击。`P/reload139.log` 99 项通过。未动充电驱动、授权或启用时限。
- `P/typed139/{gesture139,final139}.log`、`{disabled139,beforeUp139,afterUp139}.png`：前台在开关按住期间临时取消再恢复 partner 的 systemd 就绪；显示禁用，恢复后再松手仍关闭，固件 auto。临时规则已撤。`holding139.log`、`held139.png`、`off139.log`：重新点击 27.8 秒确认，8.905 V、0 µA、倒计时 58 秒；点整行恢复 `ack auto input_suspend=0`，无持有。物理线一直在，连接仍 57826，不能作为实际拔线证据。
- `P/observe133/{test_observe.py,generation139.log}`、`P/typed139/obs-end.log`：停止、释放或跨服务实例的旧采样不再算带载；两端各 6 项通过。板端更新并重启 12 小时被动观察器，记录到 starting→held→changing→stop→ready_off。备份与试验输出在板端 `~/.cache/y900-daily/frame111.UV1D696p/edge139/`；撤回仅需还原 `before/` 内插件原文件、移除新增 BypassTarget.qml，恢复 before-observer.py 后重启 Dux 和观察器，不涉及内核。

### CP140 · UX6/7 预热过期和空桌面 · 53df846d

- `F/expire140.{attr,quality,log}`：Dux -11、Qt -12 临时运行，开预热，启动后 21 秒首次合成点按。Dock 呈现间隔 133.34 ms，抽屉首帧绘制 93.75 ms、下一次 Dock 等同步 93.67 ms。紧接着暖开间隔 16.67 ms。滚动再开后正文与初始图最大通道差 1。结合 CP138 焦点与释放结果，确认回收后冷开代价仍在，不能只测 7 秒内。
- `F/scroll140.summary`：同一候选单次、平衡档、120 Hz、3×，慢滑上/下 85.71/92.00 fps，输入至呈现 p95 32.09/25.29 ms，快甩 78.75/82.50 fps；单轮不与 CP123 的多轮合并数据直接比较。已回日用 -7/-8。
- `F/idle137/before138.json`：同次启动日用空工作区 6 秒，GPU 采样 160 MHz，niri、Dux 各自 DRM 忙时占 0.281%、0.065%；单核 CPU 分别 0.63%、1.81%，Dux 宿主另 0.43%。不能据空桌面推翻有应用时的持续占用。

### CP141 · UX7 触摸慢滑帧的实际排队时刻 · 53df846d

- `F/session141/build-tick141.log`、`F/timing141.{match,csv,summary}`、`F/session141/slow-touch.json`。临时 niri `7cc02b16-tick141`、Dux -11、Qt 观察版，同一轮共匹配 498 对相邻抽屉帧。只算慢滑输入起止内首尾均命中的 128 对：86 对单拍，38 对双拍，4 对更慢。双拍中 33 对的 DMA-BUF READ 阻塞器在上一帧 vblank 回调前安装、之后才观察到释放，4 对安装更晚、1 对已释放。上滑双拍的提交返回中位时刻在上次回调后 3.35 ms，下滑 2.88 ms；对应单拍 1.95/1.60 ms。阻塞器分发不是 GPU 完成时刻，入队也不等于已扫描输出。
- 合成慢滑上/下 80.00/94.38 fps。`F/composite141/clip.log`：176 帧中没有 Qt 整面重画，不能据此推断 niri 背景的合成面积。无全局提前排队，已回日用 niri `7cc02b16-5`。

### CP142 · UX6 命中圈轨迹与实际交付 · 53df846d

- `F/{hue142,img142}.halo.jsonl`、`F/halo140/`。3× 实板前台合成触摸、移出取消、早反向、鼠标均有多级渐入渐出，QML 结束时图标缩放 1、色环 0。带录制的一轮中，图标回到 99% 后未测到满亮停留；只有取消时像素能同时确认缩放恢复与余色。鼠标存在 QML 推进但 Dock 没有新呈现的间隙。不能用录制时间戳估算刷新率或宣称已消除卡顿。临时界面已撤。

### CP143 · PM5 / UX9 每次接电都从关闭开始 · 53df846d

- `P = R/cp91/pd126/`。`P/audit141/baseline.log` 旧版 11 项有 10 项未过。`P/live143/{edge,lifecycle,observer,boardobserver}.log`：新版写入前后和定时器设置完成后核实同一充电器、PD 受电与电压，外部释放后的归属清理加锁。并发边界 11/11，原有离线 99/99，观察器主机和 ARM 各 8/8。两次采样之间发生过短暂启动也不能判作重连无操作。
- 已在 loom9 更新 `hold-run`、`y900-bypass` 和被动观察器；未热换驱动、不自启、不记忆打开。`P/live143/{deployed,loaded,trial}.log`：重新按控制器摘要验证，100% 电量、22°C，5 次稳态和 3 次带载窗口回读均 0 µA，输入 8.940–8.979 V，电量计数未变，启动确认后 60 秒自然到期，旧连接请求拒绝（65）。满电样本不单独证明分流效果，非满电见先前记录。只保留 `trial60`。
- `P/live143/{panel,after-panel}.log`、`P/{acquireDrop143,heldDrop143}.log`、`P/{held143,disabled143,final143,off143}.png`：在 PowerUsageMonitor 合成点按，确认中及已开启时分别模拟 systemd 设备未就绪，断开时禁用、点按无效，恢复仍关闭；重新点按能开启，整行手动关闭后读回 `ack auto input_suspend=0`、无持有。临时规则已撤。实物 USB 仍在线、partner 57826 未变，未将模拟计作真实拔线。回退：无持有时还原板端 `P/live143/stage.path` 所指目录内 `before/` 的两个脚本和对应版本验证记录，观察器原件在用户试验目录 `observer143/prior.py`。

### CP144 · UX6 仅提前分配抽屉首张颜色缓冲 · 53df846d

- `F/qt144/{ab.summary,package-stage.log,initial.png}`、`F/pin144{a,b,c,d}.{attr,frames,quality}`。Dux -11、临时 Qt -12.144，3×、120 Hz 平衡档，启动 21 秒后从 Dock 点按；按关/开/开/关顺序。冷开相邻 Dock 呈现间隔 150.00 / 116.67 / 75.00 / 158.34 ms；首张抽屉绘制 91.89 / 59.00 / 47.67 / 89.35 ms。两个开启样本 MSM 提交均返回 0，颜色缓冲准备 36.19 / 40.17 ms，渲染线程仍等约 23 ms。松手后的新请求呈现仍需 125–158 ms，暖开 Dock 间隔两次均 58.33 ms。不能以提交成功代替已呈现，未纳入日用版。
- 四次滚动后重开与初始图最大通道差 1，关闭后均无独占层，临时库已撤。主机 43 项边界及两档视口检查通过。PM5 复核 `P/live143/{grabs,last}.log`：板端 Qt 6 用例 31 过，插件与验证件一致，物理 PD 连接未换，固件 auto。

### CP145 · UX6 双队列与静止桌面 · 53df846d

- `F/qt145/batch.patch`：保留场景使用独立渲染线程和合批队列，丢弃的帧也归还原队列计数。`lane145{a,b}.attr` 两次冷开中，紧接抽屉之后 Dock 等同步仅 0.21 / 0.26 ms，实际呈现间隔却仍有 116.67 / 75.00 ms；首个松手后新请求呈现为 +159.09 / +139.02 ms。不能仅凭线程等候缩短就上线。`lane145{a,b}.quality` 两次重开图最大通道差 1；`sync145.{log,focus}` 在关闭提前提交时取消、Esc、反向和重开均通过，独占层释放。已撤回临时库。
- `F/foreground143/idle145.log`：日用合成器、3×、120 Hz、同一静止测试窗，六个 6 秒窗口。可见三次 niri DRM GPU 忙时 0.885–0.936%，切离两次 0.292–0.299%，最小化 0.283%；niri 单核 0.63–1.23%，Dux 渲染进程 1.49–2.03%，GPU 采样 160/342 MHz。包含不采主平面编号的对照。尚未覆盖日用应用在后台持续交帧的情形，不据此否定原先的高占用。

### CP146 · G4 分类、空闲和能耗边界 · 53df846d

- `R/cp91/classify146/scope149.jsonl`：同一批三张公开图片变体，26 条，批量流程 CPU 2.642 秒、HTP 1.045 秒，两个文件替换增量 0.599 / 0.516 秒。两次首选标签均 26/26 一致，最大分差 0.001364；不是独立数据集的准确率。隔离作用域批处理采样匿名内存最大约 206 / 159 MiB，处理后约 18 MiB，不含全部共享内存或设备内存。
- 关闭分类、重复扫描和改名均未推理，监听器新建、原地覆盖各只推理一张，完成到空闲 68 / 70 毫秒。空闲只剩两条 shell 和 inotifywait，无常驻推理进程，退出后无子进程。满电时电池电流 0，USB 读数仅为整机观测，不对短窗积分推断节能。普通用户不能读 genpd，本轮不声称测得电源域关闭。

### CP147 · G1–G3 查看器和触摸 · 53df846d

- `R/cp91/gallery146/{prepare149.log,normal150.jsonl,viewer150.png}`：13 张合成图，文件时间与 EXIF 相差 60 天，日期取 EXIF。分组标签为 UI 测试数据，不是人物/场景识别结果。旧版首张越界拖动后横移 22.5 像素未恢复；BEST_FIT 允许 5% 裁切，触发了图内平移。`R/cp91/gallery-swipe/fit150/viewer-fit150.patch` 仅在主查看器按实际窗口适配，并将缩放后的拖动交给图像控件，避免外层惯性争抢。
- `R/cp91/gallery146/fit151-build.log`：ARM64 增量编译及动态链接通过，gThumb `0da82c8b`。`{normalfit151,reducedcalm151}.jsonl`：3× 前台合成触摸，两档均通过四页、分组进入返回、对角、纵滚、双指、短拖取消、首末越界、连续换片、缩放后平移和位置恢复。页面与大图按住跟手各 −80 像素；松手至页签选中 202.57 / 3.31 毫秒。见 `fit151{start,end}.png`。临时进程均已关闭；不等于已替换日用 gThumb。
- `R/cp91/theme146/viewer150.log`：第一次 GTK A/B/A 未过。Matugen 文件和系统强调色已改变，但原 GTK3 / GTK4 / libadwaita 窗口和查看器仍用旧色。原始 CSS 与无障碍偏好已恢复。不能以重启后颜色一致代替运行时刷新。

### CP148 · V1 / PF1 播放合成开销 · 53df846d

- `F = R/cp91/frame111/`。`F/foreground143/rules149/{base151a,off151a,off151b,base151b}.json`：日用 niri，3×、120 Hz 平衡，634×770 逻辑窗口，隔离 PiliPlus 播放固定 1080p H.264，四轮 VAAPI-copy 与 IRIS 均命中，7 秒内各画 210 帧，解码与显示丢帧计数增量 0。内嵌 5 秒观测 niri GPU 忙时 45.16 / 36.91 / 35.38 / 37.40%，播放器 10.66 / 10.58 / 9.97 / 8.85%。中间两轮仅该窗临时关模糊和相关处理；频率不同、两次基线差 7.77 个百分点，不能把全部变化归因于模糊；四轮均已确认恢复日用配置。
- `R/cp91/pd126/live143/{read151,observe151}.log`：复核时原 PD 连接 57826，8.925 V，PowerUsageMonitor 可开启但当前关闭，固件 auto、input_suspend=0、无持有；被动记录没有物理拔插，PM5 条件不变。

### CP149 · DL7 Android 原生缓冲到屏幕 · 53df846d

- `R/cp91/guest146/second/direct152.log`：XB30 在 SurfaceFlinger 导入失败。AB30 中间 PQ 和随后 SDR 可以在宿主找到同一 DMA-BUF，但第一帧从窗口切全屏后尺寸变化，不合格。首次退出清理函数误用自身的 `$3`；`direct152-restore.log` 核对临时文件后已撤并重启原 presenter。后续改用固定路径。
- `R/cp91/guest146/third/board154a.log`：只试 AB30，先等全屏尺寸稳定，3840×2559 下三张 sRGB→PQ→sRGB 均读回 10 位，Android、Wayland、niri 三处缓冲身份一致；三次释放栅栏全部 signaled。DSI-1 主面 XR30、10 bpc，色彩空间 0→9→0，PQ 期间 EOTF 2；排空后 SDR。它是测试应用明确提交的图层，不是任意 Android 应用自动协商。`hdrTypes=[]`，HEVC Main10 解码试验抛出 IllegalStateException。探针已卸载、临时单元已撤、日用 presenter `088c1da0` 已恢复；未把测试版作为日用版。

### CP150 · HDR2/HDR3 本地 AVIF 及增益图入口 · 53df846d

- `R/cp91/fx151/{board153,screen153}.log`：已升级用户 `hdrview`。Greg Benz 474×200 PQ AVIF 9/16、4080×3072 增益图 JPEG 两个公开文件分别实测 XR30、CS=9、10 bpc、EOTF 2；退出两次均回 CS=0、metadata=0。普通 P3 JPEG 拒绝。JPEG 的 935.459 nit 为解码样本峰值，并非面板亮度。
- 保留两个默认 `org.gnome.gthumb.desktop`。为避免改变 AVIF 默认应用，仅 JPEG 注册“打开方式”；AVIF 用 `hdrview 文件路径`。回滚：平板用户运行 `python3 -I ~/.cache/y900-daily/frame111.UV1D696p/gallery146/fx151/upgrade.py rollback`。不改 Firefox 原生 8 位静图路径。

### CP151 · V1 画面提交、G4 仪表及 UX6 过渡 · 53df846d

- `F/foreground143/rules149/{window153a,full153a,full153b,window153b}.json`：CP148 同启动实测窗口→全屏→全屏→窗口。四次 7 秒各 210 次 IRIS 图像回调和绘制，0 解码和显示丢帧。5 秒中间窗，Flutter 整面损伤提交分别 299/296/300/298，DSI 主面切换 291/295/300/298。窗口有效损伤含右下区域但不是全屏；全屏损伤在 3840×2559。niri GPU 忙时分别 44.25/19.00/19.96/45.07%，应用 10.68/21.01/21.22/10.51%。频率分布有别，不由此声称零拷贝或换算功耗。
- `R/cp91/classify146/meter152/meter153b.jsonl`：板端旧 `classify146.py` 缺 CGROUP；改用与主机一致的 `scope149.py` 隔离副本。四份公开样本各 24 张；首轮 CPU 结束后约 946 ms，USB 两次读数相隔约 7.29 ms、8.918→9.317 V，跨越允许范围。未形成对照，整批计量舍弃。hwmon47/48/49/57 分别指向电池、USB、无线和 UCSI；没有独立能耗计数。
- `F/{prev152a,base152a}.{attr,quality,frames}`：冷开时仅抽屉 2× 首绘再回 3×，与原生对照的 Dock 呈现间隔 108.33/75.00 ms；恢复原生前后另有 58.33 ms 间隙。重开图最大通道差 1，但时序不合格，已撤。

### CP152 · PM5 / UX9 日用弹窗和实物记录 · 53df846d

- `P = R/cp91/pd126/`。`P/menu167.png`、`P/witness163/{menu167,live172,ctl172}.log`：Wi-Fi SSH 下确认日用 Dux -7、Qt -8，实机展开原 PowerUsageMonitor，显示「PD 已连接 · 试用 60 秒，拔线即关」，开关朝左。关闭弹窗后再次读回 `ready`、`deadline=0`、`owned=none`、`ack auto input_suspend=0`；`action=on` 是允许**下一次手动**开启，不是正在旁路。UCSI=PD，电池管理器仍标 SDP，实测 8.922 / 8.964 V，满电 22°C。未新增开机请求、记忆开关或更换电池模块。
- `P/witness163/{live172.jsonl,live172.json,boundary.log}`：69 条记录中仅同一 partner，零次物理 remove、零次 USB 离线。两段观察因重启观察器而截断、末段仍在记录；没有跨段拼接。14 个顺序与边界用例是离线验证。CP139、143 验了旧按压、旧请求、带载和模拟失联，不等于拔线。实物仍需在倒计时内断开，记录原连接消失、服务停止、恢复 auto；新连接及快速重插均应保持关闭，不能由观察器代开。

### CP153 · D1 / D6 / G5 日用合成器及图库 HDR · 53df846d

- `R/cp91/window147/daily161/{install163,session163,identities163,handoff164}.log`：niri-dux-touch -6 `7cc02b16-daily162`。首次检查受第二个 niri 进程干扰，改用实际会话身份核实桌面→greeter→桌面，tty1，XR30→XR24→XR30，两路 underrun 均 0，背光 455。已回到无临时探针的桌面；不等于人眼确认两个半屏。
- `R/cp91/gallery-swipe/avif160/deploy-up161.log`、`R/cp91/gallery-swipe/install152/live159/release164.log`：已装用户级 gThumb。普通 P3 JPEG、Ultra HDR 样本 05、Greg Benz 增益图和 PQ AVIF 逐个验证 879×770 窗口→全屏→窗口，每阶段连续 3 次状态正确；HDR 实读 XR30、10 bpc、CS=9、EOTF=2，普通图与各次退出均 SDR。没有测光，不外推 Firefox。

### CP154 · DL3 / DL7 日用 Android 返回和显式 PQ · 53df846d

- `R/cp91/guest146/release161/{dldaily164,post164}.log`：droidloom-runtime -66，日用 presenter `de642ac3`。3× 下 634×770 和 164×770 窄窗通过，三侧边缘内 3–4 像素均触发返回，移出取消和两指两种松手顺序未返回，重按仅返回一次；普通对话框叠加、任务与尺寸恢复通过。旧版 2.5× 见 `R/cp85/edge86/evidence/seat-focus88.log`。
- 同目录 `dldaily164.log` 静图和动态显式 10 位 PQ 通过，末项 adb 超时，单补 `release166.log` 软件路径通过。动态序列上报 7 个释放栅栏完成，宿主读取同一 DMA-BUF，测试应用已卸载，输出恢复 SDR。`advert166.log`：Android 仍报告 `supportedHdrTypes=[]`、SDR，不能宣称任意应用自动 HDR，也不证明 HEVC Main10 硬解。

### CP155 · G1–G4 图库交互、识别及 GTK 主题 · 53df846d

- `R/cp91/gallery-swipe/install152/{apply157.log,live159/records161.log}`：日用入口已安装。隔离图库前台按 2025-01-02、2023-11-15 排序；两张公开测试照片同组、拆为 1+1、撤销回 2，手动分类为「人物」。删除后刷新剩一张，移入原空目录后相册计数 1。没有使用 Gaze 模板，不是不同人物准确率验证。时间线与换片手势见 CP147；识别内存和时延见 CP146，能耗首轮作废见 CP151。
- `R/cp91/theme146/global155/applied157.log`：修正 CP147 的运行时换色失败；不重开 GTK3、GTK4、libadwaita 窗口，A→B→A 主题颜色查询和窗口背景像素均跟随，保留日用配置，不以重启替代。

### CP156 · UX6 / UX7 冷开、滑动和日用空闲 · 53df846d

- `F = R/cp91/frame111/`。`F/mask159.stats` 四轮慢滑上下 85.33–94.38 fps，输入至呈现 p95 25.00–26.95 ms，是临时 view150，不是日用满帧。`F/compact166{a,b}.{attr,quality}` 在 daily162 上试紧凑抽屉，冷开 Dock 间隔 41.66 / 108.34 ms，第一轮开启后段还有 75 ms 空档。`F/img167.halo.jsonl` 四种操作均有多级渐变，但除取消外不能同时确认像素复位时刻。未上线该试验。
- `F/foreground143/rest167/{board170.json,owner171.log,board172.json}`：封面未播放，旧启动器超时 124 作废。改由隔离会话的直接父进程按 pidfd 结束自己启动的进程，实测回收 −15、启动器 0、私有配置已移除、桌面恢复，非正常退出测试。各 6 秒，封面可见 / 最小化时 niri 单核 1.29 / 1.16%，DRM 忙时 0.94 / 0.31%，GPU 采到 160、342 MHz；Dux 渲染进程单核 1.83 / 0.98%，播放器无新损伤提交。不是所有后台应用的负载上限。

### CP157 · 同板上游差异与候选边界

- `R/cp91/upstream167/{decisions.tsv,verified.log,board-contracts.log}`：Debian main `f823ff34`、UEFI `90bc7fed`。不同分支补丁编号会重用。CI119 的 Adreno SMMU 0292 更正与本机原厂不符的 20 条 SPI，候选 26/26 对齐；SoundWire 0280 仅修正 Linux pulse 对应的 RX/TX 核心触发沿，不改唤醒 IRQ。两个 DTB 分开验证单一差异和反向恢复，均未刷入。须有独立回程后分别测 GPU/GMU 和录放恢复。0277→0281 及 0288 仅源码正反应用，不宣称驱动通过。
- 0207 已有首次 DSI MUX 写入，未重复叠补丁；保留 0228 提前停触摸及本机错误帧保护。未引入 CI122/123 挂起路径、反转电流符号、放宽 DSP 就绪检查或第二套调频器。PM2 只读观察器仍待真实开合盖，未以空闲记录替代手指或实体操作。

### CP158 · V1 / PF1 日用视频与静止桌面 · 53df846d

- `F = R/cp91/frame111/`，`V = F/foreground143/rules149/cadence157/`。`V/release176/{test.log,native178.log,switch178.sh,daily179.switch}`：点播弹幕尽量随视频帧绘制，保留无视频时钟时的渲染。画布测试覆盖暂停、恢复、倍速、清空、跳转和无可用轨道。仅替换日用 `/opt/PiliPlus/lib/libapp.so` 为 `03ed2f56`，启动器、Flutter 引擎、媒体插件及个人配置未替换。未启动播放器时可用板端 `frame111.UV1D696p/foreground143/rules149/clean178/switch178.sh restore` 还原 `c5dd1047`。旧 `clean178a` 未匹配封面，没有输入，作废。
- `V/stock175{a,b}.json` 与 `V/release176/{clean179a,clean179b,daily179a}.json`：同一 634×770 隔离窗口、公开 H.264 1080p、3× 120 Hz 平衡档，7 秒内每轮 210 帧、IRIS 与 VAAPI-copy 均命中，解码及显示丢帧增量均 0。中间约 5 秒视频绘制各 150 次，旧版损伤提交 300 / 261，候选 166 / 150，安装后 172，其中 22 次没有新视频绘制。niri GPU 忙时旧版 42.70 / 39.45%，候选 31.32 / 26.40%，安装后 32.21%；应用安装后 6.98%。GPU 采样频率不同，不作等频或能耗推断。未以单片验证全部格式。
- `F/idle137/{daily167,ring180}.json`：同一 niri PID 和启动时刻、相隔约 41.5 分钟，各取空桌面 6 秒。niri 单核 0.62 / 0.59%，DRM 忙时 0.26 / 0.32%，PSS 176613 / 175470 KiB；后者频率采到 160、342 MHz，Dux 渲染进程 1.61% 单核，宿主 0.69%。期间重启过 Dux；不代表有后台持续提交的应用或长期无泄漏。

### CP159 · UX6 / UX7 日用 Dock 与滚动 · 53df846d

- `F/ring178/{shell/ring-sync.patch,daily-qa.log,vfs-item.log,shell/drawer180.log}`：图标缩放和选中圈共用进度，按 Dock 交换缓冲推进，一帧迟到不会让图标先复位再等圈消失。18 项通过，Qt 6 入口及组件 lint 通过。ARM64 构包 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.1`，`F/ring180-{install,activation}.log`：35 个文件无异动，handoff 校验通过，Qt -8 不变。回退包为板端 `boot-loom9/desktop/frame112/` 的 -7，安装后重启用户 dms。
- `F/board180{touch,cancel,reverse,mouse}.mkv`、`F/board180.halo.jsonl`、`F/ring178/pitch180.json`：实装前台合成触摸、移出取消、反向和鼠标。四种操作录到 9 / 10 / 16 / 13 级退色，无独占层残留。原白点阈值在暗幕和光标下丢点；改用九点图标上行和左列的局部对比度，同时测环带色差。可辨认点距稳定回到终态的 1% 内后，色差分别在 0 / 18 / 16 / 16 ms 内回到终态 ±1 色阶，未见 25 ms 平台。仅为本轮录像，不把遮挡帧或鼠标悬停放大当成恢复，不拿录像算帧率。
- `F/scroll180.{log,frames,jsonl,metrics.json,summary}`：实装二进制，仅临时开追踪，慢滑上 / 下 88.27 / 84.00 fps，输入至呈现 p95 26.40 / 25.34 ms，64 / 63 个间隔中有 23 / 27 个双拍；GPU 频率中位均 900 MHz。未达 120。`swap178a.halo.jsonl` 冷开探针还见 158.33 ms Dock 呈现间隔，不能把修复圈尾停留称为解决抽屉首帧。已撤临时日志配置，重启回日用。

### CP160 · G4 带标签图片与整机供电 · 53df846d

- `R/cp91/classify146/quality176/{acquire.py,score.py,group179.jsonl,single179.jsonl}`：按人标类别选择 Open Images 验证集 53 张公开图、15 类，每类至多 4 张；不是用户相册或人员精度。批量和单张下，CPU 和 HTP 强制首选各命中 40/53，前五包含目标 52/53。两后端首选一致 53/53、前五集合一致 48/53。建筑和山脉仍易误分；这是小样本的单一目标命中，不代表全图库准确率。
- `R/cp91/classify146/power180/{meter180.jsonl,result180.log}`：满电 PD、无旁路，24 张一组，CPU→HTP→HTP→CPU 耗时 2.377 / 0.795 / 0.800 / 2.311 秒，含采集的进程组 CPU 时间 4033 / 605 / 609 / 3989 ms。电量计数 12529000 µAh 未变、22°C。338 组三次读取中 5 组跨过 250 mV 门槛，整轮功率作废；两对电流敏感性区间都跨零，不判节能方向。`meter152/meter174.audit.json` 更早一次也跨阶作废。平板没有可分辨此负载的独立累计能耗计，下一步要独立记录输入能量，不能以速度或 CPU 时间代替。内存与空闲释放见 CP146。

### CP161 · PM5 / UX9 供电回落与重新接电 · 53df846d

- `P = R/cp91/pd126/live180/`。`R/cp91/charge/` 的 `hold-run` 在持有期间也复核本次 PD 受电、USB 在线和实测输入 ≥7 V；即便没有换线、在线位不变，输入退回 5 V 也结束本次旁路，恢复高压不自动续开。`P/{full180,edges-final,verified,deployment}.log`：99 项生命周期、12 项连接边界通过，含持有中降压、写入两侧换线、确认时换线和清理竞争。包摘要、udev、systemd 及板端同版文件核对通过。只替换控制器 `hold-run`，不换电池模块、不新增自启，未将资格文件当开关。回退须在无活动服务且固件 auto 时用板端 `P/stage.path` 指向的 `before/` 一并恢复原脚本与其对应的验证记录。
- Wi-Fi SSH，loom9、Dux -7.1。`P/{loaded,trial,menuPower181}.log`：同一连接 UCSI PD、受电、USB 仍报 SDP。100%、22°C，稳定窗五次平均绝对电流 0 µA，短负载窗口三点 8.904–8.970 V、3.02–4.43 W、电池净电流均 0 µA，计数不变。确认后 60 秒自然到期，`ack auto input_suspend=0`，过期连接开启请求拒绝（65），保留 trial60。满电不单独证明分流效果；89% 电量时的实测见 CP128，旧控制器的带线重启见 CP131/132。
- `P/{panel181,acquireDrop181,heldDrop181,recovery181,resumed181,offline181}.log`、`{menuPower181,held181,disabled181,final181,off181}.png`：在 PowerUsageMonitor 触摸注入，确认中和倒计时中分别模拟 Type-C 设备未就绪。首次持有中断只等主进程退出，采到 `changing`，不计通过；改等 systemd 完成停止后再验。两种中断均回 auto，未就绪时点按无效且开启请求被拒，恢复就绪后仍为关闭，无截止时间。再次手动点按约 28 秒进入倒计时，点整行可提前终止。临时规则已撤、弹窗关闭、无持有。
- `P/witness181.{jsonl,json}`：122 条记录，前两段观察器重启截断，末段未结束，故解析器返回 2。仅连接 57826，USB 离线、真实 remove/add 和低于门槛的电压样本均为零。**不将模拟当实际拔线**，仍待倒计时内实物拔线、重新接入与快速换线；不要跨观察段拼接。

### CP162 · UX7 同帧绘制面积与排队 · 53df846d

- `D = F/composite141/delta180/`，临时 `7cc02b16-delta180`、Dux -7.1、Qt -8，3×、120 Hz、平衡，未开全局提前排队。`D/{d181s,d181a,d181b,d182b,d182a,d182s}.{analysis,csv,metrics.json}`、`D/d182.pool`：在同一会话正反序试原路径、仅遮罩、再对已证实不透明的效果像素关闭目标混合。每次上下各一次合成慢滑，以抽屉反馈和 DSI 时间戳精确匹配，检查 MSC 间隔。首轮日志保留的 ANSI 控制符导致解析器找不到窗口，保留 `.frames.ansi` 并去色重算，反序采集直接去色通过。
- 三种合并分别 88.02 / 88.67 / 89.07 fps，单拍占 66.0 / 67.7 / 67.5%，输入至呈现 p95 27.50 / 27.22 / 26.85 ms。替换命中相邻帧中全部 1281674067 个已证明像素，但正反序相对仅遮罩一增一减，不采用。原路径 256 对中 169 单拍、83 双拍、4 更慢；单/双拍上次事件至下次开始绘制中位 0.526 / 2.284 ms，而绘制到入队 1.191 / 1.223 ms。入队不是 GPU 完成。
- 原路径上下滑时，单拍与双拍的抽屉、壁纸、模糊壁纸、桌面输入各约 482 万像素，其他层合计约 1445 万像素。只计通过裁剪的实际绘制区域，不等同显存带宽或耗时。下一步在客户端按空闲几何收缩三层，保留原生内容与输入，不按名字跳绘。

### CP163 · UX7 / PM5 / UX9 日用按需图层与电源弹窗 · 53df846d

- `F = R/cp91/frame111/`，`D = F/composite141/delta180/`。`D/idle182/geo182.pool` 正反序测试空闲层几何，慢滑从 87.86 到 115.24 fps。最终采用 `F/surfaces184/shell/on-demand.patch`：提示和菜单不用时解除映射，弹窗外点收起层仅空闲时缩小。`D/demand183/dm183{a,b}.analysis` 启用和关闭时抽屉慢滑单拍的其他层绘制中位为 0 和 1445 万像素；`ab183.pool` 分别为 115.95 和 90.34 fps。没有按名字跳过合成、降低前景精度或启用全局预排队。
- `F/surfaces184/{revision,activate,node}.log`：loom9、日用 niri `7cc02b16-daily162`、Qt -8，实装 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.2`，内嵌版本 `3665c61e6c0eb68a`。43 项通过。`D/demand183/daily184.log` 实机前台验证提示消失无残留、桌面菜单重定位和触摸关闭、弹窗外点及 Esc、抽屉右键和 F10，收起后无独占层。撤回开关：移走用户 dms.service.d 下的 `88-y900-surfaces.conf`，用户管理器 daemon-reload 后重启 dms。`F/surfaces184/daily.pool` 仅这一轮慢滑 110.22 fps，仍见 50 ms 间隔。
- `F/surfaces184/{grabs,complete,edges,physical}.log` 及 `R/cp91/pd126/live184/`：31 项触摸/鼠标按压测试、生命周期与连接边界回归。新日用版 PowerUsageMonitor 在确认中和倒计时中分别模拟设备未就绪，均结束本次持有、固件 `ack auto input_suspend=0`，未就绪时请求返回 65；恢复后重开弹窗仍关，截止时间为 0。`acquireDrop184.log`、`heldDrop184.log`、`panel184.log`、`disabled184.png` 和 `verify184.png` 分验。`witness184.jsonl` 144 行，仍是同一连接、没有真实掉线或 remove/add，不能认作实物通过。合盖接收器运行，未产生合开盖回执；NT36536 没有真实坏帧恢复记录。

### CP164 · UX7 顶栏刷新和手势呈现 · 53df846d

- 日用 -7.2、Qt -8，3× 原生，120 Hz，平衡，VRR 关。`F/pill185/{candidate.patch,original.sum,candidate.sum}`：仅更新平板 `~/.config/dms/plugins/systemMonitorPlus/SystemMonitorPlusPill.qml`，只实例化当前方向指标，隐藏图表停止随值计算，竖栏标签不随刷新重建。`qmllint` 按同一 VFS 排除旧 unqualified 类后通过，该类告警 93→87。隔离 Wayland 的 `axes185{b,c}/layout` 横竖、样式、分列网速、动态更新和切回共 9 个状态，文本和几何逐项一致；首次只读挂载缺挂载点，补目录后重测。`stock/` 保存原文件，可核对当前 `candidate.sum` 后只还原该 QML 并重启用户 dms。
- `F/{scroll184,pill185a,pill185b,scroll185b}` 依次旧、新、新、旧，结束切回新版。`F/pill185/{abba-pulse.log,abba.pool,outcomes.log}`：剔除启动前 2 秒和非周期刷新，按最后一次刷新相位 ±100 ms 取每 3 秒的顶栏帧，每版 14 次。Qt polish 中位 / p95 由 8.57 / 11.59 降至 2.10 / 4.36 ms，超 8.33 ms 从 9 次降至 0 次。这是顶栏布局阶段，不是帧总时长。
- 板端合成 240 Hz 输入，按抽屉实际呈现间隔在各手势内合并，旧 / 新慢滑 112.39 / 115.31 fps，最长间隔 50 / 25 ms；快甩 119.08 / 115.49，惯性 112.47 / 117.65。慢滑输入到呈现 p95 20.07 / 22.17 ms，单拍率 97.1 / 96.5%，不能说每项都提升。对照更早的 -7.1（86.10 fps），主要提升来自按需图层。两次新版向上首次发生大面积损伤的帧 render 20.07 / 23.26 ms，距注入开始至该帧呈现约 62 ms；平均间隔不含首帧等待。开合另计 56.28 / 75.79 fps；不宣称满帧。
- `F/pill185/final.{png,log}`：实机顶栏温度、峰值、内存和网速可见。日用 Dux、niri、合盖及供电观察器 active，两个插件 loaded，减弱动画关，无独占层、临时追踪或持有。PD 8.888 V，开关关闭，固件 auto、input_suspend=0。没有真实拔线。

### CP165 · UX7 首滑的两次模糊程序加载 · 53df846d

- `F = R/cp91/frame111/`。`F/edge186/{on186,off186,mini186a,pass186a}.result`：停滚动阴影时首次大面积滚动帧渲染 1.60 ms，开时 23.82 ms；仅减采样或改循环未消除耗时。`F/edge187/proof/` 在日用 niri `7cc02b16-daily162`、Dux -7.2、Qt -8 上，3×、120 Hz、平衡档、无 VRR，分别从新进程的真实 Dock 合成触摸。Qt 已命中磁盘缓存，但同一 `eab1b427…` 程序仍要载入两次。按 `orig187a → ready187a → ready187b → orig187b`，首次滑动的大面积帧 render 为 26.06 / 6.25 / 3.84 / 19.29 ms，触摸开始到该帧呈现 61.81 / 40.69 / 35.14 / 50.89 ms。中间两次改在打开后准备；有一次额外渲染 42.41 ms，故未采用。`F/edge188/proof/scans.report` 分列触摸起点、渲染和输入时间戳，不跨手势计算间隔。
- `F/edge187/proof/{start188a,fit188a,full188a,polish188a}.frames`：把准备挪到启动期。先隐藏再恢复锚点，首次点按仍提交 1×1，之后还有一帧失效；设回显式屏幕宽高仍有此问题。全屏预热另耗时 38.41 ms。最终只在保留场景、已开滚动阴影的抽屉用同窗 1×1 透明无输入缓冲，交换后**先恢复锚点再隐藏**。`polish188a` 的准备帧 11.71 ms，点按后第一张即 1280×853，原生 3×，未改公共组件、着色器或滚动路径。
- `F/edge188/proof/{stock188q,polish188q}.*`、`pixel188.log`：实机前台验证首开、再开、滚动、早反向和复位。初态与复位相比原版全图最大通道差 1；滑后差异超过 3 的像素只在光标及 Fcitx 两个同图标应用的标签顺序，见 `moved-label-pair.png`，不是整图一致。`edge188e/edge188r` 早滑与快速收起再开均未再载入程序；早滑首帧渲染 5.06 ms，但从注入到呈现仍为 63.92 ms。`shadow188` 关闭阴影后重启，无准备帧、无该程序载入。整组命令在最后一次回传前超时，板端 4175 行帧日志及 8 行场景完整，单独取回解析，复核原偏好和服务恢复。启动、首滑和稳态分验，不能推断已消除冷开停顿。

### CP166 · UX7 / UX6 抽屉首次滑动与启动顺序 · 53df846d

- `F = R/cp91/frame111/`，`Q = F/edge188/proof/`，`B = F/edge189/`。-7.3 实装 `Q/live188a.report`：启动虽有 1×1 帧，但首次滑动又加载了两次模糊程序，大面积更新渲染 19.965 ms、从触摸开始到呈现 53.22 ms。`B/proof/origin189.warm` 四次诊断，激活时 Loader 均在加载；第四次窗口先交空帧，无材质动画和程序加载。仅凭交换时的 `painting=true` 不能判断刚提交的帧包含材质。
- `B/shell/edge-start.patch` 让 `DLauncherV2ModalHost` 等预热组件 `onLoaded` 再显示透明窗口，交换后先恢复锚点再隐藏。`B/proof/probe189.out` 逐次重启 5/5 均有一张 1×1 帧和两次程序载入，11.50–13.65 ms，发生在用户操作前。54 项 Node 测试通过，`make lint-qml` 两个入口通过。`B/{shell/drawer189,revision,activate}.log`：板上构建安装 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.4`，1825 份内嵌文件与候选一致，版本 `4029cc4739b92a00`，包校验 35 文件无改动。构包警告动态依赖未直接链接，运行时已映射 `/usr/lib/libdux-qt-base.so.0.4.77`。回退可核对板端 `boot-loom9/desktop/frame112/verified.sha256` 后装回 -7.3；撤掉整个预热变更则用 -7.2，重启用户 dms。
- `Q/live189{a,e,r}.report`、`B/proof/metrics.json`：实装后从 Dock 正常打开、刚可见即滑、快速收回再开，启动期之外无 1×1 或失效帧；均在点按前加载两次。首滑首次大面积更新渲染 7.14 / 5.82 / 6.16 ms，触摸开始至该帧呈现 44.91 / 36.93 / 45.48 ms。关闭阴影 `Q/shadow189.report` 无准备帧、无载入，已恢复原偏好。`Q/live189q.pixels` 初态与复位全图最大差 1，滑后超过 3 的 10430 像素全部在两个互换顺序的 Fcitx 标签，顶部 405 行最大差 1，见 `B/proof/label-exchange.log`。
- `B/proof/installed.{focus,jsonl}`：取消、Esc、反向、重开焦点通过；10 轮开合含 4 次反向，关闭后 3.7 秒两个 DRM 客户端常驻各降 81920 KiB，不相加，能再开关、无独占层残留。`B/{daily.pool,mixed-first.result}`、`F/scroll189.*`：平衡档 120 Hz、3×、VRR 关，板端合成触摸慢滑 114.66 fps、单拍 97.1%、输入到呈现 p95 21.42 ms，快甩 118.18、惯性 117.19。混合场景首次向上仍有 10.82 ms 渲染、49.74 ms 等待呈现，最长间隔 33.34 ms。开 / 关 57.86 / 73.33 fps，`Q/live189a.frames` Dock 间隔最高 116.67 ms。未达全程满帧。`B/proof/final.{log,png}`：原生日用合成器、两个插件正常，减弱动画关，滚动阴影开，临时追踪和测试目录覆盖已撤。

### CP167 · PM5 / UX9 接电只允许手动开启 · 53df846d

- `P = R/cp91/frame111/edge189/power/`。`P/{installed,bridge,physical}.log`：Wi-Fi SSH，Dux -7.4。板上 8 个充电控制文件、4 个服务桥文件及 3 个插件组件与测试件摘要一致。连接设备无自动拉起项，持有单元 `static`、`Restart=no`、绑定当次 Type-C 设备。常驻的是只读状态入口和观察器，并不续开旁路。UCSI 报 PD、角色 sink，battmgr 仍报 SDP，实测 8.923 V。只允许当前已连接且通过电压、供电和电池检查的 PD 充电器开启，不接受电脑 5 V、旧连接或无连接请求。
- `P/{panel.log,menu189.png}`：前台触摸打开原 PowerUsageMonitor，显示「PD 已连接 · 试用 60 秒，拔线即关」，开关在左。打开前、关闭后均为 `ready`、`deadline=0`、无持有、`ack auto input_suspend=0`；`action=on` 只表示可点按开启。未另行启动旁路。`P/{complete,edges,grabs}.log`：101 项生命周期、12 项连接时序、31 项界面用例通过，包括无充电器、确认中及持有中快速换线、同连接降压、旧按压和新连接。观察器 8 项、证据解析 14 项通过。带载到期和模拟失联见 CP161、163，保持插线重启见 CP131–132。
- `P/{observer.log,witness189.jsonl,witness189.json}`：144 条，仅同一连接，真实 remove/add 和 USB 离线均 0。前两段因观察器重启截断、末段仍打开，解析器按约定返回 2，不认定实物验收。待用户在实际倒计时内拔线，观察禁用及恢复 auto；重接后不点开关，再观察至少 18 秒；快速重插另验。PM2 无合开盖回执，PM4 触控 checksum、WDT、释放与恢复计数均为 0，不代表发生过并已恢复。

### CP168 · PM5 / PM2 / PM4 / SEC1 / SEC3 / G4 实机与现场验收入口 · 53df846d

- `V = R/cp91/verify190/`，Wi-Fi SSH，loom9、日用 niri `7cc02b16-daily162`、Dux `9f7d6510-7.4`、内屏 120 Hz 3×。`V/{firmware190,physical190,observe-deadline,final-boot}.log`：PD 受电，8.981 V、满电、无持有，状态 `ready`、`deadline=0`、`ack auto input_suspend=0`。仅允许手动开启；没有为取证开启旁路。`V/charge-{manifest,lifecycle,edges,grabs,policy}.log` 校验清单、101 项生命周期、12 项时序、31 项按压及适配器策略通过，`V/{observe,witness}-tests.log` 8+14 项通过。CP161 实机带载到期、CP163 模拟断开、CP167 安装件和电源菜单结果沿用，均不代替实拔。
- 读到的 PM5 仍是 144 条、同一连接、USB 离线和 Type-C 移除/新增均 0。当前 `y900-pm5-observe` 是用户临时单元，订阅本轮 12 小时，非开机自启。实际验收先核对 `systemctl --user is-active y900-pm5-observe`。在 PowerUsageMonitor 手动开启，约 28 秒确认后，等倒计时显示数秒再拔线，等禁用，重新插入后至少 18 秒不操作，核实不续开和固件 auto；快速重插另验。按 `R/cp91/pd126/witness163/witness.py` 分段核对，不能跨重启拼接，未采到拔线期间快照不认作已见禁用。
- `V/{gate190,post-lock,cover,dux-lock}.log`：键盘驱动和 logind 均为开盖。正常锁屏、背光读回 455→0→455，DPMS 一直 On，Dux 安全锁与 logind 均保持锁定；未录入时人脸 PAM 返回拒绝，零提示且密码失败计数不变，常规密码一次解锁，摄像头挂起。观察器正确排除了无合盖证据的灭屏。锁屏 QML 41 项、盖状态与 Greeter 38 项通过。服务停止回退沿用 CP103；仍需实际合开盖、现场回显、本人录入、匹配和非本人拒绝。未改认证配置。
- `R/cp91/touch/physical190/`：已安装本地用户应用「触屏四角测试」。仅在本人点击开始、前台全屏且本机桌面解锁时打开 NT36536；按内屏顺时针逐角单指轻按半秒再抬起。完整窗口写 `~/.local/state/y900-corners/*.json`，无坐标，不采键盘或笔。`V/{corner-tests,corner-install,gi-abi}.log`：六项事件测试、桌面文件校验和 GLibUnix 回调检查通过。`V/{welcome190,run190,escaped190,refocused190,timeout190}.{log,png}` 及 `away-{before,after}.log`、`timed190.log`：普通用户从桌面入口启动，开始才打开 event6，Esc、失焦和 30 秒超时后均关闭，不自动恢复读屏，不产生完成回执。`restored190.log` 已回空桌面。撤回只移除本次新增的 `~/.local/libexec/y900-corners` 和 `~/.local/share/applications/io.y900.Corners.desktop`。本次无真人四角、无真实坏帧，不能用计数全零宣称恢复。
- `V/{board,tpm-live,final-boot}.log`：`/dev/tee0` 已枚举，TPM 设备、类实例和 ACPI TPM2 表仍无。早启服务结果见 **CP91**，查名见 CP80，跨启动硬件包裹样本见 CP104。上游 TPM v5 需可访问的厂商 TA，验证板为 Glymur；未重发已失败的服务请求、未修改引导或认证。
- `R/cp91/classify146/meter190/evidence.json`、`V/{meter,energy-sources}.log`：复核既有数据，18 份来源 SHA-256 一致。24 张 ABBA，CPU/HTP 墙钟比 2.99、2.89；另 26 张分组工作负载，作用域匿名内存采样最大值 206.18 / 158.98 MiB，结束后约 17.73 MiB，并非整机峰值。公开 53 张两后端首选相同，首选命中 40、前五 52。338 个电压-电流-电压样本中 5 次跨阶 410–461 mV，满电净电流为零，原功率试验作废。无独立能量通道，需带时间戳和累计能量的校准 PD 表、等长窗口、空闲扣除与电池净充放电控制后才判整机能耗。

### CP169 · PM5 / UX9 限时持有与现场验收 · 53df846d

- `V = R/cp91/verify169/`。Wi-Fi SSH，loom9、日用 niri `7cc02b16-daily162`、Dux `9f7d6510-7.4`。`V/{apply,idle-watch,pm5-ready}.log`：原 144 条记录封存，不拼接。临时用户单元 `y900-pm5-observe` 在手动启动持有时才开采样窗，闲时只等 inotify，不读电池、不发控制请求、不随开机启动。板端 `pm5-watch/hold169.jsonl` 权限 0600；`V/payload/` 保留当时的验收程序。
- `V/{actual-panel,off-after169}.log`、`V/actual169.{jsonl,json}`：在原 PowerUsageMonitor 合成触摸开启一次。满电，约 29.6 秒首次采到 held，稳定窗 5 次平均绝对电池电流 0 µA。持有时短负载 4 秒，随后 USB 8.966 V、634 mA，电池 0 µA。持有 60 秒后日志为自然到期，固件 `ack auto input_suspend=0`，无持有。`V/{started169,held169,auto169,off169}.png`：到期瞬间尚提示等待恢复，重开菜单开关关闭。120 秒观察段正常结束，14 条、仅一次启停，无移除、重插或 USB 离线；实拔和快速换线仍待验。
- **PM2/PM4**：`V/{lock169,lid-post,away,timed-out,restored}.log`。锁屏背光 455→0→455，Dux 和 logind 持续锁定。合盖观察器现核对本次启动、脚本、同一次背光服务和同一登录会话；普通灭屏被排除，实物合盖仍无回执。用户应用「触屏四角测试」支持单轮或连续 10 轮，每轮 30 秒。前台启动后打开内屏触摸设备，取消、失焦、锁屏或超时关闭，恢复焦点与解锁不重开；未保存触点，不计真人通过。`V/final/`：锁屏与盖状态 44、四角 13、观察 9、分段 14 项通过，板端 28 项通过。`y900-lid-accept` 为用户观察服务，停止观察不影响实际盖状态处理；四角应用撤回见 CP168。
- **SEC1/SEC3/G4**：`V/{gaze169,restart-paths,lid-post}.log`：7 次均为正常停止后重启；未录入时拒绝人脸认证、零密码提示、不增加密码失败计数，密码解锁成功。服务不可用沿用 CP103；没有真人匹配或非本人拒绝实测。有 tee0、无 TPM，未改认证与固件。`R/cp91/classify146/meter190/{join.py,bounds_test.py}` 支持独立累计能量、时钟误差和相邻空闲扣除。`V/final/{energy-tests,no-pd-meter}.log`：6 项通过，缺少同步独立表数据时拒绝 CP160 原始 338 组数据，不判断节能方向。

### CP170 · PM5 / UX9 确认期间供电回落也取消 · 53df846d

- `V = R/cp91/verify170/`，Wi-Fi SSH、loom9、Dux `9f7d6510-7.4`。原来只在写入前后、公布倒计时前和持有期间要求输入 ≥7 V，确认窗口中途掉到 5 V 再恢复仍可能继续。现在 6 次过渡采样、5 次稳态采样也逐次核对。掉压或读不到电压立即结束本次操作，恢复后只能重新点。供电撤销且成功清理不会让同一连接的服务留在 failed；清理失败仍报故障。开机、不点开关接电、打开菜单均不启动旁路。没有修改内核、热换电池驱动或重启设备。
- `V/final/{host,complete,edges,grabs}.log`：101 项生命周期、14 项时序、31 项交互及适配器策略通过。包括未接电、反向、无 PD、电脑 5 V、持续在线快速换线、原按压失效，新增过渡期和稳态单次跌压、最后一次电压不可读。`V/{verified,user-verified,deployment,stale,board-final}.log`：板端校验包、udev 和 systemd 通过；过期服务请求未进入确认，也未留失败单元。启动确认共读 23 个电压样本，8.890–9.341 V。`V/{loaded,trial}.log`：满电 22°C，稳定窗 5 次平均绝对电池电流 0 µA；短负载窗口 3 点 8.930–8.999 V、5.01–5.85 W，电池 0 µA、计数不变。确认后 60 秒自然到期，读回 auto。新版本仅恢复 `trial60` 资格，不是常开。带线重启沿用旧版 CP131/132，非满电见 CP128。
- `V/{tablet-ui,acquireDrop170,heldDrop170,final-panel}.log`、`V/{initial170,start170,held170,disabled170,restored170}.png`：原 PowerUsageMonitor 点按，确认中、倒计时中各模拟一次 Type-C 设备未就绪，均恢复 `ack auto input_suspend=0`。未就绪时两次开启请求均拒绝（65），触摸无效；恢复后无持有、截止时间 0，重开弹窗仍关闭。已撤临时规则、关闭弹窗，无活动或失败的持有单元、无遗留定时器。**实物未拔线**，上述结果不能替代物理验收。
- `V/{timing-final,covered,witness,rearmed-power}.log`、`V/trace.{jsonl,json}`：观察器遇到下一次手动启动后从该次重新计满 120 秒；若重插接近结束，保留接入后 18 秒取样和读回时间。两段自然结束，后段覆盖三次启停 234.932 秒，最后一次启动至结束 120.032 秒。两段都只有连接 57826，没有真实 remove/add 或 USB 离线，不能认定实物通过。用户临时单元已回 inotify 等待。当前会话实拔时保持弹窗可见，等倒计时出现数秒再拔，等开关禁用后插回，至少 18 秒不操作。快速重插另测。用 `R/cp91/pd126/witness163/witness.py` 解析完整 `pm5-watch/hold169.jsonl`，区分同连接逻辑失联与实际换线。
- 回退：确认无持有、无活动单元、固件 auto，按 `V/stage.path` 指向板端目录的 `before/SHA256SUMS` 校验，成组还原 `common.sh`、`y900-bypass`、`hold-run` 和静态模板，重载 systemd，最后恢复配套的 `y900-bypass-pm5`。观察器原件在用户测试目录 `verify170/prior/`；单独停用 `y900-pm5-observe` 不影响电源策略。

### CP171 · PM5 / UX9 电源弹窗取消读取、PM2 / PM4、SEC1 / SEC3、G4 · 53df846d

- `V = R/cp91/verify171/`，Wi-Fi SSH，TB522FU，内核 `7.3.0-tb522fu-loom9`，Dux `9f7d6510-7.4`。`V/{current171,ready171,board-state,end171,firmware-end}.log`：PD 受电 8.933 V，结束 9.318 V，满电。持有模板 static、无自动重启，设备无 Wants。电源菜单为 `ready`、`deadline=0`，无持有，固件 `ack auto input_suspend=0`。本轮没有请求实际开启。观察器仍在等手动操作，记录摘要与 CP170 的 49 行相同，未发生可核验的实物拔插，仍限 `trial60`。不因菜单可点就判为开启。
- `V/bridge-failure.log`：一次只读状态回复写入已断开的 socket，Python 退出再次刷新缓冲，状态 120。不是充电服务退出，日志不能确定哪个事件关闭了客户端。`R/cp91/bar123/bypass/root/y900-bypass-bar` 现在直接写一行 UTF-8，只将 socket 对端断开视为取消，普通管道失败仍报错。`V/{pm5-check,bridge-install,bar-smoke,socket171,isolated-request}.log` 和 `V/menu171.png`：策略及断读、101 项生命周期、14 项连接时序、31 项 QML 交互通过；真板连续两次断开读取、两次重读、前台触摸打开一次，5 个实例均正常结束，开关关闭，已清单个历史失败标志。只在独立挂载命名空间隐藏 Type-C 后实装入口返回 `unplugged`，旧开启请求拒绝（65），回到原连接仍关；不计物理验收。未改控制器、授权、启动项或充电门限。撤回时无持有再用 `V/bridge.path` 下 `before/y900-bypass-bar` 或 `V/before/` 中旧件（`670d41d5…`），恢复 root 所有、0755。
- **PM2 / PM4**：`V/{host-guard,arm-guard,install,lock171,post-lid,verify-seat}.log`。已更新用户级 `tb522fu-power` 与 `y900-lid-accept`；合盖期间屏蔽侧键和亮度变化导致的误亮，重新合盖时保留恢复亮度。主机与 ARM64 各 48 项通过；锁屏实际背光 786→0→786，DPMS 保持 On，Dux 与 logind 锁定到密码解锁。普通灭屏不算合盖。驱动开盖、无实物回执；四角无报告，checksum、WDT、释放和恢复计数全 0，不计坏帧恢复。以前台开盖、已亮屏且无灭屏操作为撤回条件，成组恢复 `V/before/` 中两个旧件，重启用户 `tb522fu-lock-idle` 和 `y900-lid-accept`。
- **SEC1 / SEC3**：`V/{measured-boot,of-consumers,gaze-branches,gaze-offline,board-state}.log`。有 tee0，无 TPM 设备、EFI、ACPI TPM2 或设备树启动事件日志来源；未将保留内存推断为可信测量。未改变认证或固件。未录入和临时停止 gazed 两种情况人脸通道均拒绝、零提示，密码失败计数不变；服务停止时仍可用密码解锁，已恢复服务。ARM64 非匹配、超时、取消及密码回退等 7 个分支通过，并非真人拒识。
- **G4**：`V/{resident,sequential}.jsonl`、`V/ram-summary.json`。图库原来在 4 张批次后为尾批打开第二个模型而不释放第一个。现在只用有效图凑批，余下 1–3 张之前先退出批模型，日常增量仍逐张。3 张公开图各取两份、平衡档、约 18 ms 间隔按同一 cgroup 中各进程 `smaps_rollup` 的 PSS 求和，不含采样器及 DSP 私有内存。修改前后各测一次，6 张 CPU 采样最大 194.61→125.46 MiB，HTP 192.17→152.99 MiB；同时见到的 ORT 子进程 2→1，空闲 0。对应整次 CLI 用时 CPU 1.024→1.085 s、HTP 0.897→1.008 s。新版本单张 CPU 0.462 s、HTP 0.546 s。该轮降低了驻留峰值，不能推断提速或节能。
- `V/{mixed,onboard,publish-gallery,gal-check,meter-guard,no-meter}.log`、`V/group171.jsonl`：两后端均处理 11 张、跳过 4 张缺失、过期或损坏样本，4+4+3，无重复；另验 4+1、增量及人物拆分撤销。53 张公开样本首选均命中 40，前五 52，逐图前五得分与旧版 `group179.jsonl` 相同。能量校验 6 项通过，无同步独立表，拒绝沿用旧数据。日用 `src/inference.py` 已随 `install152.json` 成组更新；首次部署发现用户尚无索引目录，按 CLI 约定只建私有目录和写锁，未扫描个人照片。日用监听仍禁用，自动识别仍关。撤回需关闭图库、停止自动识别并持有写锁，按板端用户测试目录 `verify171/library171/previous/SHA256SUMS` 还原旧脚本和清单。旧 CP149 运行库未重打，重新打包识别增量时从当前图库源取脚本摘要。关键证据摘要在 `V/evidence171.sha256`。

### CP172 · PM5 / UX9 按每次供电手动开启，带线重启不续开 · 53df846d → 9f692792

- `V = R/cp91/verify172/`。平板走 Wi-Fi SSH、loom9。`V/{supply,deploy,rule-result}.log`：UCSI 报 PD，battmgr 类型仍报 SDP。原来仅按 Type-C 连接辨别旧请求，墙端失电时连接可能不变。现在还区分 USB 输入连续在线的区间：任一连接失效就结束本次请求。恢复供电、插入充电器和打开菜单均不会启动旁路。供电正常的普通变更不影响本次操作。没有更换内核或增加开机启动项。
- `V/{host,complete,edges,grabs,stage,stage-user,archive}.log`：生命周期 101、供电时序 22、QML 35、观察 10、证据解析 14 项通过，另验策略、断读、udev 和包清单。覆盖断电期间按下、同线复电后松手、快速换线、排队请求、低压、定时器和新旧操作交错。`V/{loaded,qualified,trial}.log`：实接 PD、满电、23°C，确认约 29 秒，稳态 5 次平均绝对电池电流 0 µA；短负载窗口 3 点输入 8.923–8.979 V，电池均 0 µA，电量计数不变。确认后 60 秒自然到期，固件恢复 `ack auto input_suspend=0`。只恢复 `trial60`，不是常开或独立电表验收。
- `V/{acquireDrop172,heldDrop172,event-format}.log` 和 `disabled172.png`：在确认中和倒计时中各模拟一次 USB 设备未就绪，Type-C 未换线。两次均自动停止并恢复 auto；无电源时开关禁用、请求返回 65。复电后截止时间 0，旧菜单、命令行和排队请求均未启动旁路。`absent172.log`：在新启动的隔离命名空间隐藏 Type-C，使用当前连接的有效请求也被拒绝（65）。以上均非物理拔线。若系统没报离线且两次采样之间已复电，该瞬态无法判定。
- `V/{reboot,prelogin,postlogin,fresh172}.log`、`actualBoot172.png`、`fresh172.png`：从现有 PowerUsageMonitor 手动点开，剩 57 秒时保持充电器连接正常重启。旧持有停止，新启动登录前无启动记录，8.846 V、Charging；登录前后都无持有、固件 auto，两次旧点击都返回 65。桌面电源弹窗显示「PD 已连接 · 试用 60 秒，拔线即关」，开关关闭。`V/{manual,manual-held,manual-result}.log`、`stopped172.png`：重新点开后实读 `ack inhibit-charge input_suspend=0`，点关恢复 auto，关闭弹窗。`V/{final-power,recovery}.log`：仍接 PD，8.914 V、无持有、auto，无遗留测试规则。
- `V/trace172.{jsonl,json}` 和 `V/after-boot.{jsonl,json}` 分启动解析：重启前 3 段、重启后 1 段正常结束，未见 Type-C 移除/新增或 USB 真实离线，`physical_pass=null`。重启中的片段不拼接。用户临时单元 `y900-pm5-observe` 已重新布置，空闲只等 inotify，本次用户测试目录 `frame111.UV1D696p/pm5-watch/hold172.jsonl`，权限 0600。实物验收时保持电源弹窗可见，手动开启，等倒计时出现数秒后拔线，待禁用再接回，至少 18 秒不操作；快速重插另验。用 `R/cp91/pd126/witness163/witness.py` 检查完整观察段，结合开关和固件读回。
- **显示、合盖、触摸、Gaze**：`V/pm5-172-{greeter,desktop}.json`、`V/{login,live172,final-boot}.log`。本次重启登录页→桌面，XR24→XR30，37 帧各为 119.999 / 120.000 Hz，双路欠载 0，不代替实屏观察。首次密码登录前 Gaze 会话锁定，登录后开启，摄像头挂起，未录入真人。合盖与锁屏观察、Dux、niri、DroidLoom 均活动；仍开盖、无四角回执、触控故障计数全 0。未取得实际合开盖、触控故障恢复或真人匹配结果。
- **SEC1 / G4**：`V/{endpoints,live172}.log` 有 `/dev/tee0`，无 TPM 节点、EFI 或 ACPI TPM2 表。高通驱动要求可访问的 TPM TA，见 CP91、CP171；本轮没有重发服务调用或更改认证。设备树仅见 SCMI `protocol@13`（性能），未见独立累计能量通道。CP171 的图库内存及质量结果保留，不能从满电零电池电流判断 HTP 与 CPU 谁省电。
- **回退**：`V/archives.sha256` 对应本地新旧包，`V/recovery.log` 验过板端 `V/stage.path` 指向目录的 `before/SHA256SUMS` 共 10 项。回退前先确认无活动持有并读回 auto，成组还原控制器、桥、规则和模板，重载 udev、systemd，最后还原同版 `y900-bypass-pm5`。观察脚本旧件在 `V/prior.tgz`，仅停止用户 `y900-pm5-observe` 不会改变充电策略。

### CP173 · PM5 / UX9 同线复电和弹窗纠正，PM2 接管、PM4、SEC1 / SEC3、G4 · 9f692792

- `V = R/cp91/verify173/`，`U = V/popup/`。Wi-Fi SSH，TB522FU，`7.3.0-tb522fu-loom9`、Dux `9f7d6510-7.4`、Qt `5045e5a8-8`、niri `7cc02b16-daily162`。本轮未重启平板。桌面 20 → greeter 101 → 桌面 124，随后为重新载入 QML 单独重启 Dux。板端继续平衡档、3840×2560、3×、120 Hz。没有换电池、触摸或图形驱动。
- **PM5 / UX9**：`V/{fixture-173,cut173}.log`、`V/disabled173.png`：保持真实充电器连接，仅让 systemd 暂时判断 USB 设备未就绪。原弹窗在服务停止、固件已确认 auto 后仍显示剩余 56 秒。满电时插电状态可以不变。现 `R/cp91/bar123/power125/new/BypassController.qml` 仅在弹窗可见时监听限时服务退出，作废旧读数，重新读取受电与固件状态；事件本身不授权任何操作。`U/{predeploy,vfs-lint,arm,restart,ready}.log`：Dux VFS 下 qmllint 无警告，原组件一项未使用导入提示。主机与 ARM64 各 35 项 QML 交互通过，另有 22 项连接时序及策略、断读测试。仅插件重载后未见监听进程，重启 dms 后确认弹窗内有、关闭后无。
- `U/{foreground,acquireUI,stopUI}.log`、`U/{onBheld173,stopUI-170,stopUI-550,stopUI-3000,powerRestored173,freshC173}.png`：前台触摸开关。确认中及倒计时中分别模拟一次失联；无电源和复电后旧菜单动作均拒绝（65），旧 CLI、排队请求均未启动。服务退出后 +170 至 +535 ms 取得的首张图已禁用，此为抓图窗口，不是精确响应时间。失联和复电均读回 `ack auto input_suspend=0`；菜单重开仍关。**不是实物拔线**：USB 实际在线，Type-C 连接未变。CP172 的实接带载、带线重启和登录前后验证继续有效，控制器身份未变。
- `U/same-cycle.log`、`U/{manual,expiry}{Held,Released}173.png`、`U/restored-{system,desktop}.log`：供电不变，确认中关闭再打开弹窗，手动关闭一次；另一次等待 60 秒自然到期。两次从启动至停止分别为 32.519 秒、90.445 秒（含确认期），固件均由 inhibit-charge 回到 auto。到期日志 `requested duration expired` 和 `released cleanly`。无持有、失败单元或临时规则，socket 拒绝数 0，弹窗已关闭。`V/{final-probe,current-watch}.log`：PD 受电 8.953 V，`ready`、截止时间 0、固件 auto，模板 static、Restart=no，无开启记忆。仅 `trial60`，不延长、不常开。
- `V/{final-watch-tests,watch-final-arm}.log`：观察器、判读器主机与 ARM64 各 10+25 项通过，旧日志按启动分别回放。首次开启不再依赖按下前已读到菜单：仅在单次观察中按请求和菜单匹配供电序号，不输出原始连接键。`U/daily.{jsonl,json}` 三段正常结束、五次手动请求、四次进入倒计时。两段见同一 Type-C 连接的新供电周期且关闭（第 14、43 行）；最后两次手动开启仍在同一周期，不借用彼此的结束记录。无真实 remove/add 或 USB 离线，`physical_pass=null`。临时用户单元 `y900-pm5-observe` 在本次图形会话只等手动启动，文件为 `frame111.UV1D696p/pm5-watch/hold173.jsonl`（0600）。实拔操作：倒计时出现几秒后拔线，待开关禁用再接回，至少 18 秒不操作；快速换线另验。最后一次手动启动 120 秒后取完整记录，另核对弹窗与固件，不能把服务停止原因当插拔证明。
- **D1 / PM2 / SEC3**：`V/{lid-host,arm173,lock-test,offline,seat-switch,greeter-run,greeter-session,login-session,entered,returned}.log`。以请求到达时间去除开盖唤醒前已排队或随后 350 ms 内到达的空闲灭屏、侧键重复动作，真正合盖仍优先。主机及 ARM64 各 51 项通过。安全锁屏和 greeter 背光均 1282→0→1282，DPMS 保持 On；锁屏在迟到空闲动作和侧键后仍亮且保持锁定。未录入和暂时停止 gazed 时人脸通道均拒绝，密码失败计数不变，均可密码解锁。gazed 已恢复，登录页会话锁定、密码登录后可用，无录入。不把合成器图像或普通灭屏当作实物合开盖、两半屏回显或真人拒识。
- **PM4 / SEC1**：`V/{recovery,noncharging-end,sensors-end,board-before}.log`。实际 NT36536 驱动代码离线跑 12 / 16 位校验、WDT 边界、空闲、SPI 异常及电源管理六组。没有操作触摸硬件；空闲也可能增加驱动释放计数。实板坏帧计数仍零，四角与合盖回执均零。仍只见 tee0，无 TPM 设备、ACPI TPM2 表或可信启动测量日志。未更换固件或认证策略。
- **G4**：`V/cpu173.jsonl`、`V/cpu-summary.jsonl`、`V/{cpu-bound-tests,pd-limits,no-pd-meter}.log`。平衡档，公开样本重复至 12 张，按 CPU / HTP / HTP / CPU 分库，一轮各一批。两次均值：耗时 1.334 / 0.655 秒，子进程 CPU 时间 2.132 / 0.339 秒，最大分数偏差 0.001364，退出后均无工作进程。仅 CPU 工作对应的 EM 区间 5.76–22.88 / 0.41–7.94 mJ 每张，范围重叠且不含 HTP、内存及整机基线。两套边界检查各 6 项，拒绝无同期独立电表的旧数据，不能断言省电。图库自动识别仍关。
- **回退**：`V/before/SHA256SUMS` 九项及 `V/bundle/lid/SHA256SUMS` 已核验，原有三项未改资源和同摘要旧 greeter 测试已补全。无持有、固件 auto、桌面开盖已亮且未锁时，可用板端 `verify173/popup/BypassController.qml` 还原 `powerUsagePlugin` 的同名文件并重启 dms；仅停用户 `y900-pm5-observe` 不改变充电策略。桌面旧件为板端 `verify173/before/{tb522fu-power,y900-lid-accept}`，还原后重启用户 `tb522fu-lock-idle` 与 `y900-lid-accept`；greeter 原件路径见 `V/deploy-greeter.log` 的备份目录下 `before`。摘要见 `V/evidence173.sha256`。

### CP174 · PM5 / UX9 实拔、重接与快速启停，D1 启动校验 · 9f692792 → 62fc69b1

- `V = R/cp91/verify174/`。`V/user.jsonl:131–166` 是用户在旧版上的一次完整实拔。最后一次持有采样 8.918 V、0 µA；USB 与 UCSI 均离线，Type-C 移除后 83 ms 的读数为禁用、截止为零，97 ms 收到服务停止。3.495 s 后新连接，先约 5.57 V 不可开，2.643 s 后 8.808 V 可操作，至 +29.432 s 的采样始终关，电池重新充电。`V/replay.json` 第五段无问题，第四段有合并事件，不拼接。不同设备的 udev 工作线程可乱序送达，仍检查序号重复和同设备逆序；`physical_pass=null` 不是否定真实拔插，也不是新版复验。
- `V/{first-loaded,first-trial,driver-board}.log`：再次手动开启，固件 `ack auto input_suspend=0`，但内核拒绝写入 `EBUSY`。固件可在 5 秒巡检间自行退回自动充电；原 `lenovo_inhibit()` 在读回前先判断旧 `hold_owned`。`R/bypass-power/src/qcom_battmgr.c` 现在只在读到充电已使能且输入未挂起时撤销旧标志，禁充时的重复请求仍拒绝。`V/driver/{build,reconnect-test,rehearse,selection}.log`：旧源码的 ARM64 `.text` 与在机件一致；新件 ABI、符号、三组状态机、独立挂载预演、单次冷启、选择及撤销均通过。未热卸模块，未改启动分区。新 Build ID `55f97ea87c56c43db6676cedc772aa416971173c`。
- `V/driver/greeter-failure.log`：单次冷启动时 `greetd` 的启动前校验发现 CP173 更新的亮屏程序与旧清单不符，连续失败；与电池模块不是同一个问题。`V/greeter/`：`R/cp91/display105/integration/greeter-manifest.sh` 从 CP173 已测包生成配套清单，篡改样本被拒。未更改守卫或二进制校验。`V/driver/{greeter-mapped,greeter,user-session,user-ready}.log`：重启服务后进入登录页、密码进入桌面，未代替实屏观察。回退亮屏程序必须同时还原对应的 `/usr/local/lib/y900-handoff/original.sha256` 并运行同目录的 `guard verify`，不使用已退出日用的 `y900-vt-trial`。
- `V/{loaded,qualified}.log`：单次启动下 CLI 225 ms；PD 8.894–8.958 V，负载及随后 3 次电池 0 µA、计数不变；稳态 5 点平均绝对值 0 µA，60 秒自然到期恢复 auto。`V/times.jsonl`：真实桌面合成触摸松手至 systemd 就绪（已核对固件及定时器）五次 265–293 ms，非纯固件耗时。`V/row174early.png` 的抓取区间 +485 至 +571 ms；`again174` 在 +650 ms 再按成功，第二次松手至恢复读回 126 ms。`V/{offline174,afterReconnect174}.png` 和 `trials.json` 为同一条线模拟系统失联，非再次拔线。
- `R/cp91/irq174/`：`baseline.log` 以当前启动分区对照，`verify.log`、`repack.log` 验证 0292 只改 GPU SMMU 中断属性 20 字节，0280 只改两处 SoundWire 中断共 2 字节，可反向还原。PD 线没有 fastboot 数据通道，Wi-Fi SSH 不跨引导加载器；两件未刷写，未宣称中断或音质改善。

### CP175 · 内放 focus、两路高音反馈与受控增益至 1000 · 62fc69b1 → 19bb579c → 2c5ae1c9 → 854862a8 → e24eb638

- `S = R/cp91/speaker175/`，`G = S/guarded900/`。TB522FU、loom9、EasyEffects 8.3.3。`S/{focus-run,focus-after,check.e084gCLD}.log`、`G/{handoff,daily-bindings}.log`：从实际的 `media` 切换到 `focus`，内放两条自动加载均已生效，2c5ae1c9 桌面登录后实读仍为 focus。实机数字监视端小信号相对 media，400/2600 Hz 分别 +6.026/+9.431 dB。隔离播放合成音乐 +1.351 LU，1.6–4.2 kHz 对 230–640 Hz 的能量比提高 2.986 dB，保留 115 Hz 高通和 −1.5 dBFS 限幅。不是声压或听感结论。`~/.local/bin/y900-sound media` 撤回（双绑定逐字节核过），`focus` 切回，`daily` 仍保留；备份 `~/.local/state/y900-focus.dJv27Ae1/before`。
- `S/{pass2,silent,left,right,cross-hl,cross-lh}.log`：第一次配对启动 19bb579c，850 左侧 6 kHz 仅 0 号高音有非静态 ST，右侧仅 1 号，静音无；高低频互换带动 0/3/5 与 1/2/4。2c5ae1c9 恢复日用。`G/{integrated,integrated-stats,agc-factory}.log`：第二次配对启动 854862a8，AW `f8b920ac`、q6apm `2ddee5be`，原厂校准 RE、SP 收发 GET、SKTune、五段及 6×0x7250 核对，AGC 关、BOP 开。−44 dBFS 固定输入，六颗实读 767→800→850→900→950→1000→767。双麦 6/2.71/1 kHz 相对首尾 767 均值的三频中位数为 +3.125/+7.793/+12.521/+17.225/+21.905 dB，回程三频最大偏差 0.203 dB。1000 的 6×0xc02d 在播放流未关时由内核定时退到 6×0xc116；停流读回 6×0xc3ff。129 组 ST 静态，未触发热保护。`ascent` 时标未过、`matched` 末次 1 kHz 信噪比未过，不计。
- `G/ctrl-{zero,HL,LH,comparison,fixed767}.log`：850 起补偿节目输入，850 和 900 的 6 kHz 左/1 kHz 右仅 0/3/5 的 ST、R0 有变化；交换仅 1/2/4，静音均无。950、1000 及额外 767 对照（峰 −22.281 dBFS）未见变化。六路均有可区分的实物反馈，尚未证明连续有效、绝对准确或已经触发并恢复过载保护。所有通道的 VMAX 在各对照内不变。调小节目不等于调小 SP 自带导频。
- `G/{pre-return,status-daily,daily-bootcheck,login-and-alsa,music-post}.log`：e24eb638 正常重启，五个实载模块与原件一致（AW `6a407623`、q6apm `ed4e4015`），拓扑及 ACF 校验通过，五段开、无 VI 入口或试验挂载，6×767/767、双 PCM closed、ADSP running。两次启动 `greetd` 守卫通过、Wayland greeter active、零重启；e24eb638 的 niri 与 dms-greeter 均在运行，未代登入、非实屏观察。电池 `55f97ea8`，e2fsck=0。`S/music24{a,b,c}.log` 前两轮同步不合格，第三轮全采集区出现满量程，均不报音乐声压。测试仅留数字，无校准 SPL。A3 未通过，未加大日用档；临时文件随新授权 CP178 一并清理。

### CP176 · PowerUsageMonitor 日用旁路 · 2c5ae1c9

- `V = R/cp91/verify174/final/`，`D = R/cp91/verify176/`。CP174 最终驱动 `55f97ea8`：带线重启，`V/{daily-boot,greeter,loaded,natural-expiry}.log` 登录前后恢复 auto，PD 带载和菜单限时对照均有 5 个稳态读数 0 µA。`V/times.jsonl` 记录旧限时版真实桌面合成触摸松手到固件读回后服务就绪 272–317 ms，关闭 134–136 ms，+650 ms 可再按。抓图不是精确首帧。`V/{failover174,recovery-complete,expired-board,delay-release}.log` 为同线模拟失联、过期排队撤销、旧操作拒绝和恢复，不能替代更换驱动后的实拔。
- **日用策略取代上述试验**：开关请求 `connected`，无 60 秒到期、无开关记忆。PD 受电和实测 ≥7 V 才可开，固件确认即返回，不等电流窗口。手动关闭、断供、换线或保护触发时释放，电池监测保留。命令行显式 `on SECONDS` 才定时。`D/{host,complete,grabs,edges,install,stage-ui,ui,exit,health}.log`：主机离线 101 项、QML 35 项通过；板端策略与断读验证、Dux 载入和开关展示已验。`D/ready176.png` 是日用界面，确认 PD 已连接、提示拔线自动关；弹窗收起后无监听残留，读回 `ack auto input_suspend=0`，无持有或失败单元。按用户决定接受已完成的 60 秒带载数据，不再启动旁路试验，不把旧版耗时写成新策略长时实测。

### CP177 · GPU 0292 / SoundWire 0280 与无 USB 启动边界 · 854862a8、e24eb638

- `I = R/cp91/irq177/`。`I/{live,board-boot}.log`：实载 Adreno SMMU 三个 IRQ 为 GIC 705、709、710，仍是旧表。SoundWire 的 DT 核心 SPI 155/761 都声明高电平，驱动申请 rising，实载 GIC 187/793 已为 Edge；TX wake 817 为 Level。0280 修复的是再次探测时的类型冲突风险，不是声压或六路热保护。`tb522fu-module-index` 在 udev 和模块加载前结束，SoundWire 模块在探测时才调用 `of_irq_get()`；与内建 SMMU 区分处理。
- **更正**：fastboot 不是唯一能传入另一内核的机制，也未验证本机 `fastboot boot` 的适用性。`V/{boot-chain,boot-tools,kernel-boot}.log`（V 同 CP176）显示无 EFI 启动项、`CONFIG_KEXEC` 与 `KEXEC_FILE` 开、未装 kexec-tools。`I/descriptor.log`：日用与两个候选都继承原厂 36958208 B 描述，实际打包段 54198272 B，按描述长度和盐计算均与原摘要不同。字节可还原不代表 AVB 认证或引导器将接受。
- `/sys/firmware/fdt` 已是内嵌板树与固件合并结果。直接再合并会额外请求一个 12 MiB ADSP 池（`D/reservation-baseline.log`，D 同 CP176）。`I/live-memory.dtb` 只留本机内存、保留区和根类型，未导出 `/chosen` 内容。`I/prepare.sh` 调用 loom9 实际 `y900_acm_merge_fdt()`：仅去除内嵌树已提供的可复用池，反转插入次序，保留同尺寸的不同池。`I/verify.log`：日用、0292、0280 三者内存和 64 个保留区逐项同序，15 个动态请求共 567300 KiB，GPU/RX/TX 与各自内嵌树一致；8 MiB 错配样本拒绝且无输出。`warm-memory.dtb` 仅为传参候选，不能替代带改动的内核。未加载、执行 kexec 或写启动分区。
- 本板 ADSP/CDSP 均运行，绑定 `qcom_q6v5_pas`；没有已证实的切换前停 DMA 流程，`/sys/class/watchdog` 空，`panic=5` 不覆盖硬挂。先验证独立复位和未改日用镜像的回程，不能拿自动回退模块的方案替代整内核回退。`I/physical.log`、`I/board-boot.log`：e24eb638 实物四角回执和运行期触摸错误计数均零，未见 TPM。启动时 `nvt_check_bin_checksum` 是固件文件告警，不是触摸报告坏帧。

#### CP177 补充 · 不刷分区的启动入口与离线验证

- `J = R/cp91/swr179/`。`J/{inputs,suppliers,supply}.log`：e24eb638、0e9817d7 只读。当前 GPU 全局和头两条上下文为 GIC 705/709/710，0292 修正后应为 706/710/711。`tb522fu-module-index.service` 是 oneshot，执行 depmod 后，`30-coldplug.conf` 的 `ExecStartPost` 才加载 `gpucc_sm8750`。0e9817d7 服务于 3.131 s 启动，3.369 s SMMU 报配置，3.405 s 两个设备入组。这是候选窗口，不等于之前从未建立映射：`arm-smmu.c:2156–2178` 先查询 IRQ，后取时钟，`platform.c:196–200` 在 OF 下重新取映射。
- `J/{build.py,irq.c}`、`R/cp91/once.sh`：分别从 CP174 单变镜像提取 IRQ 属性，生成两个独立 ARM64 包，不携带整树。追加 oneshot 的 `ExecStart`，在 `ExecStartPost` 前执行。校验板型、启动、目标路径、实际选中驱动、旧属性、GIC、占用和触发类型；已绑定设备、带处理器或触发类型不兼容的映射拒绝。只在下次启动试一次，先撤单次入口；成功后仍须独立验收才能选择日用。`J/archived-pins.log`：内嵌树的 SoundWire 模块为 `6edaa3c5`，不是板端 `updates/` 的 `de2150d0`，即便 vermagic 相同也要区分。
- `J/{compile-final,host-window-final}.log`：两包均通过 loom9 构建、各 22 个导入符号、设备树全节点对照及 29 个 SPI 冲突检查。隔离命名空间以同 ABI 模块验证替换驱动、并行试验、同次启动、无证明选择日用、取消、迟到、损坏七类，未加载模块。`J/lid-hardware.log` 五条 `close` 都是 `lid_closed=false`，无实物回执。此处仅主机验证；CP178 音频独占期间不连接设备。交还后先单验 0280，在同次启动只读观察 GPU 时序，再决定 0292。不要将包的存在当作实载或故障恢复实测。

### CP178 · 1023 固定输入、六路反馈及普通启动 · e24eb638 → 0e9817d7 → 7d4172d0

- `P = R/cp91/speaker178/`，CP175 的 850/900/950/1000 见上，以下均为新一次性启动。`P/{status-paired,paired-bootcheck,manifest}.log`：TB522FU loom9，配对 AW `a64462ae`、q6apm `2ddee5be`、VI `d1a7406c`。独占 PCM0 播放及 PCM2 双麦，只留数值。每次读取实际 TX/RX 使能、六个工厂 RE、MBDRC 掩码与分频，六颗 `0x7250`、未强关 PSM。767→800→850→900→950→1000→1023→767，逐档读回；1023 为 `6×0xc016`，每次高档到期在流仍开时自动回 `6×0xc116`，关闭后 `6×0xc3ff`。这是定时回退而非热保护。
- `P/{pair1…5,verdict}.log`：首批 4 次 1023 共 57 组为初值；第 1 次返程 1 kHz 信噪比不足，第 5 次首个 767 已停止。1023 与 767 输入相同，但 900 用 604，1023 仅 158 或 244（S16 峰值），不能据此判为高档失去反馈。
- **固定输入推翻上述疑点**：`P/fixed-{input3,weak,HL,LH,six,six2,six3,verdict}.log`。每轮从头到尾同一 PCM 包，不作增益补偿。固定 244 时 900–1023 均回初值；重用首批 900 的 604 原包，左 6 kHz / 右 1 kHz 仅 0/3/5 更新，互换仅 1/2/4 更新，900 至 1023 均成立。双声道同时含 1 和 6 kHz、每音 544 时，三次独立开流的 1023 各 14 组读数，每次连续 8 组六路 ST 和 Te 同时偏离初值，其中连续 6 组 R0 和 T0 也全部偏离。停音仍在 1023 即回到 RE / 25。三轮双麦相对首尾 767 均值，1/6 kHz 中位 +24.098/+24.078 dB，最大回差 0.253 dB。非标定 dB SPL。
- `P/{programme-focus,programme-media,music-channels,te-fit}.log`：同一合成和弦首 0.96 s，经两套实际 EE 输出、相同缩放、各自固定峰值 −30.583 dBFS。在 1023 各自 2–5 更新，0/1 静态；4 kHz 以上能量比 100 Hz–4 kHz 低 38.5–40.1 dB。不是每段音乐都会激励高音。14 条谱线合计未过首尾信噪比或一致性检查；`source=timing chirp` 只作阶梯控制，不是音乐响度。Te 与阻抗偏差高度相关，4 号一秒内可从 25 到 17 再回 25，不能解释成真实降温或独立温度实测。VMAX 未变，未用真音圈做过载试验。
- `P/{daily-bootcheck,login-and-alsa,daily-bindings}.log`：7d4172d0 正常启动，e2fsck=0、greetd 零重启，niri 和 dms-greeter 在运行，未代登入。AW `6a407623`、q6apm `ed4e4015` 与日用原件一致；恢复 6×767/767、五段、两条 focus 绑定，试验 VI 未加载。1023 的双频反馈通过；原日用路径没有这套 SP 配对图，不能只改 UCM 复制。日用放宽需把配对、全路径输出约束和失联降档作为一个候选验收，不再以每次弱信号都偏离 RE 为判据。
- `R/cp91/speaker175/music24e.log`、`P/{chord-model,result-audit,post-music,cleanup}.log`：普通启动固定 focus 合成和弦、固定 ADC=8 / DEC=96，511→639→767→767→639→511，平衡极性叠加、独立扫频定位。首 68 帧接近满幅在测试起点 69628 之前；计入窗口双麦峰值 894/897。相对 511 的匹配音乐量 639 为 +12.20 dB、767 为 +24.28 dB，最大往返差 0.601 dB。只验证普通图向下两档的相对变化，不是 1023 档音乐实测或宽带声压。恢复六路 767，PCM 均关闭，ADSP running，核对原包、清单及撤回入口后清除三套临时件，保留 focus 备份，7d4172d0 登录页交还 CP179。

### CP179 · SoundWire 0280 独立启动，核实 GPUCC 前置条件 · 7d4172d0 → 5f3219d7

- `J = R/cp91/swr179/`。`J/{swr-proof,swr-audio,swr-gl,swr-selection}.log`：仅在首次探测前改 RX 和 TX 核心触发类型，核对两处实际设备树哈希；GIC 187/793 Edge，817 唤醒仍 Level。此时 GPU 仍是 705/709/710。双向 48 kHz S16 时 WCD 两端 Attached、六路同时运行，1080/2720 Hz 在双麦均高出静段至少 17.71 dB。停流后六路关、PCM 关闭、RX/TX 均 suspended，五段三次启用，筛查的总线和功放错误为零。没有触发 817 或验证整机深睡。
- `J/gpu-slot.log`：3.392 s 时没有 GPUCC、SMMU 驱动绑定或目标 GIC 占用，仍在等供应者；3.485 s 才探测。0280 选入日用、撤销、再选，下一次启动验实载。未替换控制器、功放或电池驱动；固件原有 TX dout-ports 差异不在此修复范围。

### CP180 · GPU SMMU 0292，日用双补丁与交接 · 5f3219d7 → c0dfa46e → 53ce5ba0

- `J/{gpu-proof,gpu-gl,gpu-selection,daily-proof,daily-gl}.log`：在日用 0280 上单独加入 0292，验证选入、撤销、再选后普通重启。53ce5ba0 无一次性标志，3.520 s 加载 0292，3.592 s 加载 0280，3.637 s 才探测 SMMU。20 个 SPI 整表哈希正确，实用三条 GIC 706/710/711，GPU/GMU 分别进组 11/12。登录页 3840×2560@120、Quickshell 图层在，Adreno 830 / Mesa 27.0 devel 两项 GLES 绘制通过，未见 GPU 故障、IRQ 错误或恢复事件。未注入 SMMU 故障；不据此推断帧率收益或屏幕实物回显。
- **分开计分**：`J/{gpu-first-duplex,gpu-audio,mic-onset}.log` 保留直接录音失败。第二次原始 PCM 的第 0–63 帧第二路到满幅，约 250 ms 后才开始放音，测试段峰值 369/357。CP178 前已有起录类似现象。仅录音三次，第二路头 100 帧峰 23227–23972。作为 A2 追查，不用裁掉头帧的结果当作修复，不把麦克风尖峰解释成声压。
- `J/{gpu-route-pw-audio,daily-pw-audio,pw-autosuspend}.log`：另验登录页实际 PipeWire 通路，保持输出 40%、输入 100%，从第一帧起各收 144000 帧；无近满幅帧，但第二路前 10 ms 峰仍有 6456 / 27489。日用双频对双麦最低余量 24.65 dB；六路全开后均释放，五段三次启用，错误零。早期 `gpu-pw-audio.log` 未等播放节点运行，`gpu-rawstream-pw-audio.log` 在关流后 8 秒误判 TX；按真实所有者分计，普通重启后 WirePlumber 5.003 s 释放 PCM，硬件再用 3.6 s 休眠（总线 autosuspend 3000 ms）。应用链通过不覆盖原始 PCM 失败。
- `J/{handover-health,handed-off180}.log`：CP181 接收的是 53ce5ba0 日用登录页，六路 767、ADSP/CDSP running，原 30-coldplug 与 60-{audio,battery,touch}-daily 加 60-{gpu,swr}-daily。无 51 或 80 试验项。保存状态 `56f88543`，与 CP178 交还时 `0a6f5c00` 不同；核对当前存值和上限均为 6×767，未推断整文件相同。CP181 仅管理自己的 80-vi-*，不能再叠其它音频试验。
- **撤回一项 IRQ**：在无其它试验时，依据 `J/{gpu,swr}.path` 确定板上目录，核对 `SHA256SUMS`、`/run/tb522fu-daily-<项>` 的本次 boot 和摘要及 daily.conf 硬链接，执行 `bash once.sh deselect <gpu或swr> <当前boot_id> <SHA256SUMS文件的sha256>`，`systemctl daemon-reload`，普通重启后查对应 GIC、设备树和剩余项。验证的是选择与撤销入口及日用重启，不是死机自动回滚。未刷启动分区；内核告警针对移除 overlay，禁止在线卸载。

### CP181 · 六路保护首轮，尚非日用 · 53ce5ba0 → b1e6056b → de98daf7 → b2757036

- `S = R/cp91/speaker181/`。`S/reference.log` 为 CP180 日用 767 同源对照。首版 `trial-watch.log` 在 PCM 打开后仍读到 `idle`，不计通过；普通重启 `original-bootcheck.log` 回到登录页。以下为 `S/approved/` 保存的修正版实测，不是继续修改中的 `driver/`。
- `trial-watch.log`：b2757036，loom9，MMAP 48 kHz 双声道 S16，五段及 TX/RX 同时启用。第 5 代 18 个样本中有 5 组六路 ST/Te、R0/T0 同时变化；音尾回初值。六路均 `0xc016`，停止获取反馈后 299.4 ms 读到六路 `0xc116`。这是从停止请求计的一次观测，不是从最后有效样本起的回落上界，也不证明独立过热保护。
- `trial-mixer.log` 在操作混音器前已经超时；`reopen-timing.log` 第 7/10/12 代分别 timeout/interrupted/interrupted，六次开流只有三次维持高档。原版一次锁内要做六路检查和 8×6 次增量写读，不能靠延长 320 ms 期限掩盖。下一版每次完整新采样和六路校验后最多升两步，任意中间档也须保护。复核起播、断反馈、改音量、关流、短音、稳态与实际回落时间。未验收前不改日用上限。设备由本专项独占，回到日用的启动号、模块、混音器、服务与临时项另记。

#### CP181 续 · 分步升档，外声与同频对照 · 107af151 → 277ae867 → c8e77c7b → e0ecc455 → f012e64d；27201ea9 → b9388924

- `S = R/cp91/speaker181/`，`step/`、`stereo/`、`coded/` 三次单次启动都用同一份清单 `08d14034`。loom9 实载 AW `b8fc3aae`、q6apm `0aee777c`、前端 `cb11fc88`、声卡 `edf26755`、VI `d1a7406c`。每次完整新反馈最多升两步，六路实读核验；五段、SKTune、SP 双端、工厂 RE 与 767 基础混音器保留，只有播放期间内部允许到 1023。前端仅提交独立受限缓冲区，不能把 CP178 的固定输入 +24 dB 当成应用净增益。
- 三份 `trial-reopen.log`：交替 RW 与 MMAP 的 18 次静音冷开流均读到 6×`0xc016`，触发后 472–652 ms 到顶。100/250/500 ms 短音有独立关闭验证，不保证短通知达到高档。`step/early-{interrupt,watch}.log`、`stereo/{trial-interrupt,checked-watch}.log`、`coded/trial-{interrupt,watch}.log`：320 ms 截止，从最后有效采样至六颗回 `0xc116`，中途 348/336/340 ms，满档均 344 ms；混音器中途 72/80/96 ms，同流不再升档。非音圈过热试验。`coded/trial-{mixer,mixrw,pw}.log`：混音器回落后两种访问各触限 16 块，登录页 PipeWire 保持 0.40；不代登录，不改 `focus`。
- `stereo/{reference-stereo,reference-pair,checked-measure,paired-again-measure,ambient-base}.log`：原图前后夹测，6 kHz 双麦增量差仍超 1.5 dB。`coded/{reference-stereo,reference-pair,trial-measure,gain-diagnosis,dsp-routes}.log`：另以单侧 1 kHz、另一侧 6 kHz，左右交换，各自正负负正，逐麦检查静段、边带、同频残留和重复性，录音只存数值。受控档取到 185 组，其中 23 组六路 ST/Te/R0/T0 均偏离初值。对两份原图，和弦两麦 +1.71 至 +2.05、1 kHz +4.53 至 +5.17、6 kHz +1.79 至 +5.32 dB；6 kHz 两麦增量差 2.51 / 3.53 dB，未过。不能把它直接归因于外声。低频 `focus` 片段相干不足，不报其增益。以上不是标定 SPL。
- `f012e64d` 原图撤回和交接见 `stereo/interim-{quiescent,bindings}.log`。CP185/186 交回 `27201ea9` 后，`b9388924` 仅本次试验图，入口已消耗，`trial-measure.log` 关流并断电，无日用选择。CP187 接管供电排查期间不连板。交还后先独立普通重启核实原图；正常 PD 不要求拔线。旧图与配对图有相同三块 MFC、五段和 SKTune 数据，但旧图没有末级 SP_RX。`control767/` 为 CP75 只支持 767 的原模块及同一 `95ad26ee` 拓扑的对照包，目前仅离线；同源对比需区分分频变化与增益，不得删去原超差。
- **分窗更正（主机离线）**：`S/coded/trial-measure.log` 第 223–245 行的 23 组全六路四项同时偏离，都在独立双频尾音，不能算作和弦或音乐证据。换频窗分别见 1/2/4 和 0/3/5，和 CP178 交叉包对应。`S/coded/trial-pw.log` 的 20 组有新序号且 PCM 推进，但峰 68、没有一组估值偏离初值；只证实 PipeWire 播放、寄存器和反馈通信。`S/accept.py` 按 PCM 完成进度分开换频与尾音；`S/replay.py` 从逐帧值重算，缺任一路、恢复记录或完整退出均不得选入。
- **控制变量**：`S/driver/pcm_bound.h` 在送入 DSP 前有 100 Hz 高通与 3/32 衰减。旧图 767 → CP75 配对 767 用来测整条配对路径的差异，CP75 → CP181 不能直接算功放增益。新增仅诊断用的 `guard park`：CP181 同包、同次启动内先送全零，经原混音器联锁，读回六路 `0xc116` 后才放行同一主段（无估值尾音），与新流的 `guard measure` 分开比较。`replay.py contrast` 不签发日用结论；仍须对两份原图逐项过同播及换频的双麦判据。新对照未上板；CP187 取完事件并明确交还前，不连板、不重启。

### CP182 · 双麦首帧修正候选，未加载

- `M = R/cp91/mic182/`。CP180 保留异常原始帧。不能直接吞掉 `prepare` 的解静音请求：快速重开时 DAPM 未必重新供电。`candidate-v3.patch` 按 DAI 路由和每个 DEC 的稳定期共同决定静音，合并共享路由，断电先同步取消旧工作，通道数取自实际掩码。旧版补丁只作对照。
- `verification-v3.log`：隔离构建 `module-trial/snd-soc-lpass-tx-macro.ko`（`5e264de9`），ARM64 loom9，65 个外部符号全部可解析。首帧分析器 11 例通过，ALSA null 115200 字节仅验采集长度。未改板。CP181 退出后分开比较原版和候选，保留第 0 帧起两个声道、稳定段、重复 prepare、快速重开及停流恢复；不以静音或截掉开头算修复。

### CP183 · 抽屉与 Dock 跨线程呈现，离线重算

- `F = R/cp91/frame111/`。`F/next183/{lanes183,validated183}.txt`：CP145 分线程后不能用抽屉序号加一找 Dock。按实际呈现，冷开 #614（渲染 92.80 ms）对应 #617，等待 40.99 ms、同步 40.86 ms、渲染 24.44 ms；另一轮 #676 对应 #681。两轮 Dock 间隔 116.67 / 75.00 ms。等待减同步只剩 0.13 ms，不等于总等待 0.13 ms。
- CP166 日用轨迹 #778 从手势起点到呈现 49.742 ms，末次输入到呈现约 28.365 ms，渲染 10.822 ms；#651 Dock 间隔 116.671 ms，末次关闭 #1048→1049 间隔 83.336 ms。`next183/test183.log` 的 8 项解析回归通过；旧临时 Ninja 目录不存在，重建隔离目录后 `objcheck.log` 中 `rendercontrol.cpp.o`、`presentation.cpp.o` 均编译成功，仅主机。
- Qt -8 源码按 `phase134/observer.patch`、`next183/safecommit-ready.patch` 顺序叠加，仅诊断用。下次实机核对 `ready_ns`、同一帧 `safeCommit` 返回、`wp_presentation` 时间，不能把返回当成 niri 收到；验证后恢复日用及关闭追踪。本轮没有更改板端 Qt、Dux 或 niri，也没有新帧率成绩。

### CP184 · 合盖与触控交付包、TPM 和图库证据复核，未占用设备

- `V = R/cp91/verify184/`，`V/cp184-user.tar.gz` 为用户侧候选和原件。只更新 `~/.local/libexec/` 下的 `tb522fu-power`、`y900-lid-accept` 和 `y900-corners`（来源 `touch/corners.py`）。上机前核对 `before/` 三件与已装版本，观察器和电源程序成对替换。仅在用户桌面已亮、开盖、无锁且 blank 未运行时重启 `tb522fu-lock-idle` 和 `y900-lid-accept` 用户服务，回退用 `before/` 原名三件及同一重启步骤。包内 greeter 亮度脚本只用于测试，不装入登录页；不覆盖 CP174 校验清单。
- **PM2**：空闲灭屏后合盖无需再写零。现有 blank 服务在 `LidClosed` 变化时同时核实驱动开关和零亮度，记录同一服务内的合盖事件；验收还需同一次启动、同一前台锁定会话、互不重叠的时间顺序、开盖恢复原亮度及 1 秒后仍安全锁定。普通灭屏不能代替。**PM4**：修正恢复帧已到、用户态才收到强制抬手的计数竞态；手指未离屏时的自动重报不能算第二次触摸。仍要真实再次按抬及现场见证。`V/lidlogs/host184.log`：主机 56 + 21 项，未代填实物回执。
- **SEC1**：`R/cp91/qtee/{started,base-module}.log`：3.872 s 与 12068.684 s 均为 QTEE 5.2.0、UID 81、传输 0、结果 11、对象 0；QSEECOM 查名 −2。未获服务对象，不能由 11 断言缺失或拒权。CP171 全树启动测量核对与 CP173 接口清单没有可验证的启动度量来源。新公开包和驱动条件见 `findings.md`。只在本 SKU 出现受支持的量产 TPM 端点时重开；先验证设备和能力，再核对启动度量来源、PCR、跨启动解封及错误绑定拒绝。CP104 的 HWKM 不提供这些保证。
- **SEC3**：CP173 `9f692792` 的 `verify173/{lock-test,offline,after-stop}.log`：未录入和停用服务均拒绝人脸通道、零提示，密码计数不变，密码可解锁，服务已恢复。非匹配仅有 ARM64 分支测试；未录入本人、未实测非本人拒绝。本轮未改认证。
- **G4**：`R/cp91/classify146/paired184/` 复核 53 张不同公开图，CPU / HTP 首选 53/53 一致，首选正确 40/53，前五正确 52/53，前五集合相同 48/53。CP171 新版六张进程组采样峰值 PSS 分别 125.46 / 152.99 MiB；无残余推理进程，不是所有内存归零。CP173 三图各重复四次仅用于时延，不能混作准确率。`V/{g4-184,missing-meter184}.log`：配对审计与 6 个计量边界通过；缺同窗独立电表，338 行含 5 个跨阶样本，不判哪端省电。

### CP185 · 合盖两种顺序、触控与公开图库验收包

- `V = R/cp91/verify185/`。`board-start.log`、`release-paths.log`、`units.log`：107af151，loom9，登录页，用户的三个脚本仍为旧版，相关用户服务未运行。登录页不是用户桌面，不拿它验收合盖。音频试验期间不并行操作。
- `V/user185.tar.gz` 包含 CP184 的电源与四角工具、配套的新版观察器和公开图测量程序。`V/{lid,touch,gallery}-release.log`：主机 69、21、8 项通过。合盖两种顺序可互换，第一次成功继续等另一种；同一登录和观察轮、两次独立灭屏，逐轮核实锁定及开盖后亮度，已灭屏时合盖必须有同一次灭屏的开盖快照。原用户单元不改。实物回执不由测试程序生成。
- `V/gallery/measure185.py` 使用公开的 53 个不同裁剪，在日用推理接口上对比单张和 13×4+1，记录各组启动、推理、进程树 PSS 及回收；`check185.py` 只核对测量数据。采样不含 DSP 私有内存，不代替校准输入电表。

### CP186 · HWKM 加口令的 Gaze 会话后端

- `H = R/cp91/gaze186/`，基于 CP103 的 `gaze-y900 0.6.2-4` 和 CP104 的同板硬件路径。`H/receipts/build.log`：loom9 ARM64 外部模块 `643ecbc1` 的 57 个未定义符号可解析，PAM `527ff33d` 仅导出 4 个 PAM 入口。主机与 QEMU AArch64 通过缺硬件、错误 ioctl、旧包口令不符、错误格式、链接、权限、冲突、半途发布和租约关闭用例。`makepkg --printsrcinfo`、`systemd-analyze verify` 已过。未将模拟环境计作 HWKM 正向试验。
- `auth` 阶段仅派生口令因素，既不调用硬件也不解封数据密钥。只有已通过密码的本机 greetd 目标用户会话首进程、且原服务可接收时才解封。版本 2 使用每次独立生成的 HWKM 包裹材料、口令因素与 AES-GCM，硬件派生秘密不送到用户态。旧包迁移先验证，再封装和重新解封比对；确认库空则换数据密钥，非空保留。新包持久化且读回正确后才删除旧包，双文件时也必须通过硬件。既有快照不因文件删除获得回溯保护。改口令前仍需另行重封或重新录入。
- 不给 sudo、SSH 或开机增加刷脸入口。缺硬件、服务或解封失败时原密码链独立可用，禁止降级到软件解封。CP184 的原生 TPM 作为上游跟踪，不再阻挡 Gaze。真实随机样本与设备绑定、跨启动、日用登录及回退另记，未以真人身份试验。

### CP185 上板 · f012e64d → 27201ea9 · loom9

- `V/board-stage.log`、`installed-user.log`、`desktop.log`：旧版 3 件与 CP185 实读指纹相符，确认用户服务未运行才按原权限更新；没有改登录页。UID 1001 下 69 + 21 项通过。登录后 `tb522fu-lock-idle` 和 `y900-lid-accept` 在运行，重启后脚本摘要仍正确。回退件在板端 `~/.cache/y900-daily/cp186.6FMwNBxr/acceptance/before/`，相对 `../before.sum` 核对后，在这三个用户服务都未运行时按原权限放回 `~/.local/libexec/`，重登生效。
- `V/ui-live.log`、`started.png`、`daily-lock.log`：触屏四角测试从桌面入口在内屏全屏运行，120 Hz，开始打开一个触摸设备，取消后释放，没写结果。Dux 安全锁定下，开盖时用日用 idle、resume 实测背光 662→0→662，恢复后仍为安全锁，密码可解；观察器只记开盖时灭屏，没有误判成合盖。真实合开盖和四角回执为 0，坏帧计数为 0；都不算实物通过。
- `V/gallery/{measure185.jsonl,summary185.json,results.sha256}`：f012e64d 平衡档、电池供电、用户 1001。53 张不同公开真值图，ORT 1.32.0，CPU 与 HTP 首选 53/53 一致，首选正确均 40、前五正确均 52。两端各自单张与混批结果一致。连续单张 53 张共 4302 / 857 ms（每张中位 78.58 / 11.64 ms），混批 13×4+1 共 4370 / 1028 ms。合计为各组启动至退出之和，不计测试用 1 秒等待、预检、入库或整库扫描。固定先 CPU 后 HTP、每组仅一次，非冷启动每张耗时。
- 同次对照进程树总 PSS 采样峰值，连续单张 136.08 / 135.42 MiB、混批 162.71 / 137.80 MiB；含测试驱动，100 ms 采样，可能漏峰，不含 DSP 私有内存。6 组退出后及 1 秒后均无 worker，最终测试驱动仍占 41580 KiB。主机用公开真值重新计算与板端 JSON 逐字节一致。无同步独立累计能量计，不能由时延、CPU 时间或电池百分比声称节能。未开启常驻自动识别。

### CP186 日用实装 · f012e64d → 27201ea9 · loom9

- `H/receipts/`。`handoff.log` 见初始模板目录空、旧包 88 字节；首个清单含平板上不存在的 `/etc/pam.d/dankshell`，未用于安装。改为全部实存 `/etc/pam.d/*` 和 Gaze 配置，实装及重启后摘要相同。`seed.log`：实机随机密钥封装、复开，换另一份 HWKM 包裹材料、错误口令因素、盐、随机数、密文和标签篡改均拒绝，失败后正确输入可恢复。空库换密钥与有数据保留密钥、发布中断及复接都在私有测试目录跑过，不是跨两台设备的测试。
- `pkg.log`、`checkpkg.log`、`install.log`：原版载荷对照后安装 `gaze-y900 0.6.2-5`（包 `35efc741`），仅换会话钩子并增加 loom9 模块、可选服务和 gazed 依赖。`pacman -Qkk` 47 项、0 改动，备份配置与发行默认值有差异，实装前后配置文件未变。`gaze-y900-camera-gui` 未改。Gaze 不负责验证桌面登录密码。
- **换包瞬间**：`no-hw-login.log` 是旧 greetd worker 的登录，`old-worker.log` 中进程仍映射旧 inode 79326（deleted），安装件是 79354，所以不能当作新后端验证。注销后新进程映射 79354，`unavailable-login.log` 的真实无模块登录打开桌面、Gaze 仍锁定，保留 v1，无 v2。`migrated.log` 恢复模块、再次经原密码登录，空库轮换，v1 退出，v2 为 root:0600、176 字节，服务收到会话密钥，仍未录入。
- `lock-fallback.log`：用户会话 98，未录入和停止 gazed 分别实测 Dux 安全锁、独立人脸通道拒绝、零提示、密码失败计数不变，实际密码解锁成功。重新启动服务后没有自动解封。真人录入、本人匹配和非本人拒绝未测；无用户模板时不能代测非匹配。
- `reboot.log`、`reopen.log`、`normal-login.log`、`normal-exit.log`、`returned.log`：一次普通重启，27 秒后 SSH 可达，未改分区。登录前硬件服务成功、设备节点 root:0600、普通用户不可访问，Gaze 锁定。跨启动随机样本解封正确，再次拒绝错误因素，样本已清理。本地 seat 15 密码登录，原 v2 未变，gazed 进入 `password-session`。注销后回到 `password-session-locked`、监听口重建、硬件引用计数 0。niri 退出偶见 IPC EOF，由实际登录页和 logind 独立核实。回交时 greeter 32、greetd 重启 0、背光 662、DPMS On、电量 98% 放电、ext4 错误 0，未动音频。
- **维护边界**：硬件包与原包留在板端 `/var/lib/tb522fu/gaze186.DQTgMQkl/` 与 CP103 回退目录。后续正常启动可直接使用；更换内核前需重编对应模块。模块不可用时保留 v2，先用原有密码登录；修复对应模块后注销再登录。不用旧密码包或回退软件版本来解 v2，不删除密钥包或模板。硬件绑定不是 TPM 或引导度量。

### CP187 · S7 登录页接线仍掉电，区别于 PM5 持有 · 107af151 → b9388924

- `P = R/cp91/charge187/`，时间均为 UTC+8。`P/events.log`：最后一次旧限时旁路于 10:01:03 到期，服务释放成功并读回 auto，此后至现场核查没有新启动。`P/preflight.log`、`P/window.log`：107af151 同次启动、同一 greeter、实载电池模块 `55f97ea8`，11:53:55 Charging，12:07:27 起 UPower 记录持续瓦级放电，12:14:59 Discharging，两次固件都是 `ack auto input_suspend=0`。12:10:17 独立实读 USB offline、1.122 V、100%、23°C（音频专项 01a279ba，记录 70313ae2）。不拿放电起点当作物理拔线时间；其间没有对应的内核报错可定位到充电器、线或端口。
- `P/{live,again,history,module,timeline}.log`：12:46–12:47，b9388924、loom9、同一驱动、seat 1 greeter，用户确认线仍接着。无持有文件、无旁路服务，固件自动充电且输入未挂起。受电端没有 Type-C partner，UCSI 和 battmgr 均 offline，输入约 1.1–1.2 V，非有效 5 V / PD 电源。电池 98%、24°C、健康 Good；电量计数 12222000 → 12203000 µAh，非只看图标或功率符号。未写充电控制、未热换、未重启。暂停音频实机负载，`P/attach.log` 只记录实际重接，不代开旁路。下次按 partner、USB 在线与电压、固件及电池电流和计数分层复核；不把未启用旁路的重接当作持有中实拔通过。
- **用户已拔插一次，未恢复**。`P/{replug,typec-after,policy}.log`：同一 b9388924，12:50:48 仍无 partner，USB 1.108 V、双 offline、98%、电池放电 489 mA；12:53:13 仍离线，电量计数 12194000 → 12177000 µAh。ADSP running，固件 `ack auto input_suspend=0`，无持有。`P/{interfaces,get-connector,ucsi-rc}.log`：额外的 UCSI debugfs GET_CONNECTOR_STATUS 返回 EINVAL，未取得原始应答，不算端口损坏证据。`debugfs.c` 请求 24 字节，而 `ucsi.c` 的正常读取会裁到协议长度（1.x 最多 16 字节）。未复位端口、未强制切换角色或改限流。下一步换已验证供电头与线，基础 5 V 和 PD 分验，不要求重复原线拔插。
- `P/{attach,after-observation}.log`：只读监听 12:48:18–13:03:18 结束，未见对端出现或 USB 转在线。13:03:36 同一启动、仍为登录页，电池 97%、23°C、4.388 V、+520 mA 放电，固件 auto 无持有，USB offline、1.095 V。没有收到已换第二套电源的确认，不将其记为换线失败；后续可直接读当前电源状态。

#### CP187 续 · 事件记录和现场条件 · b9388924

- `P/{actions,action-markers}.log`：107af151 的 12:02–12:11 内，sudo 日志里三条电源相关命令均不早于 12:10:06，晚于 UPower 持续放电记录，未见开关旁路或修改限流的命令，充电单元无记录。只查时间与已知控制字段，不据此推断具体物理原因。
- `P/{observer-gate,passive-service,passive-start,readiness}.log`：复用板上 `pm5-watch/observe133.py`（摘要与主机 `pd126/observe133/` 一致）。`P/greeter-sample.jsonl` 在登录页以 UID 1001 完成一次独立采样，`witness163/witness.py` 无异常。13:08:28 起 `y900-s7-observe.service` 为当前启动的临时只读服务，按 USB、Type-C、充放电变化取样，不要求旁路请求。初读双离线、无对端、1.095 V、放电 550 mA，另读固件 auto，无持有。约 19:08 自动退出，重启不再启动。提取 `journalctl -b b93889247deb483b91c6370d74faacaf -u y900-s7-observe.service _UID=1001 -o cat --no-pager`；提前结束用 `systemctl stop y900-s7-observe.service`。没有结束行时不得把片段当成完整插拔验收。插上后另查固件、充电电流与电量计数，不以收到事件直接判定回充。
- `P/{state-after,physical,boot-services,other-interfaces,energy-devices}.log`：CP185 在机三件摘要一致，合盖观察器和锁屏服务已链接到图形登录，仍为 greeter、开盖、无合盖或四角回执；NT36536 运行期坏帧、释放、恢复计数均 0，启动固件校验告警不是触摸坏帧。`gaze-hwkm` 是已成功完成的 oneshot，设备 0600、PAM inode 匹配、握手监听就绪，未录入和停服务时密码回退见 CP186，未代录人脸。唯一 `power1_input` 来自电池且为 0，无独立累计能量通道；不重复在放电中跑图库负载。这四项所缺仍为实际合盖、真实触控与坏帧、授权本人及非本人验证、独立同步电表。

#### CP187 结案 · 外部电源已拔下

- 用户确认充电头已拔下，取消本次故障排查。之前两路离线和真实放电符合断电，非旁路未关。恢复 S7 原有 battmgr / UPower 有线充电验收结论；不是一次新的 PD 回充或持有中重插测试。
- `P/closed.log`：13:21 临时监听已停止，固件 `auto input_suspend=0`，板端 USB 已连回电脑。13:22 核对 b9388924，seat0 为用户会话 68、未锁定，UDC configured、ttyGS0 服务 active；USB ACM 和板端独占权交还 CP181。用户确认已自行录入人脸，取代 CP186 的“未录入”现场状态，未代表锁屏匹配通过。

#### CP181 结论 · 六路受控 1023 已选日用并复启验证 · b9388924 → 631280fc → 3d91274c → 82d583ea → 22d9c630 → c7c5483a

- `S = R/cp91/speaker181/`，`U = S/usb/guarded/`。CP187 交还，用户桌面正常退出。`S/usb/acm-{pre,original}.log`、`S/control767/acm-{control,original}.log` 为实串口回执。631280fc 确认原六路 767；3d91274c 用仅支持 767 的配对包，两个独立开流六颗 `0xc116`、关闭 `0xc3ff`。`S/control767/sp-insertion.log`：只换路径也会改变响应，交叉 6 kHz 双麦增量差最高 2.221 dB；原图起初两次同播不稳，未作为选择基准。82d583ea 回原图再取两份独立对照。22d9c630 见 ttyGS0 已是 login，停止串口操作；其余测试经已有认证通道，只在空闲登录页执行，未改登录或 USB 配置。
- `U/{reference-stereo,reference-pair,bracket,test-park,quiet-park,contrast-trial,contrast-repeat}.log`：原图两次最大漂移 0.566 dB。第一次弱音联锁对照漂移 1.008 dB 拒收，另一次先静音确认六颗 `0xc116` 再送主段。同驱动、同前端、同激励，767 → 1023 五项两麦 +23.824 至 +24.490 dB。此数不含换图和约 20.56 dB 的输入衰减，不能当作应用增益。外声按前后静窗、邻频、同频正反码残差、相干及组差独立拒收；不存录音。
- `U/decision-boot-trial.log` 和 `U/decision-daily-daily.log` 分别 VERIFIED。`U/scheduled-daily.log` 验证选择、撤销、再选择；`U/status-daily.log` 普通重启后 loom9、同清单 `08d14034`、AW `b8fc3aae`、q6apm `0aee777c`、前端 `cb11fc88`、声卡 `edf26755`、VI `d1a7406c`。两次启动各 6/6 冷开流、100/250/500 ms 短音退出、升档中断、满档失联、混音器联锁、MMAP/RW 回落后各 16 块限幅、PipeWire 0.40 保持。日用 476–624 ms 到 1023，最后有效反馈至六颗回 767 中途 360 ms、满档 352 ms，混音器 92–128 ms，同流锁存。ALSA 仍显示基础 767/767，受控档只在播放期间由驱动自动进入；供电、温度、六路读回或反馈不符会阻止或撤销升档。未把硬件 AGC 当作保护依据。
- `U/verified-ranges.log`：每次启动两次测量逐一对照两份 82d583ea 原图，未删去同播或换频。日用两次最大重复差 0.040 dB，逐项两麦增量差最大 1.314 dB（限 1.5），和弦 +1.24 至 +1.89、1 kHz +4.46 至 +4.87、6 kHz +5.51 至 +6.95 dB；另测低频为主的 `focus.raw` 匹配分量 +5.91 至 +6.10 dB。后者为测试片段，非整套桌面、原厂 Android 或绝对 SPL。两次 184 / 188 组反馈均见换频的 1/2/4 与 0/3/5 正确交替；四项六路同时变化的 22 / 23 组仅在双频尾音。低频片段两次各 35 组四路中低音均变，高音未变。PipeWire 低电平只证实链路与读回，不能证明估值变化。真实过热限幅、逐颗独立温升及标定 SPL 未验，A3 仍为部分。
- `U/confirmed-{bindings,quiescent}.log`：保留 `focus` 双绑定、原 30/60 启动链，新增已验 `80-vi-daily.conf`，无一次性入口。c7c5483a 交还，greeter 会话 1、PCM 全闭、六颗断电、双 DSP running、98% 正在充电。后续专项不得将 80-vi-daily 当作残留试验；需核对 `/run/tb522fu-vi.boot` 的本次启动、清单和 daily 标记。撤回只在空闲时经授权从板上 `U/root.path` 所指目录执行 `bash ./vi-once.sh deselect "$(cat /proc/sys/kernel/random/boot_id)"`，随后 `systemctl daemon-reload` 并正常重启，再核对 60-audio-daily 与六路 767；不热卸模块或删除底包。

### CP188 · Gaze 前摄画面与转头提示 · c7c5483a / loom9 / seat 48

- `G = R/cp91/gaze188/`。CP101 的板级 ISP 已给 SC820ACS 镜像，Gaze 的 `mirrored_bgr_frame` 对所有取流再作水平翻转。用户确认其已录入，实际左转却看到右转。仅更换 `gaze-y900-camera-gui 0.6.2-6`；主包 `0.6.2-5`、ISP `0.7.2-8`。新建、补充采集共用的预览和录入流都仅翻转 GTK 图像，文字和定位框不翻转。对于唯一明确为 SC820ACS 的纯 RGB 相机组，将后台左右提示转换为用户方向；保持上下、正视、错误和完成提示原义。依据守护进程返回的相机组，非前摄、混合备选或 IR 不套用。识别帧、角度判据、原样本不变。
- `G/{pre-gui.sha256,gui.patch,build-gui,PKGBUILD,release.sha256}`：在原 CP103 缓存的临时覆盖层顺序应用 CP123 和方向补丁。首轮测试闭包借用跨调用，改为显式引用类型后 `roundtrip.log` 源文件一致，`build.log` 平板原生 34/34 通过、翻译 282 条，二进制 `182d3d38`。旧 CP123 标签测试仍有既存排版差异，未增加新差异。`pkg.log`、`install.log`：仅安装 `/usr/lib/gaze/gaze-gui-y900`，包摘要 `a7aa83f3`，相同构建产物不重复 strip。
- `G/{render.log,proof-card.png}`：3×、120 Hz 用户桌面，用同一套 GTK 代码打开 SC820ACS 真预览 638×480；X 634→0、Y 111→588。释放后用独立控件经 `show_remote_frame` 显示非人脸 JPEG，黄色标记在两组前摄图的右上、后摄对照左上。后台 LookRight → 请稍微向左转头；LookLeft → 请稍微向右转头；未翻转对照 LookLeft 仍为左。没有保存相机画面、发起录入或替人刷脸。后摄对照是测试图，非重新开后摄。现场真人转头、本人解锁和非本人拒绝仍待验。
- `G/{mapped,auth-before,auth-after,auth-live,final-state,end-state}.log`：桌面入口实际 PID 13277 的二进制摘要与打包前一致，加载板级 ISP。主页现有 5 次采集、RGB 就绪；会话已解封、仍有录入。`gazed` PID 741、0 重启，PAM、配置、守护程序摘要未变。`pacman -Qkk` 主包、前端、ISP 各 47、4、31 文件，0 改动。CCI、ISP、PHY3 均已挂起。保留音频 `08d14034 daily`，未重启。`witness.log`：无合盖与四角回执，触摸计数均为 0；无独立累计能量接口。
- `G/{cleanup,revert}.log`：编译临时目录和探针已移除。两版 GUI 包都留在平板 `/var/lib/tb522fu/gaze188.P6tIuytm/`。需撤回时先退出 Gaze 界面，只用 pacman 装回该目录内 `gaze-y900-camera-gui-0.6.2-5-aarch64.pkg.tar.zst`（`52e6b594`），不回退主包或 HWKM，不删除档案。

### CP189 · Dux 锁屏输入、熄屏停扫和触控验收 · c7c5483a / loom9 / seat 48

- `V = R/cp91/verify189/`。`V/{manifest,entrylint,qml-lock,duplicate,board-package}.log`、`V/shell/lockfocus189.log`：`dux-shell-touch 2.1.0.r6171.g9f7d6510-7.6`（包 `10b21bd1`）。主机与 ARM64 板端各 47 项锁屏测试通过，重复处理器 7 项和两个 QML 入口通过。`V/{install,activate}-7.6.log`：35 个文件无改动，登录页清单通过，运行中内嵌目录 `4cc7857d2c561c1a` 与打包时相同。`V/{user-stage,active-user}.log`：用户工具包 `fab56c07`，合盖和电源 71 项、四角 29 项在主机和板端均通过。实际更新 `tb522fu-power`、`y900-lid-accept`、`y900-corners`，摘要见 `V/candidate.sum`。
- **SEC3**：-7.5 的空输入箭头已能请求人脸，但按完焦点会留在按钮，随后输入进不了密码框，见 `V/{pw-after-touch,events-after-tap}.log`。-7.6 统一触屏箭头和 Enter，并修正回车、密码显隐及软键盘按钮的焦点。`V/focus/{tap,tap-phases,direct,direct-proof,keys,keys-unlock}.log`：平板真实锁屏、合成触摸和键入。空输入点箭头只发起一次 RGB 扫描，5 秒无人脸后仍锁定，前摄释放，未再点输入框即以原密码解锁。Enter 启动后打字取消，显隐、软键盘开关和 Tab 激活后仍可键入，再次密码解锁。未录入、服务关闭的密码回退沿用 CP186；无人脸超时不是非本人拒识。保留用户原有采集，仍待本人转头、匹配和非本人拒绝实测。
- **PM2**：`V/focus/{panel,panel-keys,scan-blank,blank-unlock,sensors}.log`：开盖时调用侧键同一电源动作，背光 662→0→662，Dux、logind 均保持锁定；两次前摄活动时间分别保持 18012 / 24670 ms。亮屏锁定并已在扫描时灭屏，前摄转挂起，唤亮后维持 25254 ms，未自动重扫，密码可解。`V/focus/{ui-state,helpers}.log`、`V/reconcile189.log`：观察器将开盖状态下的八次灭屏仅当作候选，真实合盖回执为 0。未按实体侧键、未模拟合盖，不能替代同一登录内的亮屏合盖和先灭屏后合盖。两轮开盖均应恢复原亮度、保持锁定且不自发启动相机。
- **PM4**：`V/touch/{start,active,cancelled}.png`、`input-{Return,Escape}.log`：120 Hz 内屏前台启动，开始与取消时触屏句柄 1→0，取消未写成绩。`V/touch/cross.log`：主机 C 用例 9 组通过，候选 `d96c5dcc` 以 loom9 配置交叉编译，65 个导入均有定义。新计数区分 SPI、固件握手、活动触点上坏帧和首个恢复帧带触点，不存坐标；恢复重报不算真人抬手再触。`V/touch/{daily-pins,ordering}.log`：CP181 内放的 `80-vi-daily.conf` 同时校验 `60-touch-daily.conf` 与触控日用清单。**未更换内核模块**，实载仍为 `13e0229b`（清单 `8a5a0d15`）六字段，坏帧、释放、恢复均 0。不能单换触控文件或热卸。新计数需在配套启动清单及回退路径验证后再随独立候选实测；当前四角工具兼容原版。真人顺时针十轮与真实坏帧恢复都未通过验收。
- **G4**：`V/{reconcile189,meter-interface}.log`、`R/cp91/verify190/meter.log`：本次启动唯一 hwmon 功率输入仍是电池 `power1_input=0`。QCOM 统计读到的是次数与驻留时间、DDR 时钟计数；AOSS 仅写控制，SDAM 单元为重启原因，没有可用的整机累计能量接口。沿用 CP185 的 53 图质量、时延、PSS 和退出数据；不重复跑无表负载。独立同步输入电表、排除电池净充放电及同窗空闲对照仍是判定能耗的前提。
- **交还和回退**：`V/prepare-auth.log` 对比 `V/reconcile189.log`，`gazed`、两个 PAM 模块、Gaze 配置、greetd 与 sudo 的 PAM 文件摘要相同，守护进程 PID 741、零重启。14:36 仍在原桌面，亮度 662，前摄挂起，充电 99%，没有旁路持有；保留 `08d14034 daily`，未重启。`V/focus/{rollback,helpers}.log`：如需整组撤回，仅在开盖、亮屏、未锁定且 blank 未运行时，停止合盖观察和锁屏空闲用户服务，以板端 `/var/lib/tb522fu/boot-loom9/desktop/frame112/` 中已核对的 -7.4 包经 pacman 回退，按 `before.sum` 校验 `~/.cache/y900-daily/frame111.UV1D696p/lock189helpers/before/` 的三件，以原权限恢复到 `~/.local/libexec/`。重启用户 Dux 和两项服务，重查登录页校验、当前锁屏与前摄状态；不动 HWKM、录入、声音或启动选择。-7.5 为中间版，不作回退基线。

### CP190 · 合盖与触摸证据、图库 cDSP 释放 · c7c5483a / loom9 / seat 48

- `F190 = R/cp91/field190/`（不是旧的 `verify190/`）。`host-{lid,touch}.log`、`board-stage.log`：主机和 ARM64 平板各通过 74 项合盖与电源、33 项四角测试。首次修改后，旧断言仍将第二次中断所在的按压计为新点击；按中断在抬手确认阶段或后续重按阶段分别补验。`field190.tar.gz` 摘要 `88c3903b`。`deploy.log`、`candidate.sum`：只更新用户级 `y900-lid-accept`（`5921c3d6`）和 `y900-corners`（`b5b10858`），均 0700；`tb522fu-power` 仍为 `aae51340`，仅重启只读合盖观察器。
- **PM2**：第 4 版回执把 Dux `panelBlanked` 与背光、锁定和前摄 PHY3 `adaf000.phy` 交叉核对。灭屏及合盖时须为真，恢复动作先打印亮度、再通知 Dux，故交接中允许任一布尔值，稳定 1 秒后必须为假。每轮前摄在各次采样须为 suspended，累计活动毫秒数不变；两轮之间允许主动刷脸。缺数据、旧版、观察到中途短暂激活或计数倒退都不能通过。重复导入只复用证据和判定一致的同版回执。`deploy.log` 真实开盖采样：亮度 662、Dux 未灭屏、前摄 25254 ms；本次启动已有 8 次普通灭亮，没有完整合盖记录，导入返回 3。仍须同一登录、同一观察器内分别完成亮屏合盖、先灭屏后合盖；观察器不操作锁和摄像头。
- **PM4**：EV_ABS 省略未变轴，改在空闲时取一次各槽位的边缘分类，不在处理排队事件时读可能已属于下个触点的位置。若按下时已读到丢失和恢复，不能把紧随的强制抬起算成新点击，须在原角重新按。完成记录分 `uninterrupted` 与 `counter_scope`；旧六字段仅 `gap_only`，不能据此判定坏帧发生于活动触点。读事件中断且统计有增量时只在 `~/.local/state/y900-corners/interrupted/` 留计数，不存坐标、不写成绩。`touch/{opened,one,ten,stopped}.png`、`touch/{one,cancelled,ten,stopped,desktop}.log`：启动时事件流未随检测退出，已终止该观察子进程。120 Hz 实机前台，两模式均用键盘启动、取消，触屏句柄各 1→0，成绩 0、异常记录 0；已关工具并回到原 Gaze 窗口。未注入触控、未换模块；真人十轮、现场坏帧与恢复仍待验。
- **G4**：`idle190.py`、`sleep190.jsonl`、`sleep-check.json`。首次经提权通道标准输入没有传到脚本，未发生推理；改为传入观察程序参数。仅观察器读 debugfs，推理进程为普通用户 1001。复用 CP185 的校验脚本、公开图和已装模型，分别取首张及前四张，同形状输入和首选相同。单张、四张两组 CPU 的 cDSP 休眠计数均无变化，HTP 分别增加 27、26。四组退出后工作进程均为 0，退出后的首次采样已在休眠；约 100→400 ms 两点间，cDSP 睡眠计数及入睡、醒来时刻不变，NSP/NSP2 均 off-0，按板端 19.20 MHz 换算的睡眠增量均在实际采样窗口上下界内。HTP 两组分别约 300.95、301.38 ms。此为共享 cDSP 驻留，不能解释为每张推理时间、独占功耗或节能率。`meter-limits.log` 6 项计量边界通过；无独立整机累计电表，电池仍在充电，能量保留 null。CP185 全集质量和性能不重测。
- **交还与撤回**：`end-{root,user}.log`：仍为原启动与前台登录，Dux -7.6、Gaze GUI -6，gazed PID 741 零重启，前摄挂起，合盖观察器 active，触控计数全零，`08d14034 daily` 未变，充电 99%，无旁路持有。没有更改认证、音频、日用驱动或开机选择。板端备份 `~/.cache/y900-daily/frame111.UV1D696p/field190/before/` 已对照 `../before.sum` 复验；如需撤回，开盖、亮屏且四角工具已退出时，按原权限恢复其中上述两件到 `~/.local/libexec/`，重启用户 `y900-lid-accept.service`。不要混用两次观察器的记录。

### CP191 · 内放静音直入 1023、Media 动态、启动恢复 · loom9 / ac60e1e9 → 3b02e75b

- `S = R/cp91/speaker191/`，`V = S/voice/build/`。`S/{preflight1,warmup2,srcu3}/` 留存拒收包：首包前端早于后端返回 -67，第二包 500 ms 短音的六路估值尚未齐就超时；第三包 5a56187c 在用户正常登录后遇到 ALSA START 与 APR 回调互等，见 `srcu3/diag-stacks.log`，六颗未通电。上述版本均未选日用。
- **启动停在画面**：`S/{boot-recovery,offline-identity,offline-replay,offline-final,original-bootcheck,previous-boot-evidence,previous-boot-termination}.log`。2028b140 在 initramfs 停止，根分区未挂载，有待回放的 ext4 日志。原 `/check-root` 先读板级标记，`debugfs` 打开分配位图遇校验错误，空标记比较返回 13，未执行到 e2fsck。经 USB ACM 核对维护环境、几何、UUID、标签、`debugfs -c` 只读取得的系统标记，确认与预期一致后仅回放已提交日志，处理两项孤儿，退出 0。原检查和复启 a5d31021 均 `e2fsck=0 root-ready=1`，原图、登录页校验通过。前一次重启触发原因无确定记录。未改启动镜像、分区、认证或校验顺序；不干净关机仍有可能在回放前遇到相同情况。
- **A3/A5**：`S/{source.sha256,direct.log,rehearse.log,scheduled-daily.log,status-boot.log,status-daily.log,health-trial.log,health-daily.log}`。APR 在收包时计数和续录，不再持 SRCU 取 PCM 流锁；两端启动后在独立工作中检查配对。开声前在静音下核对两端、六路 RE、五段分频和各芯片 ACF、温压、状态，六颗 `0xc016` 读齐才开声，不经过可闻 767 或中间档。最初 320 ms 只允许真实新通道就绪且 PCM 前进时更新期限，随后须完整新反馈；不把冷值当有效估值。保留跨 MMAP/RW 的 100 Hz 高通、3/32 系数和峰值、短时能量限制。实机回放前离线验 14172 条逐路样本、360000 帧和干扰拒收。单次启动和普通启动均为清单 `5e9a0527`，AW `dd629574`、q6apm `8e24bfec`、前端 `36d2dd64`、声卡 `edf26755`、VI `d1a7406c`。日用实测 SKTune 11120 字节，MBDRC 开启、分频点 600/1200/2400/4000 Hz，SP 双端 GET 正常。
- `S/decision-{boot,daily}.log` 均 VERIFIED。`S/field/{trial,daily}-*.log`：两次启动各 6 次 960 帧、2 次 480 帧冷开，日用从触发到六颗解静音 44–60 ms，非应用端总延迟。登录页 PipeWire 480 帧 MMAP 正常释放（300/306 周期，音量 0.40 不变）。日用 100/250/500 ms 无前导短音双麦都检出，最小余量 26.37 dB，每麦三段峰值差 ≤0.332 dB；采集起始仍见 CP182 尖峰，在测试音前分开计数。停 GET 后初始/稳定期分别 364/336 ms 整组回 767，混音器联锁 68–76 ms，同流不再升档；回落后 MMAP/RW 各 16 块触限。ALSA 控件仍显示 767/767，实际档看播放时的 `speaker_guard`。
- `S/{decision-boot-matched2-rejected,boot-drift-diagnosis,full-group-report}.log`：首次同播 6 kHz 两麦增量差 1.5484 dB，超 1.5，拒绝整组。保持同一信号、极性、前后静段、邻带、相干和漂移门槛，重新独立取 `matched2` 全组（联锁在 767 的对照 + 两次 1023）；不跨组取样，麦克风仅留数字。日用复启 `daily` 首组和弦、交叉及同播 1/6 kHz 每麦 +23.637～24.531 dB，最大两麦增量差 0.373 dB，最大重复差 0.605 dB。这是同驱动同信号两档的差，非桌面净增益或相对 Android 的 SPL。低档 `focus.raw` 相干不足，不报片段增量。日用两次 188/185 组反馈，换频时 1/2/4 与 0/3/5 对应变化，六路四项同时变化的 23/24 组均在独立尾音；真实音圈热限幅、恢复和标定声压仍未验。
- **A6**：`V/{partials,cal3,cal3-activate,restart-settled,confirmed-bindings,confirmed-profile}.log`。默认 `cinema` 复用 Media 卷积，按原厂表近似 20 段 Regulator、8 组低频动态（后两组衰减为零）、独立 H2/H3/H4，并保留 115 Hz 高通和 −1.5 dBFS 限幅，不是原版 Dolby 二进制。对相同受控前端重放，相对 Media 的低电平音乐/语音 +3.752/+3.586 LU，常规 +0.711/+1.006 LU；整套样本触限 954 块，原 focus 为 1205。c7c5483a 用户桌面已验内放两绑定、focus 切回、效果器重启、音量 0.88 未改；非内放自动旁路和返回用隔离图验证。3b02e75b 均在登录页测驱动，复核用户配置与动态插件摘要，没代登录。暂停后用 `y900-sound media` 或 `y900-sound focus` 切换，`y900-sound cinema` 恢复。
- **交还**：`S/confirmed-quiescent.log`，3b02e75b 正常启动，选入过撤销演练的 `80-vi-daily.conf`，保留 30/60 全链，未热卸、未刷分区；后续触控、双麦变更须匹配 CP191 新清单。登录页空闲、PCM 全闭、六颗断电、双 DSP running、充电 99%。旧 CP181 清单保留但未选中。需退回原图时，经授权核对空闲登录页、`/run/tb522fu-vi.boot` 本次启动及上述清单，从 `S/root.path` 指向的板端目录执行 `bash ./vi-once.sh deselect "$(cat /proc/sys/kernel/random/boot_id)"`，再 `systemctl daemon-reload` 和正常重启，核对 60-audio-daily 及原六路 767。勿删除挂载中的模块。

### CP192 · 合盖回执与双区键盘设计 · 2026-12-16

- [x] **PM2 日用合盖锁屏、掀盖复亮且保持锁定**：用户实物确认，核对 `c7c5483a` / loom9 上 CP190 第 4 版观察器回执摘要。证据在板端 `~/.local/state/y900-lid-accept/receipts/`，不是 CP191 后续音频启动的重测。下列时刻为当地时间，文件名为 UTC。
- 15:08:38 `receipt-20261216T070838Z-1797404918191987301-9c3bbc18be974964.json`，`lit-close`：合盖背光 0，掀盖 662，稳定后 662；`missing=[]`。15:09:04 `receipt-20261216T070904Z-1797404944314991669-39e18f2661f34d56.json`，`dark-close`：开盖先灭→合盖→掀盖→稳定为 0→0→662→662，服务记录 `Lid closed while blank`。锁定和背光无缺项；唯一缺项 `final: front camera suspend evidence missing`。按 `R/cp91/field190/lid/y900-lid-accept` 判据，第一份 PASS，第二份综合判定仍为 INCONCLUSIVE，不能说第二次掀盖后前摄已证实持续停扫，也不说明前摄一定启动。不改原始回执，前摄另跟 SEC3。
- **范围**：CP189 `R/cp91/verify189/focus/panel.log` 的侧键同路径实测是 Dux 锁定并只关背光，不是完整 DPMS、注销接管或整机挂起。CP85 `R/cp85/suspend-after.log` 记录五个 sleep 目标 masked、成功/失败均 0。PM1 仍部分，PM3 冻结；上游 CI122 也有唤醒仅背光亮和按键挂起重启记录，详见 `findings.md`。未改电源策略、未发起休眠或新一轮合盖。
- [x] **UX4 调研和开发计划**：`虚拟键盘.md`。对照用户的分离打字与双框调整示例、Gboard、iPad、Denial、AOSP、CP56 的 `r41.g5674f038` 与 CP189 Dux。首项是可选择任一半操作的双区编辑，位置与大小解耦；继续处理 Dock、模糊、大小写与长按、剪贴板页内切换。旧范围实测仍保留，扩展后的 UX4 待实施和实机验收。本项只改主机交接资料，不改插件、平板或构建，不操作音频专项的设备窗口。

### CP193 · 登录后没有桌面图层 · loom9 / 3b02e75b / 会话 27

- **原因**：`V = R/cp91/speaker191/login.ZxaYFaf1/`。`V/{initial,initial-desk,launch,service-order}.log`：niri `7cc02b16-daily162` 能应答，桌面层为零，PipeWire 可查询，Dux `-7.6` 已启用但没有启动过。图库监听已启用，仅排在 Dux 后面，图形目标却默认排在监听之后；Dux 又要求图形目标在先。启动后 346.003775 秒 systemd 为解除顺序环删除了 `dms.service/start`。不是 CP191 旧候选的音频互等，亦不计作双 DSI 或锁屏恢复失败。
- **原会话补启动**：`V/{restore-shell,affected,companions,restore-companions,companion-journal}.log`。仅启动缺失的 Dux（538.852→542.105 秒），再补锁后空闲计时、自动亮度和键盘状态复查。键盘复查是一次性服务，346.554 秒因依赖缺失跳过，693.269 秒完成，回收后启动时间为空，以日志为准。
- **持久修复**：`V/{installed-watch,install,recovered}.log`。主机 `gallery/tools/y900-gallery-watch.service`（CP154 打包源）及板端 `~/.config/systemd/user/` 同名单元改为排在图形会话、Dux 之后。持图库写锁同步 `~/.local/lib/y900-gallery/install154.json` 的单元摘要（`1e4366a1` → `db2676f8`），保留 `unit_owned=false` 与其他字段。用户管理器重载，监听 PID 4468 不变，自动识别一项启用，未切开关、未触发手工扫描。撤回件在板端 `~/.cache/y900-daily/cp193.ih23qxlj/`，按 `before.sha256` 校验；旧版会重现排序环，只有用户先关闭自动识别、监听停用后才可持写锁成对还原并重载用户管理器。
- **验收**：`V/transaction.log` 使用同一板端 `systemd-analyze --user verify niri.service` 离线构造事务。旧单元重现同一环，演算这次删的是图库而非实登被删的 Dux；两次退出码均为 0，不能只看退出码。新事务无环，Dux、图库、自动亮度与锁后计时均入队。`V/{desktop,recovered}.log`：图形目标所需的 8 个服务均活动，失败单元 0，原 niri PID 4470、Dux PID 8755 零重启；顶栏、Dock、桌面输入、模糊壁纸及 Dux IPC 已恢复。保留 CP191 音频，无注销、重启、切 VT 或模拟输入。下次自然登录核对自动启动及实屏，不把本次补启动当重登实测。

### CP195 · 内放 Studio 音质及等响比较 · loom9 / 3b02e75b / 会话 27

- **A6 日用**：`B = R/cp91/speaker195/build/`。`B/{quiet1.state,mix2-activate.log,after2.state}`：用户 1001 原会话，内放两入口改用 `studio`。保留 CP191 的 `y900-cinema.service`，现按两份绑定选择动态程序；Studio ARM64 `8eb7cc33`，配置 `785de934`，预设 `089e86ba`，`y900-sound` `eb201866`。保留原版 `media`、`cinema`。实机低电平两次经 Studio → Media 卷积 → 均衡 → −1.5 dBFS 限幅，无通用压缩器。996/1556 Hz 数字分离 69.6 dB，64 Hz 输入的二、三、四次谐波相对基频 +4.51/+0.32/−3.53 dB。两次六颗均为 `0xc016`，第 2 通道报告直入 48 ms。回切 Media、Cinema、Studio 及重启动态服务通过；停播约 5.1 秒 PCM 关闭、六颗断电。系统音量 1.00 不变，未用麦克风，未重启桌面、EasyEffects 或系统，未改 CP191 内核、功放或保护。
- **原厂资料与近似**：`B/{mix2,mix2-extra,speech-final}.log`。采用 vendor 76 横屏与 Music 内放资料，保留 20 段 Regulator、8 组低频（后两组零衰减）及 35–160 Hz → 94–469 Hz 的独立谐波。预测后级能量并联动两声道，撤掉 Cinema 固定 +14.5 dB 补偿。保留 100 Hz 内核高通，用户层从 115 Hz / Q 0.7 调为 128 Hz / Q 0.9；逐音相对 1 kHz 的实测加内核线性模型，58/78 Hz 比 Cinema 低 1.62/1.15 dB，172/208 Hz 高 1.89/1.94 dB，不是声学频响。64 Hz 从 −32 到 −6 dBFS 时，合成支路 H2 相对基频由 −14.9 收至 −27.9 dB，基频不增益。
- **单模块对照**：复数表按公开 77 子带近似投影，656/2438 Hz 实测 −2.15/−2.05 dB，1/3.8 kHz 不变。强嘶声 −4.18 dB，安静嘶声和主体带不变；合成普通话/英语单独开人声增强，1.6–4 kHz +1.55/+1.52 dB，单声道左右仍相同。空间实验保留单声道和，3.4 kHz 纯左向右泄漏 −24.89 dB；按 Music 关闭，不是 Dolby 对象渲染。隔离 PipeWire 实验通过外设自动旁路、返回、播放中拒切及重启 EasyEffects 恢复，未用实体蓝牙重测。非原版 Dolby，也不代表 Android 运行参数。
- **同段、同响度**：`B/lab.d1zZHSFl/{levels.json,*-matched.wav}`。隔离主机用实际 PipeWire/EasyEffects 录末端数字信号，再经 CP191 同源 120 帧 PCM 算法。MDN Outfoxing 36–41 秒（解码 SHA `20158345`）及合成和弦鼓点前两秒，三链首尾同步标记均零漂移。按 Media/Cinema/Studio 顺序，未配平时直接触限比例为 13.60/36.85/1.65% 与 41.00/61.00/9.625%，另验三个分块偏移。Studio 比 Cinema 低 3.47/1.65 LU。驱动后只衰减到 −34.354/−32.907 LUFS，首段 50 ms 能量 P95−P10 为 3.43/2.44/5.05 dB，峰均比 11.59/11.18/13.33 dB，原始起音窗口中位峰均比 7.69/7.44/7.74 dB，左右相关 0.504/0.492/0.510。第二段峰均比 9.78/9.38/10.83 dB。另在驱动前衰减再匹配驱动后响度（误差 <0.02 LU），Cinema 触限 0/0.375%，反低于 Studio；默认触限改善含响度代价，不能当同响度失真率或实机声压。`mix1.log` 第二段首次配平偏差 0.0508 LU 未通过，改二分求解并重跑完整组。用户播放旧链计数另见 `R/cp91/speaker191/play.WIOCzcnG/`，不与这组混算。
- **撤回**：选内放、暂停播放后 `y900-sound cinema` 恢复原方案，`y900-sound media` 原媒体，`y900-sound studio` 恢复新日用。旧选择器与两份原绑定备份 `~/.local/state/y900-studio.Plfqh0rm/before/`，按 `SHA256SUMS` 核验。A3 的标定声压与独立音圈热保护仍未验。

### CP196 · 正常播放中突然小声 · loom9 / 3b02e75b / 会话 27

- **A3 现场**：`D = R/cp91/speaker195/drop.PvWH3VjF/`。`D/{initial,dmesg,os,pw}.log`：17:04:11，CP191 日用 `5e9a0527`，当前 PCM 第 45 次配对 48 ms 已进入 1023，随后六颗均为 `paired=1 high=0 raw=0xc116 reason=timeout restored_ms=332`；这是自最近一次有效续期到整组回 767 的时间，不是从开流算。初查芯片 28–32 ℃、无监测错误。应用和动态输出均 100%，系统 68%（−10.05 dB），Studio 与 EasyEffects 均在链。档位差约 24 dB 来自 CP191 同驱动双麦测量，不把系统当时的设置当成突降量。
- **为什么仍小声**：`D/{check1.live,entry45.feedback}`。同代 6 秒内反馈序号 1130→1190，117 次读取均为 `errno=0 inhibit=0 settled=0x3f`，双端、分频可读，六颗仍锁在 767。CP191 `driver/speaker_group.h` 只在新配对时清除本轮降档原因，防止出声中突然升约 24 dB。320 ms 未完成有效续期的具体环节未被当时的驱动记录；此后应答正常不证明超时瞬间的 DSP、调度或总线状态。没有依据归因 Studio、Dux 或过热。
- **处置**：先不要拉满音量；暂停所有内放约 6–8 秒，实际以 PCM 关闭和六颗断电为准，再正常播放并核对新一代 `speaker_guard`。不在原流中强制升档，不延长保护期限。复发时应采集首次超时对应的配对状态、最后一次有效采样和 DSP/总线各段用时，区分首轮未收齐与稳态续期延迟。

### CP194 · 双区键盘、触摸输入、抽屉焦点 · loom9 / 3b02e75b / 会话 27

- `V = R/cp91/keyboard194/`。`V/{preflight,desktop}.log`：DSI-1 横屏 3×，逻辑 1280×853，用户换上皮套，键盘探测 NO/0。原版插件 `0.0.0.r41.g5674f038-1`。平板从本地快照实装 `-3` 和 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.8`，插件现用 CP197 的 `-4`。Dux 补丁 `V/shell/keyboard.patch`，包校验见 `V/{install,activate}-3-7.8.log`。本次未动 niri、内核、greeter、音频或认证。以下交互是板端前台合成触摸和应用回读，并非手指长稳。
- `V/{symmetric3,case3,keys3,allkeys78,clip3}.log`：分离双区等大，移动间隔 218→266 不改宽高；同步调宽 373→385，取消和重开可复原。键盘 Overlay 覆盖 Top Dock。Shift、Caps 实收 `Ab`、`A1B`，字母、双 G/V、数字和长按符号逐个送入 GTK；气泡、取消、双指与 `&` 见 `bubble3.png` 和 `keys3.log`。悬浮剪贴板往返 10 次，框 373×377、间隙 218、占位 0 不变；停靠往返一次占位 341 不变。`imecommitweb.png`：WeTypeX 在实际浏览器底栏提交「你好」。
- `V/launcher78.log` 与 `cold78/kitty78/warm78/tap78.png`：从 Dock 冷开、再次打开都不唤出键盘，直接键入可搜索，点搜索框才唤起软键盘，退出收起。`V/{node,qml,focus,shell-tests}.log` 是该阶段 177 / 69 / 26 / 43 项通过，非逐帧测量。真键盘热插拔、竖屏、2.5×、同层和隐藏 Dock、手指长稳与逐帧延迟另验。

### CP197 · niri 双区模糊及无坐标浮窗 · loom9 / 3b02e75b / 会话 27

- **原因**：`V/contrast196/web197.log:495–511`。旧版重触网页输入框，效果仍在即将销毁的 `wl_surface#115`，实际接收输入的 `#120` 没有对应效果；`seq197.log` 的 `blur=true` 仅表示请求。`-4` 将关闭推迟到本轮事件处理结束，重开可取消；真正关闭时同步分离加载器，旧对象延迟销毁，下一次不用退场中的窗口。复用 niri `ext-background-effect-v1` 和 Dux 透明度，圆角遮罩只覆盖两块键区，不改桌面模糊强度。
- **实测**：`V/{seriesr4,contrastr4,swapr4}.log`、`pixels197.json` 及同目录 PNG。用户名和底部框交替四次，同一区域的网页边缘投影旧为 −0.007 / 0.1732 / 0.1732 / 0.1732，新四次均 −0.007。下层每 6 个逻辑像素交替的明暗条纹，以无遮挡为 1，自动弹出、重触、停靠、悬浮、底图反转共五组，左右键区投影绝对值均 <0.004，中缝 1.000。反转大色块时两侧亮度仍变约 20/255，不是涂了不透明底。收起后无残留层。
- **避让**：`V/{webr4,dockReturnr4,longr4,handr4,gtkr4}.log`。Thorium 未给出可用的文本框坐标，平铺时保留底部 345；浮窗整体向上但不越顶，352 高的窗 Y 450→104→450；高窗由 Y 55、高 720 临时改为 Y 31、高 425，关闭还原。用户另改成 Y 146、高 368 后关闭保持改动。GTK 有框坐标，用户名原高 770 不动，底栏只让 323，收起恢复。没有读取表单内容来算坐标。
- **版本与交还**：`V/key4/{PKGBUILD,keyboard.tar.gz,build.log}` 对应 `dux-plugin-virtualkeyboard 0.0.0.r41.g5674f038-4`，ARM64 包 `63c1f633…`，`V/position197.log` 74 项通过，运动 QML 6 项、插件 lint 通过；主机离屏 AT-SPI 连接有告警。`V/{install-4-none,activate-4-none,return197}.log`：包文件零异常，交接保护检查通过，Dux、niri、锁后计时运行，仅剩原窗口，临时诊断及测试应用已退出。之后板端交还 CP198。
- **撤回**：板端 `/var/lib/tb522fu/boot-loom9/desktop/frame112/` 按 `verified.sha256` 先验再用 `pacman -U` 安装同名 `-3` 退回 CP194；如需整组回到改造前，选插件 `-1`（`f2995529…`）和 Dux `-7.6`（`10b21bd1…`），重新加载用户单元、重启 Dux。按 `V/{old/build,shell/lockfocus189}.log` 核对，保留用户偏好。私有构建，不等于公开 stack 的 `5674f038` 源码。

### CP198 · 六路反馈超时后同流恢复、日用复验 · loom9 / c1004788 → 1fdf3734

- **A3 / A5**：`S = R/cp91/speaker198/`。CP196 锁低的原因是第一次超时会锁住整个配对，反馈恢复也不能再升档。旧记录缺触发瞬间，无法断定第 45 次是首轮还是稳态、DSP 还是总线；`S/natural.log` 原版 47 代复开六颗直入，用户音量 0.68 不变。新驱动以 GET 起点排下次采样，不累积六路检查时间；只有播放推进且有新反馈才能续期，记录各段耗时、过期间隔和有效次数。保留 320 ms 独立保护、直入 1023、原 PCM 上限和六路温压检查。仅首次短暂超时在六颗确认回 767 后，须三次连续新完整反馈和六路健康，才每次 8 档分 32 步升回。二次失联、硬件错误、手动联锁或停流不继续升档。该策略为本机实现，非原厂时限。
- `S/{source.sha256,offline.log,rehearse.log,scheduled-daily.log,status-boot.log,status-daily.log,decision-boot.log,decision-daily.log}`：离线重放 14172 个逐路样本和 360000 帧，含超时边界、停流和计时回绕。单次及普通启动清单均 `02214416`，AW `4a1638ba`、q6apm `c01d63fd`、前端 `36d2dd64`、声卡 `edf26755`、VI `d1a7406c`，均 VERIFIED。`health-valid.log`、`health-daily.log`：实播核对 SKTune 11120 字节、配对参数 32712 字节、两端 GET、五段 MBDRC 启用、600/1200/2400/4000 Hz 分频。ALSA 保持 767/767；高档以实际六颗 `0xc016`、低档 `0xc116` 为准。
- `S/field/daily-{recover,interrupt,reopen,watch,mixer,mixrw,pw,short,notify}.log`：日用 8 次复开直入 52–56 ms（非应用延迟）。100/250/500 ms 通知音双麦均检出，最低余量 27.94 dB。仅在静音 PCM 中延迟一次真实采样，480 帧 MMAP / 960 帧 RW 间隔 436/428 ms，从上次续期到六颗回低 348/340 ms，回低后 4089/4095 ms 同流回到 1023。恢复中再断、改混音器、停播均截断，后续新流独立；停 GET 首轮/稳态分别 368/352 ms 回低。两种写入在回低后均命中 16 块限幅。未强制真实过热。
- **代价**：登录页 PipeWire 保持 0.40，2.35 秒内 20 轮，轮询工作占单核 1.356%，每轮经过 41.02 ms（含等待），主动切出约 1184 次/秒，不等于整机唤醒。开静音 PCM 仍占单核 1.355%；关流 3.303 秒轮询与六颗监测计数均不变。不包含 DSP、其它 IRQ、桌面音效，不推算续航。双麦只在声学测试中开，日用反馈为 ADSP 内部电压/电流通路和状态查询。
- **双麦复验**：首启 `freeH` 原包两次高档最大差 0.559 dB。普通启动 `daily`、`fixed2`、`settled3`、`consistency4` 有 6 kHz 漂移；换位后 Wi-Fi SSH、PD 正常受电，`hush5` 低档 1 kHz 第二麦仅 9.77 dB，`room7-floor` 见 980–988 Hz 背景。保留拒收组。`S/field/{sync1-model,sync2-model,sync2-client,syncA-park,syncA-measure,syncA-repeat-measure}.log`、`S/syncA-stationarity.log`：仅 767 对照在原包后追加 15 次等幅正反双音及静段，按 250 ms 网格同步平均；16 组标记零滑移，前后半最大差 0.162 dB，双音最低余量 15.91 dB。和弦及高档激励不变，单麦增量与重复门槛不变。第 39–41 代两麦和弦、交叉及同时播放 1/6 kHz 为 **+23.886～24.296 dB**，高档两次最大差 0.202 dB。低档音乐相干不足，不报其增量。高档两次各 189 组反馈，换频对应两组三路，六路四值同时变化各 23 组均在独立尾音。不是 Android 对比、绝对声压或原厂热保护等效证明。
- **交还与撤回**：`S/{daily-studio,confirmed-quiescent}.log`，CP195 Studio、两入口绑定及旧 CP191 清单校验通过。1fdf3734 greeter，背光读数 0，未代登录；双 PCM 关闭、六颗断电、反馈 idle、双 DSP running。日用 `80-vi-daily.conf` 已演练选入、撤销、再选入，保留 30/60 全链；改触控须与本清单配套。旧 `5e9a0527` 在 `S/preflight.log` 记录的目录，未选入。需回到基础 767 时，经授权核实登录页空闲与启动标识，进入 `S/root.path` 所指板端目录，核验包和当前选择，执行 `bash ./vi-once.sh deselect "$(cat /proc/sys/kernel/random/boot_id)"`、`systemctl daemon-reload` 后正常重启核对原图。不热卸或删除正挂载的模块。

### CP199 · 3× 键盘避让、内屏亮度、触控和图库 · loom9 / 1fdf3734

- **会话**：`F = R/cp91/field199/`，`V = R/cp91/keyboard194/`。`F/{handover-ssh,login199,desktop199,seat-ready}.log`：Wi-Fi SSH，登录页转入本地 Wayland 会话 82。新登录时 niri、Dux 和 `y900-gallery-watch` 共同启动，三者重启计数均为 0，未再记录排序环。未改变识别偏好；不据此认定双 DSI 实屏每次回显都正常。
- **键盘**：`V/key5/build.log`、`F/{install-5,activate-5,fit-release,animation5}.log`。实装 `dux-plugin-virtualkeyboard 0.0.0.r41.g5674f038-5`（`724b7b7b…`）。有输入框坐标且只挡住少量时先利用屏幕底部余量。自动隐藏 Dock 时，框底 482，键盘顶从 464 调至 490，左右等宽 373，中缝 218，窗口高保持 815，预留从 389 降至 0。几何、避让与拖动 43 项、动效 QML 6 项通过。
- **浮层**：`F/shell/{keyboard-osd.patch,osd199.log,embedded.log,install-7.9.log,activate-7.9.log}`。实装 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.9`（`e4264e69…`）。该屏有键盘时底部提示移到上方，收起后回到底部。Dux 定向 24 项、两端 QML lint、包文件和登录页校验通过。`F/osd79.log`、`F/proof79/`：3× 120 Hz，合成触摸前台实测横屏普通、Overlay、自动隐藏 Dock 以及竖屏普通 Dock；中框预留均为 0，底框分别预留 323、323、368、323，收起恢复。横屏重叠处收到空格，中缝实点落在应用。亮度提示显示时空格不误调背光。`F/{restored-lamp,return79,post-warnings}.log`：恢复横屏、原 Dock、原配置摘要、自动亮度柔和 5 秒、预留 0。`duxZones/SnapPickerPopout.qml:227–230` 在两轮显示测试均有空对象宽高警告，单列 SN2；未当作键盘修复。
- **PiliPlus**：`F/pili-capabilities.log` 及[来源说明](../../../findings.md)。日用 ARM64 `2.2.1+5695` 的 `libapp.so` 仍是 CP158 `03ed2f56…`。设置有左右滑动总开关，Linux 左右两边实际都选音量，系统亮度子开关仅 Android。原 ARM64 会话的 `screen_brightness` 记录涉及依赖，不是 Linux 背光实现。活动用户经 Dux 只指定 `backlight:ktz8866-backlight`，实测 15% → 19% → 15%，`actual_brightness` 579 → 745 → 579；手调暂停自动，显式恢复后已继续。不是应用内调光通过；未改播放器、权限或键盘灯。
- **触控**：`F/{host-touch,board-install,one,cancel,ten,timed-out,release,released}.log`。更新 `~/.local/libexec/y900-corners`（`0cb1296a…`），超时前补采本轮异常。主机、板端各 35 项通过。实机单轮取消、十轮空等超时，触屏描述符均释放，无成绩或中断记录。六项驱动计数为 0；无真实坏帧或十轮手指证据。未换驱动。
- **图库**：`F/{latency.log,cpu_pair.json,model-crosscheck.log,bounds.log,meter.log,no-meter.log}`。复算 CP185 的 53 图：CPU / HTP 热调用中位 78.53 / 11.61 ms，连续单张工作进程峰值 PSS 91.57 / 93.08 MiB，退出均为 0。另用 CP173 各 24 图估计 CPU 部分，计入累计计数尾差后，CPU 路径 5.89–19.38、HTP 路径 0.44–5.96 mJ/图，区间有交叠且不含加速器供电。4 项计数边界、6 项计量校验通过。缺同时段独立供电计量，不能给整机节能率。
- **撤回**：板端 `~/.cache/y900-daily/frame111.UV1D696p/` 下，按 `V/shell/vkfocus194.log`、`V/key4/build.log` 核验 `vkfocus194/` 的 Dux `-7.8`（`57b49746…`）和 `vk194-4/` 的键盘 `-4`（`63c1f633…`）后用 `pacman -U` 同装，重载用户单元并重启 Dux，保留用户设置。或按 CP197 的留存包清单恢复。四角工具单独按 `F/before.sum` 核对 `field199/before/y900-corners`（`b5b10858…`）后以用户权限、模式 700 恢复到原位置。

### CP200 · 内放 Studio 2 · 仅主机离线，未部署

- **范围**：`T = R/cp91/studio2/`，`B = T/build/`。不访问平板，启动标识与板端实载不适用，CP195 音色、CP198 六路保护日用不变。主机没有切换用户音频，私有 PipeWire 1.6.12、WirePlumber 0.5.19、LSP LV2 1.2.37，无声卡、无网络、无 EasyEffects。`T/verify.sh` 可重建、离线重算并单独起隔离会话；`verify.sh offline` 与 `verify.sh live` 复验已有构建。`B/referenced-{build,offline,live}.log`，`B/results/levels.json`，`B/results/{outfoxing,music}-{studio,studio2}-matched.wav`。
- **音色**：沿用横屏 Media 4096 点卷积、四段均衡和 −1.5 dBFS 真峰限幅。先从原声提取并混入 H2/H3/H4，再做卷积、均衡、复数表近似与双声道联动动态控制。只预测剩下的内核高通。纯后置检测会把 −6 dBFS 的 656 Hz 持续音抬高 8.25 dB；加入只检测、不混音的校正前参考后差 0.42 dB，470 Hz 差 0.50 dB，24 个频点两档最大正差 1.76 dB（78 Hz）。0、+3 dB 调节前/后、+1.5 dB 后置分别对照；选后置 +1.5 dB 动态参考，不是固定增益或原版 DAP。120 帧窗口每 24 帧更新，5 ms 前瞻平滑；同一原生框架脉冲峰位置 1284→1524 帧，不是端到端延时。
- **对照**：CP195 实录与本机 SPA 旧拓扑回放的原响度和触限一致。相同 Outfoxing 36–41 秒（20158345）／合成和弦鼓点前 2 秒，同步标记无偏移，复用 CP198 `pcm_bound.h`（74911f5b）。默认响度差 −0.25／−0.33 LU，直接触限块 1.65→0.05%、9.625→0%；另验 30/60/90 帧偏移。只在 PCM 前衰减到两版输出相差 <0.01 LU，`pair.matched_hits` 分别 1.20→0.05%、4.50→0%，不与全组选最低目标混用。另取 60–63 秒，旧拓扑与新版默认 1.167→0.083%。少触限不等于失真率或实机听感。
- **权衡**：仅 PCM 后衰减到 −34.608／−33.235 LUFS 的两组 WAV，50 ms 能量 P95−P10 为 5.05→5.34、2.55→2.66 dB；起音中位峰均比 7.74→7.79、8.61→8.44 dB，整段峰均比反而 13.33→11.60、10.83→10.21 dB。125–250 Hz 占比变动 <0.05 dB；不是绝对声压或音质胜出的证明。`B/{first-ab,balanced}/`、`B/balanced-sustained.log` 为早期非交付组。
- **交接**：`B/live.f0ueQU6B/` 实际内放目标、非零外设直通逐样本相同、切回、进程重建及释放通过。两插件 QEMU ARM64 对本机最大绝对误差 2.09e−7；仅插件，未在 ARM 上跑完整 PipeWire。`B/studio2-{native,arm64}.tgz`，ARM64 插件 `3f2d7884`、配置 `9b21f0f5`，解包校验通过。仅候选，非安装包；工作目录及 LADSPA_PATH 均指向解包目录。后续获准再核实板端运行库和唯一内放路由，不能叠接旧动态或 EE，先低电平核对旁路、重开与回切。当前无需撤回。

### CP201 · PiliPlus、duxZones、Miyu 和帧探针 · loom9 / 1fdf3734 / 会话 82

- `F = R/cp91/field199/`。Wi-Fi SSH，ARM64。`F/pili200/{test,snapshot,installed,daily,off}.log`：2.2.1+5695 在 CP158 播放器基础上只换 `/opt/PiliPlus/lib/libapp.so`（`03ed2f56` → `e634fe53`），引擎、媒体插件和入口未换。Linux 左侧手势开始时通过 Dux 只读内屏亮度，合并滑动写入、结束提交最后一个值；失败后下次重读。实装版在隔离偏好、公开 H.264 样片及真实前台合成触摸下背光 579 → 1034 → 745，右侧音量 0.700 → 0.522，中间 634×770 → 1280×853 → 原窗，禁用后均不动。键盘灯不变，手调暂停自动，测试退出恢复 579、柔和 5 秒。IRIS VAAPI-copy 解码丢帧 0，手势组视频输出丢 9 帧，不是零掉帧。退出播放器后在板端 `frame111.UV1D696p/field199/pili200/` 用 `bash switch.sh restore` 核验并恢复 CP158 的备份。
- `F/zones200/{tests,build,install,choose,choose-final}.log`：`dux-plugin-zones 0.0.0.r14.gef1a594a-2`（`1d31c877`）修复重建期间经已销毁父项读取预览尺寸，QtTest 5/5。选区弹窗打开时依次设置 90°、180°、270°、正常，点选窗口宽 953 → 634，拖区开始与更新各 8 区、取消 0，运行期相关错误 0。未以软件切方向代替传感器。原包 -1 `ca9e0c49` 留在板端 `boot-loom9/desktop/frame112/`，依 `verified.sha256` 校验后用 pacman 切回并重启 Dux。
- `F/miyu201/install/verify.log` 及 `runtime/{adapter-release,activate203,ask203,tray203}.log`：用户级 ARM64 Miyu 2026.12.1（托盘自报 2026.12.0），7 个二进制无缺库。适配器 6/6，按 OMP 启用范围从 27 个提供商的 185 项映射 180 项，过滤 5 项，`miyu check` 没有问题。目录是一次同步；日常入口只给核心进程传运行时引用值，配置与引用表权限 600。真实默认模型单轮按原文返回，Wayland 托盘数 1 → 2 → 1，退出测试实例；没有逐模型验证或启用托盘自启。若退回原程序，停止自己启动的核心、保留并移出这次生成的配置及引用表，恢复 `~/.local/bin/miyu{,-applet}` 指向 `~/.local/lib/miyu/current/` 的同名程序，勿删会话或 OMP 配置。
- `R/cp91/frame111/present200/{regression,comparison201,cadence201,final201}.log`：解析回归 11/11。临时 Qt 探针同时记录帧就绪、提交返回和 `wp_presentation` 呈现时间，旁路 frame callback 不代表 Qt 私有回调。旧 IPC 打开后滑动 60/60 fps，提交至呈现中位 27.09/28.40 ms；Dock 打开后第二轮 116.19/118.09 fps。暂撤探针，恢复 Qt -8 `3bc19029`。同一入口开/关键盘的对照见 CP202。

### CP202 · 设置平铺和首次打开 · 同一启动和会话

- `S = R/cp91/field199/settings202/`。`S/{first-map,rule,initial,b710,geometry710}.log`、`S/{b710,geometry710}.jpg`。只在 `~/.config/niri/config.kdl` 所有 include 之后匹配 `dev.duxlabs.shell` 的 `设置` / `Settings` 主窗口 `open-floating false`，生成的 `dms/windowrules.kdl` 不改。窗口从浮动 1100×757 变成平铺 634×770，系统监视器仍浮动。`niri validate` 通过。只撤销该规则可移除末尾专用块，原件 `config.before.kdl`，不要覆盖后续新设置。
- `S/shell/{browse.patch,browse202-tests.log,browse202-embedded.log,install-7.10.log}`：-7.10 包 `efa386d9`，内嵌 `6f9e3e0d25daee67`。无实体键盘且启用自动弹出时，设置、进程和空查询抽屉优先浏览，点击搜索、Ctrl+F、有查询的调用仍进入输入。设置预建导航，紧凑首开不先建隐藏页，关闭销毁上次会话。53 项通过；主机、平板双入口 lint 通过。两次均已平铺，IPC 发出至 niri 登记新窗口，首次 763.51 → 117.55 ms，再开 914.24 → 98.01 ms。不是每次冷启动或全页绘完的保证。切 50% / 100%、直达规则、点击搜索、键盘快捷键及关闭再开通过。撤回浏览改动可按 `frame112/verified.sha256` 恢复 -7.9，平铺规则独立。
- `S/b710.log`：同一轮先开软键盘再关、反序再做，抽屉有键盘时 KMS 约 59–60，收起后 113–118 fps。入口不是唯一变量。单独打开系统监视器仍有长帧，继续验公共合成路径。

### CP203 · 桌面合成与跨窗口滚动 · loom9 / 1fdf3734 / 会话 82

- `S = R/cp91/field199/settings202/`。`S/shell/backdrop.patch`：niri 按需图层且有独立总览背景时，桌面菜单改由普通壁纸接收，不再叠全屏透明输入层。不透明底色创建不透明壁纸窗口，让合成器剔除后面的总览层；透明和不透明相互切换才重建，单壁纸保留独立输入层。未降桌面精度，未关模糊。`S/shell/backdrop203*.log`：58/58，主机和板端双入口 lint 通过，ARM64 -7.11 `e1a9daec`，内嵌 `bb95ea3940c5f917`；`install-7.11.log` 确认安装和登录页检查通过。需撤回本次改动时用同目录 `install-7.10.log` 对应包（CP202，摘要前缀 `efa386d9`），核对完整构包摘要，pacman 降级后重启用户 dms，保留平铺规则。
- `S/{cross203,long203}.log`：独立探针按同窗口 `wp_presentation` 匹配。带键盘抽屉对照 I 与 A，绘制就绪到提交返回的中位均不足 0.2 ms，提交返回到呈现中位从约 28–29 降至 15–19 ms；后者含排队和等刷新，不等于 GPU 绘制时间。系统监视器仍有超过 80 ms 间隔，部分发生在下一帧提交前，不把所有长帧归为合成或刷新率限制。
- `S/{installed203,release711}.{log,jpg}`：桌面菜单、总览、顶栏、半透明底色、单壁纸回退和双区模糊实测通过，左右按键区压低条纹，中缝仍清晰。搜索点击、Ctrl+F、显式查询、开关重入均通过。普通设置窗 634×770 平铺，IPC 至窗口登记首次 150.49 ms，再开 94.42 ms。数据不表示整页绘完。
- `S/{b710,geometry710,release711}.log`：3× / 120 Hz，平板前台合成触摸，短段 KMS 换帧，非真人长稳或逐应用呈现。-7.10 → -7.11，抽屉开键盘 58.8–60.4 → 82.3–93.9 fps，收起 113.5–118.2 → 112.6–120.1。窗口规则全宽 53.8–59.2 → 63.8–70.1，半宽 107.8–110.1 → 100.1–101.6，半宽该轮回落。监视器 1183 宽表格 56.9–59.8 → 66.3–70.4；首次上滑最长 89.26 ms。不同轮次不能当作稳定增益。后续分开核对大面积损伤、合成和首滑线程停顿，保留同页面宽窄、正反序和无键盘对照。
- `S/{installed203-original,final711}.log`：偏好已原样还原，设置 `341bf036`、插件 `8856770c`，niri 含平铺规则 `13389cdd`，Qt -8 `3bc19029`，无探针变量。niri、Dux、自动亮度、锁屏空闲服务均 active，当前实例指定 QML 错误匹配 0，无测试窗口或键盘占位。

### CP204 · Gaze 真人验收与两项实物前提

- **SEC3 通过**：用户确认「gaze 的真人识别验收已完成」。按现有使用约定，首次密码登录后用本人面容解锁 Dux 锁屏，不用于开机登录或 sudo。沿用 CP186 的 HWKM 封存、CP188 的前摄与已录入状态、CP189 的锁屏重试和密码回退。未读取人脸模板或更改认证配置。不从这次确认推断误接受率、生产 HTP 推理或原生 TPM 可用。
- `R/cp91/field199/physical204.log`：Wi-Fi SSH 只读，启动 `1fdf3734`，内屏 3× / 120 Hz。`y900-corners` 摘要前缀 `0cb1296a`，未见四角回执，`spi0.0/report_stats` 六项均零；三个路径是同一控制器。当前只证明尚无真实坏帧证据，不等于故障恢复通过。四角十轮与坏帧后真实抬手、再触分开验收。
- **G4**：沿用 CP185、CP190、CP199。53 图连续单张 CPU / HTP 热调用中位 78.53 / 11.61 ms，工作进程 PSS 采样峰值 91.57 / 93.08 MiB，关闭后与空闲 1 秒后均无工作进程。53 张首选全一致，目标首选命中 40、前五 52。`physical204.log` 满电，电池 `power1_input=0`，未见独立累计输入能量；USB 供电时不能把净电池功率当整机功率。无同窗负载侧电表数据，不重跑无仪表负载，不给出整机节能比例。

### CP205 · 方向音量键与实际休眠状态 · loom9 / 1fdf3734 / 会话 82

- `F = R/cp91/field199/`。`F/vol205/{install,grid,release205,portrait205}.log`：用户服务 `tb522fu-sidekeys` enabled、active，仅读两个单键设备。按下时读 DSI-1 的实际逻辑宽高，长按沿用本次方向。向机身输入节点注入按键，Normal/180° 下键 +3%、上键 −3%，90/270° 下键 −3%、上键 +3%；四向长按可连发并停止。独立虚拟 USB 键盘始终不反转。横竖屏电源键与物理音量上键两种顺序都出现 mark-shot，未锁屏或改变音量；退出后恢复 Normal、3×、当时的 68%。非手持旋转或真 USB 键盘验收。停用 `tb522fu-sidekeys.service` 可释放两键给 niri；原文件见 `F/vol205/orig/`。
- `F/vol205/board.log`：内核列出 `s2idle [deep]`，五个睡眠目标均 masked，成功与失败计数均 0。锁屏灭背光和合盖不等于系统挂起。保留屏蔽；有独立恢复通道后先分开验内核是否唤醒、双 DSI 是否真实出图，再验断电待机及多轮恢复。不能用同板 CI122 的 RTC 唤醒替代实屏，更不部署冷启动黑屏的 CI123。

### CP206 · 语音助手：功耗、关键词与 NPU 分工

- `F/vol205/{voice206,board,status}.log`：低功耗 VA macro 已绑定，声卡只有内放、VI 反馈、普通内麦链，用户态是 MultiMedia1 播放和 MultiMedia3 采集。`charge_full` 12,549 mAh，接电时电池满、净电流 0，不能由此得到监听功耗。`F/voice207/power209.log` 是预算：若额外平均电流 5/10/50 mA，8 小时约多用 0.32/0.64/3.19 个百分点；要每天额外低于 1 个百分点，平均增量须低于 5.23 mA。不是 Y900 实测。后续同供电、同唤醒状态交替测关、普通录音、低功耗检测和命中后转写，记录误唤醒与驻留率。
- 原厂 SoundTrigger / AISpeech 有引擎线索，不能据此认定已有可加载的中文关键词模型。首级 ADSP 只检测人声，二级才判断唤醒词，命中后按需调用 ASR；先验首字不丢、关停释放及与会议互斥。HTP 候选与源码见 `findings.md`；现有图像推理不是语音实测。本轮未启动麦克风、监听服务或睡眠。

### CP207 · 原厂音频资产与原神故障交接

- `F/voice207/{stock207,slots209,factory209,factory209b}.log`：补查原机只读分区，纠正仅凭主机提取件说“没有模型”的判断。两份 vendor 基础区读到相同的 `etc/models/acd/speech.eai`（14,108 字节，SHA-256 前缀 `a2f99abe`）。另见原厂 `libcustomva_intf.so`、SoundTrigger HAL、小天 APK。B 有 COW，不能当成两次独立 Android 启动验证。没有确认可用的中文唤醒词包；模型与校准数据仅留私有目录。
- `F/voice207/{host385.txt,offline207.log,payload209.log,current209.log}`：原机 QC_ACD 图为 3 个子图、6 个模块，ACD `0x4762`、DMA `0x43d4`；原始 OPEN/CFG 1400/912 字节。离线按上游剔除 4 项 HW-AAD 后 832 字节，端点改为单声道 16 kHz；模型注册包 14,136 字节回读一致，事件包 28 字节。未向 DSP 下发。Y900 是 AMIC1 / ADC1 / SWR_MIC4，不是参考机的 AMIC5 / ADC4。当前没有 `/dev/q6apm-lpi` 和 VA PCM。先接本板 VA 路由、低功耗图和模块事件，清醒时验证人声/噪声、停流释放、普通双麦及 VI 不退化；PM3 独立通过后才验睡眠唤醒。
- `F/handoff207/{transfer,omp-readback,render207,miyu-reply}.log`：原会话 `01a2797b-dc4c-73c9-bdf3-52a14a18bc3d` 可见文字已校验传至平板 `~/Y900/droidloom-genshin/`，两文件权限 0600。板端 OMP 导入 ID `01a27ecd-2e40-7120-a97b-df87670c84b7`，Miyu `01a27ecd-9b5f-758b-a98f-5817a54f4c2d` 已回执。Miyu 的设备命令未获执行，主线补查 DroidLoom -66 和现有包日志，无可判定 API 的标记；没有启动游戏、改驱动或确认原因。下次保留启动渲染器证据，固定场景、视角与其它画质，仅切换阴影质量。

### CP208 · 3× 合成路径与主线程停顿 · 候选未装机

- `R/cp91/frame111/queue205/evidence.txt`：CP203 探针的 7,837 帧从准备提交到接受中位 14.74 µs、P99 50.00 µs；不是提交至上屏。键盘和监视器部分场景仅提交到合成器回调就用 10–13 ms，超过 120 Hz 的 8.33 ms。监视器上滑帧 1067 渲染 2.71 ms，准备耗时 73.76 ms，上一帧呈现反馈也迟到；不能全部归因于 GPU。与无探针的 CP203 日用 KMS 结果分开。
- `R/cp91/window147/blur208/{roi.patch,verify.log}`：原生键盘是全屏透明层，旧路径最后只画两区，前面仍跑全尺寸模糊。候选仅收窄中间层写入，保留采样网格和精度；主机 EGL 16 项、关闭优化的回退 5 项通过。`F/proc205/proc.patch` 为监视器延迟建页、行内容和索引候选。均未替换平板日用 niri 或 Dux；分别验画面、首滑、开合延迟和日用 KMS 后再定。未把关闭模糊或改桌面缩放列作优化。

### CP209 · QTEE → 原生 TPM 2.0 重开复核 · 仍阻塞

- `R/cp91/qtee209/{findings.md,verify.log}`：34 项主机离线对照通过，核对本地驱动与公开 v5 的服务号、调用顺序、字段及已存实机日志，不是 34 次 TPM 实测。CP91 同一链路可读 QTEE 5.2.0；TPM UID 81 的 `transport=0 result=11 object=0` 只证明通信完成但未取得对象。不能把 11 直接译为权限拒绝或服务不存在。备用 QSEECOM `qcom.tz.tpm` 查名 −2。
- 本轮 `F/voice207/{current209,factory209,factory209b}.log`：Wi-Fi SSH，loom9 启动 `1fdf3734`，有 `/dev/tee0`，无 `/dev/tpm0`、`/dev/tpmrm0` 或 EFI/ACPI TPM2 表。所查原厂路径与清单无匹配；不能证明安全固件内部永久不支持。未发现可修的 Linux 参数错误。重开依据：本 SKU 官方固件提供 UID 81、已加载的 QSEECOM TPM 应用或标准 TPM 设备。届时分别验能力、PCR 与事件日志来源、跨启动封存。未改固件、PAM、Gaze、HWKM 或引导。

### CP210 · Studio 2 热切内放 · loom9 / 1fdf3734 / 会话 82

- **A6**：用户要求直接部署、自己试听。`T = R/cp91/studio2/deploy.A7YaC0jW/`，`T/{preflight,prior,deps,hot,active}.log`。先核对原版 Studio、两入口、CP198 所记用户层摘要及空闲 PCM。安装 CP200 ARM64 包 `233cd1b4`（插件 `3f2d7884`、配置 `9b21f0f5`、Media `3a3b61f6`）。板端 PipeWire 1.6.12、WirePlumber 0.5.21、LSP LV2 1.2.37、FFTW 3.3.11。`y900-studio2.service` 已启用、实载、无重拉；工作目录及 LADSPA_PATH 均为 `~/.local/lib/y900-studio2`。两个被动声道只连内放，实读 H2/H3/H4、Regulator、Bass、ComplexEQ、DeEss、Level、Dialog、Anchor 和 Reserve 开，VolMax 1.5、Space/PreReg 关、峰限 0.841395。播放和采集均关闭，未发测试音。原音量 68%、未静音，PipeWire 9840、WirePlumber 9842 不变。未重启、未动 CP198 保护或系统配置。
- **选择与撤回**：图形会话启用链接决定引擎；旧 `y900-cinema.service` 与 EasyEffects 自动启动项使用互斥条件，实读均 inactive。旧 EE 两入口仍存 `studio` 供切回，不能据此判定当前路径。内放暂停且无录音时，`y900-sound studio` 退回 CP195，`y900-sound studio2` 再启用。板端 `~/.local/state/y900-studio2.87bdXgbR/before/` 备份校验通过。仅核验本次安装、加载和静态路由；未重登、未在板上来回切换或代替用户试听。隔离整链、旁路和同响度证据见 CP200；原版实播见 CP195。
- **后续自然播放**：`R/cp91/studio2/observe.RnRwQWtf/{music,meter-nonzero,meter-delta}.log`，用户播放第 63 代，Studio 2 与音乐流均 0 dB，系统 99%。六路 `0xc016`、1023、`settled=0x3f`；MBDRC 开，峰值 1286，`limited=0`。停流后六路 off、PCM closed、`reason=stop`、回 767，超时 0。仅只读观察，未调整音量，不据此验收声压、听感或热保护。

### CP211 · 整机待机与唤醒 · 离线方案，实机仍阻塞

- **PM3 提至 P0**。[实施与验收顺序](整机待机与唤醒.md) · [源码对照](findings.md#pm3-整机待机与唤醒--cp211)。Miyu 在用机，按要求只查主机存档、源码和公开资料；未连接平板、发起挂起或改变五项屏蔽。A7 与 AI3 靠后，SEC1 仍等本 SKU 的官方入口。
- **证据**：`R/cp91/sleep211/{initial,baseline}.log` 取自先前 loom9 / `1fdf3734`。接线满电、亮屏，`s2idle [deep]`，挂起成功/失败 0/0。系统域 Usage 196981，但状态延迟与驻留描述均 0，S2idle 0，APSS/AOSD/CXSD/DDR 计数与累计时长均 0。板级 0220 删除系统域 SS3 引用，保留 CPU C4 和簇 CL5。不能把逻辑关域、ADSP 独立休眠或 PM2 开盖点亮算作整机深睡。
- **修订**：实际构建有系统唤醒延迟接口；主机提取件中已有本机 `soccp.mbn`。两项均修正 `E/piano-pm/REPORT.md` 的旧前提，不表示已加载固件。SoCCP 是否仍在 D0、带宽何时撤销、是否进入 D3 均待证。旧版进入睡眠循环前重启、唤醒后黑屏、稍后复位分案，不用同一个推论解释。
- **下次从 G0 开始**：设备交还后先验证不依赖当前 Linux 的恢复通路与日用启动链，没通过就停。既有 CP177 内存投影、CP179–180 的中断调整和 CP198 的模块选择都不能证明新内核有独立回程。先验设备回调和双屏真实新帧，再分档测 `freeze` 与 RTC，最后才单独验证 SS3、实体侧键、开盖与离电长稳。保留 PM2，不开自动挂起，不用 `deep` 兜底。

### CP212 · PM3 源码与上游对照完成 · 仅主机，实机仍阻塞

- **范围**：[分阶段实施方案](整机待机与唤醒.md) · [源码位置和原始来源](findings.md#pm3-复位取证与显示恢复--cp212)。沿用 CP211 的 loom9 / `1fdf3734` 存档，非当前实读。对照同板 main `f823ff34`、CI122 `9b24623f`、联想 SM8750 `210981a0`、Armada、Piano、Denial。Miyu 独占期间未访问平板，未改内核、固件、五项屏蔽或日用锁屏，无需板端撤回。
- **先查回程**：本板原厂有两页 PON 历史，Linux 存档未证明能读。先验无挂起恢复和跨启动留证。普通设备回调已能影响显示；最早 noirq 回调前已设防并挂起设备 IRQ。按 `freezer → devices → late 后设防前 → 首个 noirq 前 → platform` 分界，人工取消与 PM 成功、实际睡眠分列。
- **不重复旧候选**：当前触控代码已有提前停扫，重点是锁、面板命令错误和首次有效触摸。侧键会补发按下，按子 IRQ、RTC、实物与双屏新画面验。先核 SSC 同一次调用冻结恢复，再单查 ADSP 唤醒。SoCCP 启动保底、加载票和运行期请求分开；拒绝复制第二路错误映射，不以 D3 假设解释全部故障。
- **下一步**：设备明确交还后从 G0 开始；任一前置不成立就停在相应阶段。完整的受限 C4、CL5 回程和双 DSI 实屏通过后再评估系统域。没有新驻留、耗电或长稳成绩；PM3 保持 P0 阻塞。

### CP213 · PM3 接管、清醒 RTC 与重启留证 · loom9

- `T = R/cp91/sleep213/`。`1fdf3734` → `d1cde49f`。`T/{preflight,awake-rtc,attempt,reconnected,after-normal}.log`：清醒态相对闹钟，RTC 自身秒数 299925 → 299930，子 IRQ 增 1，闹钟释放，PM 0/0。普通重启 SSH 约 42 秒，boot_b 完整摘要 `f79b0a99…` 未变，0292、0280、日用模块、五项屏蔽均在。上次 journal 中找回预收编号及正常关机记录；本轮两个 pstore 位置均空。USB ACM 只作边界回执。不能据此推断硬挂必能自复位。
- `T/read-pon.py` 实机用 root 只读 regmap 定位两页，每次校验地址和指针，`T/d1cde49f-pon/` 两次 256 B 摘要相同。`T/pon/` 离线解码 58 条，窗口内有重复的 PS_HOLD、HARD_RESET 和 PON_SUCCESS，无 FAULT；首份没有前图，不能倒推历史黑屏的原因。原始值不进公共索引。`T/bootloader-return.log` 首次在 Linux 预检退出，已从 greeter 进入用户桌面、挂上 exFAT，未发送引导器重启。
- `T/{ssc-abi,ssc-pre,tcsr-interfaces,soccp-public}.log`：实载 FastRPC Build ID `54e124e2…` 对应磁盘模块，PD 2 的等待确有 `0x2001`，当前 SSC 监听阻塞在 `0xc0105203`。ADSP、CDSP running；SoCCP 统计和版本字段为空，互连 `qxm_soccp` 的读数 0/0 不是 D3 证明。`T/awake-{a,b}.json` 是清醒对照，不是挂起结果。
- **DL8 仅归档**：`R/cp91/field199/miyu213/`，Miyu 会话 `01a27ee9-c5a7-76ce-8edd-71ee3b9c93ba`。原神 7.3.0 的旧记录含 ANGLE → Vulkan/Turnip 与原生 Mesa 26.3 两种 GLES 3.2 路径、两种窗口尺寸和候选日志，现场无游戏进程。不能从日志片段认定某条路径解决或造成了闪烁。未改图形栈，等待同场景对照，不占 PM3 机时。

### CP214 · PM3 独立引导回程、复位差分与进程冻结 · loom9

- `T = R/cp91/sleep213/`，`U = R/cp91/sleep214/`。`d1cde49f` 清醒实测：`T/dstate-verified.log` 只读 TCSR 三次均为 `0x2`（D0），不能据此推断睡眠期间状态。`T/bw-validated.log` 中 SoCCP→DDR 单独请求 1200/1200 kB/s，八个节点均出现该请求，释放后请求行归零。两个诊断模块均撤下，未接管固件、未改 SS3。
- `U/{bootloader-return,usb3-return,pon-result,returned-health}.log`：从桌面退出 DroidLoom、释放卡后进入引导器。主机 USB 从 7-1 转到 8-1，确认 mojito、b 槽可启动且成功；仅发普通 reboot，24 秒后 SSH 可达，`aa683e33`，ACM 恢复，日用 boot_b 完整摘要、两项 IRQ、greetd 校验通过。未刷写或改活动槽。上一启动 journal 有编号及正常关机；临时 PON 取证单元已禁用。引导器能回原链不等于能远程强制复位。
- `U/{before.capture,after.capture,boot-diff.txt}`：PON 最短差分为 20 条，两组 PS_HOLD → HARD_RESET → PON_SUCCESS，与两次引导一致。剩余 154 字节全匹配；短环不能排除整圈覆盖，不作唯一归因。
- `U/fr1/`：冻结仅 2.092 秒即返回，电池唤醒计数增加。`U/bat-cadence.log` 清醒接电约每 7.46 秒上报。`U/freezer.py` 保留电池唤醒和 wakeup_count 握手，改为上报结束后请求。`U/fr2/`：31 ms 后入场，500 µs 约束，串行 `pm_test=freezer` 5.144 秒，SSC 同 PID、同 ioctl 上下文，清队列后 12 次光感更新，监听无重启。两轮 PM 成功计数均 +1、实际睡眠均为零，第一轮不算通过。第二轮回读 120 Hz、双接口零欠载；PM 设置、闹钟和 QoS 已还原，五项屏蔽保留。
- **下一关**：设备回调会关闭显示链。须有人能硬复位并核对双半屏和首触；不以 KMS 图像或引导器回程代替。先 `devices`，不能跳到 `platform` 或实际待机。RTC 睡眠唤醒、实体侧键、SS3、离电功耗均未验。

### CP215 · 例行交接：清理、QQ/微信密度、PM3、Dock 与 niri 最大化候选

以下为主机侧登记，不新增板端操作；旧检查点保留。

- **清理**：`R/clean214/summary.txt`：本轮清理释放 4,064,980,992 字节；独立移除 sway，保留 swayidle、配置和回滚；包数据库无错误。
- **QQ / 微信**：`R/qq213/`：普通 QQ 9.3.95 已装，平板条件满足但未扫码实登；微信框架 480 dpi、主界面资源 585 dpi，不改全局。
- **PM3**：沿用 `R/cp91/sleep214/`，主线仍阻塞。CP214 第二轮 freezer 5.144 秒非真实睡眠；`R/sleep215` 已交付离线 G2 流程，`review-fix-validation.log` 最后 11 个定向测试通过，人工现场回执不可替代，仍无 `devices` 或实际睡眠成绩。待机专项归还清醒核验：`R/sleep215/awake-aa683e33-{snapshot.json,preflight.json,pon-before.txt}` 仍是 greeter，背光因 120 秒 idle 从 497 降至 0，DPMS On 不算肉眼看到；系统 asleep 驻留为零，`success=2` 来自 freezer；实际 `mem_sleep=s2idle [deep]`，后续不得把 `mem` 当成指定 `s2idle`，G2 仍限定 `freeze/devices`；SSC、RTC 空、触控临时 fd 单调时钟均已核到，但实际首触、真正唤醒和在场硬复位能力未验；五项屏蔽保留。自动挂起保持关闭。
- **Dock 候选**：旧 `-7.12` 的 `R/dock214/proof/accept216-*` 前台注入保留为旧版证据：已核触控长按、右键显示编辑应用与固定、直接拖入/取消、滑动不启动、短按只起一个、分组持久/成员移出/解散，四个原 pins 原序恢复，非真人手指；右键 Esc 使搜索框抢焦的反例留作旧版未验证据。原负责人已处理并安装 `-7.13`（`R/dock214/pkg/dock214-focus-*.log`）：按开菜单前焦点恢复，定向 40/40，`pacman -Qkk` 35 项 0 改动，guard 通过，保留 `-7.12` 回退，greeter 未切换；`-7.13` 在两种布局的浏览/主动搜索、长按与 Esc、点空白、切窗仍待登录后前台验收，未判通过。
- **niri 最大化候选**：`R/max214/evidence` 首轮 519 通过、0 失败、4 忽略；已核验 aarch64 `-7` 安装为 17 文件 0 改动、双配置 validate 通过、guard 通过、28 个认证配置前后相同，`-6` 可回退；空桌面单次退出后 greeter 已运行 max214。3× 用户桌面标题栏实屏仍待正常登录后验证，niri `-7` 同样待验，未判通过。

### CP216 · PM3 G2 `devices` 实测失败与停测 · loom9 / `aa683e33`

- **本轮证据**：`R/sleep215/g2-devices-aa683e33-20261217-1014/{round,post_report,post_user_report.json}`。用户确认此前 greeter 普通空闲背光恢复后左右有新帧、首触有效；这是普通空闲观察，不是 `devices` 测试。
- **实际执行与失败**：仅一次 Full 静默 15.015 秒后执行 `pm_test=devices` + `freeze`，`state_writes=1`，6.006 秒返回，仍为同次 boot `aa683e33`；`status=wake_event_during_test`，`suspend_stats` success 2→3、fail 0，系统 `wakeup_count` 2405→2406、电池 wakeup 1→2。原因与屏幕因果未定。
- **显示与触控边界**：PM/RTC/QoS/五项屏蔽已还原，双 DSI 日志和背光 497 正常，但用户明确实屏黑或仅背光；20 秒无首触记录且用户不确定，不能记为触控坏。后续一次普通 greeter `greeter-light resume` 背光 0→497 仍黑，不能靠背光恢复。不能据此记为真正睡眠、唤醒成功或自动重启。
- **停测要求与重启回执**：`R/sleep215/g2-devices-aa683e33-20261217-1014/{post_reboot_receipt.json,post_report/reboot-post/}`：旧 `aa683e33` 于 10:20:02 按用户选择仅一次有序 `systemctl reboot`（非强制、无重试），10:20:25 SSH 新 boot `b7de0c91`、相同 loom9，`pm_test none`、五项屏蔽、RTC 空、ext4 errors=0。用户此后明确现场确认左右两半正常、触摸可用、已正常登录并留出空桌面。只算重启恢复成功，设备回调恢复仍失败；停止一切挂起测试、禁止升档，PM3 保持 P0 阻塞，优先修复设备回调后的真实回显。
- **收口边界**：`R/panel216/analysis.md` 及 `R/panel216/evidence/`：亮度与 DSI/PPS 软件参数可与重启后同型，但不能证明面板输出；无 `reset-gpios`，既有健康对照非同基线，不能断言根因。电池唤醒计数增加不能证明具体打断时间，更不能解释黑屏。诊断候选仅 AArch64 `.o`、未安装；仍不允许再次测试挂起。

### CP217 · 虚拟键盘默认覆盖需求与 niri 最大化实机边界

- **虚拟键盘需求（待验，不标通过）**：用户要求将虚拟键盘改为默认覆盖、不缩窗，仅实际遮挡按最小差值抬起当前窗；顶部与未知坐标不动；只平移当前输入窗口，不移动相邻窗口、Bar、Dock 或壁纸，边界未相交不预留。拖动、剪贴板内部切换不抢焦，也不收浏览器原生候选；不采密码。旧 `-5` 实机反例：`R/max214/evidence/live-initial{,2}.png` 高 770→437、y 34、宽 634 不变。`R/keyboard217/device/` 新 `-6` 键盘已装、guard 通过、0 inset；`R/qq217` 旧 `-5` 有 11 秒 26 次 d00 且高度振荡，`-6` 同时段未见 d00 但用户报告浮动仍缩回，手动切换模式 2205→1155 后约 110ms hide。用户反馈“悬浮/固定都没有问题了，但是 qq 窗口不会收起来，会遮挡一部分内容，继续推进单窗上移”。`R/keyboard217/key7/install`：`-7` 已上板，48 files 0 altered，guard 通过，活动 niri 仍 `-7`。`R/qq217/live7-120245.txt`：QQ 首次键盘保持到 18 秒后主动关闭；固定/悬浮切换保持 `inset=0`、窗高 770，两次主动收起再点同框重开，0 次 d00；12:04:48 有一次 Android hide 先于插件再 show，不断言人为原因。不缩窗和同框再开通过，不等于下方编辑框已避让。`R/popup217` 主机隔离测试真实拖动、切换剪贴板与返回未失焦，但候选只露 7px 的反例仅记待修；真实 QQ 单窗视觉抬起/还原仍要 `-9` 和 `-8`，未验不改判级。11:20、11:39 DroidLoom 重启为外部并行 Android 专项已确认操作，非键盘安装触发。
- **niri 最大化实机关联**：`R/max214/evidence/live-*.log`、`live-summary.txt`：DroidLoom 标题栏触控注入已证 `634→1272→634`，圆角顶栏底部不变；`Meta+F` 脚本还原为 622 待改（有效 gaps 4 与脚本读 layout.kdl 的 12 不一致）。Alacritty 自绘按钮触摸无响应，SSD 没有用户启用目标；`R/max214/scriptfix/evidence/accept/summary.txt` 旧候选竞态验收失败并已回滚（恢复 `b87ce5…`），`-9` 候选及真实平移/下拉/QQ 都不得虚标通过。
- **Dock 7.13 前台验证**：`R/dock214/proof/focus713/summary.txt`：DMS 7.13 当前 3× spotlight apps icons 8 列前台验证，按 Esc、点空白、触控长按退出均无键盘，主动点搜索后还原，切走不抢焦，已清场；不扩大为其他布局或真人手指已验。

### CP218 · 内放 Studio 2 +2 dB 增益调整与部署 · loom9 / b7de0c91 / 会话 9

- **A6 主机审计**：`G = R/cp91/studio2-gain/`，`G/build/audit.json`、`G/build/audit-final.log`。用真实 PipeWire SPA 图、CP200 原生插件与原 CP198 `pcm_bound.h`；`-DSTUDIO2_AUDIT` 探针只额外输出 `drive_db`/`reserve_gain`，正常 native/ARM64 重编与 CP200 逐字节一致。Outfoxing 输入 −10.30 LUFS→FIR −3.68 LU、累计 EQ 后 −5.00 LU、动态后 −13.24 LU；`drive_db` 均值 +3.90 dB（中位 3.87、最大 5.39），Reserve 28.17% 块生效、最小增益 0.594。合成音乐 `drive_db` 均值 +1.89 dB，Reserve 85.1% 块生效、最小 0.785；基线 LSP 真峰限幅 GR 为 0。
- **+2/+4/+6 阶梯**：只改 LSP `peak:g_in`，阈值 −1.5 dBFS、内核 3/32、3072/1030 不变；LSP LV2 直连输出与 SPA 最大差 ≤2.4e−7。Outfoxing 驱动后增量 +1.53/+2.67/+3.43 LU；内核限幅块 6.05/19.05/39.35%，LSP GR>0.1 dB 块 0/43.5/64.8%，短时 span 5.34→4.36/3.46/2.49 dB。合成音乐增量 +0.85/+1.27/+1.74 LU，内核限幅 18.25/36.25/61.63%，LSP GR>0.1 dB 0/5.9/87.7%。`music_low`/`speech_low` +4 可近零伤约 +4 LU，+6 至多 +5.2/+6.0 LU；响母带受内核 RMS 1030 上限约束。候选包 `G/build/candidates/studio2-g+{2,4,6}-arm64.tgz` 与 `manifest.json`，仅配置改变；隔离 PipeWire 三包加载、`g_in` 读回、0.841395 阈值、外设旁路、重启均通过。
- **部署与回退**：用户授权后台热切，先选 +2 dB。启动 `b7de0c91` 会话 9、seat0 UID1001，原 `y900-studio2.service` active PID 1828；无前台播放/采集，默认内放。只替换板端 `~/.local/lib/y900-studio2/{studio2.conf,SHA256SUMS}`，`peak:g_in=1.2589254117941673`、配置 `db8a7d7a…`；ARM64 插件 `3f2d7884…`、Media `3a3b61f6…`、服务 unit 与 `y900-sound` 未改。`systemctl --user restart y900-studio2.service` 后 active PID 59808、NRestarts 0；`pw-dump` 实读 `peak:g_in=1.258925`、`peak:th=0.841395`、`ovs=21`，两路仅连内放，旧 EasyEffects/动态服务均 inactive；默认 sink 不变，音量保持 26%（−35.10 dB）、未静音，PCM closed。未重启系统/桌面、未发测试音、未改六路/3072/1030。回退备份 `~/.local/state/y900-studio2-gain.4YMVVUSo/before/`（配置 `9b21f0f5…`，manifest `d80620b1…` 已复原为基线清单并校验）。日志 `G/build/{board-preflight,board-verify,board-deploy-gain2,board-backup-fixed}.log`。用户实播听感、六路 1023 热安全与真实声压仍待用户验收。

### CP219 · Studio 2 提升到 +6 dB 候选 · loom9 / `b7de0c91` / 会话 9

- 用户随后要求调到 +6 dB。按 CP218 的 `studio2-g+6-arm64.tgz`（`788ba8c0…`）热切，`y900-studio2.service` 从 PID 59808 重启到 PID 65742（active、`NRestarts=0`）；板端文件只改 `~/.local/lib/y900-studio2/{studio2.conf,SHA256SUMS}`，配置摘要 `fbf82082c2430e34343e88024e02a5ec6f730a00cef4b2e75cc0c32a4e28cbe8`，插件 `3f2d7884…`、Media `3a3b61f6…`、服务 unit 与 `y900-sound` 未改。未重启系统、桌面、PipeWire（PID1820）或 WirePlumber（PID1821），未发测试音，未改六路/3072/1030。
- `pw-dump` 实读 `peak:g_in=1.995262`、`peak:th=0.841395`、`peak:ovs=21`、`dyn:VolMax=1.5`、`Reserve/Anchor=true`、`Space/PreReg=false`；两路只连内放，EE/旧动态服务均 inactive；默认 sink 不变，系统音量保持 100%（0.00 dB）、未静音，PCM closed。切换前只有 corked Chromium 和运行中的 DSP 流，无前台播放；切换时存在的 `cava` 采集流/进程在滤波器重启后消失（无对应 systemd unit，未擅自重启未知前台工具）。回退备份 `~/.local/state/y900-studio2-gain6.rdnJQlkz/before/`（+2 配置 `db8a7d7a…`、manifest `71da351f…`，经 `before.files.sha256` 校验）；如需回到 CP210 原始 Studio 2，另有 CP218 的 `.../y900-studio2-gain.4YMVVUSo/before/`。日志 `G/build/{board-preflight-gain6,board-preflight-gain6-detail,board-verify-gain6,board-deploy-gain6}.log`。实机听感与六路热保护待用户验收。

### CP220 · DroidLoom Activity Embedding 启用与 Settings 双栏实机验证 · loom9 / `b7de0c91`

- **改动**：`E = R/cp91/embedding218/`；基树 `droidloom-port/renderer/compat.Fhk1UB0l` + `embedding-supervisor.patch` 只在 Y900（tablet、model TB522FU、device y900）的 `product_properties` 追加 `persist.wm.extensions.activity_embedding_guard_with_android_15=false`、`persist.settings.large_screen_opt.enabled=true`，原 hwrng、平板身份、400 dpi、Turnip submit.thread=false 保留。板端 native cargo 1.100.1 离线 `--release` 构建，`identity::tests` 6/6 通过。
- **部署与回退**：安装新 supervisor `f242923d…` 与更新校验块的 wrapper `860f2cb8…`（4 项 sha256 -c 全过），`systemctl --user restart droidloom.service` 后 cell u1001、Android ready，`droidloomd`/`droidloom.service` active；新 supervisor PID 83333。板端备份 `~/.local/state/y900/droidloom-embedding218-backup/{supervisor.orig,wrapper.orig,android-product.prop.before}`；回退为还原 supervisor+wrapper 并重启 droidloom（持久化 persist 属性如有需另清）。
- **实机结果**：`getprop` 读回 `persist.wm.extensions.enabled=true`、`activity_embedding_guard_with_android_15=false`、`persist.settings.large_screen_opt.enabled=true`、`ro.sf.lcd_density=400`、`debug.mesa.vk.enable.submit.thread=false`、`ro.build.characteristics=tablet`。`am start -a android.settings.SETTINGS` 后 Settings task #29 同时含 `SettingsHomepageActivity` 与 `Settings$NetworkDashboardActivity`，两者 `isEmbedded=true`，taskBounds 1902×2205 拆 691/1211；logcat `isEmbeddingActivityEnabled = true`、`SplitController: Setting embedding rules. Size: 13..18`。`settings-embedding.png` 实屏显示 Settings 左分类右「网络和互联网」双栏，其余宿主窗口/布局正常（测试后已 `am force-stop com.android.settings`）。
- **边界**：只对自带 ActivityEmbedding 规则/属性的应用生效（当前验证 AOSP Settings）。AOSP 17 纯 framework 无 system rule provider，未使用 `PROPERTY_ACTIVITY_EMBEDDING_ALLOW_SYSTEM_OVERRIDE`；微信/QQ 未声明属性也未注册规则，且微信多为单 Activity+fragment，不会自动出现 ZUI 式平行视窗；系统级方案需自研 services.jar/规则注入并按 app 配 activity 对。

### CP221 · 微信平行视窗触控修复、可拖动分栏与 Dux Matugen Monet · loom9 / `b7de0c91`

- **微信双栏触控**：`W = R/cp91/wechat-split221/`。微信带 `ActivityEmbedding` 规则，拉宽后确实拆为 `LauncherUI`（左）+ `EmptyActivity`（右），但 `DroidloomTaskBackend.Snapshot` 只发布 `getTopNonFinishingActivity().getInputApplicationHandle(false).token`（右侧 EmptyActivity），application-token-targeted injection 只命中该 token 的窗口，左栏触摸被丢弃。给 `/usr/lib/droidloom/runtime/lib64/libinputflinger.so` 做 4 字节 ARM64 补丁：`DroidloomInput::inject` 的 `bl injectInputEventToApplication@plt`（`0x9404fac4`）改为直接 `bl injectInputEvent`（`0x9401af11`，同前 5 个 ABI 参数），使输入走正常 display hit-test/focus；原文件备份 `~/.local/state/y900/droidloom-wechat221-backup/libinputflinger.orig.so`（`c01c0ad9…`），补丁后 sha256 `3b51b58b…`。实机：微信左栏 host 触摸切换 微信↔通讯录，点会话在右栏打开 `ChattingUI`；焦点任务在 `dumpsys input` 中位于最前，host focus→`setFocusedTask` 正常。
- **可拖动分栏**：`androidx.window.extensions.jar` 经 `/etc/droidloom/cell.json` 新增 override 到 `/usr/lib/droidloom/current/framework-ext/androidx.window.extensions.jar`（原 cell.json 备份 `~/.local/state/y900/droidloom-embedding218-backup/cell.json.orig`）。smali 补丁（`jar/smali`，baksmali/smali 3.0.10；产物 sha256 `d4ff5ec3…`）：`SplitAttributes.<init>` 在 divider 为 null 时注入 `DIVIDER_TYPE_DRAGGABLE` 默认（widthDp=4、min/max 0.2/0.8、颜色 `0xFF666666`、允许拖到全屏；v3 曾用带 alpha 的 `0x80555555`，导致 Settings 的 AndroidX `EmbeddingAdapter` 报 `Divider color must be opaque` 启动崩溃；v4 已改为不透明；2026-12-17 12:33 重启 droidloom 加载 v4 后 Settings 双栏复验通过（`SettingsHomepageActivity` + `Settings$NetworkDashboardActivity` 均 `isEmbedded=true`，无 crash））；`DividerPresenter` 两处绕过 interactive-divider flag 假门；`DividerPresenter$Renderer.drawDragHandle` 让 handle 宽度等于竖条宽并贴齐竖条边（END/START gravity + `ScaleType.CENTER`），给 `mDividerLayout` 根视图挂同一触摸 listener（整个 24dp×任务高度的竖条均可拖，不再只有中心 48dp handle pill 可点）；`updateDivider` 把 decor surface owner 从 primary 改到 secondary，解决两栏 ±74px 扩展 touchableRegion 抢走 divider 触摸的根因。实机 `adb shell input swipe 1147 393 1000 393 500` 后 TaskFragment bounds 由 `1140/1154` 变为 `993/1007`，`input_interaction` 指向 `Embedded{AE Divider}`；最终截图 crop `W/crop-div7.png` 为细竖条＋内嵌浅色 pill。回退：还原 cell.json（移除 override）并重启 droidloom。
- **Matugen Monet**：`M = R/cp91/monet222/`。真机只读查得 DroidLoom Android 17 镜像**没有 ThemeManagerService**（`service list` 无 `theme`、`aflags` 无 `enable_theme_service`），故 Settings.Secure 路线不可用。改为 root `cmd overlay fabricate`（OverlayManagerService 在运行）：root 脚本 `droidloom-monet-overlay` 读取 Dux 当前 `~/.cache/dms/dms-colors.json`（与 `~/.local/state/dms/dms-colors.json` 同步，按最新文件选择），生成 49 角色×light/dark=98 个 `android:color/system_<role>_light|dark` 的 XML，经 DroidLoom cell 的 nsenter/root 调 `/system/bin/cmd overlay fabricate --target android --name DroidloomMonet --file /data/local/tmp/droidloom-monet.xml` + `cmd overlay enable --user 0 com.android.shell:DroidloomMonet`；同名再注册由 OMS 更新。已安装 root `droidloom-monet-overlay.{service,path,timer}`（path 监听 `.cache/dms` 与 `.local/state/dms` 的 `dms-colors.json`；timer 120s 兜底），service `Result=success`、path/timer active。实机 `cmd overlay lookup --user 0 android android:color/system_primary_light` 由 AOSP 默认 `#ff4c5e8b` 变为 Dux 当前 `#ff91453b`（dark `#fffd9c8e`、surface light `#fffff4f2`、surface dark `#ff130d0b`），overlay dump `STATE_ENABLED`。未重启/注销 droidloom、未改布局/键盘、未截屏 QQ/用户内容；运行中的应用需重启/重新加载资源才重绘。Tonal palette 资源（`system_accent*`）暂留 AOSP 默认，若组件缺少 accent 色调再扩展。
- **边界与保留项**：QQ 9.3.95 manifest 无 ActivityEmbedding 属性/规则，系统级 ZUI 式规则仍需重编 `services.jar`（ActivityTaskManager/ActivityEmbeddingController）与 oat，主机无 AOSP/Soong 完整构建环境，未实施；目前可调分栏只覆盖自带 ActivityEmbedding 的应用（微信、Settings 等）。所有新证据与回滚说明见 `W/README.md`、`M/README.md`。

### CP222 · Y900 QQ/微信平板属性与本机真实身份 · loom9 / `b7de0c91`

- 按用户要求把参考模块的两组属性补进 Y900 DroidLoom supervisor `identity.rs`(`I = R/cp91/identity221/`):Y900 专属 `persist.sys.app.layout=tablet`、`ro.product.characteristics=tablet`、`ro.product.marketname=Lenovo Legion Y900 13`(含 `ro.product.product.marketname`),并把真实 codename 写为 `ro.product.name=y900` / `ro.product.product.name=y900`;保留原有 `ro.product.manufacturer=Lenovo`、`brand=Lenovo`、`model=TB522FU`、`ro.product.device=y900` 与 `ro.build.characteristics=tablet`。同步在 `host()` 对 Y900 tablet 设 `identity.product = "y900"`,避免 `app_properties` 回写 `droidloom_y900`。
- 板端 native cargo 1.100.1 离线 release 构建,`identity::tests` 6/6 通过;新 supervisor `374d4ad4…`,wrapper `691e725b…`,备份 `~/.local/state/y900/droidloom-identity221-backup/{supervisor.orig,wrapper.orig}`。按用户指示重启 `droidloom.service`;`getprop` 实读上述全部属性正确(包括 `persist.sys.app.layout=tablet`、`ro.product.characteristics=tablet`、`ro.product.name=y900`、`marketname=Lenovo Legion Y900 13`),fingerprint `Lenovo/y900/y900:17/CP2A.260605.016/15885347:user/release-keys`。
- 重启后同时复验 Settings 双栏:`SettingsHomepageActivity` + `Settings$NetworkDashboardActivity` 均 `isEmbedded=true`,无 `Divider color must be opaque` 崩溃(v4 jar `312db5ea…` 生效)。QQ 平板登录/微信界面由用户现场登录确认。

### CP223 · niri -9 / 键盘 -8 上板与单窗上移验收边界 · loom9 / `b7de0c91`

- **正常切换与身份**：用户已登录确认桌面正常。`R/cp91/lift217/evidence/exec-{04,05,07,08,09b,10,11,12,13,14}`：Y900 loom9 `b7de0c91` 正常双包切换，seat0 会话 `9→684→688` 同 boot；新 niri `-9`（`0808d6ec…`）、keyboard `-8`（`2d4c6097…`）、Dux `7.13`；双配置 validate 通过，guard 与认证一致，回滚已核；capabilities 含 `window_lift`、`trusted_input_layer`、`text_input_geometry`。
- **主机候选验证**：`R/cp91/popup217/evidence/run-acc8-fixed.log` 及 `R/cp91/keyboard217/key8/`：主机浏览器原生建议列表 0 像素重叠；剪贴板与拖动保焦；Esc 收候选退回字段；外点清零；隔离注册被 niri 正确拒绝（`not a trusted desktop shell process`）。不是实际密码库验证。
- **用户验收边界**：用户本次明确“第一次不动，第二次才上移”，仍不能记通过。`R/cp91/qq217/live8-now.txt`、`live9-now.txt` 仅见空窗及 `LoginActivity` 非编辑态，未覆盖实际反馈，不能据此否定用户。
- **其他**：Android 身份与 Settings 见 CP222；前台和脚本候选仍在实测，不改判级；PM3 冻结不变。
- **首轮实机验收（不改判）**：`R/cp91/field217/evidence/y900-live-b7de0c91-accept2.log`：实机 Thorium 新 profile 3×，输入顶 0→底第一次 +345→再点不累计→外点 0，634×770 自然布局不变、层与既有窗未变；实测字段下沿 429、左分离键盘顶 409.621，仍挡 19.38，不是完全通过。`R/cp91/editcontrol217/evidence/`：首次 Android 真 EditText 单点与重开各 +356，只有 tap 信号，下缘仍遮挡约 17；中缝点 0，左右仍挡字段。两类均映射前早订阅报拒后 retry 成功；-9 键盘待试。不外推真实 QQ，不写个人信息或坐标。
- **面板诊断候选（PM3）**：`R/cp91/panel223/` 诊断 KO 离线核验，完全未装未测；最新 UEFI `57b71454` 的两条补丁与 CP95 已撤版无实质增量，PM3 仍禁止再测。
- **当前状态**：CP223 对应系统仍日用 niri `-9` + 键盘 `-8`，脚本 `cc50996d` 正在实测；不改判级。
- **niri 最大化脚本首轮确认**：`R/cp91/max214/scriptfix/evidence/cp223/summary.txt`：实机 Meta+F + GTK CSD 最大化交互，普通 634、定制 500 皆回原宽，1255→634，真全屏/浮动/邻窗与清场通过；旧 `b87ce597…` 备份保留，当前脚本 `cc50996d…`，非所有 CSD 已验。
- **Thorium 无障碍入口**：用户已批准仅本用户 `form-controls` 模式并保留 WebRTC 既有 flags；用户入口 `~/.local/share/applications/thorium-browser.desktop` + `~/.config/thorium-flags.conf`，包内原件 287 files 0 altered，`org.a11y.Status` 全局仍 false，不强退旧窗口；只到入口验证，实际全字段待验。

### CP224 · 键盘 -10 部署、语音输入实测与面板 TE/DCS 边界 · loom9 / `b7de0c91`

- **键盘 -10 部署**：同 boot `b7de0c91`、niri `-9`，`972310` 已正常部署 `dux-plugin-virtualkeyboard -10`（由 `-8` 直升；包含 `-9` EditorBounds `c0882e0b…`、geometry `7ea8f6c9…` 和首帧订阅策略；不代表板端首击已通过）。55 文件 0 变化，guard root verify 通过；插件 reload 只刷新顶层 URL、嵌套 QML 未更新，重启一次 DMS 后 `qs 492595`、新 mic 可见。短空格提交 1 字符、长按 650ms 不插入且弹四向板，左移 1→0；用户亲测语音有实际输入，journal 报 `WowType QNN HTP`；不记输入文本、无麦克风原始数据，不等于 AI3 能耗/唤醒词通过。受理 `-10` 证据主机 `/home/kidult226/dux-kb-merge/{vk10_new.png,cursorpad_grid.png}`，不访问用户输入内容；`-11` 未装。
- **Android IME 主机核验**：`1963aa8c…` 签名与原开发 cert 一致、SDK37；只完成主机核验，标题栏+几何合并中，浏览器现场待验，暂不改判。
- **面板证据（PM3）**：`R/cp91/panel224/findings.md`：本板原厂为 TE 检测而非其它面板的 `0x0a`/`0x9c`；TE86、reset98 在 loom9 均未交给 Linux，DCS 读非被动信号，不能认定缺复位是根因，仍暂停所有挂起。
- **浏览器首轮（key10）**：`R/cp91/field217/evidence/y900-live-key10-b7de0c91-{3,4}.log`：使用用户 entry 的 temp-profile、3×，顶框不动，同一展开下底→中缝→底→外点抬起 348→0→348→0，原布局、另窗、Bar 与 Dock 未变；外框含 CSD 阴影导致 helper 返回 null，仍有 16.38px 被挡，首次订阅间歇 WARN，未通过；真实 QQ 与浏览器现场当时仍待验（QQ 见 CP226 用户已通过）。
- **Android 合并首轮**：`R/cp91/bounds223/host/merged/evidence-{all-unit-tests,board-restart,board-post-verify}.log`：合并用例 166 通过、0 失败、2 忽略；13:52:53 仅一次重启 droidloom.service，未退登录、未重启平板。实载 presenter `db02ad41…`、gate `71233e17…`、IME 实际 base.apk `1963aa8c…`（同证书），默认 IME、数据 inode、身份属性均不变，cell.json 仅改 `/droidloom/ime` 对应 source；回退位于 `/var/lib/droidloom/ime-updates/bounds223-db02ad415487/backup`。
- **Android EditText 首轮**：`R/cp91/editcontrol224/evidence/summary.txt` 使用真实 Android EditText 控件（非 QQ）：当前 override 399、3×、标题栏 35；设备合成触摸底部宽字段从中缝首次、收回重开均抬 375，字段下沿 408.875 < 键盘顶 409.621，两片交叠 0；中缝窄框→底→窄 0→375→0，单字符仅送到聚焦框，窗口 1272×770 无缩放，临时应用已清；首触/重开各一次 `not a trusted input layer` 后恢复，未消除竞态。`-10` 仍为当前日用；不改判级。

### CP225 · DroidLoom 标题栏 matugen/系统正文字体与返回 chip 实机验收 · loom9 / `b7de0c91`

- **候选与合并**：来源 `R/cp91/window-theme224/`(独立副本基于 `bounds223/host/tree`),candidate `droidloom-wayland` sha256 `db02ad415487d9214e716c3a751336f72f789a84e6eef132c9d502f37b41299e`;HostBounds223 合并实载 `/proc/517035/exe`=db02ad41…,wrapper `71233e17…` 已去 `FONTCONFIG_FILE`。新增 `title_theme.rs` 读取 Dux `dms-colors.json` 并用 inotify 监听热更新;返回按钮 24px 圆 chip + hover/pressed/inactive,最小宽 54;vendor `sctk-adwaita` 优先系统 `org.gnome.desktop.interface font-name`(Adwaita Sans 11)并用 `fc-match :charset` 中文回退;ColorTheme 交换 R/B 修正 Argb8888 字节序。合并树主机 166 通过、2 忽略;未在板端重跑单测。
- **实机验收**：`A = R/cp91/window-theme224/evidence/accept/`(README/pixels)。独立新建 Settings Task #22/window id27 on ws2(启动前无 Settings 任务),只截自有窗口标题栏 `(4,34) 634x35` logical(1902x105 physical);DMS dark palette `surface_container #201716 / highest #2e2322 / outline_variant #504644 / primary #fd9c8e`,实拍 header `#211918`、chip idle `(46,34,33)`、hover `(79,69,67)`、pressed `(249,153,139)`,红棕方向正确无 R/B 互换,与 `editcontrol224/evidence/before.png` header/chip 一致;标题「设置」比例中文无 tofu、非 mono。合成鼠标仅在本窗标题栏 hover→press→release 返回:Settings Task 关闭、焦点回 `com.android.droidloom.home`、window 删除。
- **watcher 只读证据与收尾**：运行中 PID 517035 fd19 inotify `wd:1 ino:44ccd`=281805 `~/.cache/dms`、`wd:2 ino:44cd1`=281809 `~/.local/state/dms`,mask `0x388`;未改用户壁纸/DMS/全局主题,真实换壁纸热切换留用户自然操作。验收后已恢复 ws1 active/focused、原用户窗 id19 focused、ws2 空、仅 Task #1 home、mouse unit inactive、临时文件清理;未重启/改设置。

### CP226 · 用户确认 QQ 已通过 · loom9 / `b7de0c91`

- **用户亲验**：用户明确“QQ 已经通过”，按已通过记录，不再要求用户重复验收。不附会具体像素、模式、画面或运行版本等测量值；Android EditText 数据见 CP224，单独保留。
- **范围**：仅确认用户验收结论，不改判整体 UX4；浏览器完整可见与首帧仍在验收（浏览器复测和首帧在做，不改判级）。同日键盘已推进至 `-13` 日用实装，见下条；`-14` 尚未装。
- **日用实装**：同 boot 用户会话 688，键盘 `-12→-13` 包 `029c193f…`，WowType NPU `0.7.18.npu1-1`（lib `b307e90c…`）与 `dux-handwriting 0.1.0-1`，`Qkk` 55/110/18 均 0 改动，guard rc0；旧版见板端缓存 `vk194-{8,9,10,13}`、`~/.local/state/y900-keyboard-rollback/`，fcitx5 保留用户设置并重启一次，maps inode 相符。证据主机 `/home/kidult226/dux-kb-merge/{k12-release-summary.txt,isotest-result4.log,k13/}`：隔离公开 WAV NPU 六组通过（流式、取消、敏感拒绝、无 surrounding 仅结束提交、手改不删、换焦不串）；实机手写单横识别、提交、短按空格、长按左拖、全屏右移和安全区内“完成”命中并回原焦点已验，Node 225、QML 122、helper 60、lint 通过。
- **边界**：当前 `-13` 贴底空格上拖有 niri 48px overview 手势抢夺，独立临时 hot zone 实证能消除且已退，不等于已永久修复，`-14` 尚未装。
- **独立注记（身份会话）**：另经用户明确同意，于 14:55:32 正常重启一次 DroidLoom（不是输入服务第二次部署，勿与 13:52:53 混为同次）。证据 `R/cp91/identity-official225/{README.md,evidence/deploy-audit.log}`：supervisor `d7ec0b19…` / wrapper `8c378798…`；实际官方 `LENOVO`/`Lenovo`/`TB522FU`、`product.name=TB522FU_PRC`、`device=TB522FU`、官方显示名，tablet 兼容字段分开；cell.json 未改，执行后 supervisor exec 为 Android init；presenter `/proc/627382/exe` `db02ad41…`、已装 IME base.apk `1963aa8c…` 与默认 `HostInputMethod` 保持，`0c6e93a3…` 仅原包。另录 WowType 构建留存 `/home/kidult226/Y900/private/wowtype-npu-release/`。

### CP227 · 独占边缘手势三包上线 · loom9 / `b7de0c91`

- **需求**：Dux 触摸手势/屏幕边缘拟设 `0..48`、默认 12 逻辑像素；`0` 关闭；未绑定边正常；已绑定边/角从落指优先；底部连续概览算绑定。
- **边界（上线前记录，已由三包上线替代）**：弃用键盘 `SetDockEdgeZones` 绕过用户手势方案；`-14` frame 包当时仅候选，尚未部署，不写成新功能已可用。后续结果另补。
- **k14 候选**：仅构好为下次联测候选，未安装；板端 `~/.cache/y900-daily/frame111.UV1D696p/vk194-14/` 包 `c628eb87…`，主机 `/home/kidult226/dux-kb-merge/k14-pkg/`，源包 `3da3ca93…`（清理 symlink）+ 配方 `1c595c3f…`。
- **-13 浏览器首轮通过**：证据 `R/cp91/field217/evidence/y900-live-key13-browser-accept-5{.log,-summary.json}`。实机 Thorium temp-profile 3×，真实两半键盘顶 y476，8 阶段合成触摸全过：底框下沿 774→476（抬 298），同一展开期底→中缝→底→外点为 298→0→298→0，顶框与真实浏览器地址栏 0；两半全框重叠均 0、来源 `helper-rect`，原布局 634×770、既有窗、Bar/Dock 不变，外点清零。三次首次展开仍有 `not a trusted input layer`，随后恢复；首帧仍待验。
- **面板读路径边界（仅主机离线）**：`R/cp91/panel227/{findings.md,verify.log}` 显示诊断读路径不对称：bonded sync 下 DSI1 读仅 prepare DSI1，但 `SET_MAXIMUM_RETURN_PACKET_SIZE` 和读包均会对 DSI0+1 写 trigger 寄存器；panel 当前根本没有调用 read，现有证据不能说明是 CP216 黑屏原因；禁止挂起或读命令试板，PM3 仍阻塞。
- **主机验收（非板端现状）**：`R/cp91/edge227/dux-evidence/unit-edge.log` 27/27、logic 与 lint 通过，旧 niri 不写未知键；`R/cp91/edge227/isolated-ui/acceptance-final.json` 与 `runs/final10/evidence/` 显示真实 Dux 在私有 headless 下旧无字段 JSON 首启补默认 12，保留左右移动列和 OSD/连续；拖 24→Home 关闭→重置 12→拖 36，关闭重开和重启均保留 36，真实 KDL 一致。`R/cp91/edge227/proof/evidence/summary.json`：headless niri 合成触摸+真实 `wl_touch` 29/29、16 份 KDL 验证，覆盖 3× 和旋转、绑定边角优先、Dock/窗口拖柄/全屏/键盘/多指、热改、取消后恢复和 End 恰一次；距底 39 逻辑 px 时宽 12 归键盘、宽 48 归手势。仅主机验收，不是板端现状；预修版 7.14 包 `3576d3d8` 作废，不纳入上线。
- **三包单事务上线（用户授权）**：证据 `R/cp91/edge227/{evidence/board-01…board-17*,evidence-board-package-verify.log,dux-evidence/board-verify-final.log,ops/release227.sha-versions}`。已在 Y900 `b7de0c91` 经用户授权三包单事务部署：niri `-10` 包 `9ba439b7…`、ELF `93000794…`，Dux 7.14 包 `6e20fc65…`、ELF `2f89504a…`，键盘 `-14` 包 `c628eb87…`；`Qkk` 17/35/60 均 0 改动，guard、双 validate、认证摘要均通过。受控回退位于 `/var/lib/tb522fu/boot-loom9/desktop/edge227-deploy/{rollback,config-before}` 及 `edge227-inputs/`。有序 `droidloomctl stop` 一次→会话 688 注销一次、同 boot greeter 1368，用户已现场确认重登后双半屏正常，可以继续；不外推深睡或键盘实机通过。
- **重登实载与迁移**：`R/cp91/edge227/evidence/board-18…20*`：同 boot `b7de0c91` 重登、会话 1371，实际进程 niri `679542`（`edge227`/ELF `93000794…`）、DMS `679632`（ELF `2f89504a…`）；JSON/KDL 自动迁移 12，保留左右移动列和连续底边/提示；DroidLoom 自启，0 失败单元，键盘已加载。安卓与边缘通过结果见下。
- **键盘 `-14` 浏览器专项通过（仅本项）**：`R/cp91/field217/evidence/y900-live-key14-browser-accept-2{.log,-summary.json}`：Thorium 临时 profile、3×，8/8 严格通过；三次展开首次订阅无 WARN/retry，Dux 子进程 `679749` 映射库 inode `559247` 与安装一致。底框自然 y720 h54→视觉 y436 h54（抬 284），同一展开期 284→0→284→0，中缝/顶框/真实地址栏 0，两半全框重叠 0，Bar/Dock 与自然布局不变，已清场。严格区分此前 `-13` 与本轮 `-14`；仅浏览器本项完成，不外推各应用；安卓与边缘通过结果见下。
- **Android 严格 PASS（仅自建零权限 EditText，非 QQ）**：证据 `R/cp91/editcontrol227/evidence/{summary.txt,observe.txt,A1-result.json,A2-result.json}`。同会话仅 `org.droidloom.editcontrol` v3/227，无 QQ、用户应用或私有内容；399 dpi、3×、标题栏 35、1272×770 测试窗。底框横跨两片，首击与手工收起后同框第二击都抬 294，无累加；稳定后字段下沿 489.875 < 键盘顶 490.684，两片零遮挡，来源 `geometry-rect`；两次首次订阅均无未授权警告和重试；收起后焦点保留、归零。已恢复原窗口记忆尺寸 634×735 并卸载清场。与浏览器合计，首次订阅整改在两个目标通过；边缘与空格见下，不推及 QQ 或其它应用。
- **板端边缘手势四项通过（用户无需重复操作）**：证据 `R/cp91/edge227/proof/device/evidence-cp227-device.log`。实际 `-10` 三件套，3× 压在真实全屏 Wayland 事件窗上，UInput 合成触控：12 px 宽，距底 6 上划 18，概览 begin→update→end 恰一次、短划回落、下层未收到 down/up/motion/cancel（不穿透）；`touch_frame` 仅退出汇总总数 6，非分阶段实测，原日志保留；距底 39、中心、未绑定距顶 5 三次各收到一次正常 down/up、无概览。测试前后 SHA 不变，临时文件/窗口/虚拟输入清理。面向用户入口：系统设置→触摸手势→屏幕边缘→边缘触摸热区（0–48 逻辑 px，0 关闭保留绑定，默认 12，在 3× 是 36 物理像素，改后下一笔生效，不改触发距离；仅已绑定边角与底部连续概览独占）；设置页拖动/重启保留是主机真实 Dux 隔离测试，板端保持 12。不外推真人长稳或其它未验；空格见下。
- **贴底空格专项 PASS（收官）**：证据 `R/cp91/space227/{SUMMARY.txt,y900-live-key14-space-cursor-1.log,y900-live-key14-space-cursor-2.log}`。同 boot `b7de0c91`、会话 1371、3×，隔离 Thorium textarea + 合成触控；距底实际 36.232 逻辑 px（不是旧样本的 39），长按 500 ms 不插空格，两次上拖都未触发概览；第一轮多步上拖先走就地移动光标路径 19→0，再进入光标板（保留该项观察）；第二轮一步越过触发线打开光标板后点 ↑ 实际光标 19→14、长度 19、焦点未丢，完成收回光标板，外点收起键盘，已清场。CP227 边缘与 CP226 空格误开概览专项可关闭；UX4 其它实指长稳/逐帧等仍按原判据。

### CP228 · PM3：双路写命令与面板供电 · loom9 / `b7de0c91`

- `cp91/bonded228/evidence/{verify.log,parser-sleep215.json}`：同步写由 DSI1 触发两路，日用代码只等 DSI1。分路观察补丁正反应用、两个 AArch64 对象及解析正反例通过，未链接或装载。CP216 旧日志没有带序号的记录，不能补推 DSI0 完成、面板接收或实屏输出；不向面板发读命令。
- `cp91/rails228/{verify.log,live/,fix/}`：清醒时 VDDIO、VCI、TVDD 各有一个使用引用。VCI 的 L13B 是 regulator.23，父引用在 dummy 下。日用树把 BOB1 写成 `vdd-l13-l14-supply`，PM8550 驱动查找 `vdd-l2-l13-l14-supply`。独立修正仅改这一属性名，原 phandle 不动；DTB `c8bfbb8a…`。CP216 没有断链期间的电压或引用记录，不能倒推实际掉电。

### CP229 · PM3：共享 PHY 与 DTB 交接 · loom9 / `b7de0c91`

- `cp91/phy229/board_live_l3i_229.log`：仅 SSH 读取静态树、名称、链接和计数。L3I 的 regulator.3 父引用也挂 dummy；两路 DSI PHY 都指向 `0xbf`，另有 `adad000.phy-vdda-0p9`，合计 use/open=2/3，不能据此指定哪两路正在用。后者是**后主摄** CSI2 PHY，见 `cp91/rear-capture/dts/rear-capture.dtso:100–150`。S1D、BOB1 当时也各有 3 个使用引用。不能以 dummy 证明物理父轨已关。
- `cp91/phy229/{manifest.json,verify.log}`：原厂给出 L3I 消费者与电压、未给父 phandle；同板 `front-camera/boarddt/sm8750-lenovo-y900-regulators.dtsi:388–397` 指向 S1D。仅据此单列 `vdd-l3-supply` 候选 `b6f11a09…`，不和 CP228 合并。两件各自正反构建、日用 GPU/SoundWire 及五份相机 overlay 回放通过；不是启动验证。
- `cp91/handoff229/{verify.py,findings.json,verify.log}`：实际 `y900_acm_merge_fdt` 配 CP177 脱敏内存树，基线 / VCI / PHY 合并后 135615 / 135618 / 135631 B，64 个保留区及中断不变；容量不足、截断、额外属性、错父和无关内存变化均拒绝。原日用 `f79b0a99…` 内嵌 DTB 133588 B 后紧接 `mem` 参数，不能原位多写 3 或 16 B。若采用，须重建嵌入对象并重链内核。未生成或写入启动镜像，未改日用树、模块或供电，无需回撤。
- **决定**：先拆出单一面板保电策略，不改 PHY、供电树、MSM 或触控。后续若单验电源模型，需同时核对后主摄、音频及相关父引用的取得和释放。G2 保持停止；没有独立实屏与首触证据不得升档。

### CP230 · 面板保电第二版 · 仅主机离线

- 目标为 `b7de0c91` 日用的 loom9，不改启动镜像或供电树。第一版因失败退场可能重复释放、准备失败后仍可能发命令而停用。`R/cp91/panel230b/` 源码 `95687fb6…`、ARM64 模块 `3122b328…`，仅无复位脚 BOE 且加载时指定 `keep_panel_on=1` 生效。
- `evidence/verify-full.log` 153 项通过：逐路逆序释放，失败后不再扣减未知引用；准备失败阻止发命令，恢复 `0x29` 失败保留原错，不重发；重入及退出顺序含异常路径。`evidence/modinfo-candidate.txt` 匹配 `7.3.0-tb522fu-loom9`，49 个未定义符号均在日用符号表。这是驱动回调及故障注入，不是物理上下电或实屏验证。

### CP231 · 单次面板包与撤回 · 仅主机私有命名空间

- `R/cp91/paneltrial231/{MANIFEST.json,selftest.log}`：正式包 `94b002d8…` 内仅含 CP230 第二版面板、临时策略、基线摘要和交接脚本，未携带或替换 MSM。12 项通过，含取消、首启不可重放、挂载后冲突撤回、已加载时拒绝及日用七项配置不变。旧 `rehearsal-v1/` 仅预演，禁止上板。
- 未上板、未启用、未触发关屏或挂起。PM3 仍阻塞。需要独立回程及同时观察双半屏与首触的条件，先验清醒显示链；触控恢复仍会重刷固件，日志不能代替实屏。

### CP232 · 中转站与跨协议拖放 · 仅板端隔离测试

- `R/cp91/shelf232/it232/evidence/{final,recheck-1ddad0f}/`：私有 HOME、总线、sway、niri 和 DMS，只有 renderD128，GTK4 合成数据。`9dac0c34` 搜索收起后仍过滤且 432 字节 PNG 被存为 1388 字节十进制文本。`1ddad0f4` 在 ARM64 Dux 7.15 复验：搜索命中后恢复四行、重开空词；PNG 80×48 原样入库（源与导出 SHA `08ba9d2e…`），解码与缩略图通过。标题拖动、位置还原、文本拖入拖出、文件拖入并置顶、复制与粘贴均通过。未读取用户剪贴板。
- 隔离环境默认策略下置顶跨 DMS 重启保留。**日用 `clearAtStartup=true` 不适用此结论**：7.15 的启动路径直接删除整个历史桶，不能照此启用。中转站、独立 X11 拖放桥均未部署。设备侧 DroidLoom 已有选择同步与分享不等于任意应用间长按拖放。待部署版见 CP234。

### CP233 · 触摸热区主色预览与控制中心编辑 · 日用 7.15

- `R/cp91/release233/{pkg,ops,evidence}/`：7.14 加 `edge-preview.patch`（`c0550584…`）、`cc-touch.patch`（`611c210f…`）。定向 Node 105/105、`make lint-qml` 两入口、ARM64 原生 `makepkg` 通过，五个 QML 文件已核对内嵌副本。`libdux-qt-base.so` 是运行时加载，makepkg 的非直接链接提示不删依赖。
- 同 boot `b7de0c91` 会话 1371，仅更新 `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.15`（包 `b7eb63d8…`、ELF `ba547fbb…`），重启用户 DMS 一次，niri `-10` PID 679542 未变。`pacman -Qkk` 35 文件 0 改动，认证/greeter 摘要、guard、`niri validate`、进程与安装文件一致性通过。7.14 回退件在平板 `/var/lib/tb522fu/boot-loom9/desktop/edge227-deploy/candidate/`，SHA `6e20fc65…`。不重启设备、不注销、不改启动与电源。
- `R/cp91/preview-proof233/runs/final-*/evidence/probe.json`：主机隔离 98 项全过，含无绑定、单独连续底边、独立对角、全边、宽为 0、关页、松开约 0.7 秒消退和不拦下层。板端实测见 `release233/evidence/{touch.log,edge-widths.json,edge*.png}`。3× 前台同一次合成触摸拖动，左右与连续底边在 14、24、48、0、13 档实测宽 42、72、144、0、39 物理像素，未绑定顶边为 0。`grim` 3840×2559 取帧底部有 1 行偏移；左侧窗口外框本已为主色，同色处无差分。主色 30% 叠加，按住不退，松手、加减、方向键、重置、透过预览点关闭均实测。最初记录 14，正式拖动前现场变为 13，测后 JSON/KDL 与最新基线逐字节相同，未还原旧值。
- `R/cp91/cc233/evidence/`：同柄两指曾因 Qt 取消后合成鼠标而重新提交；修订后四个 Qt 触摸套件 29/29（含鼠标、出界、两种抬指顺序、下一次输入），`logic/qt/lock` 通过。板端通过 IPC 打开控制中心，实际合成触摸点编辑与「正在运行的应用」，两种抬指顺序均保持 4×1，单指拖出手柄至 5×1，仅该项变化，完成后关闭并重开仍为 5×1，再拖回 4×1，全部布局与开始前一致。见 `release233/evidence/cc-*.png`、`restored.log`。随后检测到独立布局变化，停止前台操作；未写回旧布局。已清理板上临时截图、输入脚本、构包目录，保留候选/回退包。实机合成触摸，不代替真人多指长稳。
- **用户实指验收：通过，已关闭。** 用户确认控制中心用触摸调整部件大小已修好。无需再操作或复测；此结论不涉及另一个顶栏排列编辑器。

### CP234 · 中转站日用候选与 X11 拖放首轮 · loom9 / `b7de0c91`，未安装

- `R/cp91/release233/evidence/restored.log`：日用 Dux 7.15，启动清理开、100 条、单条 50 MiB；未安装中转站，系统桥 0.8.3-1。只在私有 HOME、总线和嵌套显示中用合成数据，未操作真实剪贴板或切换日用会话。
- `R/cp91/pinned234/`：7.15 仅叠加 `3e0cc246` 的启动清理改动。新 7.16 包 `43f99f3f…`、ELF `11dcaec1…`，与回退包 `b7eb63d8…` 的 14 个非元数据文件相比，只改 `/usr/bin/dms`。主机 `TestClearHistoryInternal_PreservesPinnedAtStartup` 通过。回退 7.15 时须注意旧启动路径会连置顶一起清除，不能把退包说成能恢复历史。
- `R/cp91/shelfpkg234/licensed/verify.log`：`70c40ebc` 包 `a9e932fb…`，系统插件目录 `transferShelf`，9 个运行文件均与 `9b9ab64f` 相同，仅补入许可证。`makepkg.log` 有一次 fakeroot 报错，包内容、归属、权限和哈希见核对记录。同 ID 的用户插件优先；不覆盖用户副本。
- **阻断反例**：`R/cp91/dnd-fixture232/arm-final/run1/`，板端私有 niri `-10` 与 `satellite234/` 的 `f185962` systemd ELF `8e3411ed…`。Wayland→X11 文本、URI、PNG、分块 PNG 和取消 5 项通过。反向 4 项目标收到正确字节（分块 PNG 16,845,533 B），取消无数据，但 5 项源端均没有 GTK 结束回执。`satellite.log:203–205,1100–1103` 只证明桥已结束；`probe.json` 仍为失败。不能只验数据抵达或装包成功，须验证同一源端可继续拖。

### CP235 · 系统唤醒：回退时点与双路命令取证 · 主机离线

- `R/cp91/panelguard235/{MANIFEST.json,selftest.log}`：替代 CP231 的单次包，载荷 `a80f5bb4…`、清单 `73da5077…`、面板仍为 `3122b328…`，不带 MSM。`ExecStartPre` 在首个有效启动中先摘除持久配置并同步，`ExecStartPost` 仅消费本次启动、同一服务调用、同一路径和清单的临时凭据。15 项通过，包括前序失败、重入、错身份、已加载拒绝、绑定失败撤回与日用七项不变。若尚未运行到 Pre 就断电，持久配置仍在，下次有效启动才会消费。
- `R/cp91/bonded235/evidence/verify.log`：精确区分同次启动的多命令初始化和仅一次 `0x29` 的重开窗口，按序号关联双路 DMA。只编两个 ARM64 对象；补丁正反应用及解析正反例通过。同长度其它命令不算，CP216 历史日志缺记录，不能补推面板收到命令。追踪由早期 `y900.trace` 参数控制，**未加入上述面板包**。
- PM3 保持阻塞。没有上板、切换电源、启用追踪或重试挂起。下一步只在具备独立回程、实屏观察和单次启动条件时先验清醒显示；不是直接重跑 `devices`。

### CP236 · 中转站分项复验与 SoCCP 来源核对 · 未部署

- `R/cp91/shelf234/evidence/final-9b9ab64/`：loom9 `b7de0c91`、Dux 7.15、niri `-10`，插件 `9b9ab64f` 仅映射在私有 `/etc/xdg/quickshell/dms-plugins/transferShelf`，无同名用户副本。`00-settings-zh.png` 与 `17-after-drag-in-image.png` 确认设置、侧栏、缩略图实际出图。搜索收起后恢复、单行粘贴和仅复制、文本双向、文件置顶与图片拖入通过，80×48 PNG 导出仍为 432 B、SHA `8553a1c9…`。左右折叠柄在 1280 逻辑宽、边缘热区 0/13/48 下左沿分别为 0/1250、14/1236、49/1201，关闭手势、未绑两侧与各单侧未绑亦验。七组虚拟指针居中展开通过，**不是实指**。见 `verification.json` 与 `cleanup_receipt.txt`。
- `R/cp91/pinned234/evidence/sandbox/result.json`：另在 ARM64 私有会话加载 7.16 `11dcaec1…`，保持启动清理开启，首次进程 114 与套接字退出后新进程 154 只保留 id=2 的合成置顶原文，普通 id=1 不再可取。主机 clipboard 定向 58 例通过。没有读取或搬迁日用内容，私有目录已清理。与上项为两个独立场景，不算三件整链。
- `R/cp91/dnd-fixture232/host-sim/runs/`：X11 源在 `f185962` 上未收到终态，换 GTK 控件仍可复现；进程存活，主循环仍有心跳。不以桥的 finished 或目标哈希代替源的 `drag_end`。新桥须同一源成功两次、取消不传数据、再成功，另验双向大图分块。文件及图片拖入后从最新普通项猜置顶对象也需修正。
- `R/cp91/sleep213/{slot-digests.log,host-source.sha256,firmware-source.log,slot-match.log}`：回查 `d1cde49f`，本机提取的 SoCCP 和四份 DSP 元数据全部匹配 `modem_b`，与 `modem_a` 均不同；当时 Linux 安装的四份 DSP 元数据也匹配 B。纠正“未核来源”，不证明 SoCCP 已装、PAS 已接管或进入 D3。实屏受阻期间仅离线准备；不动 0220、SS3、挂起屏蔽和启动链。

### CP237 · 唤醒前置与中转站分项核对 · 主机离线

- **显示路径**：`R/cp91/edge227/niri/src/backend/tty.rs:2993–3010` 关闭时清 CRTC，开启时由下一帧激活。`R/cp91/panel230b/candidate/panel-novatek-nt36536.c:293–315` 的保电重开只发一次 `0x29`，不重发 PPS。日常只关背光、交接会话或输出一帧黑色均不走这一整条路径。即便清醒重开成功，也没有覆盖内核暂停时的原子状态保存、重置和恢复。
- **单次包**：`R/cp91/receipt235/selftest_r2.log` 74 项通过。候选实载看面板 GNU build ID `d934e927…` 和 `keep_panel_on=Y`，不是文件 SHA `3122b328…`；日用为 `8e725791…`，MSM 保持 `48456390…`。分别判实载、磁盘和 systemd 缓存。若仅缓存残留 `51`，能识别实际加载的版本，但不放行；回退还要比对日用和候选两次不同的前序启动 ID。没有启用单次包或重载服务。
- **SoCCP**：`R/cp91/soccp-dt236/{verify.log,findings.json}`。日用 `loom9.img`（`f79b0a99…`）内嵌基线 `148c38df…` 133588 字节；诊断版 `e802add6…` 134498 字节。真实合并函数在冷、热内存样本和不足一字节的反例均符合预期，保留 `0220`、原 TCSR、SCM、GPU 和 SoundWire 中断。内嵌位置紧跟其它数据，不能原址扩写。`R/cp91/soccp-fw237/out/{inspect_boot,verify_firmware}.log`：本板 `modem_b` 同源固件的哈希段和两个 LOAD 段都在整包内，不需 `.bXX`；非重定位，最高内存末端 `0x9ecc76fa`。现行 PAS 模块在换根后加载，日用 DT 与驱动还不匹配此处理器；不证明已安装、鉴权或进入 D3。
- **折叠把手**：`R/cp91/shelftouch234/evidence/test4.log`。原生 niri `wl_touch` 定向 3/3：在 3840×2560、3×、左右绑定 0/13/48、未绑定和关闭共 10 个侧别中，把手中心各收到一次按下和抬起。非零绑定边界恰好触发一次系统滑动，旧 48 贴边布局会吞掉把手中心。只验证矩形输入区投递，ARM64 界面展开另见 CP236，不是实指验收。
- **回退件**：`R/cp91/shelf-release237/run.log` 94 项通过，三项阻断中的原桥签名已由 `signature/run.log` 18 项核实。用 Arch Linux ARM 发行公钥离线验原包 `0.8.3-1`，改一字节返回 `BADSIG`；不代表自编候选获发行签名。旧桥 `f185962` 的源端结束和 `70c40ebc` 的置顶身份仍阻断。未安装中转站，退回 Dux 7.15 不会恢复已清除的数据。

### CP238 · 中转站置顶修复、X11 桥阻断与复位/按键口径 · 主机离线

- **Dux 7.17 置顶修复（仅准备，未安装）**：`R/cp91/pinned238/REPORT.txt`：提交 `1b2408cd…`（父 `3e0cc246`），包 `0f8027fb…`、ELF `93c5a54f…`；私有显式 `clearAtStartup` 下确实保留置顶并删除普通项。板端私有 bwrap 回归（私有 HOME/DBus/headless，合成数据）通过；日用仍为 7.15 / niri `-10`，未安装，7.15 回退不恢复已清除数据。
- **插件 670848c0 七场景通过**：`R/cp91/shelf-pin238/{preflight.json,run-console.txt}`、`evidence/r1-fixed-670848c/`：7 场景均过，含 S3b、重复文件/PNG、同名异路径、PNG URI、满额 2 测试不误报、并发复制和普通 PNG 导出。插件 `670848c0` 包 `998653ed…`，9 个运行文件逐个 SHA 通过；树散列差异来自 `LC_COLLATE`。`R/cp91/shelf-release238/prepared.json` 仅 DMS+插件两件（`PARTIAL_2_OF_3`），satellite 未交，不放行旧桥或 `7f75a2b7`。
- **X11 桥仍阻断**：旧 `f185962` 未结束；`7f75a2b7` 有协议错误；修订中间版 `4d809694` 在 `R/cp91/dnd-fixture232/host-final/observe-20261217-185037/runs/counterexample-observe/evidence/{host-sim-run.log,x11-observer.log:3457–3465,satellite.log:329}`：第三笔已发取消但第四笔未到源，DND 虚影仍映射且有输入区。待同源成功→取消不传数据→再成功、双向 INCR 和三件 ARM64 私有联验，后续桥定版另开 CP239。
- **PM3 仅主机边界**：G2 A/B 仅主机离线、`R/cp91/awake238/selftest.log` 43 项含历史 CP216 拒绝、`R/cp91/soccp-users238/findings.json` 无 Linux 消费者；未准入挂起或切档，保持停测与 `0220`。
- **强制关机与复位口径**：Lenovo 官方 TB522FU 指南（<https://iknow.lenovo.com.cn/detail/440350> 第 10 页）称实体电源+音量下同时长按 8 秒以上是强制关机，不保证重启，也不要求现在试。CP216 是 `systemctl reboot`；`R/cp91/sleep214/boot-diff.txt:19–23` 为 `PS_HOLD`，`HARD_RESET` 是类型或后续 PON；本版没有可证独立看门狗，CP213 pmsg 没找回，旧启动 journal 不能当作 pmsg。
- **按键与唤醒口径**：`R/cp91/field190/lid/tb522fu-power:218–255,316–327` 是 swayidle `timeout 20 ... resume`，明确为再次活动，不是 `after-resume` 或 logind 系统唤醒（见 swaywm/swayidle/master `swayidle.1.scd:41–57`）；`R/cp91/field199/vol205` 的 power press/release 及实体音量上组合仅解锁时截图，与强制关机不同。`K/drivers/input/misc/pm8941-pwrkey.c:174–185` 可补发，spawn 无原始物理身份、时间；不得增大 0.35 s 吞键，须证实本轮来源并配对，快速下一按及非电源键唤醒不能吞。不把唤醒、截图或深睡判通过。

### CP239 · 主机离线合并交接：显示/触控、PM3 诊断与 UX15 三包 · 主机离线

- **显示/触控口径**：`K/drivers/gpu/drm/drm_panel.c:258–275` 为 enable→背光→follower `panel_enabled`；`R/cp91/panel230b/candidate/panel-novatek-nt36536.c:293–315` 在 `0x29` 返回成功后再走到 follower，`R/cp91/touch/src/nt36536.c:2106–2137,2242–2282` 先排队、`msleep(500)` 后才重刷。`R/cp91/sleep215/g2-devices-aa683e33-20261217-1014/round/kernel.log:49–87,108–138` 下载耗时 `217241 us`；不据此称首帧、首触或共片已证。原厂面板 GPIO98 / 触控 161 不申请。`K/drivers/gpu/drm/msm/dsi/phy/dsi_phy_7nm.c:1242–1257` 已有与 `ad98aa1f1119` 等同的首启 `0xc0`；CP216 主路 `0xc0`、副路 `pll_off`，勿重复补。`K/drivers/usb/dwc3/dwc3-qcom.c:346–369` 固定 peripheral 的 HS-PHY not in L2 是告警、不是错误返回，不消音。
- **PM3 离线诊断**：`R/cp91/wake-irq238/evidence/` off/on 与 ARM64 对象通过，仅能与阶段补丁共同 `apply --check`，未实测。`R/cp91/smp-replay239/out/` 的 0569 回放 29/29；旧父/ready 计数 4445/4443 无协商实证。`R/cp91/soccp-pas238/r5/` 42 个实际函数切片 ASan 通过；未发布/旧高/早到不能撤票，不许解锁 `0220`，尚未实测。均未准入挂起/切档。
- **UX15 三包与整链**：`R/cp91/shelf-release239/final-manifest.json`（`480d6ce7…`）三包已核，日用未安装。`R/cp91/dnd-fixture232/arm239/`（761a8b44，ELF `f8cc338e…`、包 `b861985c…`）私有 ARM64 12/12，含双向 INCR、同源成功×2→取消→再成功；旧虚影另有夹具持有因素。`R/cp91/join238/cp239-run2/evidence/` 同 boot `b7de0c91` 7.17 + `670848c` + `761a8b4`：首拖 Copy 后松手取消、历史空，反向未跑；此时不放行，单组件≠整链。SSC、PAS 可达性及更新桥接后续另发增量，不猜。

### CP241 · 双机日用实装与 Files 拖出修复 · 主机准备 + Y900 实机（boot `b7de0c91-3933-4630-baac-ae2129b9f77e`）

- **本机回执**：host（`972310`）已装 Dux `2.1.0.r635.g1b2408cd-1`（ELF `ddac8a67…`）、Transfer Shelf `cc21c5e`（`e2c924e8…`）和 Dux Files `2.1.0.r129.g9a33346-1`；`xwayland-satellite-git 0.8.3.r30.g41674b2-1` 包已装，旧运行进程因活跃 X11 客户端未强切，下次自然 niri/Xwayland 重启生效。主机 `/tmp` 已满，后续构建用 `/home` 下临时目录。
- **Y900 四件实装**（`R/cp91/live241/`，板端私有暂存 `live241.Qx6xbe/`）：
  - Dux `dux-shell-touch 2.1.0.r6171.g9f7d6510-7.17`，`/usr/bin/dms` SHA `93c5a54f…b969`，`dms.service` active `903172`。
  - Dux Files `dux-files-touch 2.1.0.r268.g66500d40-1`（`59881099…`，ELF `fabda34c…`），`dfiles` PID `910330/910343`，运行版本 `2.1.0-130-g66500d40`；初装 9a333462 时发现鼠标拖出被 StateLayer 抢占，已修（见下）并覆盖安装，回退包 r267 留在板端暂存。
  - 桥 `xwayland-satellite 0.8.3.r30.g41674b2-1`（`c0867d4d…`，ELF `96c650e2…`），niri 按需重启后实载 `906186`，Xwayland 新 PID `906187`；未启用 user service、无双套监听。
  - 插件 `dux-plugin-transfer-shelf 1.0.0.r8.gcc21c5e-1`（`e2c924e8…`，源码 `cc21c5e`），9 个运行文件与源码逐字节一致；DMS 日志 `Plugin loaded`/`Daemon plugin loaded`，默认 bar `rightWidgets` 在 clipboard 后插入且保留原部件，`plugin_settings` 仅新增 `transferShelf.enabled=true`。
- **配置/数据边界**：`clsettings.json` 停 DMS 前 `clearAtStartup=true`，短时置 false 等 `Clipboard manager initialized successfully` 后立即恢复，最终字节与备份一致；历史记录未导出、未读取，原有条目保留。测试仅用私有合成文件 `cp241-drag-test.txt`，测试条目和文件均已清理；未保留含用户剪贴板内容的截图。
- **Files 拖出修复（durable）**：真实命中落在 `FileItemSurface` 的 `StateLayer` MouseArea；鼠标/虚拟指针在 Qt Wayland 归为 TouchPad，`acceptedDevices: PointerDevice.Mouse` 的 DragHandler 收不到按压，只加 grabPermissions 也无效。修复为 `acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad` 且 `grabPermissions: CanTakeOverFromAnything | ApprovesTakeOverByAnything`（`dux-qml-common` `3932bf3db0f4…`，`dux-files` `66500d404e26…`）；`dux-qml-common` 的 `touchDragHandler` 未改。`quickshell/tests/run-qml.py shell` 23/23 PASS（含 `touch-files` 长按 500ms→移动>12px、`touch-cancel`、`touch-menu`、`touch-mixed`、`interactions`）；构建包更新到 r268，`usr/bin/dfiles` 内含新 QML 字节。
- **Y900 实机验收（前台，3× 逻辑坐标）**：
  - 顶栏中转站图标点击可打开/关闭，无 QML TypeError/ReferenceError/Binding loop；关闭态右侧常驻呼出柄可见，侧滑或点击可打开。
  - 修复后 Files：真实鼠标拖出 `cp241-drag-test.txt` → 悬停右侧呼出柄 160ms spring-open → 落入卡片 → `dms ipc` 状态 open=true，`dms clipboard search cp241-drag-test` 收录 `text/uri-list`（`[[ file cp241-drag-test.txt ]]`，104 B）。
  - 触摸路径：板端 UInput 虚拟触摸屏（物理触控空闲校验通过）按住行 650ms 静止/微动 <12px → 移动>12px 触发 touch DragHandler → 到达呼出柄 `open=true` → 落入卡片生成新条目 id 20；鼠标与触摸两条路径均实机通过。测试后条目 `dms clipboard delete 20` 搜索归零，测试目录删除，测试 Files 窗口关闭。
  - **后续补验(cc21c5e 当前实装)**:中转站内文本(21B)与 PNG(300B)条目长按拖出至外部 Qt DropArea 已实机通过:鼠标/触摸分别覆盖,目标含 Wayland 与 X11(Qt xcb, 新桥 41674b2),收到完整文本/image/uri-list/pngBytes(CopyAction);测试条目 21/22 已删除,证据 `live241/verify/shelf-out/RESULTS.txt`。仍未验:外部 X11 客户端->中转站的实机双向;插件第二轮 d038696/UI/边距/边缘手势优先级待用户指示覆盖;host 桥运行进程待自然重启。
- **证据/回退**：`R/cp91/live241/{baseline*.log,pre-state.log,upload.log,switch-*.log,final-verify*.log,backup/}`、`live241/verify/{live-screen.png,bar-mid.png,drag-open*.png,touch-hold*.png,touch-drop.png}`、`R/cp91/files242/{out/,log/,PKGBUILD}`、`R/cp91/files-drag241/evidence/candidate-result.json`。回退：旧 Dux 7.15 `b7eb63d8…`、旧 Files r267/r265、旧桥 `e9f11f8f…` 在板端暂存，插件 `pacman -R dux-plugin-transfer-shelf` + 恢复备份配置；Dux 7.15 回退会按旧实现清历史，需先评估。

### CP240 · 整链前置与 SSC/SoCCP 主机离线增量 · 主机离线

- **SSC 跨线程取消与订阅边界（已交付离线补丁）**：`R/cp91/ssc-power239/r2/{libssc-sensor-open-bound.patch,proxy-ssc-lifecycle.patch}`；libssc 使用任务上下文 cancel source，取消后的 open 不再发 enable；light/accel 首样本与 proximity ACK 语义分开，pending 重复 Claim 排队并在首样本/失败/Release/消失时统一完成/报错。`r2-libssc-tests.log` 9/9（含 precancel/threadcancel/successcancel/timeout）、ASan 相关通过；proxy 9 项 + 三路 driver 各 7 项 PASS；旧代理基线在重复 pending 失败。**边界**：仍为离线 mock，未部署到日用；`tb522fu-ambient` 3 秒超时 fail-closed 后不会把旧正 lux 当新样本，但超时客户端不会发 ReleaseLight，服务端会保留其 pending/claim 到采样/消失/后续事件。真实 suspend 期间 SSC/ADSP 是否停流没有数据；freezer 与 `devices` 回调失败均不等于完整 suspend，PM3 保持停测。
- **不启动 SoCCP 的只读入向位核查（离线结论 + 板端只读一次）**：日用 loom9 无现成受限接口可读 `19:617`：`qcom_smem` 固定 item 603，`qcom_stats/soccp` 固定 19:607 且本机样本为空；纯用户态无通用 SMEM getter；`qcom_smem_get(19,617)` 在 GLOBAL_HEAP 的 item_count=512 会直接 `-EINVAL`，GLOBAL_PART 需 smem_info.num_items>617 才能继续，私有分区未分配 `-ENOENT`、非法 `-EINVAL`。候选只读模块 `R/cp91/soccp-read240/src/tb522fu_soccp_inbound.ko`（SHA `082df11b…`，vermagic loom9，12040 B）仅固定读取 host19/item617 并解码唯一 `slave-kernel` bits；`soccp-read240/verify.log` 全部检查通过（含 ASan、边界与稳定性）。板端按授权做了一次只读加载（`R/cp91/soccp-read240/board-read.log`，boot `b7de0c91`，模块 SHA 核对一致，debugfs mounted，`insmod`/`rmmod` rc=0 且已确认卸载）：首次读取 `status=-2 format=unchecked slave_kernel=unchecked bit1=unknown bit2=unknown`，第二次读取 `status=-11`（one-shot latch 正常）。`-2` 即 `-ENOENT`：SMEM 可达且未被 `-EINVAL` 的 item_count 门挡住，但当前启动的 host19/全局分区中 19:617 未分配/不存在，因而没有已发布 inbound bits 可读；不能就此证明其他分区/早期启动不存在该 item。**边界**：未改 DT/驱动/固件/睡眠策略，仍保持 0220 与停测；即便读到 bits 也不能证明 PAS/D3/交接/可启动。
- **日用与休眠前置口径**：CP241 四件实装与鼠标/触摸拖入验收见上；仍不进行系统挂起或 DCS 读探测。`0220` 未解锁，SoCCP/SSC 离线件只作候选，不在真板挂起前当准入证据。

### CP242 · 触摸 DnD ghost、双指菜单与拖柄层级 · Y900 实机（boot `b7de0c91`）

- **最终实装**：niri `niri-dux-touch 26.04.r3226.g7cc02b16-11`（包 `7b0a223a…`，`/usr/bin/niri` `31437ce5…`）、Dux Files `2.1.0.r271.g07ee5770-1`（包 `466797c3…`，ELF `1fb367c4…`，提交 `07ee5770ca` + 子模块 `6e5b8e235a`）、Transfer Shelf `1.0.0.r10.g7034e6e-1`（包 `219e7322…`）。用户 22:00 注销重登后 niri PID `940752` 运行新二进制；DMS/dfiles 均新版本，`clearAtStartup=true` 且历史为空。
- **根因与修复**：
  1. niri：触摸把 `pointer_visibility` 置 Disabled，旧路径只在 `render_pointer()` 且指针可见时绘制 `dnd_icon`；patch 在 touch DnD 时按 `layout.dnd_position_within_output` 绘制图标并覆盖输出/截图/screencast；同时加入 Top/Overlay 层边缘输入优先补丁。用户重登后确认拖柄正常可呼出。
  2. Dux Files：旧 `onPressedChanged` 在长按释放且未达拖动阈值时调用 `openTouchMenu()`，导致手势冲突；新提交移除长按菜单，长按只进 `touchSelection`/arm drag，背景/pane 长按也不弹菜单；选中后 `PinchHandler` 双指轻点/双击任意位置呼出选中项菜单。QML `logic+shell` 26/26 PASS（含 touch-files/touch-menu/touch-gestures/touch-background/touch-mixed）；ARM64 包已安装并重启 dfiles。
- **Y900 实机验收（UInput 虚拟触摸，物理触点空闲校验）**：
  - 长按 1.0s 释放：行保持选中、无右键菜单（`cp242/verify/hold-release.png`）。
  - 选中后双指轻点 Files 空白区：`Hold Menus` 成功弹出（`cp242/verify/twofinger.png`）。
  - 触摸长按拖拽：原生 ghost 随手指显示（`grim -c` 截图 `cp242/verify/ghost2-mid-crop.png`；早先无 ghost 的截图是 `grim` 未加 `-c`）；`externalDrag=true` → 右边缘 `open=true` peek/展开 → 落卡入库，`count=1`；测试条目已删除、窗口/中转站关闭，当前 `count=0, windows=0`。
- **边界/未验**：外部 X11 客户端→shelf 的实机双向未重跑；shelf 条目→外部目标在 r10 下未重测（cc21c5e 下六项已过）；host niri 工作树 patch 待主线另合。
- **证据/回退**：`R/cp91/files244/{out/,PKGBUILD,log/}`、`R/cp91/cp242/{verify/,log/}`、`R/cp91/cp242-deploy/{pkgs/,rollback/,backup/}`。回退包：niri `-10`（`9ba439b7…`）、Files r268（`59881099…`）、插件 `cc21c5e`（`e2c924e8…`）。

### CP243 · Dux Files 慢速触摸拖拽、单文件选择栏与中文界面 · Y900 实机

- **实装**：Dux Files `dux-files-touch 2.1.0.r272.g0df148cf-1`（包 SHA `89a9ecc0…`，ELF `e3186235…`；提交 `0df148cf5f` + 子模块 `f113c6c095`，`Qkk` 42/42）；`~/.config/dfiles/ui-settings.json` 的 `language` 由 `""` 设为 `zh_CN`（备份 `R/cp91/cp242-deploy/backup/ui-settings-before-cp243.json`）。niri `-11`、插件 `r10.g7034e6e` 未变。
- **修复**：`FileItemSurface` armed 起拖阈值 `touchDragLimit 12 -> 3 logical px`（低于 Flickable 阈值），并在 touchDragHandler/touchTap `onCanceled` 清手势；`FilesTopbar` 新增 `touchSelection`，`selectionShown = selectionCount > 1 || (touchSelection && selectionCount > 0)`，`MainWindow` 传入；`zh_CN.json` 填满 689/689 应用词条和 156/156 DCommon 词条；QML `logic shell` 26/26 PASS。
- **Y900 实机**：长按后以 3 logical px / 25ms 慢速小步移动，原生 drag 正常启动、ghost 跟随、中转站边缘 peek 显示（`R/cp91/cp243/verify/slow3-mid.png`），拖到边缘落卡成功；长按单文件释放后顶部显示 `已选择 1 项 · 2.7 MB` + 复制/剪切/删除（`selection-single.png`），无右键菜单；中文界面列头/路径/底部计数/文件夹类型均中文（`chinese-ui.png`）；测试条目已删除，当前历史 `0`、shelf 关闭、`language=zh_CN`。
- **英文根因**：此前经 SSH 重启 dfiles 未带 `LANG`，且 Dux Files `language` 配置为空，`Qt.locale()` 退化为 POSIX；DMS 进程本身有 `LANG=zh_CN.UTF-8`。现显式配置 `language=zh_CN` 并重启，不依赖进程环境。


### CP244 · 真实 s2idle/RTC 唤醒与 panel230b 保电修复 · Y900 实机

- **持久化修复**：将 `panel230b` 保电模块 `panel-novatek-nt36536.ko`（sha256 `3122b32856afb5f81cf03b205c626f68376a924d54dfaa369704e85ba9135fb9`，build-id `d934e9273591d6bd1c0827fbd029542a14820149`）安装到 `/usr/lib/modules/7.3.0-tb522fu-loom9/updates/panel-novatek-nt36536.ko`，并写入 `/etc/modprobe.d/tb522fu-panel-retained.conf` 的 `options panel_novatek_nt36536 keep_panel_on=1`。boot `dac695b6` 冷启动实载 `keep_panel_on=Y`，`modinfo -n` 指向 `updates/`，无 trial 标记，日用 7 个 drop-in 完整。
- **单次 trial 验收（boot `b40006c3`）**：G2 `pm_test=devices` 首轮因 QCA Bluetooth 初始化中 `qca_suspend -110` 中止（非面板问题）；等待 `hci0` setup 后两轮完整 5.607/5.636s 成功（`success` +1/失败步骤全 0、boot 不变、恢复全过；G2 仍缺人工首触窗口，正式 observation receipt 未生成）。`pm_test=platform` 6.57s 成功。真实 `freeze`（RTC 6s、`pm_async=1`）成功：内核 `Timekeeping suspended for 6.539s`、`pm_wakeup_irq=251 pm8xxx_rtc_alarm`、boot 不变、success+1；display PPS 保持 1、panel_enabled+1、双路 DSI 恢复、触控固件 resume、背光 538 前后保持。期间一次真实轮因充电电池 `battery_wakeup_count` 更新竞态 EBUSY，充电对齐后等待 150ms 重新读取 wake 计数即解决。
- **持久化 boot 验收（boot `dac695b6`）**：等待 `hci0` 完成后真实 `freeze`（`pm_async=1`、RTC 6s）`status=returned`、boot 不变、`pm_wakeup_irq=251`、`success=1/fail=1`（唯一失败为首轮 QCA BT 初始化 -110），背光 497 前后保持、`DISPLAY_LINK pps` 保持 1、`panel_enabled` +1、双路 DSI start +1、触控恢复；恢复后 `pm_test=none`、`pm_async=1`、`pm_debug_messages=0`、alarm 清空、QoS 默认。
- **自动登录**：`R/cp91/sleep216/greeter_login.py` 经 root uinput 虚拟键盘输入密码+Enter，成功从 greetd 进入 `kidult226` 的 niri 桌面（seat 用户会话 17、niri PID 1935、DMS active），无需用户代操作。
- **边界/回退**：五项目标（sleep/suspend/hibernate/hybrid-sleep/suspend-then-hibernate）仍 masked；G6 长循环/整夜耗电/用户实屏首触未做；未验证 deep/SS3/SoCCP PAS。回退：删除 `/usr/lib/modules/7.3.0-tb522fu-loom9/updates/panel-novatek-nt36536.ko` 与 `/etc/modprobe.d/tb522fu-panel-retained.conf`，执行 `depmod -a 7.3.0-tb522fu-loom9` 后重启回 stock 模块。证据位于 `R/cp91/sleep216/`、`R/cp91/panelguard235/`。

### CP245 · G6 电池 RTC 短稳 20 轮、亮/息屏耗电探测 · Y900 无外接电源 · boot `dac695b6`

- **条件**：实际 `usb_online=0`、`battery=Discharging`、容量 99–100%、21°C；WiFi SSH `192.168.1.216`；桌面为 `kidult226` 用户 niri 会话（PID 1935、DMS active、DroidLoom 后台 active）；`panel_novatek_nt36536 keep_panel_on=Y`。
- **亮屏耗电（60×1Hz）**：DPMS On、背光 497、load ~0.4；mean `561.6 mA`（552–580）、`4.505 V`、mean `2530.3 mW`；`charge_counter` 在 100% 附近保持 12,700,000 µAh（满电量化），temp 21°C。
- **息屏耗电（60×1Hz，niri power-off-monitors + 背光 0）**：DPMS Off/backlight 0 实测生效；全 60 样本 mean `293.0 mA`/`1321.5 mW`，剔除前 6 个切换瞬态后 54 样本 mean `287.8 mA`/`1298.1 mW`（4.510 V，282–301 mA）；比亮屏少约 `268 mA / 1.21 W`；结束时恢复 DPMS On/backlight 497。`charge_counter` 阶梯变化 -20,000 µAh（满电附近计量粗）。
- **G6 电池 RTC 短稳**：自定义脚本 `R/sleep216/g6_battery.py`（不要求 USB online/greeter；正常用户桌面 + DroidLoom 后台；每轮 RTC 5s、`pm_async=1`、`pm_test=none`；`wakeup_count` 握手与 state 写入分离）。
  - 诊断：首轮曾因 QCA BT 初始化中 `qca_suspend -110` 中止；一次批处理在第 3 轮因 `alarmtimer.1.auto platform_pm_suspend -16`（DroidLoom Android `system_server` 持有 `clockid 8/9` alarm timerfd，2 秒内到期）中止；另一次在第 4 轮因 `wakeup_count` 握手写入 `EINVAL`（读到的计数已变化）中止——均非面板/挂起恢复失败。
  - 修正：arm RTC 前读取 `/proc/timer_list` 的 `alarmtimer_fired`，≤3 秒到期则等待其过期；唤醒后增加 4 秒网络/后台稳定窗口；`wakeup_count` 写入单独重试（最多 20 次），只有 state 写入才算 suspend 请求；批次期间主机不 SSH 轮询（避免 WiFi wake 干扰）。
  - **最终 20/20 通过**：`started 16:59:00Z`→`finished 17:04:13Z`（约 5m14s）；20 轮 `boot_id_unchanged=true`、`pm_wakeup_irq=251`、`pm_success_delta=+1`、`pm_fail_delta=0`、所有 `failed_*` 增量 0、`boottime_delta 4.692–6.828s (avg 6.545s)`、`handshake_retries=0`、6 次 alarmtimer 自动等待；`niri_pid_after=1935`，每轮 `DPMS On/backlight 497`；批次前后 `DISPLAY_LINK pps` 保持 1、`panel_enabled 14→34`、DSI start id0/id1 `14→34`；电池 `charge_counter 12,610,000→12,555,000 µAh`（55mAh）、99%、21°C、始终 Discharging。`wifi_ping_gateway` ICMP 返回 false，但主机 WiFi SSH 在批次前后均正常。
- **结束状态**：boot `dac695b6`、`pm_stats success=28/fail=2`（最终 20 轮无新增失败）、alarm 空、`pm_test=none`、`pm_async=1`、`pm_debug_messages=0`、QoS 默认、屏幕 On/497、niri PID 1935、DMS active、USB offline。临时测试条目/脚本已在私有目录；未清用户数据。
- **未覆盖**：G6 的接线供电、实体侧键/开盖、10 分钟/1 小时/整夜长稳与两轮 8 小时电池验收未做；`deep/SS3/SoCCP PAS` 未做；亮/息屏耗电基于 `current_now` 连续采样（`charge_counter` 满电附近仅阶梯更新），睡眠平均电流未单独计量。

### CP246 · 整夜耗电诊断、电池健康/预计时间修复与自动亮度状态持久化 · Y900 · boot `ffcc7d70`
- **整夜状态(08:22)**:上一夜 boot `dac695b6` 从 01:05 到 08:22 保持 `DPMS On`、背光 621、电池 `Discharging 99%→57%`、charge_counter `12,544,000→7,341,000µAh`(约 713mA/3.0W 平均)、uptime 8h22、`pm_stats=28/2`、`wakeup_count=12632`。DMS 当前 `acMonitorTimeout=0`、`batteryMonitorTimeout=0`、`batteryPostLockMonitorTimeout=0`，因此屏幕不会自动熄灭；`acLockTimeout=600`/`batteryLockTimeout=300` 仅锁屏。
- **整夜日志/热点**:top CPU 时间(自 boot)为 `tb522fu-iio-sensor-proxy` 10m50s、`tb522fu-ambient` 10m36s、`dms` 9m04s、`niri` 7m00s、`QQ MSF` 6m45s、`composer3` 3m38s、`surfaceflinger` 3m21s、`dbus-broker` 3m08s、`system_server` 1m57s；wakeup sources 高计数为 `eventpoll` 4004/1871、`[timerfd]` 1166/651/54、`qcom-battmgr-bat` 849；日志中无 dms/niri 错误，`healthd` 每分钟电池日志、`sing-box` 有代理错误、`droidloom-monet-overlay` 每小时一次。亮屏实测 561.6mA/2.53W(背光497)，息屏(DPMS Off+背光0)稳态 287.8mA/1.30W；主要优化是开启电池/AC屏保与锁后灭屏、降低背光、暂停/限制后台 DroidLoom(QQ/WeChat)与传感器轮询。
- **电池页修复**:`qcom_battmgr.ko`(hash `01bd94ab...`)在 SM8550 属性集中新增 `ENERGY_FULL_DESIGN/ENERGY_FULL/ENERGY_NOW`，并由 `charge_* × voltage_now` 计算 µWh、由 `current_now × voltage_now` 计算 `POWER_NOW`(只读，不改充电/旁路逻辑)；源码/候选在 `R/cp91/battmgr245/`。更新 `/var/lib/tb522fu/trial.1b3g6dYL/qcom_battmgr.ko`、`SHA256SUMS` 及 `daily.conf`/`60-battery-daily.conf` 摘要为 `58e4084c...`(保留 hardlink)。另加 `/etc/systemd/system/upower.service.d/10-wait-battery-ready.conf` 等 `voltage_now`/`energy_full_design` 就绪后再启动 upowerd。重启后 UPower 自带 `energy 30.3243Wh`、`energy-full 50.0117Wh`、`energy-full-design 51.0159Wh`、`capacity 98.0315%`、`energy-rate 0.6508W`、`time to full 30.3h`，日志无 `assuming 10V`；DMS 的预计时间与电池健康字段输入已恢复。
- **自动亮度持久化**:`R/cp91/ambient246/tb522fu-ambient`(源同 `bar123/ambient`，测试 37/37 PASS)：`DEFAULTS.enabled` 改为 False；`latch_path()` 默认改用 `~/.local/state/tb522fu-ambient/manual.json`，`cmd_run/shadow` 使用持久路径，`shadow.manual_latched` 读 `engine.paused`。部署后当前状态 `paused:true`、持久文件 0600、/run 旧锁不存在；重启 boot `ffcc7d70` 后 `tb522fu-ambient status` 仍 `paused:true`，背光 `t0=1903,t5=1903`，服务 active；`tb522fu-ambient.service` 仍在图形会话启动但默认/已暂停时不改亮度。
- **挂起路径边界**:`XF86PowerOff`→`tb522fu-media-key power`→`tb522fu-power toggle` 只做锁定+背光/面板息屏(不是 suspend)；systemd sleep/suspend/hibernate/hybrid-sleep/suspend-then-hibernate 五目标仍 masked。已确认的真实 suspend 是 CP245 的 20/20 电池 RTC `freeze`(`PM: suspend entry (s2idle)`、RTC IRQ251、boot 不变、显示/触控恢复)；从电源键/logind 菜单进入 suspend 的路径尚未启用/测试。

### CP247 · 启用 suspend、长时 s2idle/电源键/耗电与 DroidLoom 墓碑/PPD Performance 90°C 热控 · Y900 · boot `ffcc7d70`
时间:2026-12-18 08:54-09:24 HKT。
- **系统 suspend 已启用**:只解除 `sleep.target`/`suspend.target` mask(`LoadState=loaded`);`hibernate`/`hybrid-sleep`/`suspend-then-hibernate` 仍 masked。新增 `/etc/systemd/system/systemd-suspend.service.d/10-s2idle.conf` 在每次 suspend 前写 `/sys/power/mem_sleep=s2idle`;系统默认 `[deep]` 的旧 9 秒返回路径不用于日用。
- **电源键唤醒实测**:用户实体按电源键,08:54:44 进入 s2idle -> 08:55:45 退出(约 61 秒,RTC 原定 08:58 未到期);日志 `tb522fu-power: Backlight: 1282`,屏幕 DPMS On。不是 SSH/RTC 唤醒。之后长时 RTC 唤醒时屏幕因 DMS lock/panelBlanked 保持黑,虚拟键盘输入密码可正常亮屏解锁(backlight 1282/DPMS On)。
- **Android alarmtimer 根因**:DroidLoom cell 运行时,Android `system_server` 的 clockid 9 timerfd 会写入内核 alarmtimer/RTC,把 6 分钟 s2idle 提前打断(08:58:06->08:59:29 仅 83 秒;实读 `it_value=168s` 等 15-193s)。DroidLoom `android/framework/0012-droidloom-host-wake-alarms.patch` 在 `ro.droidloom.chassis=tablet` 时故意允许所有 Android wakeup alarm;因此无 Android 的严格长测需临时 `droidloomctl stop`(用户 DBus/`XDG_RUNTIME_DIR` 下;`start` 约 6 秒恢复 Android ready,Linux 会话不受影响)。长期解耦方案是 Android image+supervisor 增加独立 `host_wake_alarms=alarm_clocks` 属性,保留 tablet 身份;未实施。
- **长时 s2idle 验收**:
  * 09:06:16->09:12:11 = **355 秒(5m55s)**,DroidLoom stopped,boot 不变,`pm_success/fail=4/0`,RTC 唤醒;WiFi 7 秒重连;虚拟键盘解锁后屏幕正常亮。
  * 09:15:41->09:21:40 = **359 秒(5m59s)**,电池供电 `usb=0`,DroidLoom stopped,boot 不变,`pm=5/0`,RTC 唤醒;`charge_counter 8,490,000 -> 8,465,000 µAh`(总降 25 mAh,含唤醒后约 25 秒),约合 suspend 窗口 230-250 mA / 0.95-1.0 W;当前锁屏息屏电流约 264 mA。`keep_panel_on=1` 保电面板与 s2idle 不下电是主要耗电来源。
  * 唤醒后 NetworkManager 在 PrepareForSleep 主动 deauth WiFi,恢复后约 **7 秒**自动重连(5 秒自动激活延迟+关联/DHCP);真正 s2idle 期间 CPU 停,SSH 不可能在睡眠中应答。要持续 SSH 只能不 suspend(仅锁屏/DPMS+背光关),或改用远端唤醒设计。
- **DroidLoom 开发者/墓碑预置(专用 subagent 完成)**:
  * Android user 0 Settings DB 已写 `development_settings_enabled=1`、`cached_apps_freezer=enabled`;备份/复核在板端 `/home/kidult226/.local/state/droidloom-tombstone-20261218/`(含 `settings-global.after.txt`、`settings_global.xml.after`、`manifest.txt`、`use_freezer.txt` 等;回滚用 `adb shell settings delete global ...`)。
  * 实际 App Freezer 仍不可用:`use_freezer=false, Apps frozen: 0`, logcat `Freezer disabled: Unable to read freezer info: Invalid argument`。根因是 DroidLoom cell PID namespace 内 Android 传 namespace pid,binder.c `binder_ioctl_get_freezer_info`/BINDER_FREEZE(约 5755/5911/5931 行)拿 `proc->pid`(init ns 全局 pid)直接比较。候选最小修复:`task_tgid_nr_ns(proc->tsk, task_active_pid_ns(current))`;需内核重编后生效。
- **PPD 0.30-8 Performance 90°C 热控**:
  * 在平板板端用 makepkg 构建 `power-profiles-daemon-0.30-8-aarch64.pkg.tar.xz`,完整 meson 测试 **257/257 PASS**(含新增 `test_y900_performance_hotspot_90`),安装后日志:`Y900 thermal: 47 SoC zones, 70 C balanced / 90 C performance targets, GPU ceiling 1100000000 Hz`。
  * `0007-y900-performance-thermal.patch`:Balanced 70°C 阶梯不变;Performance 新增独立 90°C 阶梯(0/71/75/79/82/84/86°C -> CPU 100/92/82/70/57/42/1%,GPU 1.1/1.1/1.1/0.9/0.734/0.607/0.607 GHz),Performance 低温仍为 `performance` governor + 无 CPU 上限;旧 PPD 二进制备份 `/home/kidult226/.local/state/ppd-perf90/power-profiles-daemon.before`。
  * DMS 设置(备份后修改并重启 DMS 生效):`batteryAutoPowerSaver=true`(16% 低电自动 power-saver)、`acProfileName="2"`(插电 Performance)、`batteryProfileName="1"`(电池 Balanced);`lowerDisplayRefreshRateOnBattery` 保持 false(保留 120Hz)。实测插电 `ppd=performance`、CPU governor=performance、max 3.533/4.090 GHz;拔电后 DMS 自动切 `balanced`(max 1.996/2.438 GHz)。
- **自动亮度/事件驱动**:
  * `tb522fu-ambient` 默认 `enabled=false`;暂停/手动锁持久化到 `~/.local/state/tb522fu-ambient/manual.json`(重启后 `paused:true`、亮度稳定);`check_manual` 1 秒轮询改为 `poll(POLLPRI)` 监听 `actual_brightness` + GLib idle(内核 `sysfs_notify` 支持);板端服务 active、当前 paused。
  * 其他常驻脚本审计:`watch-gallery` 用 inotifywait,`niri-rotate` 用 monitor-sensor 流,`sidekeys` GLib fd,`lock-idle` 用 `tb522fu-power watch`,`y900-lid-accept` 用 journal 订阅;`iio-sensor-proxy` 为编译 daemon(约 0.6% CPU)。
- **内核/内存优化结论**:`CONFIG_ZRAM`/`CONFIG_ZSWAP`/`CONFIG_UCLAMP_TASK` 均未编译;THP `[always]`,无 swap;14.6GiB 内存当前可用约 8.8GiB,无压力。Zram/UCLAMP/TEO及 binder freezer 修复需重编内核;已确认 `torvalds/linux` 最新可达 HEAD `d0d7679...`,本地 loom9 为 7.3 浅基线+146 个未提交补丁;按用户要求若重编必须从最新 upstream pull+rebase,本轮未重编。
- **结束状态**:boot `ffcc7d70`,usb=1 Charging 70%,屏幕 On/1282、解锁,DroidLoom running(host_pid 56517),DMS/niri/ambient active,ambient paused,Ppd=performance(AC),sleep/suspend loaded,hibernate 三目标 masked。

### CP248 · Linux 7.4-rc7 loom10 重编与内存/调度验收 · Y900 实机（boot `6002a3df-c1c9-4e29-ab21-b7088af27d57`）

- **构建/部署**:GitHub Actions run `50220091082` 成功(59m51s),新内核 `7.4.0-rc7-tb522fu-loom10`;修复合并冲突(audioreach `audioreach_gpr_dest_domain`、`adreno_is_a830` 重复、a6xx/a7xx/a8xx catalog 结构、`a6xx_gmu` `cx_link`、`adreno_is_x285_family`、`camss-csiphy` 重复 `msm_csiphy_subdev_init`);启用 `CONFIG_RUST=y`/`CONFIG_ANDROID_BINDER_IPC_RUST=y`/`CONFIG_PROC_CHILDREN=y`/`CONFIG_UCLAMP_TASK=y`/`CONFIG_ZRAM=y(LZ4)`/`CONFIG_LRU_GEN=y`+`LRU_GEN_ENABLED=y`;裁剪无关大驱动(CI 仍约 60m)。`Image` sha256 `c2c45f7b…`、`loom10.img` sha256 `3cdd8f43…`;`boot_b` 写入并直接回读校验;`loom9.img`(`f79b0a99…`)保留于 `/var/lib/tb522fu/boot-loom10/`;`select-kernel.loom10` 修复 root mount 检查并改用当前 `/usr/local/lib/y900-handoff/guard verify`。
- **ZRAM/MGLRU/THP**:`/dev/zram0` 4G LZ4、swap 优先级 100,`zram-swap.service` enabled/active;`/etc/sysctl.d/90-y900-zram.conf`:`vm.swappiness=120`、`vm.page-cluster=0`、`vm.min_free_kbytes=65536`;MGLRU 运行时 `/sys/kernel/mm/lru_gen/enabled=0x0003`;THP 运行时从 `always` 切到 `madvise`(未持久化,重启回 always,可 `echo always` 回退)。
- **DroidLoom/墓碑**:DroidLoom 保持无内存上限(`MemoryHigh/Max=infinity`,MemoryCurrent 约 5.3GiB);`cached_apps_freezer=enabled` 且 Android `dumpsys activity` `use_freezer=true`(Rust binder PID namespace freezer 修复生效);DroidLoom active/running,Android adb 在线。关键模块 `panel_novatek_nt36536`、`nt36536_ts`、`qcom_battmgr`、`msm`、`gpucc_sm8750`、`snd_q6apm`、`snd_soc_aw88461` 已加载;背光 1117、电池 90%、无关键 dmesg 报错。
- **suspend/热控快速回归**:单次 6s RTC s2idle(DroidLoom 停止、直接 `freeze`)成功:`PM: suspend entry (s2idle)` 13:03:59 → exit 13:04:00,boot_id 不变,`niri`/DPMS On/backlight 1117/触控 resume 均正常;随后 DroidLoom 已 `start`,adb 在线,`use_freezer=true`。热区读取最高约 45.5°C,PPD `performance` 正常;长循环/电池耗电未重做。
- **未解决/边界**:`tb522fu-npu-ready@kidult226.service` 失败:激活包装器仅支持 `7.3.0-tb522fu-loom9`,一次性 `tb522fu-cdsp-enable.ko` 绑定 loom9 vermagic,需基于 7.4 重建后才能支持 NPU;未绕过。THP 为运行时值;回退内核用 `/var/lib/tb522fu/boot-loom10/select-kernel loom9 install --desktop-boot <boot_id>:<sid>`(先停 DroidLoom、卸 SD 卡),或保留的 `loom9.img`。

### CP249 · NPU 激活兼容 loom10 并纳入每次内核更新 · Y900 实机（boot `978911ec-a6d3-4502-9e0a-ec234942d248`）

- **绕过版本门**:`tb522fu-npu-ready@kidult226.service` 失败是旧脚本/模块写死 `7.3.0-tb522fu-loom9`,不是硬件/固件问题。新 `y900/npu` 模块 `tb522fu-cdsp-enable.c` 去掉硬编码 release 检查(保留 vermagic ABI + `lenovo,y900` DT/固件/DT 节点校验);`activate` 改为按 `uname -r` 后缀自动分发 `activate.<tag>`;`activate.template`/`install-npu-bundle.sh` 为任意新 release 生成 `/var/lib/tb522fu/npu-<tag>` 与 `activate.<tag>`(模块哈希 pin、fw 20/20、`/usr/local/lib/y900-npu/INSTALLED.sha256` 更新)。
- **内核更新集成**:`y900/build-kernel.sh` 每次构建自动 `make M=y900/npu modules`,把 `tb522fu-cdsp-enable.ko` 安装进 `modules.tar.gz` 的 `extra/` 与 artifact,并产出 `.note`/`cdsp-session.sh`/`fw.sha256`/`activate`/`activate.template`/`install-npu-bundle.sh`;`prepare-boot-loom10.sh` 在写 `boot_b` 前强制调用 `install-npu-bundle.sh` 安装同 release 的 NPU bundle。源码提交 `319e33a2…` 到 `y900/loom10`,CI run `50230582773` 验证新流程(构建进行中)。
- **验收**:loom10 模块 vermagic `7.4.0-rc7-tb522fu-loom10 SMP preempt mod_unload aarch64`,与 `qcom_q6v5_pas.ko` 一致;无 `cleanup_module`,未定义符号全部在 ABI 中;`activate verify`/`check` 通过;`tb522fu-npu-ready@kidult226` active,`/dev/fastrpc-cdsp` 660 root:root + ACL `kidult226:rw`;`y900-npu run` 实测 `PASS (2 rounds, non-secure cdsp / nsp1000 unsigned PD)`;重启(boot `978911ec`)后服务自动激活,无 failed units,DroidLoom `use_freezer=true`、ZRAM 保持。
- **回退/边界**:旧 `/var/lib/tb522fu/npu-loom9`、`activate.loom9` 保留;新 bundle 安装保留 `.prev`;内核回退仍用 `loom9.img`/`select-kernel`;NPU 激活仍是一次性、重启撤销,不改持久 DT;THP `madvise` 为运行时值,重启已恢复 `always`。
