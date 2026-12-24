# 已知问题与规避（Y900 / TB522FU）

[返回 Hub](../README.md) · [硬件矩阵](HARDWARE-MATRIX.md) · [复现教程](REPRODUCE.md)

## ISSUE-1：ath12k/WCN7850 长时 s2idle 唤醒后 WiFi 不可用，后续唤醒卡 ~20s

- **报告**：[`KIDult2226/y900-porting#1`](https://github.com/KIDult2226/y900-porting/issues/1)
- **首发环境**：`7.4.0-rc7-tb522fu-loom10 #86`（2026-12-24），boot `db757025-af17-4c40-984d-bacf4f3e3a79`。
- **现象**：
  - `wlp1s0`（ath12k/WCN7850 PEACH）在 s2idle 长睡（本次 2h22m）唤醒后进入
    `mhi0 ... SYS ERROR` / `RAMDUMP`，`failed to set mhi state: RESUME(7)`、
    `failed to wakeup from wow: -108`；NetworkManager 反复重试 supplicant 后放弃，必须重启。
  - 之后每次 suspend/resume 多等约 20 秒（`timeout while waiting for restart complete`），
    对应 `ATH12K_RESET_TIMEOUT_HZ (20s)`。
- **根因/触发链**：
  - 休眠路径中 `wiphy.wowlan_config` 非空时，ath12k 走 `ath12k_wow_op_suspend`，
    固件保持 WoW 状态；WCN7850 在长时间休眠/+ WoW 事件路径下固件 page fault/RAMDUMP，
    驱动无法从 MHI SYS ERROR 恢复。该卡在 SM8750 上也无法用 WoWLAN magic packet 唤醒
    （CP350 研究：固件只在 PERST# low 时发 WAKE#）。
  - 恢复失败时 `ath12k_core_restart()` 提前返回未 `complete(&ab->restart_completed)`；
    后续 resume 的 `ath12k_core_resume()` 还会在 `ath12k_hif_power_up()` 失败后继续等满 20 秒。
- **修复/规避（已进入主线补丁）**：
  - 内核 `KIDult2226/linux y900/loom10` 提交 `ffd85b64a`：
    - 新增 `ath12k.wowlan_enable` 模块参数（默认 true）；置 0 时不向 cfg80211 广告 WoWLAN，
      且 `ath12k_wow_op_suspend()` 拒绝 WoWLAN、让 cfg80211 回退到非 WoW 的普通 suspend
      （接口 teardown + 唤醒后 firmware restart）。
    - `ath12k_core_resume_early()` power-up 失败和 `ath12k_core_restart()` recovery 失败时
      立即 complete `restart_completed`，消除 20 秒黑屏等待。
  - `[y900-local]` 包 `y900-porting-services` 1.0.0-5 安装（或直接从 `y900-loom10-20261224-universal` release 的 `y900-userspace-20261224.tar.gz` 安装同一组文件）：
    - `/etc/modprobe.d/90-y900-ath12k.conf`：`options ath12k wowlan_enable=0`
    - `/usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable`：pre 阶段清空运行时
      WoWLAN 配置（对旧模块/手动 `iw phy ... wowlan enable` 的兜底）。
  - 手动启用/回退：临时实验可设置 `/sys/module/ath12k/parameters/wowlan_enable=1` 并重新加载
    模块；日常不要启用 WoWLAN。
- **验收命令**：

  ```sh
  cat /sys/module/ath12k/parameters/wowlan_enable          # 期望 N
  iw phy phy0 wowlan show 2>&1 | head -3                  # 应不支持/被拒绝
  # 设置 RTC 兜底后 suspend；唤醒后检查：
  journalctl -b -k --no-pager | grep -Ei 'ath12k|mhi|PM: suspend|reconfigure' | tail -40
  nmcli -f DEVICE,STATE,CONNECTION device status
  ```

- **状态**：内核补丁已推送（`ffd85b64a`）并发布 [`y900-loom10-20261224-universal`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-universal)（31 资产，已包含本修复；历史 `y900-loom10-20261224-wifi-fix`）；`y900-porting-services` 1.0.0-5 配方已提交到 `[y900-local]`（`94b952e`）。板端当前离线/休眠，待开机后安装新模块+配置并做真实 s2idle 复验。
