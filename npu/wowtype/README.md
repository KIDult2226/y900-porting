# wowtype-npu source, patches, and public assets (NPU/QNN)

> **设备系列 / device-series scope**: 仅适用于 **Lenovo Y900 13 (TB522FU, SM8750)**
> 的 QNN HTP NPU + 原厂 vendor runtime。上游源码为 [Gloridust/WowType](https://github.com/Gloridust/WowType)
> （base commit 见 `UPSTREAM_COMMIT.txt`）；本地 NPU 修改补丁见 `patches/`；
> 不包含用户数据、序列号或官方模型权重（模型由用户按原厂方式自行取得）。
> QNN/DSP/ORT 二进制遵循各自原厂许可，仅通过公开 release 分发给自有 Y900 使用。

此前 `wowtype-npu` 只存在于私有 `y900-local-pkgs` / 板端缓存，公开环境无法取得
源码或运行时；现在：

- 本目录直接提供：`BUILD.md`、`PKGBUILD`、`patches/`（含 `tracked-changes-vs-de0aa926.patch`）、
  `UPSTREAM_COMMIT.txt`、`source-SHA256SUMS.txt`。
- 公开 release [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226) 提供：
  - `wowtype-0.7.18-npu-source.tar.zst`（完整源码快照，SHA-256 见下）
  - `wowtype-npu-runtime.tar.zst`（板端 `/usr/local/lib/wowtype-npu/{qnn,dsp,ort}` 运行时树）
- 模型 `wowtype_asr_masked.onnx` 属于官方/用户数据，不随仓库分发；按 `BUILD.md` 放到用户目录。

## Hashes

`wowtype-0.7.18-npu-source.tar.zst`:
`bb09b701b0ea604b9b313c2d89d42a1e04ef9a1b07c126c26d08781e7e0becd7`

## Build

按 [`BUILD.md`](BUILD.md) 在 aarch64 构建（**Y900 平板绝不编译**，用 GitHub-hosted
`ubuntu-24.04-arm` 或工作站交叉/原生构建）；运行时树解包到 `/usr/local/lib/wowtype-npu/`
后安装编译出的 `libwowtype.so` / CLI 到系统路径。详细安装位置见 `BUILD.md`。
