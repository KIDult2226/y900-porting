# EasyEffects · STAX SPIRIT S3 AutoEq 模板

来源：CP286 实机部署；预设文件与板端 `~/.local/share/easyeffects/output/y900-stax-spirit-s3-autoeq.json`
一致（AutoEq Filk over-ear Edifier Stax Spirit S3 fabric earpads，预放 −6.7 dB，10 段参数 EQ）。

## 安装

```bash
mkdir -p ~/.local/share/easyeffects/output ~/.local/share/easyeffects/autoload/output
cp output/y900-stax-spirit-s3-autoeq.json ~/.local/share/easyeffects/output/
# 查看耳机的实际 bluez sink 名：
#   pactl list short sinks | grep bluez_output
# 把设备名里的 XX_XX_XX_XX_XX_XX 替换为实际 MAC，并让文件名与 device 字段一致：
mac=AA_BB_CC_DD_EE_FF
for f in autoload/output/*.example; do
  dst=${f##*/}; dst=${dst%.example}; dst=${dst//XX_XX_XX_XX_XX_XX/$mac}
  sed "s/bluez_output.XX_XX_XX_XX_XX_XX.1/bluez_output.$mac.1/" "$f" > \
    ~/.local/share/easyeffects/autoload/output/"$dst"
done
```

把 `easyeffectsrc.snippet` 的配置合并进 `~/.config/easyeffects/db/easyeffectsrc`：
`outputSinkBlocklist` 排除内置扬声器（走 `y900-studio2` / `y900-stockdax`），
`processAllOutputs=true` 让蓝牙耳机走 Easy Effects；输入默认内置麦克风、1 秒空闲断开，
避免把 A2DP 耳机切到 HFP。合并后重启 Easy Effects：

```bash
systemctl --user restart app-com.github.wwmm.easyeffects@autostart.service
```

说明：预置文件只针对 STAX SPIRIT S3；换其它耳机需重新生成 AutoEq 预设与 autoload。
内置扬声器不经过 Easy Effects。Easy Effects 自启动保持开启即可，不需要额外自定义服务。
