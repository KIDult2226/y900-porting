# Y900 / TB522FU CDSP (NPU) firmware (device-series specific)

> **设备系列 / device-series scope**: 仅适用于 **Lenovo Y900 13 (TB522FU, SM8750)** 的
> Qualcomm CDSP (NPU/HTP) 固件。文件从该型设备的原厂 `firmware_mnt` 提取，
> **不是通用固件**；不包含单机序列号或用户数据。版权归 Qualcomm / Lenovo 所有，
> 仅用于你自己的 Y900，遵循原厂许可，不提供担保。

这 20 个文件与公开 `linux` 仓库 `y900/npu/fw.sha256` 一一对应；此前只在参考机
固件目录中，`flash/arch/make-firmware-overlay.sh` 和公开环境无法生成完整的 NPU
固件集。现在直接纳入公开仓库，并由 `make-firmware-overlay.sh` 复制到：

```
/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/
```

同时发布在 [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
的 `y900-cdsp-firmware.tar.zst`（解包路径即 `usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/`）。

## Files

见同目录下 `cdsp.*`、`cdsp_dtb.*` 共 20 个文件；每个文件的大小与 SHA-256 已登记在
[`flash/arch/firmware-manifest.tsv`](../../flash/arch/firmware-manifest.tsv) 中。
`y900/npu/fw.sha256`（`linux` 仓库）可直接校验它们（需在目标目录运行）：

```bash
cd /usr/lib/firmware/qcom/sm8750/lenovo/tb522fu
sudo sha256sum --strict --quiet -c /var/lib/tb522fu/npu-<kernel-tag>/fw.sha256
```

## 设备系列相关的位置（annotation）

- 板型标识：`/etc/tb522fu/board` 必须为 `lenovo-tb522fu`；
- 内核：`uname -r` 必须匹配所安装 NPU bundle 的 `kernel-release`（`*-tb522fu-loom10`）；
- 设备节点：`/dev/fastrpc-cdsp`（非安全 CDSP compute）；
- 固件路径：`/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/cdsp*`；
- 这些是**设备系列/型号级**检查；没有逐机序列号或单机校准字段。

NPU 用户态 helper（`y900-npu` / `y900-npu-app` / `npu-run` / `npu-status`）及
二进制 artifacts 在 [`npu/`](../../npu/README.md) 与同一公开 release 的
`y900-npu-runtime.tar.zst` 中。
