# StockDAX ARM64 profile pack

仅在已授权的音频验收窗口使用;参考机已部署 `landscape` profile(见 [docs/REPRODUCE.md](../../../../docs/REPRODUCE.md))。三个预编译 profile pack:

- `landscape/` = `speaker_landscape/Music` (VolMax 3 dB)
- `portrait/` = `speaker_portrait/Music` (ComplexEQ/DeEss off)
- `game/` = `speaker_game/game` (VolMax 7 dB, surround boost 96)

每个目录含 ARM64 `y900_stockdax.so`、`media.irs`、`stockdax.conf`、`profile.json`、`SHA256SUMS`。

## 安装(用户级,不覆盖原 Studio 2)

```bash
install -d ~/.local/lib/y900-stockdax ~/.local/bin
cp -a landscape portrait game ~/.local/lib/y900-stockdax/
install -m755 switch-stockdax-profile.sh ~/.local/bin/y900-stockdax-switch
install -m644 y900-stockdax.service ~/.config/systemd/user/y900-stockdax.service
systemctl --user daemon-reload
# 先选择 landscape,但不要在有其他音频任务时启动
~/.local/bin/y900-stockdax-switch landscape
systemctl --user enable --now y900-stockdax.service
```

`switch-stockdax-profile.sh` 只切换 `~/.local/lib/y900-stockdax/current` 软链并尝试 `try-restart`;不会停止当前 Studio 2 服务。切换前后先确认路由和无播放状态。回滚:
```bash
systemctl --user disable --now y900-stockdax.service
rm -f ~/.config/systemd/user/y900-stockdax.service
systemctl --user daemon-reload
```
如果要回切现有 Studio 2,重新启用 `y900-studio2.service`;原配置和二进制保持不变。
