# 给板端会话的自更新请求（可直接发送）

完整步骤见 [REPRODUCE.md 2.10](REPRODUCE.md#210-板端自更新release-直装与回退)。复制以下请求给板端（联网、运行 Arch 的 Y900）：

```text
请读取 y900-porting 仓库 docs/REPRODUCE.md 的 2.10 节，在本机（Y900 平板，联网）执行板端自更新。
默认从 KIDult2226/linux 的最新完整 release 安装（脚本按资产自动选择同时带 portable boot_b、Image、
modules、DTB、userspace、companion 服务/脚本与 SHA256SUMS 的 release；不要写死日期版本；需要固定时
用 RELEASE_TAG=<tag>，REPO 可覆盖）。

1) 克隆 y900-porting 到 /tmp/y900-porting，先以 root 运行
   `bash flash/arch/board/self-update.sh --plan` 核对将选的 release 与全部资产名；
   再以 root 运行 `bash flash/arch/board/self-update.sh`。
   脚本会下载并校验 SHA256SUMS，备份当前 boot_b/Image/DTB/旧模块/userspace/companion，
   安装模块/DTB/Image/userspace，生成并安装 NPU bundle、IRIS/相机/AON/PM3 helper 与服务，
   回读核验 boot_b。确认输出 SELF-UPDATE STAGED AND VERIFIED 后重启；失败不要反复覆盖 boot_b；
   只有当前内核已匹配但缺 companion 时运行 `bash flash/arch/board/self-update.sh --companions-only`。
2) 重启后验收：uname -a、modinfo tb522fu_pen_charger、模块参数、
   /sys/class/power_supply/tb522fu_stylus 与 UPower、pen-charge-status、
   NVTCapacitivePen 分辨率(ABS_X/Y≈140, TILT=57)、三路 GPIO IRQ、
   camera/IRIS/AON 服务、NPU activate verify、zramctl/free/sysctl vm.min_free_kbytes/内存压力服务、
   systemctl --failed、dmesg；8+128 / 12+256 / 16+512 等机型特别核对自适应 ZRAM/内存阈值与 rootfs 已扩满。
3) 回报结果、启动标识、实际 release tag/资产名与异常；失败按 REPRODUCE 2.10 用
   /var/lib/tb522fu/self-update-<tag>/boot_b.old.img 回退，不要反复覆盖 boot_b。
```
