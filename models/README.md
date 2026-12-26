# Dux Gallery TinyCLIP / QNN NPU models

Dux Gallery 的 TinyCLIP 模型归档归属 **`KIDult2226/dux-gallery` 自己的公开仓库**，
不再放在 `y900-porting` 的设备支持 release 中。

- 仓库：<https://github.com/KIDult2226/dux-gallery>
- 模型 release：<https://github.com/KIDult2226/dux-gallery/releases/tag/dux-gallery-models-v1>
  - 资产：`dux-gallery-models.tar.zst`（`models/labels.json`、`models/vision.onnx`、`models/vision4.onnx`）
  - SHA-256: `65243a9544ee9c942aa60e24f30b08115ea5dd71d0beb69e4912b1247a8dd9f1`
- 安装（在 `dux-gallery` 仓库检出中）：

```bash
./scripts/install-models.sh --from-release
# 或从 release 下载该资产并解包到模型目录
```

模型权重按 `dux-gallery` 仓库设计不提交到 git、不塞进 pacman 包；许可与第三方声明见
`dux-gallery` 的 `THIRD_PARTY_NOTICES.md`。QNN HTP 运行时属于 Y900/TB522FU 设备资源，
仍在公开 `y900-device-support-20261226` release（`y900-npu-runtime.tar.zst`）和 `npu/`。
