# Y900 / TB522FU · 日用验收

- [待办与解冻条件](TODO.md) · [能力矩阵](硬件能力矩阵.md) · [检查点](CHECKPOINT.md) · [待机方案](整机待机与唤醒.md) · [键盘方案](虚拟键盘.md) · [图库](图库.md) · [来源和历史](findings.md)

## 当前状态（CP249）

- 日用：niri `-11`（已重登生效，exe `31437ce5…`）、Dux `7.17`、Dux Files `r272.g0df148cf`（提交 `0df148cf5f`，QML 子模块 `f113c6c095`，UI `language=zh_CN`）、桥 `0.8.3.r30.g41674b25`、Transfer Shelf 插件 `r10.g7034e6e`（`externalDrag` peek、拖柄贴边、`dragBegin/dragEnd`）、键盘 `-14`；UX14 控制中心部件触摸调大小已实指确认关闭。
- **触摸拖拽/中转站/中文已验收（boot `b7de0c91`）**：niri 触摸 DnD 原生 ghost 跟随手指（`grim -c` 实拍验证）；Dux Files 长按只选择、不弹菜单；选中后双指轻点/双击空白区呼出选中项右键菜单；慢速 3px 小步长按拖拽正常启动原生 drag/ghost/边缘 peek→展开→落卡通过；长按单文件顶部显示“已选择 1 项 · 2.7 MB”复制/剪切/删除栏；中文界面 689/689 + 156/156 词条实机生效。QML `logic+shell` 26/26 PASS；测试条目/窗口已清理，当前历史 `0`、窗口 `0`、shelf 关闭。`clearAtStartup=true`。
- 遗留边界：外部 X11 客户端→shelf 实机双向未重跑；shelf 条目→外部目标在插件 r10 下未重测（cc21c5e 下六项已过）；host niri patch 待主线另合。
- **CP245 G6 电池短稳/耗电**：实屏已确认后拔电，WiFi SSH 下 20/20 轮电池 RTC 真实 freeze 通过（平均 6.545s、IRQ251、无新增失败、显示 PPS 不变/背光 497、niri PID 1935）；亮屏 561.6mA/2530mW、息屏 287.8mA/1298mW（60s 采样）；G6 接线/实体侧键/开盖/10min/1h/整夜及 deep/SS3 未做。详见 CHECKPOINT CP245。
- **CP246 整夜耗电诊断/电池健康/自动亮度持久化**：整夜 01:05→08:22 亮屏，电池 99%→57%，平均约 713mA/3.0W；DMS `acMonitorTimeout=0`、`batteryMonitorTimeout=0`、`batteryPostLockMonitorTimeout=0`，屏幕从未自动熄灭。修复电池页：`qcom_battmgr.ko` 增加 SM8550 只读 `ENERGY_FULL_DESIGN/FULL/NOW` 与派生 `POWER_NOW`，更新 `trial.1b3g6dYL` SHA256SUMS/drop-in digest；新增 `upower.service.d/10-wait-battery-ready.conf` 等驱动就绪；重启后 UPower `energy 30.3Wh / full 50.0Wh / design 51.0Wh / capacity 98.03% / time to full 30.3h`。自动亮度改为默认关闭且 paused latch 持久化到 `~/.local/state/tb522fu-ambient/manual.json`，重启后仍 `paused:true`、背光 1903 稳定。（CP247 已启用 sleep/suspend 并完成电源键唤醒与长时 s2idle。）boot `ffcc7d70`，详见 CP246。
- **CP247 suspend/DroidLoom/PPD 热控**：启用 `sleep/suspend`（hibernate 三目标仍 masked）并加 `systemd-suspend` `s2idle` drop-in；用户实体电源键 08:54:44→08:55:45 唤醒实测成功（`Backlight: 1282`）。Android `system_server` clockid 9 alarmtimer 会提前唤醒（83s）/阻止 6min suspend，停 DroidLoom 后验证 355s（5m55s）与电池供电 359s（5m59s）完整 s2idle，charge 降 25mAh（约 230-250mA，含唤醒后 25s）；WiFi NM sleep deauth 后 7s 重连，真正 suspend 中 SSH 不可用。DroidLoom 预置 `development_settings_enabled=1`/`cached_apps_freezer=enabled`（备份 `~/.local/state/droidloom-tombstone-20261218/`），但 binder freezer 因 PID namespace `proc->pid` 不匹配 `use_freezer=false`；alarm 过滤受 `chassis=tablet` 限制；均需后续内核/Android 镜像改动。PPD 0.30-8 已板端构建安装，257/257 测试通过，新增 Performance 90°C 热阶梯（70°C balanced 不变）；DMS `batteryAutoPowerSaver=true`/`acProfileName=2`/`batteryProfileName=1`，插电实测 performance（3.533/4.090GHz），拔电自动 balanced。ambient 改 `poll(POLLPRI)` 事件驱动并保持 paused 持久化。内核 ZRAM/ZSWAP/UCLAMP 未编译，需按最新 upstream+rebase 重编（未做）。
- **CP248 loom10 内核与内存/调度**：GitHub Actions `50220091082` 成功；`7.4.0-rc7-tb522fu-loom10` 已写入 `boot_b` 并启动（boot `6002a3df`），`loom9.img` 保留回退。Rust binder PID-ns freezer 修复使 Android `use_freezer=true`、`cached_apps_freezer=enabled`；MGLRU `0x0003`，UCLAMP/ZRAM(LZ4) 编译启用；`zram0` 4G swap（prio 100）+ sysctl `swappiness=120/page-cluster=0/min_free_kbytes=65536` 已持久化；DroidLoom 保持 `MemoryHigh/Max=infinity`；THP 运行时切 `madvise`（重启回 always）。单次 6s RTC s2idle 回归通过（boot 不变，面板/触控/背光恢复，DroidLoom 已重启）；热区约 45.5°C、PPD performance。**NPU 服务因激活模块仅支持 loom9 仍失败**，需按 7.4 重建；详见 CP248。
- **CP249 NPU 已随 loom10 内核更新并激活**：去掉 `tb522fu-cdsp-enable` 的写死 release 门禁（保留 vermagic/DT/固件校验），`activate` 按 `uname -r` 后缀自动分发 `activate.<tag>`；`y900/npu` 源与 `install-npu-bundle.sh` 已加入内核树，`build-kernel.sh` 每次构建自动编出 `tb522fu-cdsp-enable.ko` 并打入 `modules.tar.gz`/artifact，`prepare-boot-loom10.sh` 写 boot_b 前强制安装同 release bundle。loom10 实测 `y900-npu run` 两轮 `PASS`，`tb522fu-npu-ready@kidult226` active，重启后自动激活；旧 `npu-loom9`/`activate.loom9` 保留。源码提交 `319e33a2`，CI `50230582773` 验证中；详见 CP249。
- 键盘 `-14` 浏览器、Android、边缘手势、贴底空格专项已过；UX4 仍部分/等待。
- **PM3 休眠修复已验证并持久化**：panel230b 保电模块安装到 updates/ 并设 `keep_panel_on=1`，boot `dac695b6` 冷启动实载；panelguard235 trial boot `b40006c3` 上 G2 devices(5.6s)、platform(6.57s)、真实 `freeze`(RTC 6s、pm_async=1) 均成功，持久化 boot 上真实 RTC 轮 `success=1/fail=1`（仅首轮 QCA BT 初始化超时）、boot 未变、IRQ251、显示 PPS 保持 1、背光 497 前后保持。sleep/suspend 已按 CP247 解除 mask（hibernate/hybrid-sleep/suspend-then-hibernate 仍 masked），G6 长循环/整夜/用户实屏首触与 deep/SS3 未做；详见 CP244。TPM 仍阻塞，见 CP209。

<!-- 自动统计开始 -->

| 范围 | 已通过 / 计入 | 部分 | 待验 | 阻塞 | 延后 | 不适用 |
|---|---|---:|---:|---:|---:|---:|
| 硬件 | `████████░░░░░░░░` 23/45（51%） | 13 | 1 | 8 | 1 | 7 |
| 跨组件 | `████████░░░░░░░░` 29/59（49%） | 25 | 3 | 2 | 1 | 0 |
| 全部 | `████████░░░░░░░░` 52/104（50%） | 38 | 4 | 10 | 2 | 7 |

只计通过项。部分、待验、阻塞仍计入分母；延后、不适用单列。跨组件另验用户场景，不算额外硬件。

<!-- 自动统计结束 -->

## 当前接手点 · 整机低功耗待机与唤醒、中转站 CP242 / 内放增益 CP219

- **loom10 内核、NPU 与回退（CP248/CP249）**：日用已切 `7.4.0-rc7-tb522fu-loom10`（boot `978911ec`）；`zram-swap.service` 与 `/etc/sysctl.d/90-y900-zram.conf` 已持久化；回退镜像 `/var/lib/tb522fu/boot-loom10/loom9.img` 与 `select-kernel loom9 install --desktop-boot <boot_id>:<sid>`（先停 DroidLoom、卸 SD 卡）。NPU 已改为随内核构建 `y900/npu/tb522fu-cdsp-enable.ko`，`prepare-boot-loom10.sh` 安装 `npu-<tag>`/`activate.<tag>`；以后更新内核必须沿用该步骤并在重启后检查 `tb522fu-npu-ready@<user>`。THP `madvise` 仅运行时生效，重启已恢复 `always`。
- **中转站 CP242**：[Files r271 包](private/build/tb522fu-loom7/cp91/files244/out/dux-files-touch-2.1.0.r271.g07ee5770-1-aarch64.pkg.tar.zst) · [触摸手势验收截图](private/build/tb522fu-loom7/cp91/cp242/verify/) · [CP242 检查点](CHECKPOINT.md)。niri -11 + Dux Files r271 + 插件 r10 已实载；长按只选择/不弹菜单、双指手势菜单、触摸原生 ghost、边缘 peek/展开/落卡均实机通过。未验：外部 X11 客户端→shelf 双向、r10 下 shelf 条目→外部目标；不读取日用剪贴板。
- **触摸交互 CP233**：设置 → 触摸手势 → 屏幕边缘 → 边缘触摸热区。只画绑定的边角和连续概览底边，按住预览、松手淡出；宽度 0 关闭，保留绑定。控制中心点编辑、点部件、拖右下角弧柄。Y900 前台触摸注入、实拍宽度与保存后重开见 `R/cp91/release233/evidence/`。后续现场改动优先，不还原旧快照。
- **键盘 `-14` / 边缘手势 CP227 基线**：当时为 niri `-10`、Dux 7.14，用户确认重登后双半屏正常。浏览器严格 8/8、Android 自建 EditText 同框两次均通过，贴底空格与独占边缘不穿透均已实测。证据及未覆盖范围见检查点 CP227、[虚拟键盘](虚拟键盘.md)。
- **键盘 CP217/CP223/CP227 待验边界**：默认覆盖不缩窗、仅实际遮挡最小差值抬起当前窗、顶部/未知坐标不动、只平移当前输入窗口、不移动相邻窗或 Bar/Dock/壁纸、边界未相交不预留、拖动/剪贴板换页保焦、不收浏览器原生候选、不采密码；边缘手势要求 `0..48` 默认 12 逻辑像素，0 关闭，未绑定边正常，已绑定边/角从落指优先，底部连续概览算绑定。旧版反例与各版实装证据保留在检查点，见[虚拟键盘](虚拟键盘.md)。

- **[PM3 · CP216、CP228–231、CP235–240](整机待机与唤醒.md)**：一次 `devices` 回调后实屏黑，仅重启恢复。CP239 确认 `0x29` 成功在触控排队前、500 ms 后才重刷（CP216 `217241 us`），不称首帧/首触；主路首启 `0xc0` 已有上游等价；PAS 42 函数 ASan、0569 29/29 与 wake-irq off/on 均仅主机离线，未准入挂起或切档。CP240 离线补丁修正 SSC open 跨线程取消/订阅边界（mock/ASan 通过，未部署）；SoCCP 只读模块 `082df11b…` 已按授权在 Y900 当前启动只读加载一次（`soccp-read240/board-read.log`）：`status=-2 format=unchecked slave_kernel=unchecked bit1=unknown bit2=unknown`，二次读 `-11`，已卸载；说明 SMEM 未被 item_count 挡住但当前分区 19:617 未分配，无已发布 inbound bits，未改睡眠策略。保持停测与 `0220`；官方长按电源+音量下 8 秒为强制关机，不等同可证看门狗/重启，swayidle resume 与截图不是系统唤醒。
- **DroidLoom 标题栏 CP225**：`R/cp91/window-theme224/evidence/accept/`（`README.md` 与实拍）已核验标题栏中文与配色：比例中文无 tofu、dark palette 实拍匹配、无 R/B 互换；返回 chip 正常/悬停/按下/松开后生效（松开返回 Android BACK，Settings 任务关闭、焦点回 home）。实机 inotify 监听已在，真实换壁纸热切换尚未验；右侧原生 hover 不扩大到三态。CP225 原文保留在检查点。
- **niri 最大化 CP217 实机边界**：`R/max214/evidence/live-*.log`、`live-summary.txt`：DroidLoom 标题栏触控注入已证 `634→1272→634`，圆角顶栏底部不变；旧 `Meta+F` 脚本还原 622 问题已由当前脚本 `cc50996d…` 修正（CP223），旧 `b87ce597…` 备份保留；Alacritty 自绘按钮触摸无响应，SSD 没有用户启用目标；`R/max214/scriptfix/evidence/accept/summary.txt` 旧候选竞态验收失败并已回滚，真实平移/下拉/QQ 都不得虚标通过。
- **Dock 7.13 CP217 前台验证**：`R/dock214/proof/focus713/summary.txt`：DMS 7.13 当前 3× spotlight apps icons 8 列前台验证，Esc/点空白/触控长按退出无键盘，主动点搜索后还原，切走不抢焦，已清场；不扩大为其他布局或真人手指已验。
- **清理 CP215**：`R/clean214/summary.txt` 清理释放 4,064,980,992 字节；独立移除 sway，保留 swayidle、配置和回滚；包数据库无错误。
- **QQ / 微信 CP215**：普通 QQ 9.3.95 已装，平板条件满足但未扫码实登（历史记录）；CP226 用户已明确 QQ 通过，不再要求重复验收。微信框架 480 dpi、主界面资源 585 dpi，不改全局。
- **Dock 候选 CP215**：旧 `-7.12` 的 `R/dock214/proof/accept216-*` 前台注入记录保留为旧版证据（长按、右键显示编辑应用与固定、直接拖入/取消、滑动不启动、短按只起一个、分组持久/成员移出/解散，四个原 pins 原序恢复，非真人手指；右键 Esc 使搜索框抢焦的反例留作旧版未验证据）。原负责人已安装 `-7.13`（`R/dock214/pkg/dock214-focus-*.log`）：按开菜单前焦点恢复，定向 40/40，`pacman -Qkk` 35 项 0 改动，guard 通过，保留 `-7.12` 回退，greeter 未切换；`-7.13` 在两种布局的浏览/主动搜索、长按与 Esc、点空白、切窗仍待登录后前台验收，未判通过。
- **niri 最大化候选 CP215**：`R/max214/evidence` 首轮 519 通过、0 失败、4 忽略；已核验 aarch64 `-7` 安装为 17 文件 0 改动、双配置 validate 通过、guard 通过、28 个认证配置前后相同，`-6` 可回退；空桌面单次退出后 greeter 已运行 max214。3× 用户桌面标题栏实屏仍待正常登录后验证，niri `-7` 同样待验，未判通过。
- **TPM CP209 仍阻塞**：本地驱动与高通 v5 对照未发现协议错位。QTEE 可通信但没有返回 TPM 对象，QSEECOM 备用入口也未命中，当前系统无 TPM 设备。等待本 SKU 官方端点，保留已验收的 Gaze 和 HWKM。
- **语音 CP206–207 · P2**：原厂人声模型和校准图封装离线通过。未启用麦克风；待机优先，暂缓 AMIC1 低功耗链、关键词和 HTP 转写。
- **原神 CP213，已存档**：`private/build/tb522fu-loom7/cp91/field199/miyu213/`。Miyu 已试过 ANGLE 和原生 GLES，阴影问题未解决。以后接手从同尺寸同场景对照开始，不重跑原调查。
- **机身音量 CP205 已启用**：横屏下键增、上键减，竖屏相反。内屏四向、长按、外键对照和横竖屏双顺序截图组合均在板端用输入事件验证。

- **登录桌面 CP199**：启动 1fdf3734，会话 82。CP193 修复图库监听的启动排序环后，已在新登录核对 niri、Dux 和图库监听共同启动，无重试。不代替双 DSI 实屏验收。
- **S7 · CP187 已结案**：用户确认充电头拔下，未遗留旁路，临时监听已停止。平板接回电脑，c7c5483a 为 Charging。无需再换线测试。
- **旁路供电已日用**：PowerUsageMonitor 中手动开启，只对本次合格 PD 受电连接生效，实测输入须 ≥7 V。固件确认就返回，没有 60 秒试用或固定等待；再次点按、失去外电、换线、保护触发即恢复自动充电，重新连接默认关。不再安排限时复测。旧限时版带载及启停实测见 CP174、CP176，新电池驱动的实际快速重插另等自然事件。
- **合盖 CP192 已确认**：亮屏合盖和先灭屏后合盖都能掀盖复亮、保持锁定，用户已验，不再要求复做。第二种最后一次采样缺前摄挂起证据，后续自然事件补录。日用锁屏只关背光，整机挂起后的开盖唤醒另验。
- **PiliPlus CP201**：日用快照 `e634fe53` 已接入 Dux 内屏。左右竖滑分别调光、调音，中间切全屏；关闭手势、自动亮度暂停与恢复、键盘灯不变均在平板前台验证。保留 IRIS 硬解。
- **Miyu / duxZones CP201**：`miyu` 和托盘可用，OMP 同步 27 个提供商、180 个模型，已实调默认模型。duxZones -2 在四向显示切换和选区调整中无原来的空引用；仍待实物转动和转场长稳。
- **设置 CP202–203**：只让主设置窗平铺。触摸浏览不抢焦点，点按或快捷键仍可搜索。均已平铺，从 IPC 到 niri 登记窗口，原版首次 764、再开 914 ms，-7.10 为 118 / 98 ms，-7.11 为 150 / 94 ms；不等于整页加载完成。
- **触摸 CP199**：「触屏四角测试 → 长稳测试 · 10 轮」，按亮圈顺时针，每轮限 30 秒。工具已补记超时前异常，取消和空等不留成绩；真人十轮及真实坏帧未验。不要单换 CP198 启动清单中的触控驱动。

- **启动与中断已日用**：CP179–180 的 SoundWire 0280 和 GPU SMMU 0292 在普通启动 53ce5ba0 均先于探测生效；CP182 双麦第二路起录尖峰修正已编译为 loom9 模块，未部署。后续单测双麦要保留 CP198 日用图；抽屉和功耗不与构建并行。
- **帧率 CP203 / CP208 · P0 仍部分通过**：日用 niri `7cc02b16-daily162`（-6），Dux -7.11、Qt -8。3× / 120 Hz，保留原生模糊。实机合成触摸 KMS：带键盘抽屉约 59–60 → 82–94 fps，收起 113–120。窗口规则全宽 64–70、半宽 100–102 fps。监视器首滑仍有 89 ms 间隔。探针已撤。CP208 局部模糊为主机 EGL 通过，监视器为源码候选，尚无新版实机帧率。
- **图像与 Android**：CP153 用户级 gThumb 的增益图 JPEG、PQ AVIF 在窗口和全屏切换 HDR，普通图与退出恢复 SDR。CP154 日用 DroidLoom -66 返回键与显式 PQ 已验，Android 仍未宣告 HDR 能力。CP155 记录 GTK 换色与图库分组实测。屏幕实物回显及测光仍待验。
- **内放自动恢复 CP198 已日用**：1fdf3734 `80-vi-daily.conf` 清单 `02214416`。正常新流仍从静音直入 1023。首次短时超时回 767，重新收齐三次有效反馈才渐升，实测回低后约 4.09 秒恢复，无需拉高音量。持续失联、再次超时、手动改档不强升。若仍小声，保留现场读 `speaker_entry`、`aw_feedback` 与同代日志，再关流重开。实机双麦相对差与开销见 CP198；原厂热限幅与绝对声压未验。
- **内放音色 CP219**：CP218 的 +2 dB 后按用户要求热切 +6 dB（`peak:g_in=1.995262`），`y900-studio2.service` active PID 65742、`NRestarts=0`，默认内放双路，旧 EE/动态服务未运行；系统音量 100% 不变，PCM closed。增益审计 +2/+4/+6 阶梯见 CP218；+6 已部署，听感与响母带是否退回 +2/+4 待验；切换使原 `cava` 采集流消失，未重启未知前台工具。内放暂停且无录音时 `y900-sound studio` 回 CP195，`y900-sound studio2` 保持 Studio2。
- **Android Activity Embedding CP220**：Y900 本地 supervisor 在 product properties 增加 `persist.wm.extensions.activity_embedding_guard_with_android_15=false` 与 `persist.settings.large_screen_opt.enabled=true` 并重启 droidloom；Settings 实机已双栏（`SettingsHomepageActivity` + `NetworkDashboardActivity`，`isEmbedded=true`，1902×2205→691/1211），截图/日志/回退见 `R/cp91/embedding218/`；只对自带规则应用生效，微信/QQ 无系统级规则注入。
- **Gaze 锁屏真人识别 CP204 已通过**：用户实机确认，不再重复验收。首次登录用密码，之后仅 Dux 锁屏可刷脸，密码可回退。不用于开机登录或 sudo。口令与 HWKM 封存、注销清除见 CP186，前摄方向和锁屏见 CP188–189。原生 TPM 与日用 HTP 推理分开跟踪。
- **图库 CP204**：CP185 连续单张处理 53 张公开图，HTP 0.857 秒、CPU 4.302 秒，首选一致。CP190 退出后工作进程为零、cDSP 休眠。仅整机能耗等待同步独立电表；没有新计量条件不重跑。CP193 现场自动识别偏好不改。
- **其余边界**：顶栏自动亮度开关、1/5/10 秒间隔、标准与柔和曲线、暂停及恢复已验。三摄与镜像见 CP101，平衡档温控见 CP100。双簇权重未刷写；真实触摸坏帧及待机恢复另验。图库继续靠后。

## 设备窗口与停止条件

| 窗口 | 主线动作 | 验收或停止条件 |
|---|---|---|
| 当前 · PM3 独占 | G0 独立回程、G1 清醒对照、G2 分段回调，之后才是受限挂起。其余窗口暂缓。 | 用户前台占用时不重启；没有硬挂回程或回显证据不升档。 |
| 1 · 只读 | 核实 PM1/3/4/5、A3/5、L1、S8 与 SEC1。收集 I3/6、X3/5 的新线索。 | 不启动私有传感器、写校准、驱动马达或释放保留脚。无事件不是阴性实测。 |
| 2 · 用户态 | 先做低干扰的 HTP/CPU 单张、批次和空闲回收，再前台复测图库、抽屉及 Android。 | 不并行构包与帧率/功耗采样。不使用私人照片、聊天内容或真实身份模板作为测试集。 |
| 3 · 独立候选 | 每轮只变一项：日用五段、后主摄识别、显示电源、USB 角色分别验。 | 先核实可自动回到日用镜像的独立回程；不热换电池或图形模块。缺硬件前提不进入。 |
| 4 · 物理验收 | 统一记录合盖/开盖、键盘插拔、外屏、USB 外设与实际屏幕回显。 | 不用软件模拟代替实体；无笔按用户要求延期。 |

## 如何更新

先追加 `CHECKPOINT.md`，再改矩阵中相应编号和本页接手点。执行 `python3 update-progress.py` 和 `python3 update-progress.py --check`。不要手改 `TODO.md`。命令只读取本目录，不会唤醒或更改平板。
