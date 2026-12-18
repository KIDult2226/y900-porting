# StockDAX 用户态回滚

部署脚本会创建备份目录:`~/.local/state/y900-stockdax/backup-<timestamp>/`
(或 `$XDG_STATE_HOME/y900-stockdax/backup-<timestamp>/`)。

```bash
cd audio/loom10-stock/stockdax
systemctl --user disable --now y900-stockdax.service || true
./scripts/rollback-stockdax.sh ~/.local/state/y900-stockdax/backup-<timestamp>
```

回滚脚本会停止并移除 `y900-stockdax.service` 和新切换脚本,恢复备份中的
`~/.local/lib/y900-stockdax`、用户 unit 和 switch(如果原来存在),然后执行
`systemctl --user daemon-reload`。它不会修改 `y900-studio2` 的配置/二进制;
如需回到 Studio 2:

```bash
systemctl --user enable --now y900-studio2.service
```

若没有历史备份,脚本会删除本次安装的用户文件;确认原 `y900-studio2` 服务仍可启动,
并在恢复后检查默认音频 sink、音量和当前播放状态。整个过程不需要 root,也不修改
内核模块、固件、UCM 或系统包。
