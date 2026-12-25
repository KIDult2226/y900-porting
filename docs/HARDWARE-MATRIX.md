# Y900 / TB522FU 硬件能力矩阵

[复现教程](REPRODUCE.md) · [Y900 线](Y900.md) · [Universal 线](UNIVERSAL.md) · [子仓库索引](REPOS.md) · [发布清单](RELEASES.md)

**状态**：✅ 通过 · 🟡 部分 · ⏳ 待验 · ⛔ 阻塞 · ⏸️ 延后 · ➖ 不适用

**读法**：每行只验收「能力」列限定的范围。✅ 通过＝有该范围的实机或明确的用户验收；🟡 部分＝已通一段，仍未达目标；⏳ 待验＝没有该结果；⛔ 阻塞＝已知前提不成立；⏸️ 延后＝用户暂缓；➖ 不适用＝无此独立硬件。未验、阻塞计入分母，延后和不适用单列。一个通过项不代表其余场景都通过。历史有效回执可沿用，但不算本启动重测。

**范围**：前三组硬件小节沿用原厂清点（`factory-gap-audit/inventory.tsv`）的全部编号。其后是新增的跨组件验收，单独计数。`原厂` 表示固件或原厂功能有线索，并不保证本 SKU 已装；`待定` 不推定有实物。`CP`、`R`、`E` 分别是作者本机的检查点、原始证据和专项证据目录编号（`/home/kidult226/Y900/private/build/tb522fu-loom7/…`），不在本仓库；本页只保留实测结论与边界。`—` 表示达到本行范围或不适用。P0 为稳定性与保护；P1 当前迭代；P2 后续；等待为实物、授权或上游条件；冻结禁止按旧失败路径反复操作。

## 硬件 · 显示、触摸与键盘

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| D1 | 双 DSI：开机、注销、重登及异常接管 | 在机 | 🟡 | 等待 | CP105 含异常退出，CP173 桌面→登录页→桌面，CP174 修正亮屏程序与登录前校验。CP227 同次启动更新三包并重登后用户确认两半屏正常，未独立确认注销瞬间。 | 只补注销到登录页及异常接管的实屏证据；不重复要求确认已验的重登。 | CP227 |
| D2 | 30/60/90/120/144 Hz 长稳 | 在机 | 🟡 | 等待 | NT36536 新模块实测 30/60/89.919/120/143.928 Hz，各两窗无双路欠载，已回 120。 | 五档补真实触摸四角、坏帧及高刷长稳和冷启。 | R/cp91/touch/modes.log |
| D3 | 双背光亮度控制 | 在机 | ✅ | — | 两路绑定、4095 级、历史亮度保存与恢复；不等同物理唤醒。 | 自动亮度见 SN1；面板或背光驱动升级重验。 | R/receipts/installed-board.log |
| D4 | NT36536 手指触摸 | 在机 | ✅ | — | 实机 int_trigger_type=2；已是下降沿，不能再按基础 DTS 判为上升沿。 | 风暴恢复见 PM4；高刷长稳见 D2。 | E/touch-wdt/source-audit.txt |
| D5 | NVT 手写笔 | 在机 | 🟡 | P1 | 物理分辨率原生化已实现：`sm8750-lenovo-y900-acm.dts` 增加 `touchscreen-x-mm=183`/`y-mm=275`，`nt36536.c` 为 NVTCapacitivePen 设置 `ABS_X/Y` 约 140 units/mm、`ABS_TILT_X/Y` 57；CPS8601/OCH1909 原生充电驱动与 UPower `tb522fu_stylus` 已合入 `y900/loom10`（旧 `61-y900-nvt-pen.hwdb` 废弃）。 | 新镜像上板后复验压力/倾斜/侧键、`event` 分辨率、吸附充电与 UPower 上下线；长睡/满电截止见 `KNOWN-ISSUES`/参数。 | e2539e91c |
| D6 | HDR10：应用至面板 | 在机 | 🟡 | P1 | EDID 10 bpc、PQ、BT.2020；mpv 视频有 KMS 信号；1207/604 为声明值，不是测光。 | 对照原生 PQ 灰阶、同亮度原色与 SDR，核实 REGDMA/DSPP 实载和面板输出。 | CP39 |
| D7 | 逐机出厂色彩 | 在机 | 🟡 | P2 | 三份逐机表已解出；mpv LUT 数字输出验证，不是全桌面色准。 | 区分 SDR 逐机表与 HDR QDCM，查系统应用点和仪器对照，避免叠加。 | R/factory-color/REPORT.md |
| I1 | 磁吸键盘 UART | 在机 | ✅ | — | 有键码、触摸及持续心跳，不能用外壳磁吸或 input 节点存在代替。 | 自动弹屏与插拔见 UX3。 | E/cover-installed.log |
| I2 | 实体键盘白色背光 | 在机 | ✅ | — | 白灯开关、跟屏、重复切换与输入功耗变化有记录。 | 仅 0/1；不作分级或 RGB 宣称。 | R/features/README.md |
| I3 | 键盘彩灯和效果 | 原厂 | ✅ | — | 主线驱动 `rgb`/`mode`/`speed` 已按原厂 Zui `setRGBBacklight()` 11 字节帧 + 补零 14 字节发送，先 0x34 后 RGB；支持常亮/彩色律动/白色呼吸与 slow/medium/fast 周期；Dux「联想附加功能」设置页及 `plugin_lenovoKbdLight` 快控瓦片已接入。用户于 2026-12-18 目视确认灯效生效。 | 持续检查不同固件/键盘版本兼容性；见 [DUX-LENOVO-EXTRAS.md](DUX-LENOVO-EXTRAS.md)、[ANDROID-HARDWARE-EVIDENCE.md](ANDROID-HARDWARE-EVIDENCE.md)。 | 用户目视确认（2026-12-18）；stock system/services.jar `KeyboardInfo.setRGBBacklight`；kernel `lenovo-yoga-keyboard.c` |
| I4 | 键盘触控板 | 在机 | ✅ | — | 用户确认原装键盘触控板正常，多指、滚动、触控帧及实体点击均无问题。 | 更换键盘或驱动后复核。 | 用户确认（2026-12-18） |
| I5 | 合盖与底座开关事件 | 在机 | ✅ | — | SW_LID 与 SW_TABLET_MODE 有独立来源；后者仅处理键盘重扫。 | 策略与实物整体验收见 PM2。 | E/guest-disp.log |
| I6 | 独立霍尔检测 | 在机 | 🟡 | P1 | OCH1909 `hall@c` 已声明 GPIO54 主霍尔 + GPIO67 辅助霍尔；`tb522fu_pen_charger` 注册两路 hall 中断用于手写笔吸附/取下识别（event5 合盖仍来自键盘驱动 GPIO11，不混用）。 | 新镜像上板验证两路 hall 边沿/去抖与吸附识别；不用键盘开关替代。 | e2539e91c |
| I7 | 侧边电源键事件与锁定 | 在机 | ✅ | — | 已有电源键触发锁屏、背光关及恢复的记录；未触发系统挂起。 | 重复物理回显另见 PM1。 | R/HARDWARE-CHECKLIST.md |
| L1 | 背部 AW22xxx 灯环和灯带 | 原厂 | ✅ | — | 已释放 GPIO28–29 并启用 i2c8；`leds-aw22127` 在 0x6a probe 成功(chip ID 0x27)，按原厂时序发送复位/固件；Dux helper 可写颜色/亮度/steady-rotation-cycle。`LenovoExtrasDaemon` 已实现充电电量颜色、通知分类闪灯并实测 sysfs/真实通知；`plugin_lenovoRingLight` 总开关瓦片已加入。用户确认灯环通过。 | 后续可按原厂通知/充电场景继续细化颜色表与时长。 | 用户确认（2026-12-18）、[ANDROID-HARDWARE-EVIDENCE.md](ANDROID-HARDWARE-EVIDENCE.md)、[DUX-LENOVO-EXTRAS.md](DUX-LENOVO-EXTRAS.md)；R/cp85/ring-live.log |
| L2 | 后置补光灯 | 原厂 | ✅ | — | PM8550 4 通道(源 1+4)torch 已在主线 `leds-qcom-flash` 中补 0x65 master switch，DTS 启用；用户已确认灯珠点亮。原厂 camera `torchStrengthMaxLevel=5`，Dux 手电筒 tile/设置页按 5 档映射(约 100–500 mA，总限流 500 mA)。 | 相机 HAL strobe/闪光拍照路径后续可继续接入;保持 torch 热/电流回归观察。 | 用户确认（2026-12-18）、[DUX-LENOVO-EXTRAS.md](DUX-LENOVO-EXTRAS.md)、R/cp91/daily/display95/flash-targeted.log |
| L3 | 另设通知 LED | 未见 | ➖ | — | LPG 无独立消费者，背部通知效果归 L1。 | 有独立装配证据再拆项。 | R/factory-gap-audit/inventory.tsv |
| H1 | 线性马达/触觉 | 待定 | ⛔ | 冻结 | 只有 HV haptics DT，未见 EV_FF；曾发生硬复位，不能断言因果或有马达。 | 缺实际装配及安全证据，禁止重载、校准或波形试验。 | R/factory-gap-audit/CP36-CLOSEOUT.md |

## 硬件 · 摄像、音频、网络与存储

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| C1 | 后主摄与 AF | 在机 | 🟡 | P2 | CP349/CP359/CP361:OV13B10 + GT9772B AF;2026-12-24 参考机部署公开 release `#86`(`5d909632b`, boot `db757025…`)后 `ov13b10` probe/自动曝光/实拍 4208×3120 JPEG 成功;GT9772B probe/供电/焦点扫描正常。 | 定量验收 EEPROM/逐机色彩/暗场/AF 精度与长稳。 | CP349/CP361/CP366 |
| C2 | 后副摄 OV02B10 | 在机 | 🟡 | P2 | 已接白平衡与校色矩阵,1600×1200 成片、预览、libcamera 有色且方向与 RAW 一致;CP359/CP361 由 `y900-camera-broker`/`braun` 统一宿主;`#86` 上实拍 1600×1200 JPEG 通过。 | 补暗场、色卡及逐机标定。 | CP101/CP361/CP366 |
| C3 | 前摄 SC820ACS | 在机 | 🟡 | P2 | CP101 的横屏、镜像及色彩保留;Thorium 独立配置本地 WebRTC 两轮各 60 帧无丢帧;CP359/CP361 原厂美颜 helper 接入 broker;`#86` 上 SC820ACS 增益寄存器修复 `5d909632b` 已部署并实拍 3264×2448 JPEG 成功。 | 新增益编码与旧内核做亮度/色卡定量对照并复验冷启/长稳;不代替刷脸。 | CP125/CP361/CP366 |
| C4 | AON 注视不息屏 | 原厂 | 🟡 | P2 | CP299–301:`tb522fu_aon_cam` 按需上电 + SSC `camera_gaze` 有效注视持有 inhibitor,1/2/3/5/10s 释放;依赖参考机私有 `tb522fu-hexagonrpcd`/SSC 配置(未随公开仓库分发),未做重启自启验收。 | 公开 SSC/hexagonrpcd 依赖后复验冷启/自启;不借接近或常开前摄代替。 | CP299–301 |
| A1 | AW88461 六路外放发声 | 在机 | ✅ | — | 逐路复验：两路高频、四路中低频均有声学响应，最低同频余量 20.09 dB，已恢复六路 767。 | 不代表原厂响度，保护见 A3。 | CP102 |
| A2 | WCD939x 双麦与 USB-C 音频 | 在机 | 🟡 | P1 | CP180 原始第二路起录前 64 帧满幅，PipeWire 也有尖峰。分路解静音 v3 已编译，分析器 11 例通过，未加载。CP434：DAP 仅接管内放输出链，双麦/USB-C 未改动、未重新验收。 | 独立启动对比两路从第 0 帧起的峰值、快速重开及停流恢复。USB-C 音频另待实物。 | CP182; CP434 |
| A3 | 原厂六路动态保护及声压 | 在机 | 🟡 | 等待 | 日用静音直入 1023，首次短超时回 767，三份新反馈后同流渐升，实测约 4.09 秒；再断或手动联锁不升。相同输入两档双麦差 23.89–24.30 dB。 | 自然复发时查首次过期的有效轮数、采样间隔、总线与 DSP 耗时。独立验证各路音圈热限幅、恢复与标定声压。 | CP198 |
| A4 | 3.5 mm 接口 | 未见 | ➖ | — | 本 SKU 无独立耳机孔。 | 外接走 A2。 | R/factory-gap-audit/inventory.tsv |
| N1 | WCN7861 Wi-Fi | 在机 | 🟡 | P1 | 5 GHz 关联/DHCP/SSH/重连通过;CP360 修正 PEACH hw2.0 固件布局。**ISSUE-1**：#86 长时 s2idle 启用 WoWLAN 路径后固件 MHI SYS ERROR/RAMDUMP、唤醒后 WiFi 不可用且后续 resume 多等 20s；根因与修复见 [KNOWN-ISSUES.md](KNOWN-ISSUES.md)（`ath12k.wowlan_enable=0` + sleep hook；内核 `ffd85b64a` 补全失败时 restart 完成信号）。 | 部署 `y900-porting-services` 1.0.0-5 与新内核后做长时 s2idle 复验；不保证 6 GHz 或峰值速率。 | CP360/ISSUE-1/ffd85b64a |
| N2 | 蓝牙控制、配对及 A2DP | 在机 | ✅ | — | 实体接收端 aptX HD 双声道 96000 帧，断开后内放效果恢复。 | HFP、休眠后恢复不在本次范围。 | CP74 |
| N3 | NFC | 未见 | ➖ | — | 最终覆盖禁用，未见本 SKU 支持。 | 出现新硬件证据再判。 | R/factory-gap-audit/inventory.tsv |
| N4 | 蜂窝与物理 GNSS | 未见 | ➖ | — | 原厂未列，不等于 Android 虚拟 provider 能定位。 | 网络定位见 DL6。 | R/factory-gap-audit/inventory.tsv |
| N5 | 指纹 | 未见 | ➖ | — | 未见匹配的 DT、HAL、init。 | 不用通用固件名推断。 | R/factory-gap-audit/inventory.tsv |
| S1 | microSD 自动挂载、用户读写 | 在机 | ✅ | — | exFAT，前台用户 UID/GID 1001 可读写；中文路径写入、同步、读回和删除有记录。 | 补物理热插与长写时单列，不对 UFS 做卡测试。 | R/loom7/sd/ |
| S2 | UFS 根卷及普通启动 | 在机 | ✅ | — | 根卷为 userdata ext4（动态 PARTNAME=userdata 发现），556fd978 普通启动离线检查和错误计数均 0；portable release 不再写死 sda16/起点/大小，8+128/12+256/16+512 通用。 | 不按其它发行版分区示例切槽或重建；异常断电后先查一致性。 | CP75 |
| S3 | USB 外设模式与调试 | 在机 | ✅ | — | UDC configured、high-speed，ACM 传输有回执。 | 改 Type-C 前保留独立回程。 | E/usb-display/runtime77.log |
| S4 | USB Host/OTG | 在机 | 🟡 | P1 | CP317 USB2 OTG 候选枚举 Hub/PD/1TB USB 存储;/CP322 修复 USB3 冷启动竞态后冷启即枚举 VIA USB3 Hub 5000M 与 JMicron 5000M;物理拔出/热插回退与 USB HID 长稳仍待补。 | 补热插/拔出/键鼠与 HIDRAW 回归;保留 Type-C 调试回程。 | CP317/CP322 |
| S5 | USB-C DP 外屏 | 在机 | 🟡 | P1 | CP317/CP322 在参考机 `#61/#84` 内核(含 `a65e30568` DP altmode + `ab2f65cc0` USB3/DP)上报 DP-1 4K60 与内置 DSI 120Hz 同亮,正常回退;公开 `y900/loom10` 当前 `d41ea3501` 含该提交,热插/长稳/多屏边界按矩阵继续复验。 | 补外屏热插/冷插、HDR/音频、回退与长稳测试。 | CP317/CP322 |
| S6 | 无线充电(磁吸手写笔) | 在机 | 🟡 | P1 | DTS 声明 CPS8601 `charger@41`：GPIO127 5V boost、GPIO129 TX enable、GPIO87 falling IRQ、`lenovo,hall-sensor`；驱动 `CONFIG_CHARGER_TB522FU_PEN=m` 解析 Qi ASK 0x84/0x85，满电截止/低电流 12s/180s CV/24h 复检，动态注册 UPower `battery_tb522fu_stylus`。 | 新镜像上板复验 GPIO 控制、I2C/IRQ 应答、满电 3s/低电流截止和 24h 复检；不替代 5V 升压/线圈硬件检查。 | e2539e91c |
| S7 | 电量、充放电方向与有线充电 | 在机 | ✅ | — | battmgr 与 UPower 有线充电已验。CP187 用户确认充电头拔下，掉电期间固件 auto、无旁路，临时监听已停。 | 不按功率符号单独判定；旁路带载重插另见 PM5。 | CP187 |
| S8 | 断电后硬件 RTC | 在机 | 🟡 | 等待 | 实机 RTC 连续走时但日历仍在 1970。HCTOSYS/SYSTOHC 未编入，DT 未给偏移存储或直写许可。 | 核实原厂偏移来源和无网冷启对照，不能把 NTP 校时算作硬件持久。 | R/cp85/power-live.log |
| S9 | 温度监测与降频 | 在机 | ✅ | — | 54 个热区，实测过温降频；热点不是平均温度。 | 监测画面与功率联测，保留热保护。 | R/foreground-cpu/README.md |

## 硬件 · 算力与传感器

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| P1 | Oryon 双簇调度与调频 | 在机 | ✅ | — | 6+2、SCMI schedutil、balanced；上限 3532.8/4089.6 MHz。不是 EAS 生效证明。 | 异构权重另见 PF2。 | E/upstream-live77.txt |
| P2 | Adreno 830 桌面与 3D | 在机 | ✅ | — | Mesa 27 devel a2307d8a-4、Freedreno/Turnip；EGL、Vulkan 和桌面可用。 | 内存和帧时见 PF1、UX7。 | R/hdr-mojito/seat36.VsyhYAwx/platform.log |
| P3 | CDSP/HTP 普通用户按需计算 | 在机 | ✅ | — | 按需单元启停 15/15、热态 5/5，99/103 ms 仅为测试任务；空闲 NSP 双域 off。 | 不等于所有负载加速；跨启动见 AI1。 | E/npu80-cycle.log |
| P4 | IRIS H.264/HEVC/VP9/AV1 解码 | 在机 | ✅ | — | 28 个不同文件、37 次播放，三目标编码 33 次、VP9 两次，AVC High 10 两次软解后恢复。 | 新崩溃按具体片源、插件和内核回执排查。 | CP76 |
| P5 | IRIS H.264 High、HEVC Main 编码 | 在机 | ✅ | — | video16 短编码各 8 帧，256×192；没有 Main10 编码入口。 | 不宣称 4K 连续录像或会议已接入。 | E/iris-enc/enc2.log |
| P6 | CAMSS 和 ISP 流生命周期 | 在机 | ✅ | — | 前后依次出帧，关闭后 CCI、PHY、ISP 挂起，12 项带宽、LDO、MCLK 归零。 | 更换 DT、ISP 后再验。 | R/hdr-mojito/seat36.VsyhYAwx/cam38-idle.log |
| X1 | 加速度与陀螺六轴 | 在机 | ✅ | — | libssc 各 38 样本，用户总线 org.mojito.Sensors 可读，不依赖标准代理的 gyro 属性。 | 计步和旋转见 SN2、SN3。 | E/sensor78.log |
| X2 | 环境光 ALS | 在机 | ✅ | — | 有 13–41 lux 历史实测；非自动调光验收。 | 更换传感器服务后复核。 | R/ssc/receipts/boot-full.log |
| X3 | 光感 RGB 通道 | 在机 | 🟡 | P2 | STK6B9X 独立 rgb 已发现，获得有状态的 1025 数据和停止应答，不是 ALS。 | 核实 17 个值的字段定义、通道响应和消费者。 | R/cp85/ssc86-rgb.json |
| X4 | ToF 接近 | 在机 | ✅ | — | 历史 near/far 返回；不能推断视线。 | 不替代 C4。 | R/factory-gap-audit/inventory.tsv |
| X5 | 存在感知与 SAR | 在机 | 🟡 | P2 | ADS610x0 的 presence 1025 和 offbody 772 有回包；单查 sar 返回空，不能用前两者代替。 | 核定原厂语义并实测近远变化，单独查 SAR 暴露条件。 | R/cp85/ssc86-enum.json |
| X6 | 磁力计 | 未见 | ➖ | — | 原厂 sensor list 未列，配置文件不作装配依据。 | 不做假指南针。 | R/factory-gap-audit/inventory.tsv |
| X7 | 气压计 | 未见 | ➖ | — | 仅通用配置，原厂枚举无。 | 有新实物证据再判。 | R/factory-gap-audit/inventory.tsv |

## 跨组件 · 稳定性、音频和传感器

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| PM1 | 锁屏和双 DSI 灭亮屏恢复 | 在机 | 🟡 | 等待 | CP95 三项组合单次启动，桌面 DPMS 4 轮、Greeter 2 轮均恢复约 120 Hz，仅控制器证据；CP96 已撤回。日用合盖只切背光，见 PM2。 | 待独立面板候选、回程和实屏条件齐备后分验，不能用截图代替或热卸显示链。 | CP95 |
| PM2 | 合盖锁屏、掀盖点亮且保持锁定 | 在机 | ✅ | — | 用户实测确认。亮屏合盖 0→662→662，先灭后合 0→0→662→662，两次开盖均恢复原亮度且保持锁定。第二次末采缺前摄挂起证据，综合回执未全过。 | 不须重复合盖。前摄停扫另见 SEC3；整机挂起见 PM3。 | CP192 |
| PM3 | 系统挂起及长期唤醒 | 在机 | 🟡 | P0 | 已定位并修复 CP216 黑屏：`panel-novatek-nt36536.ko` 保电模块（sha `3122b328...`, build-id `d934e927...`）持久安装到 `updates/` 并写入 `keep_panel_on=1`；boot `dac695b6` 冷启动实载。trial boot 上 G2 devices 5.6s、platform 6.57s、真实 `freeze`（RTC 6s, `pm_async=1`）成功；持久化 boot 上真实 RTC 轮 `success=1/fail=1`（仅首轮 QCA BT 初始化 -110），boot 未变、RTC IRQ251、display PPS 保持 1、panel_enabled+1、双路 DSI 与触控恢复、背光 497 前后保持。CP245 拔电 WiFi SSH 下 G6 电池 RTC 5s×20/20 通过（平均 6.545s、无新增失败、niri PID/背光保持）+ 亮屏 561.6mA/2.53W、息屏 287.8mA/1.30W（60s）。五项目标仍 masked；G6 接线/实体侧键/开盖、10min/1h/整夜与 8h 验收未做；deep/SS3/SoCCP PAS 未做。 | 继续 G6 接线/按键/开盖与长时耗电验收；需要时再开放 logind 挂起入口；回退删除 updates 模块+modprobe conf 后 depmod。 | CP245 |
| PM4 | 坏触摸帧和 IRQ 风暴恢复 | 在机 | 🟡 | 等待 | CP92 五档短测无风暴；CP199 四角工具主机和实机各 35 项通过，取消和超时释放触屏。CP204 实查六计数均零，尚无十轮回执。 | 「触屏四角测试 → 长稳测试 · 10 轮」，单指顺时针每角停半秒再抬手，每轮限 30 秒。真实坏帧后的释放、恢复和再触独立验收；不单换 CP198 日用驱动。 | CP204 |
| PM5 | 旁路供电及断线恢复 | 在机 | 🟡 | 等待 | CP174 旧版实拔后 97 ms 收到停服，重接未续开。55f97ea8 修复旧持有报忙，实接带载 5 点 0 µA，带线重启恢复 auto。日用开关已取消限时。 | 仅在自然拔插时补新驱动断线及快速重接证据，确认不续开；不再安排限时试验。 | CP176 |
| A5 | 内放原厂五段 MBDRC 常开 | 在机 | ✅ | — | CP92 声学 ABBA，CP110/121 连续换轨和内放路由；CP198 同包两次启动实播复核 SKTune 11120 字节、SP 两端、MBDRC 开启及 600/1200/2400/4000 Hz 分频，停流释放。 | 改音频模块或拓扑后重验。六路保护与声压另见 A3。 | CP198 |
| A6 | 内放音色、限幅与外放旁路 | 在机 | 🟡 | P1 | CP434：原厂 Dolby DAP2 精确复刻 `y900-dolby-dap 1.0.0-4` 已落板并启用（y900-stockdax disabled 保留回退）；bridge/helper/路由/`pw-play`/三 profile 与离线 oracle 通过，最终听感待桌面登录/用户验收。CP195 原版回切、CP200 隔离对照；CP210 第 63 代实播经 Studio 2。CP218 增益审计完成并把 LSP `g_in` 热切到 +2 dB（1.258925），实时读回、阈值、两路内放、音量不变和备份回退校验通过；旧 EE 和动态服务未运行；CP218–219 先后热切 +2 dB、+6 dB（`peak:g_in=1.995262`），只重启 `y900-studio2.service`，板端 100% 音量不变、PCM 关闭。 | 待桌面登录验收 `y900-dolby` 自启、听感与旋转 profile 联动（失败按 CP434 回退 StockDAX）；未验重登；+6 dB 候选已部署，用户实播听感、六路 1023 热安全与响母带是否退回 +2/+4 待验。暂停且无录音时 `y900-sound studio` 回 CP195，`y900-sound studio2` 保持 Studio2。实体蓝牙见 CP74，声压和保护见 A3。 | CP219; CP434 |
| A7 | 低功耗人声检测和中文唤醒 | 原厂 | 🟡 | P2 | 取到原机 speech.eai，QC_ACD 图和注册包离线通过。普通录音口不是 VA，未开启监听或实测耗电。 | PM3 优先。恢复本项后按 AMIC1 接 VA 与 q6apm-lpi，先验清醒检测、交接和释放，再验关键词误触与功耗。 | CP207 |
| SN1 | 环境光自动亮度 | 在机 | 🟡 | P1 | 用户确认已生效；登录自启、手动接管、恢复、退出还原已验。 | 验升降光、防振荡和锁屏不争用。设置入口另见 UX8。 | CP101 |
| SN2 | 重力旋转及转场 | 在机 | 🟡 | 等待 | 六轴可读。duxZones -2 实机软件切换四向，弹窗选区、拖动取消和横屏复位通过，相关空引用 0。 | 手持四向转动、输入坐标、方向锁、短时回转与动画逐帧对照。 | CP201 |
| SN3 | 实际步数 | 在机 | ⏳ | 等待 | 已有计数接口，静止 0；合成步态不算实走。 | 需要实走、静止、重复启动漏计误计对照。 | E/sensor78.log |
| SN4 | 机身音量键随横竖屏换向 | 在机 | ✅ | — | 已部署。内置输入节点注入四向短按和长按，横屏下加上减、竖屏下减上加。外接键盘对照不反转，横竖屏物理上键和电源键两种顺序均调起截图。 | 按 DSI-1 当前方向，不代替手持旋转和真实外接键盘验收。 | CP205 |
| PF1 | niri 内存长稳 | 在机 | 🟡 | P2 | 同一进程相隔约 41.5 分钟，两段空桌面 PSS 176613→175470 KiB，DRM 客户端常驻量另计，不等同进程内存。 | 在同一启动跟踪相同前台负载重复开关、显存与 PSS 分别回落。 | CP158 |
| PF2 | 异构容量和能效调度 | 在机 | 🟡 | P2 | 两组 EM 各 16 档，SCMI 16/14 档，8 核均报 1024。原机 1792/1894 权重候选仅重链接。 | 需独立验证启动回退，再验实际容量、EAS、迁移和帧时功耗。 | CP99 |
| PF3 | 平衡档 SoC 热点温控 | 在机 | 🟡 | P1 | 0.30-7 已装，47 热区、70°C 目标；省电档触摸维持 GPU 上限 734 MHz，平衡档低温触摸提升后约 0.8 秒回落。 | 补跨启动和充电长负载热稳态，不当作硬温度上限。 | CP137 |
| IRQ1 | GPU SMMU 中断表 0292 | 在机 | ✅ | — | 普通重启 53ce5ba0：GPUCC 前整表修正，GIC 706/710/711，GPU/GMU 分组正常，Adreno 830 两项 GLES 通过，无故障记录。 | 变更内核或时钟加载顺序后重验；未注入故障，不代表性能提升。 | CP180 |
| IRQ2 | SoundWire 核心触发类型 0280 | 在机 | ✅ | — | 首次探测前应用，单验及日用重启核对 GIC 187/793 Edge，817 仍 Level。六路与双麦同时运行，释放后两总线均休眠。 | 不代表深睡唤醒、麦克风起录或功放保护通过，分别见 PM3、A2、A3。 | CP179 |
| DSI1 | 双 DSI 首次上电：PLL 路由上游备查 | 在机 | ⏸️ | P2 | 上游 Y700 Gen4 修复首次启用 PHY 时有背光无图像；非 Y900 实测，不替代 D1。 | 下次更新显示内核时对照 [lumag/msm ad98aa1f1119](https://gitlab.freedesktop.org/lumag/msm/-/commit/ad98aa1f1119)，核对 `dsi_7nm_phy_enable()` 是否已设置 `PLL_SYSTEM_MUXES`，再评估回移。 | CP106 |

## 跨组件 · 桌面、安全和媒体

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| UX1 | 四角触摸调宽 | 在机 | ✅ | — | 平铺、无遮挡浮窗、双指取消和两档缩放有实机结果。 | 遮挡和实体鼠标另验。 | CP37 |
| UX2 | 边缘横向滚列不抢焦点、设置简中 | 在机 | ✅ | — | 用户确认；81 项定向测试与设置页核对。 | 不重派已确认的滚列。 | CP77 |
| UX3 | 皮套与键盘识别、自动弹收 | 在机 | 🟡 | 等待 | UART 心跳与策略回放已验。用户换皮套后实测无实体键盘，GTK 与浏览器自动呼出，关闭可重触。从 Dock 打开应用抽屉不抢搜索框，改为点按后呼出。 | 同一启动再插真键盘，核对接入抑制、拔下重触和手动唤起。 | CP194 |
| UX4 | 虚拟键盘双区调整、输入和显示 | 在机 | 🟡 | 等待 | CP203：键盘 -5 的等大双区、错列、Caps、长按、剪贴板及 WeTypeX 已验；浮窗复位见 CP197。CP199 3× 横竖屏、横屏三种 Dock 合成触摸通过，浅遮挡不缩窗，亮度提示不抢空格。Dux -7.11 复验原生模糊和中缝。CP217 待验需求：默认覆盖不缩窗，仅实际遮挡按最小差值抬起当前窗，顶部/未知坐标不动；只平移当前输入窗口，不移动相邻窗口、Bar、Dock 或壁纸，边界未相交不预留；拖动/剪贴板内部切换不抢焦、不收浏览器原生候选、不采密码。实机 -5 反例见 `R/cp91/max214/evidence/live-initial{,2}.png`（高 770→437、y 34、宽 634 不变）；新 -6 曾装、0 inset，但 `R/cp91/qq217` 旧 -5 11 秒 26 次 d00 且高度振荡，-6 同时段未见 d00 但浮动仍缩回；-7 已上板 48 files 0 altered、guard 通过，`R/cp91/qq217/live7-120245.txt` 首次键盘保持 18 秒后主动关闭、固定/悬浮 `inset=0` 窗高 770、两次收起再点同框重开 0 d00，但不等于下方编辑框已避让。CP223：已上板 niri -9 `0808d6ec…`、keyboard -8 `2d4c6097…`、Dux 7.13，seat0 9→684→688 同 boot，双配置/guard/认证/回滚已核；`R/cp91/popup217/evidence/run-acc8-fixed.log` 主机浏览器建议列表 0 像素重叠、剪贴板与拖动保焦、Esc 收候选退回字段、外点清零，隔离注册正确拒绝，非实际密码库验证；首轮实机 `R/cp91/field217/evidence/y900-live-b7de0c91-accept2.log` 输入顶 0→底第一次 +345→再点不累计→外点 0，634×770 自然布局及层/既有窗不变，但字段下沿 429、左分离键盘顶 409.621 仍挡 19.38 不通过；`R/cp91/editcontrol217/evidence/` 真 EditText 单点与重开各 +356、仅 tap 信号，下缘仍挡约 17，中缝点 0、左右仍挡字段；两类映射前早订阅报拒后 retry 成功，-9 键盘待试，不外推真实 QQ；用户明确“第一次不动，第二次才上移”，未覆盖实际反馈，仍不标通过；系统现日用 niri -9 + 键盘 -13（CP226；此前 CP224 的 -10 已由 -12→-13 推进，55/110/18 文件 Qkk 均 0 改动、guard rc0，WowType NPU `0.7.18.npu1-1` 与 `dux-handwriting 0.1.0-1`；短空格 1 字符、长按 650ms 不插入并弹四向板、左移 1→0；语音实测有输入且 journal 报 WowType QNN HTP，不记输入文本或原始麦克风，不等于 AI3 能耗/唤醒词；`-14` 未装）。`R/cp91/max214/scriptfix/evidence/cp223/summary.txt`：实机 Meta+F + GTK CSD 最大化交互普通 634、定制 500 皆回原宽，1255→634，真全屏/浮动/邻窗和清场通过；旧 `b87ce597…` 备份保留，非所有 CSD 已验。Thorium 用户批准仅本用户 `form-controls` 模式并保留 WebRTC 既有 flags，用户入口 `~/.local/share/applications/thorium-browser.desktop` + `~/.config/thorium-flags.conf`，包内原件 287 files 0 altered，`org.a11y.Status` 全局仍 false，不强退旧窗口；只到入口验证，实际全字段待验。Android IME `1963aa8c…` 签名与原开发 cert 一致、SDK37，仅主机核验，标题栏+几何合并中、浏览器现场待验，暂不改判。CP224 首轮：浏览器 `R/cp91/field217/evidence/y900-live-key10-b7de0c91-{3,4}.log` 使用 entry temp-profile、3×，顶框不动，同一展开下底→中缝→底→外点 348→0→348→0，原布局/另窗/Bar 与 Dock 未变，但外框含 CSD 阴影使 helper 返回 null，仍挡 16.38px，首次订阅间歇 WARN，未通过；Android `R/cp91/bounds223/host/merged/evidence-{all-unit-tests,board-restart,board-post-verify}.log` 合并 166 通过 0 败 2 忽略，13:52:53 仅一次重启 droidloom.service、未退登录未重启平板，实载 presenter `db02ad41…`、gate `71233e17…`、IME base.apk `1963aa8c…` 同证书，默认 IME/数据 inode/身份属性不变，cell.json 仅改 `/droidloom/ime` source，回退 `/var/lib/droidloom/ime-updates/bounds223-db02ad415487/backup`；`R/cp91/editcontrol224/evidence/summary.txt` 真实 Android EditText（非 QQ）override 399、3×、标题栏 35，底部宽字段从中缝首次及收回重开均抬 375，字段下沿 408.875 < 键盘顶 409.621、两片交叠 0，中缝窄框→底→窄 0→375→0，单字符只送聚焦框、窗口 1272×770 无缩放，临时应用已清；首触/重开各一次 `not a trusted input layer` 后恢复，未消除竞态。CP226：用户明确 QQ 已通过，不再要求重复验收（不附具体像素、模式、画面或运行版本）；Android EditText 数据见 CP224 单独保留；浏览器完整可见、复测与首帧仍在验收；键盘同日实装 `-12→-13`（包 `029c193f…`，会话 688），WowType NPU `0.7.18.npu1-1`（lib `b307e90c…`）与 `dux-handwriting 0.1.0-1`，`Qkk` 55/110/18 均 0 改动、guard rc0；旧版见板端缓存 `vk194-{8,9,10,13}` 与 `~/.local/state/y900-keyboard-rollback/`，fcitx5 保留设置并重启一次、maps inode 相符；隔离公开 WAV NPU 六组通过，实机手写单横识别/提交、短按空格、长按左拖、全屏右移和安全区内“完成”回原焦点已验，Node 225/QML 122/helper 60/lint 通过；但 `-13` 贴底空格上拖有 niri 48px overview 手势抢夺，独立临时 hot zone 实证可消除且已退，不等于永久修复，`-14` 尚未装；CP227 三包已上线（键盘实机验收待续）：Dux 触摸手势/屏幕边缘拟设 0..48、默认 12 逻辑像素，0 关闭，未绑定边正常，已绑定边/角从落指优先，底部连续概览算绑定；弃用键盘 `SetDockEdgeZones` 绕过用户手势方案，预修 `-14` frame 包仅候选已作废；不外推深睡或键盘实机通过，不改判级。CP227：`-13` 浏览器首轮通过，证据 `R/cp91/field217/evidence/y900-live-key13-browser-accept-5{.log,-summary.json}`，实机 Thorium temp-profile 3×、真实两半顶 y476，8 阶段合成触摸全过（底框下沿 774→476 抬 298，同一展开期底→中缝→底→外点 298→0→298→0，顶框和真实地址栏 0，两半全框重叠 0、来源 `helper-rect`，原布局 634×770、既有窗、Bar/Dock 不变、外点清零），三次首次展开仍有 `not a trusted input layer` 后恢复，首帧仍待验；旧 `-5`/`-10` 反例仅作历史，不当作 `-13` 最终结果，UX4 整体仍部分/等待。CP227 主机验收（非板端现状）：`R/cp91/edge227/dux-evidence/unit-edge.log` 27/27、logic 与 lint 通过，旧 niri 不写未知键；`R/cp91/edge227/isolated-ui/acceptance-final.json` 与 `runs/final10/evidence/` 见真实 Dux 私有 headless 旧无字段 JSON 首启补默认 12、保留左右移动列和 OSD/连续，拖 24→Home 关闭→重置 12→拖 36 后关闭重开和重启均保留 36、真实 KDL 一致；`R/cp91/edge227/proof/evidence/summary.json` 见 headless niri 合成触摸+真实 `wl_touch` 29/29、16 份 KDL 验证，覆盖 3× 和旋转、绑定边角优先、Dock/窗口拖柄/全屏/键盘/多指、热改、取消后恢复和 End 恰一次；距底 39 逻辑 px 宽 12 归键盘、宽 48 归手势。此前仅主机验收；CP227 三包已上线：Y900 `b7de0c91` 用户授权单事务部署 niri `-10`（包 `9ba439b7…`、ELF `93000794…`）、Dux 7.14（包 `6e20fc65…`、ELF `2f89504a…`）、键盘 `-14`（包 `c628eb87…`），`Qkk` 17/35/60 均 0 改动，guard、双 validate、认证摘要通过，回退 `/var/lib/tb522fu/boot-loom9/desktop/edge227-deploy/{rollback,config-before}` 及 `edge227-inputs/`；有序 `droidloomctl stop` 一次→会话 688 注销一次、同 boot greeter 1368，用户现场确认重登后双半屏正常；不外推深睡或键盘实机通过。预修版 7.14 包 `3576d3d8` 作废，不纳入上线。重登实载与迁移（`R/cp91/edge227/evidence/board-18…20*`）：同 boot `b7de0c91` 重登、会话 1371，实际 niri `679542`（`edge227`/ELF `93000794…`）、DMS `679632`（ELF `2f89504a…`），JSON/KDL 自动迁移 12、保留左右移动列和连续底边/提示，DroidLoom 自启，0 失败单元，键盘已加载。键盘 `-14` 浏览器专项通过（`R/cp91/field217/evidence/y900-live-key14-browser-accept-2{.log,-summary.json}`）：Thorium 临时 profile、3×，8/8 严格通过，三次展开首次订阅无 WARN/retry，Dux 子进程 `679749` 映射库 inode `559247` 与安装一致；底框自然 y720 h54→视觉 y436 h54（抬 284），同展开期 284→0→284→0，中缝/顶框/真实地址栏 0，两半全框重叠 0，Bar/Dock 与自然布局不变，已清场；严格区分此前 `-13` 与本轮 `-14`，仅浏览器本项完成，不外推各应用；安卓与边缘通过结果见下。Android 严格 PASS（仅自建零权限 EditText，非 QQ）：`R/cp91/editcontrol227/evidence/{summary.txt,observe.txt,A1-result.json,A2-result.json}`，399 dpi、3×、标题栏 35、1272×770，首击与收回后同框第二击都抬 294 无累加，字段下沿 489.875 < 键盘顶 490.684，两片零遮挡，`geometry-rect`，两次首次订阅无未授权警告/重试，焦点保留、归零，恢复窗口记忆尺寸 634×735 并卸载清场；首次订阅整改在浏览器与 Android 两目标通过。板端边缘手势四项通过（`R/cp91/edge227/proof/device/evidence-cp227-device.log`，用户无需重复操作）：12 px 宽、距底 6 上划 18，概览 begin→update→end 恰一次、短划回落、下层未收到 down/up/motion/cancel（不穿透）；`touch_frame` 仅退出汇总总数 6，非分阶段实测，原日志保留；距底 39、中心、未绑定距顶 5 三次各收到一次正常 down/up、无概览；测试前后 SHA 不变并清场。入口系统设置→触摸手势→屏幕边缘→边缘触摸热区（0–48 逻辑 px，0 关闭保留绑定，默认 12，在 3× 是 36 物理像素，改后下一笔生效，不改触发距离；仅已绑定边角与底部连续概览独占）；设置页拖动/重启保留是主机真实 Dux 隔离测试，板端保持 12。贴底空格专项 PASS（`R/cp91/space227/{SUMMARY.txt,y900-live-key14-space-cursor-1.log,y900-live-key14-space-cursor-2.log}`）：同 boot `b7de0c91`、会话 1371、3×，隔离 Thorium textarea + 合成触控，距底实际 36.232 逻辑 px（非旧样本 39），长按 500 ms 不插空格，两次上拖都未触发概览；第一轮多步上拖先走就地移动光标 19→0 再进入光标板（保留观察）；第二轮一步越过触发线打开光标板后点 ↑ 光标 19→14、长度 19、焦点未丢，完成收回、外点收起键盘并清场。CP227 边缘与 CP226 空格误开概览专项关闭，不推及真人长稳或其它未验。 | 只验 3×，按虚拟键盘验收项补手指长稳和逐帧数据；UX4 其它实指长稳/逐帧等仍按原判据，不标通过。 | CP227 |
| UX5 | Dux 重启首开、Dock 两端点按 | 在机 | ✅ | — | 6171 首次开关成功、两端完整圆环。 | 不代替动画节拍。 | CP79 |
| UX6 | 抽屉同源开合与命中淡入淡出 | 在机 | 🟡 | P1 | CP159 圈尾消退 0–18 ms。-7.4 反向、收起、回收再开通过，开关 57.86 / 73.33 fps。CP145 跨线程重算仍有 75–117 ms 间隔。 | 冷开和回收后再开按实际呈现匹配 Dock，区分同步、渲染与提交后等待。 | CP183 |
| UX7 | 120 Hz 抽屉滑动与桌面帧调度 | 在机 | 🟡 | P0 | CP203 日用 3×：抽屉收键盘 113–120、开键盘 82–94 fps；窗口规则半宽 100–102、全宽 64–70 fps；监视器首滑最长 89 ms。CP208 已分离提交后等待和主线程长帧，局部模糊通过主机 EGL。 | 分开验 niri 局部模糊与监视器候选，复测半宽、全宽、键盘正反序、首滑、真实回显和长稳。 | CP208 |
| UX8 | Dux 顶栏亮度菜单：自动亮度 + 注视不息屏 | 在机 | ✅ | — | CP125 实机触摸注入验开关、1/5/10 秒、标准/柔和、手动暂停和恢复；Dux `cae001ca7` 将 `AmbientBrightness` 重新合入源码（此前只是 `ambient.patch` 打包补丁，重建时丢失），并在同一亮度详情快速设置加入注视不息屏开关、释放延迟（1/2/3/5/10s）与实时状态（`lenovoExtras` 插件设置与 `lenovo-extras-ctl` 同步）；host 无 Y900 内屏不会显示。 | 新 Dux 包/平板实机核对两行布局与触摸；释放延迟是写入间隔不是采样周期，感光见 SN1。 | CP125/Dux `cae001ca7` |
| UX9 | PowerUsageMonitor 弹窗内的旁路供电 | 在机 | ✅ | — | 仅本次合格 PD 连接可开，不再显示试用或倒计时。已有触摸启停和失联撤销实测；日用版已验菜单显示、关闭状态和不自启。 | 固件及实拔边界见 PM5。 | CP176 |
| UX10 | 交互负载下的特效、调度与热约束 | 在机 | 🟡 | P1 | niri 模糊缓存、半分辨率中间层及限时加速已上机，抽屉下层和还原均验。Dux 半精度阴影对照正文最大差 1，外缘差异可测。 | 比对帧时、内存与功耗，分开决定常开项。 | CP118 |
| UX11 | 过渡动画动态分辨率与原生还原 | 在机 | 🟡 | P2 | 250 帧渲染回归通过，候选在实板超过预算降至 2×、反向及静止回 3×，重开与原生图最大通道差 1。未证明常开有收益。 | 实板补减弱动画、锁屏及显示变化；对照常开收益，不降整桌面分辨率。 | CP138 |
| AI1 | HTP 跨冷启动可用 | 在机 | 🟡 | 等待 | 两次系统启动各 20 项通过：普通用户运算、停用撤权、恢复、空闲双域关断。 | 完全关机再开机验同一组，不把系统重启当断电冷启。 | CP92 |
| AI2 | Gaze 真实推理链调用 HTP | 在机 | 🟡 | P1 | CPU 与隔离 HTP 三模型的 Rust 调用合成样本对照通过；日用服务仍用 CPU。 | 验真实调用、识别精度、冷启与耗电；不能以合成样本启用认证。 | CP125 |
| AI3 | 唤醒后按需使用 NPU 中文转写 | 在机 | ⏳ | P2 | 现有 HTP 加速未验语音模型。原厂低功耗人声检测不等于中文识别。 | 先用公开普通话短句对照 HTP 与 CPU，验转写、首字、时延、功耗和释放，避免常驻主 NPU。 | CP206 |
| SEC1 | 原生 TPM 2.0 与可信启动度量 | 在机 | ⛔ | 等待 | Linux 客户端与高通 v5 对照未见错位。QTEE 有响应但 UID 81 无对象，QSEECOM 查名 −2；本次仅见 tee0，无 TPM 节点。 | 本 SKU 出现官方 TPM 服务、已加载 TPM 应用或独立 TPM 后，验能力、PCR 来源、跨启动解封和错误绑定拒绝。HWKM 与 Gaze 单列。 | CP209 |
| SEC2 | Gaze GTK 设置与授权 | 在机 | ✅ | — | 前端 0.6.2-6：前摄预览与左右转头提示按本人方向显示，真取流和不对称图卡已验；桌面入口保留已录入状态。 | 未替用户补录或做真人转头，锁屏认证见 SEC3。 | CP188 |
| SEC3 | 首次密码登录，随后仅 Dux 锁屏刷脸 | 在机 | ✅ | — | 用户已完成 Gaze 真人识别验收。CP186 口令与 HWKM 封存，CP188 前摄与录入，CP189 触屏及回车重试、无人脸超时后输密码、键入或灭屏取消扫描。 | 不重复真人验收，不用于开机或 sudo。改口令前重封或重录。下次自然先灭后合可补前摄末采（CP192）；误接受率、HTP 和原生 TPM 不在本项范围。 | CP204 |
| HDR1 | mpv 全屏 PQ 视频 | 在机 | ✅ | — | PQ 触发 10 bpc、BT.2020、EOTF 2 与 IPC；SDR 及退窗还原。 | 仅信号，面板测光见 D6。 | CP39 |
| HDR3 | 独立查看器 Ultra HDR | 在机 | ✅ | — | 6 张增益图及新增 PQ AVIF 经 hdrview 实测 PQ，普通 P3 JPEG 拒绝，退出回 SDR。 | 默认应用见 G5。 | CP150 |
| V1 | PiliPlus 日常入口与硬解换源 | 在机 | ✅ | — | CP41 的 3 个在线片源、10 段换源，另有 P4。日用弹幕跟随视频，1080p H.264 显示与解码丢帧增量为 0，niri DRM 忙时 32.21%。 | 不代表全部片源、长期负载或 4K 零掉帧。 | CP158 |
| V3 | PiliPlus 左侧亮度、右侧音量 | 在机 | ✅ | — | 2.2.1+5695 的 ARM64 日用快照已更新。实机合成触摸验左侧背光正反调、右侧音量、中间切全屏、关闭总开关、手调接管与恢复自动，键盘灯未变。 | 升级播放器需复核手势；本轮 H.264 解码丢 0 帧，手势组视频输出丢 9 帧。 | CP201 |
| APP1 | Miyu ARM64 安装及 OMP 模型接入 | 在机 | ✅ | — | 2026.12.1 用户级核心和 TUI；托盘注册和退出通过。27 个提供商、180 个启用模型，配置检查和默认模型真实单轮通过。 | 模型清单为同步快照，非全部模型连通性测试；增减模型后须重新映射。 | CP201 |
| UX12 | Dux 设置平铺与触摸首开 | 在机 | ✅ | — | 仅主设置窗从浮动改为平铺；首开免加载不可见页，监视器仍浮动。浏览不抢输入；点按、快捷键搜索、指定页、宽窄切换和关闭重开已验。 | 首开时间按 niri 登记窗口统计，列表长帧见 UX7。 | CP202 |
| UX13 | 全屏手势独占热区与主色预览 | 在机 | ✅ | — | niri -10 在落指时独占已绑定边角；Dux 7.15 拖动时按实际宽度着色。实机 3× 左右与底边 13/14/24/48 档为 39/42/72/144 像素，0 与未绑定顶边无预览；按住和透传通过。 | 变更绑定规则或缩放后复测独立角落、连续底边和下层输入。 | CP233 |
| UX14 | 控制中心部件触摸选中与调大小 | 在机 | ✅ | — | **用户实指确认已修好，已关闭。** 7.15 实机另验点选、右下柄 4×1→5×1、保存重开、拖回、同柄两指两种抬序无误改。 | 无需重复验收；仅控制中心编辑网格，不外推顶栏排列编辑器。 | CP233 |
| UX15 | 中转站与 X11、Wayland 跨应用拖放 | 在机 | 🟡 | P1 | Y900（boot `b7de0c91`）已实装并实载 niri -11（`7b0a223a…`, ELF `31437ce5…`）、Dux 7.17、Files r271.g07ee5770（`466797c3…`, ELF `1fb367c4…`）、桥 41674b25、插件 r10.g7034e6e（`219e7322…`）；`clearAtStartup` 原值保留、历史未清。实机验证：niri -11 触摸 DnD 原生 ghost 跟随手指（`grim -c`）；Dux Files r271 长按释放只保留选择/无菜单，双指轻点/双击空白区呼出选中项菜单，触摸长按拖出→边缘 peek→展开→落卡通过；拖柄层级重登后正常；QML 26/26 PASS。中转站文本/PNG 条目鼠标/触摸拖出至外部 Qt Wayland/X11 目标此前在 cc21c5e 下六项通过；测试条目/文件已清理。外部 X11 客户端→shelf 实机双向、r10 下 shelf 条目→外部目标未验。 | 补外部 X11 客户端→shelf 实机双向与 r10 反向拖出；host niri patch 待主线另合。 | CP242 |

## 跨组件 · DroidLoom 和图库

| ID | 能力 | 设备 | 状态 | 优先 | 实测与边界 | 下一步或重开条件 | 证据 |
|---|---|---|---|---|---|---|---|
| DL1 | 登录后运行、代理与微信平板模式 | 在机 | ✅ | — | CP52 用户确认平板登录；400 dpi、GMS、专用代理及单元有运行记录。CP215 只读快照：框架 480 dpi、微信主界面资源 585 dpi，不改全局；普通 QQ 9.3.95 已装，平板条件满足但未扫码实登。 | 重新安装后核对启动时点与专用路由。 | CP215 |
| DL2 | 微信公众号加载 | 在机 | ✅ | — | 保留应用级兼容路径，实测重进文章、滚动、返回，用户确认。 | 不外推为所有小程序或平行视界。 | CP53 |
| DL3 | 窗口返回键贴边和触控 | 在机 | ✅ | — | CP154：日用 -66 的 3× 普通与窄窗、边缘、取消、重按和两指通过；前版另验 2.5×。CP225：`R/cp91/window-theme224/evidence/accept/` 已核验标题栏中文与配色（比例中文无 tofu、dark palette 实拍匹配、无 R/B 互换）；返回 chip 正常/悬停/按下/松开后生效（松开返回 Android BACK，任务关闭焦点回 home）；实机 inotify 监听已在，实际换壁纸热切换尚未验；右侧原生 hover 不扩大到三态。 | 改标题栏布局或缩放后复验；实际换壁纸与右侧三态另按自然操作/单独证据补。 | CP225 |
| DL4 | 主目录五类文件双向可见 | 在机 | ✅ | — | 图片、下载、文档、视频和音乐逐对通过双向创建、读取、改名、覆写及删除；Android 侧为 shell UID。 | 不扩大应用权限，分享入口单独验 DL5。 | R/cp85/loom-files86-onboard.log |
| DL5 | Linux 与 Android 双向分享 | 在机 | ✅ | — | 两向选择、取消、单图、文本及多件实收，字节匹配，临时 URI 权限随接收页面关闭归零；54 个默认应用不变。 | 未固定默认程序的类型用「其他应用」；白名单到期与文件清理时间不同。 | CP94 |
| DL6 | 应用按需网络定位 | 在机 | ✅ | — | 测试应用实收非模拟且通过时效、精度检查的位置，撤权后请求线程归零；重启后仍为 location87。 | 应用仍需单独授权，不代表卫星定位。 | CP93 |
| DL7 | Android 原生 HDR | 在机 | 🟡 | P1 | 日用 -66：显式 PQ 静图和动态序列贯通 Android、DMA-BUF、niri 和 KMS，退回 SDR；系统仍不宣告 HDR 类型。 | 补普通应用自动协商及 HEVC Main10，不能以测试应用显式提交代替。 | CP154 |
| DL8 | 原神阴影方块闪烁排查 | 在机 | ⏳ | 等待 | 已保存 Miyu 的 ANGLE/Turnip 和原生 Mesa 两种 GLES 3.2 记录及画面尺寸；未证明根因，也未修好。 | 下次进游戏对齐实际渲染器和窗口尺寸，固定场景、视角和其它画质，仅切换阴影质量作对照。 | CP213 |
| DL9 | Android Activity Embedding 与 Settings 双栏 | 在机 | ✅ | — | 日用 -66 本地 supervisor 加 guard=false 与 Settings large_screen_opt=true；重启后 Settings 两个 Activity 同 task `isEmbedded=true`，1902×2205 拆 691/1211，实屏双栏通过；hwrng、400 dpi、tablet 身份保留。 | 只对自带规则/属性的应用生效；微信/QQ 无规则，系统级平行视窗需自研 framework 规则注入；升级 supervisor/wrapper 需同步校验哈希。 | CP220 |
| DL10 | DroidLoom 合成稳定性与 Monet 取色 | 在机 | 🟡 | P1 | `debug.renderengine.backend=skiavkthreaded` 在 Turnip 下导致 `GaneshVkRenderEngine` 析构访问已销毁 mutex(SIGABRT in `vulkan.freedreno.so`),crash buffer 累计 38 次(约每 2 分钟一次),造成 framework 重启/App 卡死退出及颜色异常;已从 runtime build.prop 和 `.mk` 移除,恢复 SkiaGL,重启后 6 分钟 RenderEngine crash=0、Settings 颜色正常;Monet `DroidloomMonet` overlay 在 cell 重启后丢失,overlay timer 由 120s 改为 15s 并已恢复取色。 | 用户确认颜色/长时间稳定性;见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md)。 | [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md); adb bugreport 2026-12-18 |
| G1 | 图库默认拍摄日期时间线 | 在机 | 🟡 | P1 | 用户级 gThumb 已安装，CP147 验 EXIF 优先，前台按日期倒序、显式打开和返回已验。 | 补无 EXIF 时间回退、跨日变更和异常文件。 | CP155 |
| G2 | 仅非空图册、封面与计数 | 在机 | 🟡 | P1 | 实机目录移动、删除和手动刷新后非空图册及计数更新。 | 补最新封面、重名、失联存储及恢复。 | CP155 |
| G3 | 本地人物分组 | 在机 | ✅ | — | 公开测试照片在平板前台分组、拆分、撤销、删除更新均通过；不使用认证模板。 | 只认分组链路，不代表泛化精度，不默认分发权重。 | CP155 |
| G4 | 场景分类、后台按需与批处理 | 在机 | 🟡 | 等待 | CP185 公开 53 图 CPU / HTP 首选一致，首选命中 40、前五 52。连续单张 4.30 / 0.86 秒，混批 4.37 / 1.03 秒。单张工作进程峰值 PSS 91.57 / 93.08 MiB，退出后均为零、cDSP 休眠。 | 仅余整机能耗：有独立累计输入电表后按同一时钟重采 CPU→HTP→HTP→CPU，核对电池净电流并扣相邻空闲。满电零净电流不能代替输入计量。 | CP204 |
| G5 | gThumb 内原生 Ultra HDR | 在机 | 🟡 | P1 | 日用入口两张增益图 JPEG 和一张 PQ AVIF 均通过窗口→全屏→窗口；普通图与退出回 SDR。 | 信号已通，仍需面板实测及混合窗口亮度对照。 | CP153 |
