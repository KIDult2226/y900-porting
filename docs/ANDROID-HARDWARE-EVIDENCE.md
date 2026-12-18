# Android 原厂硬件证据（键盘 RGB / 后置闪光灯 / 背部灯环）

本页记录从联想 Y900（TB522FU）原厂 Android 镜像提取的驱动、设备树和固件证据，用于校正 Linux 侧硬件状态与后续移植方向。原厂 Android 的启动/内核版本为 `6.6.102-android15-8-maybe-dirty-4k`。

> 重要结论：**键盘彩灯、后置闪光灯、背部 AW22xxx 灯环是三套独立硬件/驱动**，不能互相替代；目前 Linux 侧只有键盘白色背光(0/1)可用，其余仍未实现。

## 证据来源

- 原厂 `vendor_boot_a`(EDL 备份 `evidence/stock-20261213-110929/edl-backup/lun4/vendor_boot_a`)的 vendor ramdisk `lib/modules/` 提取出原始模块：
  - `lenovo_keyboard.ko` — `Lenovo Keyboard Driver v1.0`，sha256 `9c7738a96bcff7defff405d823f011fe14b56b1c08aa0fec75217651f0afb0c5`
  - `leds-qti-flash.ko` — `QTI Flash LED driver`，sha256 `813693ad5d87c4c5d25db12490f262f14cf4867771beefea9621566a4261d082`
  - `leds-qcom-flash.ko` — `QCOM Flash LED driver`，sha256 `9c7cb129bde8bd8f7517841ae02075d75613468dcb540b8cadd4f6cd858fef50`
  - `leds-aw22xxx.ko` — `AW22XXX LED Driver`，sha256 `42ba002b274b01e840b77c306ff1032d094ed83deeef0e90a5855c924ac8388c`
  - `leds-qcom-lpg.ko` — Qualcomm LPG LED driver
- 原厂主设备树 `firmware/fdt.dtb`（解编译后的节点见下）。
- 原厂 vendor firmware：`vendor/firmware/aw22xxx_fw.bin`（17,547 B）、`aw22xxx_cfg_led_off.bin`（10 B）以及 `1_rainbow_spiral.bin` … `11_earthquake_light_synchronization.bin`、`factory_all_on_*.bin` 等灯效配置。
- 原厂 DTBO：`evidence/stock-20261213-110929/edl-backup/lun4/dtbo_a` / `dtbo-51.dts`。
- 原厂 Android 服务：`lenovokeyboard: [android.app.keyboard.ILenovoKeyboardService]`、`vendor.lenovo.hardware.keyboard.IKeyboard/default`、`init.svc.keyboard_hal_service=running`。

## 1. 键盘 RGB 彩灯（`lenovo_keyboard.ko`）

原厂键盘是 UART15 上的独立 MCU（921600 8N1），驱动名 `lenovo,lenovo_keyboard`，串口引脚/电源/盖检测见原厂 DT `lenovo_kb` 节点。

原厂模块内可确认的控制面：

- sysfs `keyboard_status`：`keyboard_status_store()` 用 `sscanf` 解析 `%d-%d-%d` 三整数；`keyboard_status_show()` 输出 `status:0x%2lx`。
- 命令表 `fwk_cmd`：`FWK_INVAILD`、`FWK_SET_FNLOCK`、`FWK_SET_MUTE`、`FWK_SET_MICMUTE`、`FWK_SET_BACKLIGHT`、`FWK_SET_TOUCHPAD`、`FWK_SET_TP_AUTOSLEEP`、`FWK_SET_BACKLIGHT_RECOVER`、`FWK_SET_UPDATING_ACTION`。
- 命令表 `odc_cmd`：`ODC_INVAILD`、`ODC_FNLOCK`、`ODC_MUTE`、`ODC_MICMUTE`、`ODC_CAPSLOCK`、`ODC_BACKLIGHT`、`ODC_TOUCHPAD`、`ODC_BACKLIGHT_RECOVER`。
- 灯效模式表 `rgb_mode`：`NO`、`ALWAYS_LIGHT`、`BREATHE`、`PULSE`、`FLASH`、`BLINK`（恢复/状态日志使用）。
- 原厂模块还包含 `lenovo_kb_set_onedata_cmd`、`lenovo_kb_restore_work`、`lenovo_kb_capsled_work` 等 UART 命令组帧逻辑，以及 `recover rgb mode:%s` / `recover rgb fail` 日志。
- 原厂硬件/HAL 侧还有 `vendor.lenovo.hardware.keyboard.IKeyboard` 与 `ILenovoKeyboardService`；当前提取的 vendor_boot ramdisk 只有内核模块，未包含完整 vendor HAL 可执行文件。

Linux 现状：`drivers/input/misc/lenovo-yoga-keyboard.c` 只注册了 `lenovo:white:kbd_backlight`（`max_brightness=1`），只发送：
- steady RGB：`6a 09 39 07 01 64 64 64`（固定 `100/100/100` 白色）
- brightness：`6a 03 34 01 00/228`

因此 **“只有白灯”是 Linux 驱动只暴露并写死白色路径，不是硬件只能白灯**。要实现彩灯，需要把原厂 `rgb_mode`/颜色/效果命令接入驱动或用户态控制工具，并验证实际 MCU 响应；目前未改动。

## 2. 后置闪光灯 / Torch（`leds-qti-flash.ko` + 原厂 DT）

原厂主 DT 的 PM8550 节点：

```dts
qcom,flash_led@ee00 {
    compatible = "qcom,qti-pm8350c-flash-led";
    reg = <0xee00>;
    interrupts = ... "led-fault-irq" "all-ramp-down-done-irq" "all-ramp-up-done-irq";
    qcom,thermal-derate-current = <200 500>;
    status = "ok";
    qcom,flash_0..3 { max-current-ma = <1500>; duration-ms = <1280>; ires-ua = <12500>; };
    qcom,torch_0..3 { max-current-ma = <500>; ires-ua = <12500>; };
    qcom,led_switch_0 { led-mask = <0x09>; symmetry-en; };
    qcom,led_switch_1 { led-mask = <0x06>; symmetry-en; };
    qcom,led_switch_2 { led-mask = <0x0f>; symmetry-en; };
};
```

原厂 `leds-qti-flash.ko` 是实际驱动（匹配 `qcom,qti-pm8350c-flash-led`），符号和字符串确认它实现了：
- switch/group 设备注册与对称配置（`qti_flash_switch_enable/disable`、`qcom,led-mask`、`qcom,symmetry-en`）
- 硬件 fault / all-ramp-up-done / all-ramp-down-done IRQ
- flash/torch brightness/strobe/timeout、on/off hrtimer、最大可用电流/热限制/LMH mitigation
- sysfs `max_current`、`on_time`、`off_time` 等参数

Linux 主线的 `leds-qcom-flash` 只处理普通每通道 `CHAN_EN`/module enable，没有原厂的 switch/master/symmetry、IRQ、热限制和硬件超时语义；当前 Y900 的 torch DT 仍是未启用候选；DroidLoom 的 camera HAL 也仍是 stub。因而不是“没有闪光灯”，而是 **Linux 驱动能力尚未补齐且未启用**。后续应以原厂 `leds-qti-flash.ko` 为参考补齐开关/故障/超时语义后再实机点灯，禁止盲写。

## 3. 背部 AW22xxx 灯环/侧边灯带（`leds-aw22xxx.ko`）

原厂 DT：

```dts
aw22xxx_led@6a {
    compatible = "awinic,aw22xxx_led";
    reg = <0x6a>;
    reset-gpio = <&tlmm 29 0>;   /* TLMM GPIO29 */
    irq-gpio   = <&tlmm 176 0>;
    aw22xxx,led { name = "aw22xxx_led"; imax = <1>; brightness = <0x80>; max_brightness = <0xff>; };
};
```

原厂 `leds-aw22xxx.ko`（alias `i2c:aw22xxx_led`，依赖 `hwinfo`）有完整 `fw/cfg/effect/rgb/imax/hwen/reg/task0/task1/signal_led` sysfs 接口；`aw22xxx_hw_reset()` 通过 `reset-gpio`：

1. 拉低 reset GPIO，等待 1000–1500 µs；
2. 拉高 reset GPIO，等待 1000–1500 µs；
3. 向 I²C reg `0xff` 写 0、reg `0x01` 写 `0x55`，等待 2000–3000 µs；
4. 读 reg `0x01`，期望值 `0x76`（驱动 probe 的 chip/project 校验）。

原厂 firmware/effects 均已存在于 vendor 分区：`aw22xxx_fw.bin`、`aw22xxx_cfg_led_off.bin` 以及 `1_rainbow_spiral.bin` 到 `11_earthquake_light_synchronization.bin` 等。

Linux 侧此前 probe 得到 `-ENXIO` 的直接原因：当前主线 DTS 在 `&tlmm` 中写了 `gpio-reserved-ranges = <28 2>`（以及早期 `<28 4>`），把 GPIO29(reset) 留在保留范围，驱动无法申请/驱动 reset 线；原厂 `qcom,gpios-reserved` 只有 `36–39、74`，GPIO29 不在其中。**这是当前灯环/彩灯未工作的关键差异**。修复方向：核对 TLMM ownership 后释放/合法申请 GPIO29，补 reset/pinctrl 与 firmware/effect 初始化，再复测；不要直接写未验证的灯效。

## 4. 其它硬件核对状态

- 后置闪光灯、背部灯环、键盘 RGB 三项在 `docs/HARDWARE-MATRIX.md` 中均保持未通过状态（`I3 ⛔`、`L1 ⛔`、`L2 ⛔`），不把原厂能力等同于 Linux 已通过。
- 原厂 `leds-qcom-lpg` 只说明 PMIC LPG 存在，仍没有独立物理通知 LED 的装配证据。
- 原厂 `vendor_dlkm.modules.load` 还包含 `qcom-hv-haptics` 等；马达/haptics 仍按矩阵的未验证边界处理。


## 实现跟进(2026-12-18)

- **键盘彩灯**:原厂 Zui `KeyboardInfo.setRGBBacklight()` 帧为 11 字节 `6a 09 39 07 <mode> RR GG BB <period> 00 <times>`(再补零到 14 字节);`mode` 1=常亮、2=彩色律动、3=白色呼吸(`breathe` 传全零 RGB),`period` slow/medium/fast=2/4/7。主线 `lenovo-yoga-keyboard.c` 增加 `rgb`/`mode`/`speed` sysfs,先发原厂 0x34 开关帧再发最终 RGB/效果帧,避免 0x34 覆盖颜色;Dux 插件 `联想附加功能` 设置页和 `plugin_lenovoKbdLight` 快控瓦片已接入,用户目视确认灯效生效。
- **背部 AW22xxx**:释放 GPIO28–29、启用 i2c8;`leds-aw22127` 在 i2c8/0x6a probe 成功(`chip ID 0x27`),reseth 按原厂 1–1.5 ms 低 + 2–3 ms 高;Dux helper 可写颜色/亮度/rotation/cycle。`LenovoExtrasDaemon` 已实现充电(按电量红/橙/蓝/绿慢呼吸)与通知(来电/微信/QQ/Telegram/短信/其他分类颜色快速旋转 6 秒,默认勿扰下也闪且可关闭)自动化,指令/回读和一次真实通知测试均通过;`plugin_lenovoRingLight` 总开关瓦片已加入。
- **后置闪光灯**:PM8550 4 通道(1+4)torch 已在主线 `leds-qcom-flash` 中增加 0x65 master switch;用户确认已点亮。原厂相机 `dumpsys-media.camera` 报告 `torchStrengthMaxLevel=5`、`torchStrengthDefaultLevel=5`(副摄 max=1),因此 Dux 采用 5 档亮度(20/40/60/80/100%,约 100–500 mA),而非三档。Control Center 快捷方块 `plugin_lenovoExtras` 已加入。
- **microSD**:`tb522fu_sd` 启动失败根因是 `card.inc` 内嵌 overlay 的硬编码 phandle(TLMM=82)与新 DTB 不符;模块改为运行时读取 live FDT 的 TLMM/bob1 phandle 并修补 overlay 后再应用,新内核下已看到 `mmcblk0p1 exFAT SDCard`,桌面会话启动后由 `tb522fu-sd-mount` 自动挂载。
