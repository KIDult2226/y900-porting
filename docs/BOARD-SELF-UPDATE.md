# 板端自行更新（联网从 GitHub Release 安装）

适用场景：平板不在内网，无法由主机 `y900-run`/SSH 推送，但平板本身可以访问 GitHub。
目标 Release：**[`KIDult2226/linux` `y900-loom10-20261224-stylus`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-stylus)**。

本 Release 的同一组资产已经放进 kernel release，板端只需访问 GitHub：

| 资产 | 用途 |
|---|---|
| `Image` | 新内核 `y900/loom10` `4a16c234f`（含手写笔/ath12k/相机等） |
| `modules.tar.gz` | `/usr/lib/modules/7.4.0-rc7-tb522fu-loom10` 完整模块树（含 `tb522fu_pen_charger.ko`、`nt36536_ts.ko`） |
| `sm8750-lenovo-y900-acm.dtb` | 新设备树（`touchscreen-x/y-mm`、释放 GPIO87、CPS8601/OCH1909 节点） |
| `boot_b-y900-loom10-20261224-stylus.img` | 96 MiB `boot_b` 镜像（已由新 `Image` 打包，参考 rootfs 身份） |
| `y900-stylus-userspace-20261224.tar.gz` | udev 通知、`pen-charge-status`、ath12k WoWLAN 配置/system-sleep hook |
| `SHA256SUMS` | 下载校验 |

> 说明：`boot_b` 默认绑定参考机 rootfs。当前参考机可直接用；其它机器需按 `docs/REPRODUCE.md` 2.5 用自己 root-id 重建 `boot_b`，不要直接覆盖。
> 更新前脚本会自动备份当前 `boot_b`、`Image`、DTB 和模块树到 `/var/lib/tb522fu/self-update-y900-loom10-20261224-stylus/`。

## 一键脚本（推荐，板端 root）

平板联网后执行（需要 `curl`、`sha256sum`、`tar`、`dd`；`sudo` 或 root）：

```bash
sudo git clone https://github.com/KIDult2226/y900-porting.git /tmp/y900-porting 2>/dev/null || true
cd /tmp/y900-porting
sudo bash flash/arch/board/self-update-stylus.sh
```

脚本会：下载并校验 Release → 备份当前状态 → 安装模块/DTB/Image 和 userspace 模板 → 写 `boot_b` 并逐字节回读 SHA-256 校验。默认不重启；确认输出 `SELF-UPDATE STAGED AND VERIFIED` 后：

```bash
sudo reboot
```

需要脚本直接重启时用 `sudo bash flash/arch/board/self-update-stylus.sh --reboot`（重启后需本人在平板解锁/登录）。

## 手动步骤（不使用脚本时）

```bash
# 1) 下载
mkdir -p /tmp/y900-stylus && cd /tmp/y900-stylus
BASE=https://github.com/KIDult2226/linux/releases/download/y900-loom10-20261224-stylus
curl -fLO "$BASE/SHA256SUMS"
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb \
         boot_b-y900-loom10-20261224-stylus.img \
         y900-stylus-userspace-20261224.tar.gz; do
  curl -fLO "$BASE/$f"
done
sha256sum --strict --check <(grep -E ' (Image|modules\.tar\.gz|sm8750-lenovo-y900-acm\.dtb|boot_b-y900-loom10-20261224-stylus\.img|y900-stylus-userspace-20261224\.tar\.gz)$' SHA256SUMS)

# 2) 备份
BK=/var/lib/tb522fu/self-update-y900-loom10-20261224-stylus
sudo install -d -m700 "$BK"
sudo dd if=/dev/disk/by-partlabel/boot_b of="$BK/boot_b.old.img" bs=4M iflag=direct status=none
sudo cp -a /boot/Image "$BK/Image.old"
sudo cp -a /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb "$BK/dtb.old"

# 3) 安装模块 / DTB / Image / userspace
sudo tar -xzf modules.tar.gz -C /
sudo depmod -a 7.4.0-rc7-tb522fu-loom10
sudo install -Dm644 sm8750-lenovo-y900-acm.dtb /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb
sudo install -m644 Image /boot/Image
sudo tar -xzf y900-stylus-userspace-20261224.tar.gz -C /
sudo rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
sudo systemd-hwdb update
sudo udevadm control --reload-rules

# 4) 写 boot_b 并回读核验（只有两个 SHA-256 一致才重启）
sudo dd if=boot_b-y900-loom10-20261224-stylus.img of=/dev/disk/by-partlabel/boot_b bs=4M oflag=direct conv=fsync status=none
sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
sha256sum boot_b-y900-loom10-20261224-stylus.img

# 5) 重启并在重启后验收
sudo reboot
```

## 重启后验收清单（板端）

```bash
uname -a
# 期望：7.4.0-rc7-tb522fu-loom10（新构建）
modinfo tb522fu_pen_charger | grep -E 'alias|parm|vermagic'
cat /sys/module/tb522fu_pen_charger/parameters/*
cat /sys/class/power_supply/tb522fu_stylus/{present,capacity,status,model_name} 2>/dev/null || true
pen-charge-status
# 若手写笔已吸附：应出现 tb522fu_stylus，UPower 应出现 battery_tb522fu_stylus
upower -e | grep -i stylus || true
# 触摸/笔分辨率：NVTCapacitivePen 应为 ABS_X/Y res=140、ABS_TILT_X/Y res=57
grep -A16 'NVTCapacitivePen' /proc/bus/input/devices || true
# 三路 GPIO IRQ（hall 54/67 + CPS 87）与驱动日志
grep -iE 'tb522fu|pen|hall|cps' /proc/interrupts | head -20 || true
dmesg | grep -iE 'tb522fu|pen_charger|cps8601|ombudsman|och1909' | tail -80
systemctl --failed --no-legend
```

niri 配置里加入手写笔映射（模板已含）：

```kdl
input {
    tablet {
        map-to-output "DSI-1"
    }
}
```

## 回退

```bash
BK=/var/lib/tb522fu/self-update-y900-loom10-20261224-stylus
sudo dd if="$BK/boot_b.old.img" of=/dev/disk/by-partlabel/boot_b bs=4M oflag=direct conv=fsync status=none
sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
sudo reboot
```

需要恢复旧模块/DTB/userspace 时从 `$BK/modules-old.tar.gz`、`$BK/Image.old`、`$BK/sm8750-lenovo-y900-acm.dtb.old`、`$BK/userspace-old.tar.gz` 取回（userspace 可用 `sudo tar -xzf "$BK/userspace-old.tar.gz" -C /`）。

## 给板端会话的请求（可直接复制；也见 [BOARD-SELF-UPDATE-REQUEST.md](BOARD-SELF-UPDATE-REQUEST.md)）

```text
请阅读 y900-porting 仓库 docs/BOARD-SELF-UPDATE.md，并在本机（Y900 平板，联网）按
flash/arch/board/self-update-stylus.sh 从 KIDult2226/linux Release
y900-loom10-20261224-stylus 自更新：下载并校验 SHA256SUMS，备份当前 boot_b/Image/DTB/模块，
安装新模块/DTB/Image/userspace 模板，回读核验 boot_b 后重启。重启后检查
uname -a、modinfo tb522fu_pen_charger、/sys/module/tb522fu_pen_charger/parameters/、
/sys/class/power_supply/tb522fu_stylus、pen-charge-status、UPower battery_tb522fu_stylus、
NVTCapacitivePen 分辨率(140/57)、三路 GPIO IRQ 和 dmesg，把结果回报；若失败按文档回退。
```
