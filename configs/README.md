# Y900 配置模板

这里保存联想 Y900 13"（TB522FU / SM8750）实际日用配置的脱敏模板。它们来自板端
`~/.config` 快照、`private/build/.../cp91/` 里的部署记录，以及各子仓库已经公开的
unit/rule 文件；所有文件都按“可复制到另一台 Y900”的标准整理，不包含个人路径、
账号、API key、局域网设备地址、设备序列号或私有二进制。

| 路径 | 内容 | 目标位置 |
|---|---|---|
| [`y900/niri/`](y900/niri/) | niri `config.kdl`、布局/动画/模糊、DMS include、触控手势、Y900 输出与角抓柄、脚本 | `~/.config/niri/` |
| [`y900/dms/`](y900/dms/) | Dux Shell 设置、插件设置、触控手势 JSON、输出/温度设置 | `~/.config/dms/` |
| [`y900/easyeffects/`](y900/easyeffects/) | STAX SPIRIT S3 AutoEq 预设、蓝牙 autoload、`easyeffectsrc` 片段 | `~/.local/share/easyeffects/`、`~/.config/easyeffects/` |
| [`y900/ambient/`](y900/ambient/) | Y900 环境光自动亮度 daemon、user unit、安装脚本 | `~/.local/libexec/`、`~/.config/systemd/user/` |
| [`y900/system/`](y900/system/) | AON 相机 system 服务/udev 规则、注视不息屏 user unit、蓝牙启动等待与 modprobe 示例 | `/etc/` 或 `~/.local/` |

## 脱敏与占位符

- niri 配置里的原家目录绝对路径已统一替换成 `/home/USER`；安装时替换成自己的 `$HOME`：
  ```bash
  sed -i "s#/home/USER#$HOME#g" ~/.config/niri/config.kdl ~/.config/niri/cfg/gestures.kdl
  ```
- `dms/plugin_settings.json` 删除了 KDE Connect 设备 ID、DLNA 局域网主机/名称，并写入
  `lenovoExtras.attentionEnabled=true`；亮度设备指向 Y900 的
  `backlight:ktz8866-backlight`。
- EasyEffects 耳机 autoload 文件名和 `device` 字段里的蓝牙 MAC 用
  `XX_XX_XX_XX_XX_XX` 占位；用自己的 `pw-dump`/`pactl list sinks` 设备名替换。
- 蓝牙 modprobe 示例用 `XX:XX:XX:XX:XX:XX` 占位，需填自己平板原来的蓝牙地址。
- 不随仓库分发：vendor 固件、原厂 ICC、逐机 3D LUT `.cube`、Gaze 的私有安装包；
  对应目录和生成/校验方法在各级 README 与 `docs/REPRODUCE.md` 里说明。

## 安装顺序

1. 先完成 `docs/REPRODUCE.md` 的系统、内核、桌面栈与插件安装。
2. 合并 `y900/niri/` 与 `y900/dms/`（先备份现有配置）；`niri validate` 通过后重登。
3. 按需装 `y900/easyeffects/`、`y900/ambient/`、`y900/system/`。
4. 通用软件仓库本身的安装见 [`docs/UNIVERSAL.md`](../docs/UNIVERSAL.md)；本目录是 Y900 实机定制值，不是通用发行包。
