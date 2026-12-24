# 板端自更新（已合并进复现教程）

完整步骤、手动命令、验收与回退已合并到 **[REPRODUCE.md 2.10 板端自更新](REPRODUCE.md#210-板端自更新release-直装与回退)**；一键脚本仍是 [`flash/arch/board/self-update.sh`](../flash/arch/board/self-update.sh)。本文件只保留旧链接入口，不重复维护。

脚本默认从 [`KIDult2226/linux` Releases](https://github.com/KIDult2226/linux/releases) 自动选择**最新且同时带 portable `boot_b`、`Image`、`modules.tar.gz`、DTB、userspace tar、NPU/IRIS/相机/AON/PM3 companion 资产与 `SHA256SUMS` 的非草稿 release**（不写死日期 tag）；全量更新会一并安装 companion 并生成对应内核 release 的 NPU bundle。用下面的命令预览：

```bash
sudo bash flash/arch/board/self-update.sh --plan
```

需要复现历史版本或明确固定时设置 `RELEASE_TAG=<tag>`；`REPO=<owner/repo>` 可改仓库。已有匹配内核、只补 companion 时用 `--companions-only`（release 内核必须等于当前 `uname -r`）。
