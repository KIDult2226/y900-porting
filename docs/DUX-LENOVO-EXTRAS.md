# Dux 插件「联想附加功能」

独立插件仓库：[`KIDult2226/dux-lenovo-extras`](https://github.com/KIDult2226/dux-lenovo-extras) `main` `4d91541`（名称 **联想附加功能**），用于管理 Lenovo Y900 的附加硬件控制；设置页统一在主插件 `lenovoExtras` 中，后续 Lenovo 扩展继续追加到这个设置页。配置模板在 [`configs/y900/`](../configs/y900/README.md)，内核 AON 相机模块源码在 [`linux`](https://github.com/KIDult2226/linux) `y900/aon-cam/`。

## 组成

- `lenovo-extras-ctl` (root helper, `/usr/local/bin`):封装 sysfs/systemd,输出 JSON status;支持键盘彩灯、AW22127 灯环、PM8550 手电筒、原厂 AON 注视不息屏服务(开关、释放延迟、实时状态)。
- `70-lenovo-extras.rules`:给 `wheel` 组开放 `lenovo:*` LED/serdev 属性(含 `rgb`/`mode`/`speed`)、`aw22127*` 多色 LED 属性和 `*flash*` torch 属性。
- `70-tb522fu-aon-cam.rules`:把按需上电设备 `/dev/tb522fu-aon-cam` 设为 `root:video 0660`;由内核 `tb522fu_aon_cam` 模块提供,AON 相机仅在 daemon 打开设备时上电。
- 快速设置(Dux 亮度详情)也提供同一组注视不息屏开关/释放延迟/实时状态(`AttentionKeepAwake.qml`),与插件设置双向同步;自动亮度 `AmbientBrightness.qml` 也在同一面板(Dux `c9266aa4`,2026-12-24 恢复并合入;旧 release 包 `433abc6a` 尚无,需重建 Dux 包)。
- `LenovoExtrasSettings.qml`:Dux Settings → Plugins → 联想附加功能;键盘颜色/3 种原厂灯效/速度、灯环颜色/效果/亮度与充电/通知自动化开关、手电筒 5 档亮度、原厂 AON 注视不息屏开关/释放延迟/实时状态。
- `LenovoExtrasWidget.qml`:Control Center 手电筒瓦片 `plugin_lenovoExtras`(3×1,row5 col4);单点整块切换开关,长按/右键打开 5 档详情页。
- `companions/lenovoKbdLight/`:Control Center 键盘彩灯瓦片 `plugin_lenovoKbdLight`(4×1,row6 col0);单点开关,长按选择常亮/彩色律动/白色呼吸。
- `companions/lenovoRingLight/`:Control Center 背部灯环总开关瓦片 `plugin_lenovoRingLight`(4×1,row6 col4);单点开关,长按选择常亮/旋转/循环。
- `dux-core-toggle-on-tap.patch`:Dux core 小扩展 `ccWidgetToggleOnTap`(_CcTile_/_PluginTile_/PluginComponent_ 三处),使插件瓦片单点整块切换、长按展开详情。本机通过 `DMS_SHELL_DIR=~/.local/share/dux-shell-lenovo` 指向打过补丁的 QML 副本。

## 行为

- **键盘彩灯**:按原厂 Zui `KeyboardInfo.setRGBBacklight()` 11 字节帧发送:`6a 09 39 07 <mode> RR GG BB <period> 00 <times>` + 补零到 14 字节;先发原厂 0x34 开关帧再发最终 RGB/效果帧。`always`=1/`color_pulse`=2/`breathe`=3(黑色 RGB);速度 slow/medium/fast→period 2/4/7。用户已目视确认灯效生效。
- **灯环自动化**(`LenovoExtrasDaemon.qml`):充电时按电量显示颜色(<20% 红、20-49% 橙、50-79% 蓝、≥80% 绿,cycle 慢呼吸);新通知按类别闪 6 秒(来电红、微信绿、QQ 青蓝、Telegram 蓝、短信绿、其他暖白,rotation 120ms);默认在勿扰模式下也闪灯,可在设置页关闭"勿扰模式下也闪灯"以遵循 Dux 勿扰。充电/通知自动化已通过 sysfs 回读与一次真实 notify 测试验证;灯环总开关关闭时自动化停止。
- **手电筒**:按原厂后置主摄 `torchStrengthMaxLevel=5` 映射 5 档(51/102/153/204/255,约 100–500 mA,总限流 500 mA)。用户已确认灯珠点亮;Control Center 瓦片改用 `Quickshell.execDetached` 避免 Control Center 销毁时 `Proc.runCommand` 被 owner 清理而只改 UI 不写硬件。
- **原厂 AON 注视不息屏**:`tb522fu-gaze-awake.service` 仅在解锁+亮屏时打开 `/dev/tb522fu-aon-cam`,内核模块按需上电 CSIPHY4/CPAS/MCLK4 并取 camss runtime PM;daemon 走 SSC `camera_handshake`/`camera_gaze` 订阅 OG0VE 原厂眼动事件。有效注视时由 `org.freedesktop.ScreenSaver` 独立 inhibitor 抑制息屏;无有效事件超过设置延迟(默认 3 秒,UI 可选 1/2/3/5/10 秒)释放。锁屏、面板熄灭、关闭开关或服务停止时先退订,再关闭设备,释放 TITAN GDSC/4 时钟/runtime PM;daemon 崩溃时内核按 fd 关闭自动下电。设置页通过 `lenovo-extras-ctl attention status/apply` 显示"待机(已下电)/已上电等待注视/注视中已抑制息屏/异常"。

## 安装与启用

```bash
# root: helper + udev rules
./install.sh --system
# desktop user: plugin files + companions
./install.sh
dms ipc call plugins enable lenovoExtras
dms ipc call plugins enable lenovoKbdLight
dms ipc call plugins enable lenovoRingLight
```
原厂 AON 注视还需要内核树 `y900/aon-cam` 构建的 `tb522fu_aon_cam.ko` 及系统服务 `tb522fu-aon-cam.service`(安装后启动但保持 powered down; 模板在 [`configs/y900/system/`](../configs/y900/system/README.md), 需先有 `/etc/tb522fu/board` 内容 `lenovo-tb522fu`);插件设置页的 "启用原厂 AON 注视不息屏" 开关和释放延迟会写入 `~/.config/tb522fu-aon-gaze/settings.json` 并由 DMS 自动启停 user unit。状态也可用 `lenovo-extras-ctl attention status` 查看。

板端已写入 `settings.json` 的 `controlCenterWidgets`:
- `plugin_lenovoExtras`: w3 h1 col4 row5
- `plugin_lenovoKbdLight`: w4 h1 col0 row6
- `plugin_lenovoRingLight`: w4 h1 col4 row6

## 扩展约定

1. helper 增加新的子命令并在 `status` 返回对应状态;
2. 设置页在对应分区/「后续 Lenovo 附加功能扩展区」追加 `*Setting`/`Connections`;
3. 若需要快捷入口,扩展主瓦片 `ccDetailContent` 或新增 companion plugin(共享主插件设置键);
4. 权限统一写进 `70-lenovo-extras.rules`,避免在 QML 中调用 root/密码。
