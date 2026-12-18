# PM3 · Y900 / TB522FU 整机待机与唤醒方案

[进度](progress.md) · [矩阵](硬件能力矩阵.md) · [检查点](CHECKPOINT.md) · [源码与上游对照](findings.md#pm3-复位取证与显示恢复--cp212)

**CP244 更新**：真实 s2idle 已用 `panel230b` 保电模块修复（`keep_panel_on=1`，持久安装到 `/usr/lib/modules/7.3.0-tb522fu-loom9/updates/`）：trial boot 与持久化 boot 上真实 RTC `freeze` 均返回，`pm_wakeup_irq=251`，boot 未变，显示 PPS 不重发/双路 DSI 与触控恢复，背光保持。CP216 历史黑屏与下方停测记录保留作基线；五项目标仍 masked，G6 长循环/整夜/实屏人工首触未做，详见 CP244。

## 要交付什么

首选 **Linux `s2idle` + 高通分层空闲**。先做到单按唤醒后两半屏立即可用、会话保持锁定，再证明 APSS、CX 和 DDR 真正进入低功耗并降低整夜耗电。单独保留 `deep` 的可行性验证，不把切换菜单当成完成。

| 路径 | 实际动作 | 本板结论 |
|---|---|---|
| 现有锁屏、合盖 | Dux 锁定、灭背光，保持显示链 | PM2 已验收，作为日用退路。不是系统挂起。 |
| `freeze`，或选定 `s2idle` 后的 `mem` | 冻结任务、设备 PM、各 CPU 经 PSCI `CPU_SUSPEND` 参与分层空闲 | 主线。允许哪一档由运行树、QoS、设备和固件共同决定。 |
| `mem` + `deep` | 非启动 CPU 下线，平台经 PSCI `SYSTEM_SUSPEND` 交接给固件 | 独立支线。旧机日志停在 `suspend entry (deep)` 后换启动；目前不能作回退。 |
| 休眠到磁盘、混合休眠 | 写出、重载内存映像 | 不属于本目标，不启用。 |

这里的 **SS3 是高通系统域空闲态**，不是 PC 的 ACPI S3；Linux 的 `s2idle` 也不叫 ACPI S2。若 `s2idle` 达成整机低功耗与可靠唤醒，不为更换名称强推 `deep`。

## 1. 证据与定位边界

下文 `R` = `private/build/tb522fu-loom7/`（历史目录名），`K` = `private/build/tb522fu-debian/work/kernel/`，`L` = `R/hdr-mojito/kbuild9/inputs/port/`，`E` = `R/hdr-mojito/seat77.c9nvoiUF/`。`K` 是基础内核；判断日用版本还要叠加 `L`、启动清单和实载模块。

- **CP213 实机**：[重启前](private/build/tb522fu-loom7/cp91/sleep213/preflight.log)、[清醒 RTC](private/build/tb522fu-loom7/cp91/sleep213/awake-rtc.log)、[普通重启后](private/build/tb522fu-loom7/cp91/sleep213/after-normal.log)。`7.3.0-tb522fu-loom9`，`1fdf3734` → `d1cde49f`，USB 受电，`s2idle [deep]`，五个目标 masked，PM 0/0。RTC 相对闹钟子 IRQ 增一次；尚不能据此声称挂起可醒或节电。OS 侧 `d1cde49f` 成功、失败计数均从零开始。
- 两簇描述均为 **4133 / 9144 µs**（往返延迟 / 最短驻留），系统域只有 **0 / 0**。系统域普通 Usage 已有 196981，S2idle 为 0；`apss/aosd/cxsd/ddr` 四项计数、累计时长全零，ADSP 自身已有休眠记录。`qcom_stats/soccp` 只是列表中有此文件，驱动会预建条目、读取时才查 SMEM 607 / PID 19；空读不是零，更不是固件已接管。
- **为什么系统域有计数却没有 SS3**：原厂 `R/factory-gap-audit/fdt-stock.dts:260–307,796–814` 的两个簇都接到 `APSS_OFF`；`L/arch/arm64/boot/dts/qcom/sm8750.dtsi` 声明 SS3，但板级 `sm8750-lenovo-y900-acm.dts:1090–1093` 经 `0220` 删除引用。`K/drivers/cpuidle/cpuidle-psci-domain.c` 遇到没有状态数据的域直接返回，不覆盖 CPU 的 PSCI 参数；`drivers/pmdomain/core.c` 仍可记一次逻辑关域。只看节点名或 Usage 会误判。
- **实机反例**：[历史记录](private/build/tb522fu-loom7/resume82/archive/progress.md) L113–129、134–137、156–177。早期 `pm_test=platform` 已能触发重启，尚未进入 `s2idle_loop()`。loom7 `57a18fcd` 的 19.192 / 22.942 / 150.394 秒 RTC 回程没有四项系统低功耗增量；另一轮 `72a1cb43` 软件约 120 Hz、图像有变化，用户仍看到黑屏。loom8 `3678afbb` 完成 RTC 回程、Wi-Fi 已关联，随后换成 `c682b4c0`；末次 RTC 到下一内核起点估算约 49 秒，非精准复位时间。三种故障分开查。

| 本板状态 | PSCI 参数 | 延迟 / 最短驻留（µs） | 试验含义 |
|---|---|---:|---|
| CPU 0–5 / 6–7 C4 | `0x04` | 222 / 560；302 / 686 | 500 µs 上限允许两组 C4，排除 CL5、SS3 |
| 两个簇 CL5 | `0x01000054` | 4133 / 9144 | 5000 µs 允许 CL5，仍排除 SS3 |
| 系统 SS3 | `0x0200c354` | 7200 / 10150 | 仅恢复引用、满足条件且延迟预算允许时才可能被请求 |

`loom9.config:654` 和存档设备节点共同证实 `CONFIG_PM_QOS_CPU_SYSTEM_WAKEUP=y`、`/dev/cpu_wakeup_latency` 可用，纠正旧 `E/piano-pm/REPORT.md` 用基础配置得出的结论。`kernel/sched/idle.c` 和 `drivers/pmdomain/governor.c` 分别约束 CPU 和域。上表是允许范围，非强制选档；`/dev/cpu_dma_latency` 约束普通空闲，不能替代前者。以后先核对实际聚合值、关闭后还原值及生效的延迟表。

### 先能区分复位、挂死和失去画面

**G0 分两项，先证明能回去，再证明失败能留下信息。** 两项都不需要触发待机。

1. **独立回程**：对照 CP177，当前 Linux 内的 `kexec`、SSH 定时器或一次成功重启不算救援。核实离线可用的原日用镜像、启动选择、DT、模块和存储基线。在场人员能从无网络、无可见桌面恢复原启动，且主机能验证确实回到原链，才允许单次诊断启动。不把正在用的槽位改成试验版，也不拿 Android 槽当空位。
2. **跨启动证据**：用同一启动链做无挂起对照，先让主机收到本轮编号、启动 ID、阶段上限、镜像摘要和时刻。分别检查受控重启和回程演练后能否在早期取回同一标识，查原始 pstore、归档和上一启动日志。普通重启留存不保证断电留存。USB ACM 随控制器挂起，Wi-Fi 随 PCIe 停机；两者只能作边界回执。若需要跨复位定位 noirq 而留存无效，先解决独立记录通道，不重放已知复位组合。
3. **复位类型**：原厂有 PMK8550 两页 PON 历史，非现有重启模式寄存器。先核实只读入口；若缺，另做只读、限权诊断件，按[联想环形格式与短读约束](findings.md#pm3-复位取证与显示恢复--cp212)取两份一致记录，区分操作员强制复位、正常重启与异常事件。PON 不能定位 Linux 最后一个回调。未取到或无法归属当轮，原因记未知；不写 SDAM，不清历史，不制造崩溃测试。
4. **阶段定位**：诊断件在休眠前预分配定长缓冲，记录轮次、阶段、CPU、设备序号、入/出、返回值和丢记录数；先清醒生成设备序号表。noirq 与 CPU 空闲路径不做文件、网络、同步打印或新增总线访问。正常返回后导出；未验证可跨复位保留的 RAM 记录不当黑匣子。实际配置无 FTRACE，不能预设 tracefs 可用。任何记录丢失都不能据“最后一行”定责。

**CP213 已知边界**：普通重启后核验日用镜像、实载模块和上一启动 journal，原始与归档 pstore 都未取回标志。`R/cp91/sleep213/read-pon.py` 不用加载模块，通过现有 root-only regmap 定长读两页两次。历史是短环而非带时间戳的日志；先比较指针和未覆写的字节，再与主机预收编号、实际引导次数和 journal 核对。出现 `HARD_RESET` 不能单独定责。只在核实原 Linux 以外的回程后才进入会停设备的阶段；USB 引导器本身不是能复位卡死 CPU 的看门狗。

**CP214 实测**：`R/cp91/sleep214/`。引导器枚举在同一端口的 USB 3 伴随总线上，核对产品与槽位后回到 `aa683e33`，未刷写。`boot-diff.txt` 中两个 PS_HOLD 复位序列与两次引导一致，不能反推旧黑屏。`fr1` 在电池上报时提前结束；保留电池唤醒，等接电上报后再开始，`fr2` 完成 5.144 秒。看 `operation.log` 中实际时长、请求内唤醒计数、SSC 和新样本；两轮 `compare.json` 的 `accepted` 都只证明没有真实睡眠，不代表跑满冻结窗口。

**复位与看门狗口径（CP238）**：[Lenovo 官方 TB522FU 指南](https://iknow.lenovo.com.cn/detail/440350)第 10 页称实体电源+音量下同时长按 8 秒以上是强制关机，不是保证重启，也不是要求现在试。CP216 使用的是 `systemctl reboot`；[sleep214/boot-diff.txt](private/build/tb522fu-loom7/cp91/sleep214/boot-diff.txt) L19–23 记录 `PS_HOLD`，`HARD_RESET` 是类型或后续 PON。本版没有可证独立看门狗；CP213 pmsg 没找回，旧启动 journal 不能当作 pmsg。

## 2. 先解决能否醒来，再试更深的状态

### 2.1 显示、触控和锁屏单独验收

`L/drivers/gpu/drm/msm/msm_kms.c:370–389` 在 PM prepare / complete 调用 DRM suspend / resume。`L/include/linux/y900_dsi.h` 的保链条件要求新旧 CRTC 都 active，不能保证系统挂起时保链。即使只做到设备回调也可能丢画面。首次固定原生 3×、120 Hz、VRR 关、SDR，禁止自动切 30 Hz、额外注销、切 VT 或在请求前后重复 DPMS。

1. 登录页与锁定桌面分验。挂起前由当前界面确认已锁定，记两半屏标记、亮度和刷新率。用户唤醒时在**接回 USB 前**外部观察两侧不同位置出现新内容、首次触摸改变焦点，确认没有旧桌面闪现。闭盖或后台 RTC 轮保持暗屏，另用明确用户动作验首次亮屏；不能一边要求暗屏，一边以未亮判失败。
2. **先测而不改顺序**。给同一次开关屏编号，沿 `MSM prepare → 停扫 → 面板关闭 → DSI/DPU 停流`、`MSM complete → 双路 PHY/PLL 与 DSC → 面板开启 → 首帧 → 首触` 分别对时，记录实际先后，不假定所有回调都会发生。同一编码器的桥在 disable 时逆序执行。当前面板由 DSI1 发同步命令，关屏查 `0x28 → 20 ms → 0x10 → 120 ms`，恢复查 `0x29`，均保留原始返回值；面板可能报错却返回 0，背光成功也可能覆盖开屏失败。只在已有上电窗口内取双路首个 DMA、FIFO、CTL、欠载和清错前状态，比较解冻后第一帧。不额外唤醒硬件取样。
3. **按首个差异选修复**。触控分支先核 `0x11` 前状态、50 ms 持锁和未完固件工作。`R/cp91/touch/src/nt36536.c` 已在 `panel_disabling` 停扫，`panel_enabled` 后恢复，不整套覆盖为 CI122 的 prepare 恢复。分验仅 disable/enable、完整断电和失败回退，核实一次排队、首次有效输入及无残触。旧日志的 0.7 秒左右是恢复工作耗时，不是首触实测。保留 GPIO162 下降沿和 CP198 模块清单。
   - 若 DCS 或首帧先坏：从 `E/sleep/candidate/` 拆分 DPU 停流、双路关视频与保电重发显示命令，逐项对照；CP95 组合在 CP96 已撤。保电若有效，另测保留的电源、带宽及待机代价。不得强控复位脚，也不以关闭整个 MDSS 作修复。
   - 若寄存器、帧计数正常但实屏无图：保留黑屏反例，比较接电与离电的同阶段时序，不升档。排除 CI123 的延后视频使能；同板已在冷启动即黑屏。单独记录首次重绘后和延迟数秒才出现的错误。
4. 优先让合成器按一次正常 PM 路径恢复。仅在证据显示内核恢复过早时，再对照原厂 Android 的“任务解冻后恢复画面”：明确谁保存、恢复原子状态，避免内核和 niri 各开一次。以锁屏先于可见内容、无旧桌面闪现、按键释放不二次灭屏为硬条件。

#### CP228–231、CP235：不改供电树的独立面板候选

更正旧组合的判据：CP95 是 MSM 停流排序、双路关视频和面板保电三项一起试，只证实控制器恢复，已在 CP96 撤回。CP228–229 的两处父电源描述问题另案处理，见[供电证据](findings.md#显示供电与启动边界--cp228229)。不能据此直接给共享电源常开投票。

| 状态 | 由谁决定 | 必须满足 |
|---|---|---|
| 冷启 | BOE 面板驱动 | 仅加载时显式开启、无 reset 的 BOE 生效。沿用供电顺序、初始命令、PPS、压缩；全部成功才可保留。准备失败后即使再收到 enable 也不发命令。 |
| 暂时关屏 | DRM core、面板、MSM 分别负责 | 触控先停、外置背光关闭；保留面板的三路引用，不发显示关闭或入睡命令；双路 DSI 和 DPU 仍正常关停。不阻塞触控，也不让面板接管背光。 |
| 再启 | 面板 `enable` | 两路 host 已启用、视频提交前，由 DSI1 发一次同步 `0x29`，成功后沿用 20 ms。错误交回 DRM，不能以背光结果覆盖，不能重复初始化、重试或叠加引用。 |
| 最终退出 | 面板驱动 | 分开验已关屏及仍在显示时的退场，不能抢在停流前断电；释放实际持有的供电引用。CSOT、带复位、参数关闭及既有保链切档路径不改。 |

**仅离线通过**：CP230 第一版不再使用。第二版对每路电源区分持有、已释放和未知。释放失败可能发生在扣减引用之前或之后，因此不重复扣减，不继续断开其依赖；准备失败后即使桥继续调用使能，也不向面板发命令。见 [153 项回调与构建检查](private/build/tb522fu-loom7/cp91/panel230b/evidence/verify-full.log)。面板保电不阻止触控恢复时重刷共享芯片，不能用触控日志推定面板恢复。

**只保留 CP235 作为待验单次包**：[15 项离线验证](private/build/tb522fu-loom7/cp91/panelguard235/selftest.log)。CP231 将持久配置的消费放在 `ExecStartPost`，前序若失败会留到以后。新版在首个有效 `ExecStartPre` 即摘除，后续只接受同一启动及同次服务调用。若尚未执行 Pre 就掉电，配置仍在，不能把再次启动当作已恢复日用。应按实际加载的模块与参数验收，而不是看服务是否成功。该包不带 MSM 诊断，另备的[双路观测](private/build/tb522fu-loom7/cp91/bonded235/evidence/verify.log)只识别同一次启动中初始化和单条显示开启命令，不推断面板接收或亮屏。

**清醒验证如何排除空操作（CP237）**：在同一已锁定会话核对 [实载与撤回](private/build/tb522fu-loom7/cp91/receipt235/selftest_r2.log)，实载、磁盘残留、systemd 缓存分开判；三项不全通过就停。即使实载和磁盘已是日用七条，[PID1 仍缓存 51 的样例](private/build/tb522fu-loom7/cp91/receipt235/r2/results/r2_cached_51_only.json) 也会被拒：旧 `51-hardware-once.conf` 可留在 systemd drop-in 缓存，不能与磁盘或实载混判。只有模块索引 service 的启动作业确实结束、单元为 `active/exited/success`、后续 VI 完成、磁盘日用七条且 51 已消失，才可按授权在外部做一次 `daemon-reload` 后重查七项；不得在 `ExecStartPre/Post` 中或服务启动时执行，也不能当作本次动作已执行。日用侧键关背光或登录交接不能作对照。niri 关输出会清 CRTC，开输出在提交下一帧时重建。保电版必须有本轮 `panel_disabling`、`panel_enabled`、两路 `DISPLAY_LINK start` 增量，且不再发初始化 PPS。触控恢复工作异步执行，完成记录和首次有效输入分开判。外部必须看到暗下去和两半不同的新内容，不能把保留的上一帧当作重绘。软件不足：[清醒自测](private/build/tb522fu-loom7/cp91/awake238/selftest.log) 43 项全过但含历史 CP216 拒绝；仍只覆盖同轮顺序、观察要求与判据，不能代替实屏与首触。

**显示与触控边界（CP239）**：`K/drivers/gpu/drm/drm_panel.c:258–275` 为 enable→背光→follower `panel_enabled`；`R/cp91/panel230b/candidate/panel-novatek-nt36536.c:293–315` 在 `0x29` 成功后触发 follower，`R/cp91/touch/src/nt36536.c:2106–2137,2242–2282` 排队后 `msleep(500)` 才重刷；CP216 `round/kernel.log:49–87,108–138` 下载 `217241 us`，不据此称首帧、首触或共片已证。原厂面板 GPIO98 / 触控 161 不申请。`K/drivers/gpu/drm/msm/dsi/phy/dsi_phy_7nm.c:1242–1257` 已有与 `ad98aa1f1119` 等同的首启 `0xc0`，CP216 主路 `0xc0`、副路 `pll_off`，勿重复补；`K/drivers/usb/dwc3/dwc3-qcom.c:346–369` 固定 peripheral 的 HS-PHY not in L2 是告警、不是错误返回，不消音。

**通过条件**：离线只证明回调和构建。DRM 的 `void` 桥不把面板错误完整返回 PM，命令成功也不能证明另一侧已经接收。后续只有在独立回程可用、获准单次启动并能观测实屏时，才单验清醒显示链。看左右两半各自更新、首触有反馈、锁定保持及撤回后日用链完整。黑屏、花屏、缺半屏或缺证立即停，不再反复灭亮、不做 DCS 读探测；清醒通过也不自动放开 `devices`。保电对整机功耗的影响另测。

### 2.2 SoCCP 是首要深档假设，不是已证实的本板根因

[Armada 的 SM8750 修订](https://github.com/armada-os/armada/commit/cacf1e3abfce25c93db6b79e1637e3f0a37d4f7b) 指出早期 SoCCP 固件可能停在 D0，没有自己的总线带宽请求；在系统互连撤票时可能无法唤醒。其方案是为 SoCCP 自己保留带宽，加载厂商固件，确认 D3 后撤票。它解释不了已经发生在设备回调阶段的所有故障。

**本机固件来源已核对（CP236）**。`private/firmware/extracted/vendor/firmware_mnt/image/soccp.mbn` 为 565192 字节、ELF32 RISC-V，入口 `0x9ec00000`，两个 LOAD 段在 `soccp_mem` 的 `[0x9ec00000,0x9ed80000)` 内。[两槽记录](private/build/tb522fu-loom7/cp91/sleep213/slot-digests.log)与[提取件摘要](private/build/tb522fu-loom7/cp91/sleep213/host-source.sha256)显示：SoCCP `c0d6910a…`、ADSP/CDSP 与两份 DSP 设备树的 `.mdt` 均匹配 `modem_b`，均不匹配 `modem_a`。这是 CP213 的历史采样，不代表签名获接受、已加载或已进入 D3。改动引导前须复核版本；不分发固件。

**离线装载条件（CP237）**：[整包解析](private/build/tb522fu-loom7/cp91/soccp-fw237/out/verify_firmware.log)通过。按现行模块装载顺序，固件应在换根后的 `/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/soccp.mbn`，无需拆包或放入早期根；若以后改为内置或提前探测则重审。不能套用需要第二份 DTB 固件并假定已经启动的异机描述。[诊断 DT](private/build/tb522fu-loom7/cp91/soccp-dt236/verify.log)复用现有 TCSR，保留 `0220`。能通过冷、热合并不表示能直接塞回内核：多出的 910 字节会覆盖相邻数据，必须重建嵌入对象并重新链接。没有生成新启动镜像。

| 接口 | 原厂 Y900 证据与候选要求 |
|---|---|
| PAS、内存、时钟 | 原厂 FDT L551、17133–17155；同平台厂商驱动给出 PAS 51、崩溃 SMEM 656、自动启动。使用本板保留区、XO、CX/MX，保留相邻 ADSP DTB 与独立 SDI 区。`firmware-name` 按已有目录设为 `qcom/sm8750/lenovo/tb522fu/soccp.mbn`，核对早期根和实际加载路径。 |
| SMP2P | 原厂 FDT L1030–1051：IPCC 46 / signal 2、SMEM 617/616、remote PID 19、看门狗 SPI 167。按名称核对入向 fatal/ready/handover/stop-ack/pong = 0/1/2/3/9；出向 stop/wakeup/sleep = 0/10/9，方向不能混。 |
| D 状态 | 复用板上 `tb522fu_tcsr`，基址 `0x01fc0000` 加 `0x1a000`。不另建重叠 syscon，不动 `0x19000` 的 SCM 用途。D0/D1/D3 位为 `0x2/0x4/0x8`；厂商主动唤醒另核 spare `0xda0024`。只在已证明安全的驱动上下文读取，不直接写寄存器。 |
| 互连 | 首版只实现证据闭合的 `MASTER_SOCCP_AGGR_NOC → SLAVE_EBI1`，两端 `QCOM_ICC_TAG_ALWAYS`。1200/1200 kB/s 是 Armada 启动保护候选，非原厂常驻值。原厂第二路 `rproc_cnoc` 的 provider 与 ID 所属表不符，联想 Q6 查找的第二个名为 `crypto_ddr`；未找到其他消费者证据前不移植该路，不混用编号。 |

**CP214 实测**：`R/cp91/sleep213/{dstate-verified,bw-validated}.log`：清醒读数三次 D0。1200/1200 kB/s 请求和释放在互连框架可见，不能证明 RPMh 已写入睡眠票、SoCCP 进入 D3 或常驻该带宽能防止重启。仍保留 0220。

**消费者与 D0 口径（CP238）**：[原厂与实际消费者核对](private/build/tb522fu-loom7/cp91/soccp-users238/findings.json)显示，原厂 SoCCP phandle `0x472` 只被厂商 GMU、hw-fence、SDE 引用；日用合并 DT、`K/L` 的 msm/GMU/DPU/hw-fence 代码及已载日用模块均无 SoCCP 消费者，也没有 SoCCP PAS 或 `msm_hw_fence`。因此当前 Linux 侧不允许在没有用户时盲加首个使用者/最后释放握手，G4 的生产者保护可只按现有证据设计；原厂 Android 的依赖与硬件/固件级自治消费者仍未证明，不能据此判为不存在。清醒读 D0 只表示状态值，不证明所有权、PAS 可接管或固件归属，仍需额外的所有权、鉴权、ready、handover 与 D3 证据。

**CP239 离线进展**：`R/cp91/smp-replay239/out/` 的 0569 回放 29/29，旧父/ready 计数 4445/4443 无协商实证。`R/cp91/soccp-pas238/r5/` 42 个实际函数切片 ASan 通过；未发布/旧高/早到不能撤票，不许解锁 `0220`，尚未实测，未准入挂起或切档。

**改造顺序**（旧 `E/piano-pm/candidate/0001–0003` 仅作对照）：

- 在 `0220` 仍生效时先验证原始 D 状态、探测依赖和独立带宽请求，不动 SS3。保留 `qcom_q6v5.c` 加载期间的临时高带宽请求，与 D3 前的保底请求分开计账；前者在 handover / unprepare 清零，不得顺带清掉后者。`of_icc_get()` 缺属性可能返回 NULL，而 `icc_set_bw(NULL, …)` 返回成功；必须核实真实路径、请求及返回值。
- 先分支：若原启动已稳定 D3，核实所有权、真实带宽和运行期转换，不为复现别机假设强制重载。若为 D0/D1 且证据支持接管，才在独立启动中接入匹配固件。逐代记录 PAS 鉴权、ready、真实 handover IRQ、D3 与撤票结果，处理迟到或先后颠倒。`attach` 会预置标志，`stop` 也能补调 handover，不能作为 IRQ 证明。`.prepare` 只复核，不在 noirq 等状态或投票。
- 状态归当前固件代和持有者。撤票成功才清除持有记录；下发失败后即使软件请求已回滚，硬件仍记未知。超时、崩溃或重启先作废许可；重新启动前重新取得保护。鉴权失败、状态歧义、失去应答、旧代 IRQ、撤票失败一律不许 SS3。已进入同步关域后不临时改互连；保底请求也不是允许挂起的依据。
- 原厂 GMU、硬件围栏、SDE 都引用 SoCCP（L28491、32578、32606）。检查 Linux 实际消费者，不凭引用强造依赖。若证据表明存在活动请求，再接厂商首个使用者唤醒、最后一个释放才休眠的握手，核实 D0/D1 + spare、D3、出错退回和引用计数。未经验证不发盲目状态切换。每次复核 GPU 提交、显示、ADSP 音频/电池、cDSP/相机及其它 PAS 实例。

### 2.3 其它资源按证据分别处理

- **RPMh**：`K/drivers/interconnect/qcom/sm8750.c` 中 SoCCP 经 aggre2、SN3、SN0、`qnm_snoc_sf`，PCIe 经 SN4、`qnm_pcie`；下游共享 SH1、LLCC 与 EBI，不能用 PCIe 票代替 SoCCP。核对同步完成、各消费者、AMC/WAKE/SLEEP、`rpmh_flush()` 和拒绝数。`bcm-voter.c` 的 keepalive 不保证 SLEEP 有票，WAKE 与 SLEEP 相同也可能不产生差异命令。先分清硬件 solver、genpd `PRE_OFF` 或 CPU PM 回调，不能凭单张 `interconnect_summary` 归因。
- **GCC/CX 与 PCIe**：先保留 `L` 中 PCIe 控制器、PHY、USB 主域和 PHY 的四处 `PWRSTS_RET_ON`，不批量移除保留或 `clk_ignore_unused` / `pd_ignore_unused`。若证据指向父域，再按 `0222–0224` 一组核验 binding、`.use_rpm`、GCC→CX。旧 `0004` 依据 `PWRSTS_OFF_ON`，不是 loom9 可直接套用的版本。只有链路证据要求时再分组验证 DWC 停链后的带外唤醒、保链时控制器和 QMP PHY 的 awake path。仅当实际根端口宣告热插拔且缺原生接管导致 D3 被拒，才测 `HOTPLUG_PCI_PCIE`。不固定 PCIe 最低 OPP、不人为锁 DDR、不热卸 Wi-Fi。
- **传感器先过 freezer**：核实 `R/ssc/ssc-freezable.patch` 的实载版本。在有正常订阅时检查同一 `SENSORS_PD` 反向调用跨冻结继续，解冻后有新样本、申请和释放配对，监听进程没有重启或重复应答。若仅在普通信号或通道断链时丢应答，再成组评估上游 FastRPC 恢复补丁。不得用重启传感器服务掩盖失败。
- **ADSP 唤醒**：若有重复中断、SSC 活动或 DSP 不休眠，才按原厂 L918–929、1053–1059 与 Denial 试验 `sleepstate` 出向位 12（准备清、撤销或恢复置回），`sleepstate_see` 入向位 0（短保活 200 ms）。分别检查子 IRQ、父 IPCC 转发，不开全组 DSP 唤醒；与 SoCCP 位 9/10、语音唤醒无关。
- **仅按异常开启分支**：UFS 查恢复首个超时、文件系统和错误处理；USB 查 DWC3/PHY/L2 与接线影响；WCN 查根端口、MHI、ath12k、蓝牙串口；SoundWire 查时钟恢复、六路反馈和双麦。对比 16 个互连同步点和异常顶格请求，避免把相机供应者未就绪当作 DDR 调频问题。日用空闲与无外设的最小场景分开记录，不能以禁用必要硬件过关。

## 3. 唤醒源和桌面行为

| 顺序 | 硬件路径 | 如何证明 |
|---|---|---|
| RTC | PMK8550 `rtc@6100`，alarm `0x62:1`，`rtc-pm8xxx` | 先在清醒态验证相对闹钟读回和 IRQ；不依赖 1970 年的 RTC 日历，不覆盖已有闹钟。睡眠轮确认时刻、IRQ 增量和同一 boot。 |
| 电源键 | `pon@1300:pwrkey`，`0x13:7`，`pm8941-pwrkey`；与 RTC 共用 SPMI `periph_irq → PDC 1` | 进入稳定睡眠后短按一次，必须早于备用 RTC 且闹钟 IRQ 未增加。分辨父 IRQ 与子 IRQ，核实 wake arm 结果和按压/释放配对；Dux 不能把唤醒键再当成一次关屏。 |
| 掀盖 | `lid-gpios` TLMM11 → PDC76；检测脚 43 → 95、UART wake 108 → 133 是另外两路 | 已有 `SW_LID` 不等于睡眠唤醒。核对实装驱动，基础 `lenovo-yoga-keyboard.c` 只注册双沿与输入报告。若未设 wake，给盖信号单独配对 arm/disarm，闭盖入睡只接受开盖，恢复重读并去重。皮套、真键盘、未装三种分验。 |
| 其他 | Wi-Fi WAKE# 104 → 132，触控 162 → 109，蓝牙、USB、充电线、传感器 | 每次只加一个可选来源，校验误唤醒、无业务时反复退出与关闭后恢复。首版不依赖这些唤醒。 |

`pm_wakeup_irq`、`/proc/interrupts`、`wakeup_sources` 和事件先后共同判定，按驱动和硬件号匹配，不写死 Linux IRQ、eventN、cardN 或 remoteprocN。仅有共用父中断、多个同时命中或钟已到期均记“来源不明”，不得计作按键/开盖成功。定时维护唤醒与用户唤醒分开；合盖时不得因为 RTC、网卡或插电自动点亮并解锁。

**唤醒 IRQ 诊断（CP239，仅主机）**：`R/cp91/wake-irq238/evidence/` 的 off/on 与 ARM64 对象通过，仅能与阶段补丁共同 `apply --check`，未实测；不得当作唤醒成功或准入挂起。

**注意电源键的补发与唤醒口径。** [lid/tb522fu-power](private/build/tb522fu-loom7/cp91/field190/lid/tb522fu-power) L218–255、316–327 的 swayidle `timeout 20 ... resume` 是再次活动，不是 `after-resume` 或 logind 系统唤醒（见 [swayidle.1.scd](https://github.com/swaywm/swayidle/blob/master/swayidle.1.scd) L41–57）；[vol205](private/build/tb522fu-loom7/cp91/field199/vol205) 的 power press/release 及实体音量上组合仅在解锁时截图，与强制关机不同。`pm8941-pwrkey.c` L174–185 可在松键时补发按下；spawn 没有原始物理身份与时间，`power/wakeup=enabled`、一对 `KEY_POWER` 或接回 USB 后亮屏都不证明是它唤醒的。按下、松开分别跨越恢复边界，以及恢复后快速再次短按，三种时序单验。不得增大 0.35 s 吞键，须证实本轮来源并配对，快速下一按及非电源键唤醒不能吞。只消费与本次已确认唤醒关联的输入；若闹钟先到，按 RTC 回程保留，实体唤醒不通过。不要把唤醒、截图或深睡判为通过。

## 4. 实施清单：每一关都可停

以下为计划验收门槛，不是已取得的成绩。首轮只允许主线独占、有人可复位的单次试验。每个独立候选都需重新通过相关前置关卡，禁止自动循环重试。

| 关卡 | 操作和唯一变量 | 放行条件 |
|---|---|---|
| G0 回程和留证 | 交还后先只读核对 CP174 的 `R/cp91/irq174/loom9.img`（前缀 `f79b0a99`，比完整 SHA）、当前分区、合并 DT、0280/0292、CP198 `02214416`、锁屏与存储。按第 1 节先演练回程和留证。 | 未证实可回日用，止于清醒观测。能恢复但不能定位重启，不进入已知高风险回调。 |
| G1 清醒对照 | 无写入负载、无游戏、无在用相机/录音、无旁路；核实抑制器，安全释放可移动介质。保持预定驱动，分接线/电池测背光锁屏、RTC、按键、实屏和各外设。 | 与原状态相符；无存储错误、崩溃或异常热状态，能取得独立实屏证据。没有额外 PM 操作。 |
| G2 设备回调 | 原值归档，先串行。`freezer → devices → A/B 边界 → platform` 分次独立回程，每步先验实屏、传感器和延迟故障；A/B 是诊断候选在本板 `s2idle` + `pm_test=platform` 内的中止点，不是 `pm_test` 选项，见下表。 | `freezer` 至 `platform` 均不算真实睡眠；人为中止单列。`processors/core` 不用于 s2idle。不重放未定位的复位组合。 |
| G3 受限真实待机 | `0220` 不动，`pm_test=none`，明确 `freeze`。相对 RTC 约 20 秒，分别只允许 C4、允许 CL5，再延至 150 秒。每档先登录页，再锁定桌面；每种接线条件独立。 | 每次一个请求、同一启动、来源匹配、真实睡眠时长与目标相符、CPU/簇增量符合约束、无未解释的频繁重入。只说明受限恢复，不算 SS3。 |
| G4 接管与复测 | 仍保留 0220。清醒核原始状态、所有权和保护票，按 2.2 决定是否需要 PAS 接管，按 2.3 单测有证据的资源。 | 每一改动重验 G1–G3 和冷启撤回，D3、带宽、负载后回落和异常拒绝均可证明。不将单独修复 PCIe 计为系统功耗通过。 |
| G5 系统域 | 在独立诊断版按下述顺序恢复 SS3 引用。先限制普通空闲，再比较相同门控下禁止与允许 SS3 的结果。 | 启动到放行前无 SS3 请求；实录最终 PSCI 参数、返回、拒绝和系统驻留。无驻留回资源分支，不把许可当成功。 |
| G6 使用验收 | 先 RTC，后实体电源键、开盖，备用 RTC 晚于人工目标至少 30 秒。回到原 `pm_async`，加回日用驱动、DroidLoom 后台和正常锁屏；电池和接线分别验。短轮通过再做 10 分钟、1 小时、整夜。 | 同版两次独立启动，短轮至少 20 次（电池/接线 × RTC/侧键各至少 5 次），掀盖另验。任一失败停止；最后两轮独立 8 小时电池验收。 |

### G2：如何把旧的 platform 重启缩到一个阶段

| 停止点 | 本轮新增范围 | 回程和判读 |
|---|---|---|
| `freezer` | 进程冻结、SSC 等待 | 监听和订阅原地恢复；无设备挂起。 |
| `devices` | 含 DRM prepare/complete、普通设备回调及侧键 wake 设置 | 此时还没给 RTC 走通用 wake IRQ 设防。先确认屏幕和首次重绘，不以 RTC 未命中判错。 |
| A：late 后、noirq 前 | 诊断版在 `platform_suspend_prepare_late()` 成功后、`dpm_suspend_noirq()` 之前单次中止，经 `Platform_early_resume` 回退 | 不调用未执行过的 noirq 恢复；旧版“第一个 noirq 回调取消”实际还覆盖 IRQ 设防和普通 IRQ 挂起，两者不同。见 [CP238 候选](private/build/tb522fu-loom7/cp91/pm-boundary238/candidate/0001-pm-boundary238-y900-s2idle-platform-stops.patch)。 |
| B：noirq 入口、首个 noirq 设备前 | 先做 `device_wakeup_arm_wake_irqs()`、`suspend_device_irqs()`，立即用 `resume_device_irqs()`、`device_wakeup_disarm_wake_irqs()` 逆操作配平，再单次中止并只走 `Platform_early_resume` | 不启动任何 noirq 设备回调或异步叶子；不再走 `dpm_suspend_noirq()` 的二次回退。人工取消只认预期诊断点的一次错误；`dpm_noirq_irqs_enter()` 复用同一组入口原语。 |
| `platform` | 剩余 noirq、平台准备、相反次序恢复 | `TEST_PLATFORM` 在 `s2idle_loop()` 之前。核对最后成对回调、首次缺失、首帧及延迟故障；不开放 G3 直至每段均可解释。 |

**CP238 边界**：[行为测试](private/build/tb522fu-loom7/cp91/pm-boundary238/evidence/behavior-tests.log)与[对象构建](private/build/tb522fu-loom7/cp91/pm-boundary238/evidence/build-objects.log)仅主机离线通过。候选仅对本板 `lenovo,y900` 的 `s2idle` + `pm_test=platform` 生效；正常 suspend、其它板、非 idle 状态与休眠路径不变，`pm_test=none` 仍进 `s2idle_loop()`。A/B 的 `EARLY_UNWIND_COMPLETE` 日志只证明阶段回退完成，不证明设备、显示或完整系统挂起。实际回退来自 `prepare_late` 或 noirq 设备回调返回的 `-ECANCELED` 时按原始错误路径处理，不当作人工取消。待测不等于允许上板：仍保持停测与 0220，不能据此启动挂起或把旧复位组合当作回退。

`0260` 的 thaw/restore 和 `0261` 的 restore 并非这条 `PMSG_RESUME` 路径。若定位到具体回调，先区分进入、回退、正常恢复，再按设备依赖修正，不按序号跳过驱动。

### G5：系统域只在本轮授权时放行

1. **同条件对照**：先保留 0220，对单独的 `system_pd` 评估 `GENPD_FLAG_RPM_ALWAYS_ON`，观察普通空闲、RPMh PRE_OFF、性能和耗电是否改变；再用同样的约束恢复 SS3 引用。该标志不能阻止同步关域，不能单独作为安全条件。不得向已有 `apps_rsc` 设备叠加第二个 genpd 通知器。
2. **内核默认关闭**：诊断版只在本板系统域的同步选态处加入许可判断，保留原 QoS 和 RPMh 否决；拒绝须在 `PRE_OFF` 和写入 PSCI 域参数之前生效，而非仅改日志或最后替换参数。许可仅关联本次 `freeze`、本代 SoCCP 和完整预检，且必须正处于 `S2IDLE_STATE_ENTER`。清醒阶段完成可阻塞的检查；空闲路径只读取已发布状态。撤销、唤醒、故障、代变化和退出均作废；不留跨轮常开开关。
3. **负对照**：普通空闲、`pm_test`、未授权且延迟充足、已授权但 500 / 5000 µs，均不得发出 `0x0200c354`。区分条件未到、门控拒绝、RPMh 拒绝和固件拒绝。确认不影响 C4、CL5 的既有选择。先确认无请求，再允许一次以 RTC 兜底、上限覆盖 7200 µs 的独立短轮，不直接测无限制整夜。
4. **结果归因**：保留每 CPU 最终参数、Linux 返回和能取得的固件结果；另记 `s2idle` 重入、域拒绝、硬件时长。没有系统请求查拓扑、各子域、QoS 和门控；请求被拒查首个失败层；已返回但无 APSS 驻留查真实进入与统计；APSS 有而 CX/DDR 没有查互连、时钟和其他子系统；CXSD 有而 AOSD 没有再查 AOSS。每轮只改变有证据的一项。

### 请求与回程记录

**每轮记录**：主机预收编号、boot ID、镜像和 DT 摘要、实载驱动、锁定状态、供电/温度、RTC 所有权、QoS、PM 原值。只设空闲 RTC，按其 `since_epoch` 核对相对闹钟。参照 [Android SystemSuspend](https://source.android.com/docs/core/power/systemsuspend) 读 `wakeup_count`，复核抑制器、锁定、唤醒源和剩余时间，原值写回成功才发一次无缓冲 `freeze` 请求。已变、超时、写入失败均取消，不重发。请求结果未知时保留兜底，先确认是否回程。旧 `R/loom7/sleep-gate.py` 写死旧版本和设备号，不直接复用。

**每轮醒后**：先记录内核退出、首个有效画面、首个可操作输入、锁定状态和电源连接，再在约 10、60、120 秒核对同一启动和错误增量。检查两路 DSI、触控、Gaze 密码回退、Wi-Fi 真实流量、蓝牙、传感器、充电、GPU、音频保护、双麦和存储；只在独立业务轮打开相机、音频等。初期目标：短按至可操作锁屏 P95 ≤2 秒，零重启、黑花屏、自动解锁、文件系统错误或持续失联。用户唤醒不应等待网络。

## 5. 睡得多深、耗电多少

- **分四列记录**：内核回程；谁唤醒、实屏能否操作；硬件驻留；电池能量。任一列缺失保持未验。真实短轮要求同一启动、一次请求、`success` 增量 1、`fail` 及分阶段失败增量 0、无新错误；`pm_test` 也可增加成功数，`last_failed_dev` 可保留前轮失败，必须另有实际驻留证据。空闲回调即使失败也可增加 `s2idle_usage`，不能单独采信。
- 同一 boot 的 `Δ(CLOCK_BOOTTIME − CLOCK_MONOTONIC)` 对照 RTC 和外部时间；采 CPU 的 `s2idle_usage/time`、genpd 的 S2idle/Rejected、`apss/aosd/cxsd/ddr` 和 `ddr_stats` 的前后值，分开记录 SoCCP/ADSP/CDSP/GPU/display。区分总计数上升、真实停留时长和频繁唤醒。若原配置未编 FTRACE，诊断版才加最小阶段计数和 PSCI 请求/返回记录，关闭高开销探针后再测电。
- `qcom_stats` 的累计时长以板端核对过的时基换算（历史为 19.2 MHz，换核复核），读取时已补算未退出的区间，不重复加。分域驻留率 = 各自累计 tick 增量 ÷ 时基频率 ÷ 实际睡眠秒数，不相加。`ddr_stats` 可能触发 QMP `freqsync`，只在窗口边缘取样。记录采样前后时刻和边缘误差；缺失、回绕、跨启动、超误差先判无效。要求有系统域实际请求、可靠的 APSS 与 CX/DDR 低功耗时长和独立耗电佐证；不能由 ADSP 休眠、DDR 降频或单次退出推断。
- 在相近起始电量、温度、网络、蓝牙、键盘灯与后台条件下，电池供电比较 A 仅关背光、B 受限 CL5、C 系统域。先做相邻正反序短窗，稳定后再整夜。优先用 `energy_now` 差值；只有 `charge_now` 时报告 mAh/h，换算 Wh 须有对应电压和单位。只给整数电量时保留量化误差，不能精确排名。接线另测累计输入能量，并单列电池净变化，满电 0 µA 不表示整机零功耗。
- 建议首版目标：8 小时实际睡眠覆盖 ≥95%，电池消耗 ≤满充容量 2%，且优于同条件 A、B 并超过计量误差。按 CP206 的 12549 mAh 仅作预算，约 31.4 mA 平均；不是已测电流。深档没有净收益则保留可证明稳定的浅档，不宣称达标。

## 6. 故障分流、撤回和开放顺序

| 观察 | 立即处理 |
|---|---|
| 进 `s2idle_loop()` 前已失败 | 查最后成对标记和第一个缺失的设备回调，分 late/noirq/early/complete。暂不改 SS3。 |
| 收到预期 IRQ 但没回用户态 | 对比 PSCI 返回、RPMh、UFS、PCIe、USB 与设备恢复；仅有下一次开机记录时结论为“异常复位，原因未明”。 |
| 内核已回、只有背光或半屏花屏 | 转 2.1，核对双路首帧、DDIC、DCS 与触控顺序，不反复灭亮或自动重试。 |
| 瞬醒、反复进入、一个核心异常忙 | 区分按键残留、RTC、盖、Wi-Fi、USB 和 ADSP 消息，按 IRQ 增量逐项隔离。不能把多个域的累计时间相加。 |
| 稍后重启、I/O 故障或声学保护失效 | 终止升档，用独立回程恢复日用，先保存主机最后标记、上次 journal、pstore/ramoops、可用复位原因；存储完整性优先。pstore 空不排除硬挂。 |

每轮仅撤销自己创建的闹钟、临时单元和票据，恢复原 `pm_test`、`pm_async`、延迟、文件系统与调试参数、唤醒策略、亮度/模式、服务和五项目标状态。候选失败则回到已核对的日用镜像、DT、模块与选择清单，普通重启后复核；不热换显示、DSP 或存储驱动。硬挂时 `finally`、SSH、板上定时器都不作保障。

**日用开关最后做**：通过 G6 后才考虑最先开放手动 `SuspendState=freeze`，核实有效配置只选 `freeze`，仅放开 sleep/suspend，三项休眠到盘相关目标继续屏蔽。由一个策略入口负责 Dux 锁定与 logind 抑制器，不再让 niri、合盖脚本和空闲计时器各触发一次。首次使用默认保留原合盖锁屏和接电策略；另验开盖、低电量、充电切换、播放/会议、后台任务，再考虑自动待机。回退时先关闭自动入口和手动入口、还原策略并核对五项屏蔽，保留已验收的背光锁屏。

**`deep` 独立评估**：仅在固件能力、设备断电恢复、非启动 CPU 回归、唤醒路由和实屏均有依据后开独立分支，重走回程和能耗验收。若固件立即返回、重启、丢屏或净收益不足，明确记为不适用或阻塞，不让它成为 `s2idle` 失败后的自动选择。
