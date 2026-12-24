# 给板端会话的自更新请求（可直接发送）

完整步骤与验收项见 [BOARD-SELF-UPDATE.md](BOARD-SELF-UPDATE.md)。

```text
请在本机（Y900 平板，联网）从 GitHub 自更新到 kernel release
KIDult2226/linux y900-loom10-20261224-stylus：

1) 阅读 https://github.com/KIDult2226/y900-porting 的 docs/BOARD-SELF-UPDATE.md；
2) 拉取 y900-porting 仓库后，以 root 运行：
   sudo bash flash/arch/board/self-update-stylus.sh
   脚本会下载并校验 SHA256SUMS（Image、modules.tar.gz、DTB、96MiB boot_b、
   y900-stylus-userspace tar），备份旧 boot_b/Image/DTB/模块，安装新内核模块/DTB/
   Image/userspace 模板，写入 boot_b 并逐字节回读校验；默认不自动重启；
3) 看到 "SELF-UPDATE STAGED AND VERIFIED" 后执行 sudo reboot；重启后登录桌面并验收：
   - uname -a 为 7.4.0-rc7-tb522fu-loom10
   - cat /sys/module/tb522fu_pen_charger/parameters/*
   - cat /sys/class/power_supply/tb522fu_stylus/{present,capacity,status,model_name}
   - pen-charge-status；如吸附手写笔，确认 UPower battery_tb522fu_stylus
   - grep -A16 NVTCapacitivePen /proc/bus/input/devices（应为 res=140、tilt=57）
   - 三路 GPIO IRQ、dmesg 中 tb522fu/pen/cps 日志、systemctl --failed 为空
4) 回报结果与异常；失败按文档用 /var/lib/tb522fu/self-update-y900-loom10-20261224-stylus/
   boot_b.old.img 回退，不要反复覆盖 boot_b。
```
