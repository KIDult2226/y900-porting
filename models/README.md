# dux-gallery TinyCLIP / QNN NPU models

公开 `dux-gallery` 仓库不把模型权重提交到 git；此前 Y900 的模型归档只在私有
`y900-local-pkgs` build-inputs。现随公开设备支持 release 分发：

- [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
  的 `dux-gallery-models.tar.zst`
  - SHA-256: `65243a9544ee9c942aa60e24f30b08115ea5dd71d0beb69e4912b1247a8dd9f1`
  - 内容：`models/labels.json`、`models/vision.onnx`、`models/vision4.onnx`
  - 安装到 `/usr/share/dux-gallery/models/` 或
    `~/.local/share/dux-gallery/models/`（`dgallery` 默认搜索后者；Y900 包安装前者）
  - 许可/第三方声明以 `dux-gallery` 仓库 `THIRD_PARTY_NOTICES.md` 为准。

与 `dux-gallery` 的 QNN HTP 运行时（`/usr/local/lib/y900-npu/artifacts` 等）同属
**Y900/TB522FU 设备系列相关**资源；其他设备可能使用 CPU/GPU 路径，不能用这些
NPU 二进制冒充通用库。安装示例：

```bash
curl -L -o /tmp/dux-gallery-models.tar.zst \
  https://github.com/KIDult2226/y900-porting/releases/download/y900-device-support-20261226/dux-gallery-models.tar.zst
mkdir -p ~/.local/share/dux-gallery/models
tar --zstd -xf /tmp/dux-gallery-models.tar.zst -C ~/.local/share/dux-gallery/models --strip-components=1
```
