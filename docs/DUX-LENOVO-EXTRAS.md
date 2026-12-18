# Dux 插件「联想附加功能」

独立插件仓库位于 `projects/dux-lenovo-extras`(名称 **联想附加功能**),用于管理 Lenovo Y900 的附加硬件控制;设置页统一在主插件 `lenovoExtras` 中,后续 Lenovo 扩展继续追加到这个设置页。

## 组成

- `lenovo-extras-ctl` (root helper, `/usr/local/bin`):封装 sysfs,输出 JSON status;支持键盘彩灯、AW22127 灯环、PM8550 手电筒。
- `70-lenovo-extras.rules`:给 `wheel` 组开放 `lenovo:*` LED/serdev 属性(含 `rgb`/`mode`/`speed`)、`aw22127*` 多色 LED 属性和 `*flash*` torch 属性。
- `LenovoExtrasSettings.qml`:Dux Settings → Plugins → 联想附加功能;键盘颜色/3 种原厂灯效/速度、灯环颜色/效果/亮度与充电/通知自动化开关、手电筒 5 档亮度。
- `LenovoExtrasWidget.qml`:Control Center 手电筒瓦片 `plugin_lenovoExtras`(3×1,row5 col4);单点整块切换开关,长按/右键打开 5 档详情页。
- `companions/lenovoKbdLight/`:Control Center 键盘彩灯瓦片 `plugin_lenovoKbdLight`(4×1,row6 col0);单点开关,长按选择常亮/彩色律动/白色呼吸。
- `companions/lenovoRingLight/`:Control Center 背部灯环总开关瓦片 `plugin_lenovoRingLight`(4×1,row6 col4);单点开关,长按选择常亮/旋转/循环。
- `dux-core-toggle-on-tap.patch`:Dux core 小扩展 `ccWidgetToggleOnTap`(_CcTile_/_PluginTile_/PluginComponent_ 三处),使插件瓦片单点整块切换、长按展开详情。本机通过 `DMS_SHELL_DIR=~/.local/share/dux-shell-lenovo` 指向打过补丁的 QML 副本。

## 行为

- **键盘彩灯**:按原厂 Zui `KeyboardInfo.setRGBBacklight()` 11 字节帧发送:`6a 09 39 07 <mode> RR GG BB <period> 00 <times>` + 补零到 14 字节;先发原厂 0x34 开关帧再发最终 RGB/效果帧。`always`=1/`color_pulse`=2/`breathe`=3(黑色 RGB);速度 slow/medium/fast→period 2/4/7。用户已目视确认灯效生效。
- **灯环自动化**(`LenovoExtrasDaemon.qml`):充电时按电量显示颜色(<20% 红、20-49% 橙、50-79% 蓝、≥80% 绿,cycle 慢呼吸);新通知按类别闪 6 秒(来电红、微信绿、QQ 青蓝、Telegram 蓝、短信绿、其他暖白,rotation 120ms);默认在勿扰模式下也闪灯,可在设置页关闭"勿扰模式下也闪灯"以遵循 Dux 勿扰。充电/通知自动化已通过 sysfs 回读与一次真实 notify 测试验证;灯环总开关关闭时自动化停止。
- **手电筒**:按原厂后置主摄 `torchStrengthMaxLevel=5` 映射 5 档(51/102/153/204/255,约 100–500 mA,总限流 500 mA)。用户已确认灯珠点亮;Control Center 瓦片改用 `Quickshell.execDetached` 避免 Control Center 销毁时 `Proc.runCommand` 被 owner 清理而只改 UI 不写硬件。

## 安装与启用

```bash
# root: helper + udev rule
./install.sh --system
# desktop user: plugin files + companions
./install.sh
dms ipc call plugins enable lenovoExtras
dms ipc call plugins enable lenovoKbdLight
dms ipc call plugins enable lenovoRingLight
```

板端已写入 `settings.json` 的 `controlCenterWidgets`:
- `plugin_lenovoExtras`: w3 h1 col4 row5
- `plugin_lenovoKbdLight`: w4 h1 col0 row6
- `plugin_lenovoRingLight`: w4 h1 col4 row6

## 扩展约定

1. helper 增加新的子命令并在 `status` 返回对应状态;
2. 设置页在对应分区/「后续 Lenovo 附加功能扩展区」追加 `*Setting`/`Connections`;
3. 若需要快捷入口,扩展主瓦片 `ccDetailContent` 或新增 companion plugin(共享主插件设置键);
4. 权限统一写进 `70-lenovo-extras.rules`,避免在 QML 中调用 root/密码。
