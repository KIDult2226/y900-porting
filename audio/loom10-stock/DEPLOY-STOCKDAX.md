# StockDAX 用户态部署(仅在授权音频窗口)

前置:主 session 已结束占用并给出窗口;内核 guarded 包已按内核分支文档验证。不要在
`y900-studio2` 正在服务其他任务时切换用户路由。

## 1. 在主机/板端准备私有输入与构建

```bash
export Y900_AUDIO_PRIVATE=/path/to/private/tb522fu-loom7
cd audio/loom10-stock/stockdax
./build-pack.sh
```

私有输入目录至少包含本仓库 README 列出的 XML、graph、IR 和 `speaker130` 文件;
生成物在 `build/` 和 `pack/{landscape,portrait,game}/`,均不入 git。

## 2. 用户级安装(不启动服务、不停止 Studio2)

```bash
cd audio/loom10-stock/stockdax
./scripts/deploy-stockdax.sh "$PWD/pack"
# 输出 STOCKDAX_STAGED backup=~/.local/state/y900-stockdax/backup-<ts>
```

脚本会校验每个 pack 的 `SHA256SUMS`,备份已有 `~/.local/lib/y900-stockdax`、
用户 unit 和切换脚本,然后安装 `landscape/portrait/game` 与 `current ->
landscape` 软链。

## 3. 在窗口内启动并验收

建议先在已有音频 idle、无播放/录音时停止/保留原 Studio2 备份,再启动:

```bash
systemctl --user enable --now y900-stockdax.service
# 确认服务 active、PipeWire 节点 y900.internal.stockdax 存在、默认路由正确
systemctl --user status y900-stockdax.service --no-pager
```

低电平 A/B 验收后,可切换 profile:

```bash
~/.local/bin/y900-stockdax-switch landscape
~/.local/bin/y900-stockdax-switch portrait
~/.local/bin/y900-stockdax-switch game
```

切换只改 `current` 软链并尝试 `try-restart`;不得在播放/录音进行时切换。若任何
服务启动或路由检查失败,立即执行 `ROLLBACK-STOCKDAX.md`,不要继续 stock 配置。
