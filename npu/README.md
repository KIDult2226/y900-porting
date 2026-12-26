# Y900 / TB522FU NPU (CDSP/HTP) scripts and runtime

> **设备系列 / device-series scope**: 仅适用于 **Lenovo Y900 13 (TB522FU, SM8750)**。
> `y900-npu*`、`npu-run`、`npu-status` 检查 `/etc/tb522fu/board == lenovo-tb522fu`、
> `uname -r` 的 `*-tb522fu-loom10` 后缀及 `/dev/fastrpc-cdsp`；不涉及单机序列号。
> 脚本为 MIT 许可；二进制 artifacts / 原厂库遵循各自原厂许可，仅随公开设备支持
> release 分发给自有 Y900 使用，不提供担保。

此前这些脚本和 `/usr/local/lib/y900-npu/artifacts`（`htp-check`、`libcdsprpc.so`、
`libggml-htp-v79.so`、`fastrpc_shell_unsigned_3`）只存在于参考机/私有位置，
`docs/Y900.md` 也标注为“未随 hub 分发”。现在：

- **源码直接放入本仓库**：
  - `npu/y900-npu`, `npu/y900-npu-app`, `npu/npu-run`, `npu/npu-status`
  - `npu/activate`, `npu/activate.template`, `npu/install-npu-bundle.sh`
  - `npu/systemd/y900-npu-activate@.service`, `npu/systemd/y900-npu-revoke@.service`
- **二进制 artifacts 随公开 release 分发**：
  - [`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
    的 `y900-npu-runtime.tar.zst`（路径即 `usr/local/...` 与 `etc/systemd/system/...`）
- **CDSP 固件**直接放在 [`firmware/npu/`](../firmware/npu/README.md)（20 个文件）。
- **QNN HTP 模型**：Dux Gallery TinyCLIP 模型归档归 `KIDult2226/dux-gallery` 自己的 release `dux-gallery-models-v1`（不在本 release 重复分发）；
  `wowtype-npu` 源码与运行时在 [`npu/wowtype/`](wowtype/README.md) 及 release 中。

## Install (Y900 only)

```bash
# 1) 固件：可从仓库或 release 解包
sudo cp -a firmware/npu/cdsp* /usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/  # 实际目录需 root
# 2) NPU user runtime
curl -L -o /tmp/y900-npu-runtime.tar.zst \
  https://github.com/KIDult2226/y900-porting/releases/download/y900-device-support-20261226/y900-npu-runtime.tar.zst
sudo tar --no-same-owner -xf /tmp/y900-npu-runtime.tar.zst -C /
# 3) 内核 release 的 companion 资产（activate.template/install-npu-bundle.sh 等）
#    按 docs/REPRODUCE.md 2.9.1 运行 install-npu-bundle.sh --release "$KREL" --dir <release目录>
# 4) 验证/运行
/usr/local/bin/y900-npu status --json
/usr/local/bin/y900-npu enable
/usr/local/bin/y900-npu run
```

`y900-npu` 与 `npu-run` 默认从 `/usr/local/lib/y900-npu/artifacts` 读取运行时；
runtime 树内保留 `htp-check`、`libcdsprpc.so(.1)`、`libggml-htp-v79.so`、
`fastrpc_shell_unsigned_3`，安装后请核对 release 的 `SHA256SUMS`。

## 其它公开测试/辅助

- `y900-npu-app` 将 HTP 环境限制在被启动子进程内，不改全局环境。
- `activate.template` / `install-npu-bundle.sh` 与公开 `linux` 仓库 `y900/npu/` 同源；
  内核 release companion 资产优先使用 release 自带版本。
- 相关产品型号请只在自己的 Y900/TB522FU 上使用；其他设备系列路径/固件不通用。
