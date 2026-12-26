# 设备系列专用资产（音频 / NPU）与公开分发

本页标注此前只存在于私有 `y900-local-pkgs` / 参考机缓存、现已直接放进公开仓库
或随公开 release 分发的设备系列相关资产。**所有条目仅适用于 Lenovo Y900 13
(TB522FU, SM8750)；不同设备系列不要混用。**

## 设备系列相关位置（annotation）

- 板型：`/etc/tb522fu/board` 内容为 `lenovo-tb522fu`；
- 内核 release 后缀：`*-tb522fu-loom10`（`uname -r`）；
- 固件目录：`/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/` 与
  `/usr/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin`；
- CDSP/Compute 节点：`/dev/fastrpc-cdsp`（非安全域），NPU 激活脚本检查板型、
  vermagic、固件哈希、DT `status=disabled`、`firmware-name` 不存在等；
- 以上是**型号/设备系列级**约束；本仓库不包含逐机序列号、单机校准或用户数据。
  原厂固件/算法/库的版权归 Lenovo / Qualcomm / Awinic 等原权利人，仅用于自有
  Y900，按原厂许可分发、不提供担保。

## 资产清单

| 资产 | 公开位置 | SHA-256 / 说明 |
|---|---|---|
| 音频拓扑 `TB522FU-skt-tplg.bin` (26,184 B) | 仓库 `audio/firmware/`；release `y900-audio-firmware.tar.zst` | `c6bcf81236c6b6acf84763164cc27a5b0b416ac21098fdf76ad2c964f73a1db2`；SKT 0x4057 + vol_ctrl + SP_RX |
| 音频 ACF `aw88461_acf.bin` (4,112 B) | 仓库 `audio/firmware/` | `6cfebc681b481343c7b7505b1e956e7a3e1f1fefde57c8beec2e02ff4f3a5986`；`make-firmware-overlay.sh` 优先用公开副本 |
| 驱动输入 `sp-bank.bin` (32,712 B)、`sp-re.bin` (48 B) | 仓库 `audio/firmware/` **且** `linux` 仓库 `y900/audio/private/` | `b086e43f…` / `c84c1bb5…`；`y900/build-kernel.sh` 默认读取；已解除私有输入依赖 |
| CDSP (NPU) 固件 20 文件 `cdsp.*` / `cdsp_dtb.*` | 仓库 `firmware/npu/`；release `y900-cdsp-firmware.tar.zst` | 与 `linux/y900/npu/fw.sha256` 逐文件一致；加入 `flash/arch/firmware-manifest.tsv`，`make-firmware-overlay.sh` 自动复制 |
| NPU 用户态脚本（`y900-npu`、`y900-npu-app`、`npu-run`、`npu-status`、`activate*`、units） | 仓库 `npu/` | MIT；仅 Y900/TB522FU；release `y900-npu-runtime.tar.zst` 提供二进制 artifacts |
| NPU 二进制 artifacts（`htp-check`、`libcdsprpc.so*`、`libggml-htp-v79.so`、`fastrpc_shell_unsigned_3`） | release `y900-npu-runtime.tar.zst` | 7.7 MB；路径 `usr/local/lib/y900-npu/artifacts/...` |
| `wowtype-npu` 源码/补丁/构建配方 | 仓库 `npu/wowtype/`；release `wowtype-0.7.18-npu-source.tar.zst`、`wowtype-npu-runtime.tar.zst` | 上游 `Gloridust/WowType`；NPU QNN/ORT/DSP 运行时树随公开 release；模型不随仓库分发 |
| `dux-gallery` TinyCLIP 模型归档 | `KIDult2226/dux-gallery` release `dux-gallery-models-v1` | `65243a9544ee9c942aa60e24f30b08115ea5dd71d0beb69e4912b1247a8dd9f1`；`models/{labels.json,vision.onnx,vision4.onnx}`；模型归 `dux-gallery` 自身公开 release，不放在本设备支持 release |

## 公开 release

- Tag：`y900-device-support-20261226`
- URL：<https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226>
- 资产：`y900-audio-firmware.tar.zst`、`y900-cdsp-firmware.tar.zst`、
  `y900-npu-runtime.tar.zst`、`wowtype-0.7.18-npu-source.tar.zst`、
  `wowtype-npu-runtime.tar.zst`、`SHA256SUMS`（Dux Gallery TinyCLIP 模型不属于设备支持
  release，见 [`KIDult2226/dux-gallery` release `dux-gallery-models-v1`](https://github.com/KIDult2226/dux-gallery/releases/tag/dux-gallery-models-v1)）
- 校验：`sha256sum -c SHA256SUMS`；各子目录 `README.md` 列出安装路径与设备系列说明。

- 公开预编译包：所有 Y900 硬件/服务包（`braun`、`dux-camera`、`y900-fd-3a`、
  `y900-porting-services`、`power-profiles-daemon`、`y900-dolby-dap`、
  `y900-audio-firmware`、`tb522fu-desktop-policy`、`dux-lenovo-extras`）的
  `.pkg.tar.zst` 与固件/runtime 一起在公开 release
  [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
  发布；源码/配方在公开仓库 `packages/`（见 [packages/README.md](../packages/README.md)）。
  其它 Y900 设备按 [REPRODUCE.md 2.9.0](REPRODUCE.md) 直接下载安装，不需要私有
  `[y900-local]`、`build-inputs` 或平板编译。`[y900-local]` 仅是开发 staging。
