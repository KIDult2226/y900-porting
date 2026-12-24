# 给板端会话的自更新请求（可直接发送）

完整步骤见 [REPRODUCE.md 2.10](REPRODUCE.md#210-板端自更新release-直装与回退)。复制以下请求给板端（联网的 Y900）：

```text
请读取 y900-porting 仓库 docs/REPRODUCE.md 的 2.10 节，在本机（Y900 平板，联网）执行板端自更新：
release 为 KIDult2226/linux / y900-loom10-20261224-universal。

1) 克隆 y900-porting 到 /tmp/y900-porting，以 root 运行 flash/arch/board/self-update.sh；
   脚本会校验 SHA256SUMS、备份当前 boot_b/Image/DTB/模块/userspace、安装新模块/DTB/Image/userspace，
   写 boot_b 并回读 SHA-256 核验。确认输出 SELF-UPDATE STAGED AND VERIFIED 后重启。
2) 重启后验收：uname -a、modinfo tb522fu_pen_charger、模块参数、
   /sys/class/power_supply/tb522fu_stylus 与 UPower、pen-charge-status、
   NVTCapacitivePen 分辨率(ABS_X/Y≈140, TILT=57)、三路 GPIO IRQ、
   zramctl/free/sysctl vm.min_free_kbytes/内存压力服务、systemctl --failed、dmesg；
   8+128 / 12+256 / 16+512 等机型特别核对自适应 ZRAM/内存阈值与 rootfs 已扩满。
3) 回报结果与异常；失败按 REPRODUCE 2.10 用备份 boot_b.old.img 回退，不要反复覆盖 boot_b。
```
