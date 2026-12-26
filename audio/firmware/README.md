# Y900 / TB522FU audio firmware & driver inputs (device-series specific)

> **设备系列 / device-series scope**: 仅适用于 **Lenovo Y900 13 (TB522FU, SM8750)**。
> 这些文件来自该型设备的原厂固件/ADSP 音频链，**不是通用 Linux 固件**，也不包含
> 单机序列号、逐机校准或用户数据。只应用于你自己的 Y900；原厂固件/算法版权归
> Lenovo / Qualcomm / Awinic 等原权利人所有，遵循原厂许可，不提供任何担保。

这组文件曾只存在于私有 `y900-local-pkgs` / 工作缓存，导致公开构建的
`linux/y900/loom10` 音频驱动和安装脚本缺少输入。现在随公开仓库直接提供，
并同步发布到 [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)。

## Files

| 文件 | 大小 | SHA-256 | 用途 / 安装路径 |
|---|---:|---|---|
| `TB522FU-skt-tplg.bin` | 26,184 B | `c6bcf81236c6b6acf84763164cc27a5b0b416ac21098fdf76ad2c964f73a1db2` | 原厂低延迟扬声器拓扑（SKT `0x4057` 修正 + `vol_ctrl` + `SP_RX` companion chain）；`/usr/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin` |
| `aw88461_acf.bin` | 4,112 B | `6cfebc681b481343c7b7505b1e956e7a3e1f1fefde57c8beec2e02ff4f3a5986` | AW88461 ACF（6 HDR_REG + 6 MONITOR）；`/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/aw88461_acf.bin` |
| `sp-bank.bin` | 32,712 B | `b086e43ffa631ab826640383a1f4a6b90f78f3511e46a53e107ce69bd235b3c4` | `q6apm` 驱动 `aw_bank.S` 的 SP bank 输入（构建期 `Y900_AUDIO_INPUTS`） |
| `sp-re.bin` | 48 B | `c84c1bb5a5804e55d32d8d9b52490903c85e72cbaeea8a01560b1f14ca568ed9` | `q6apm` 驱动 `aw_bank.S` 的 SP RE 输入（构建期 `Y900_AUDIO_INPUTS`） |

## Build / install

Kernel:

```bash
# 仓库已直接包含 y900/audio/private/{sp-bank.bin,sp-re.bin}
Y900_AUDIO_INPUTS="$PWD/y900/audio/private" y900/build-kernel.sh
```

Firmware（在有 root 的 Y900 上）:

```bash
sudo install -Dm644 audio/firmware/TB522FU-skt-tplg.bin /usr/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin
sudo install -Dm644 audio/firmware/aw88461_acf.bin /usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/aw88461_acf.bin
# 或者使用 [y900-local] 包（配方现在从本公开仓库取源）
sudo pacman -S y900-audio-firmware
```

`aw88461_acf.bin` 同时会由 `flash/arch/make-firmware-overlay.sh` 从本目录复制；
`TB522FU-skt-tplg.bin` 的 m4 拓扑源码在 `linux` 仓库 `y900/audio/topology/`。
