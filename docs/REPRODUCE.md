# Y900 / TB522FU Arch Linux 复现教程（最短路径）

对象：联想拯救者 Y900 13（Lenovo TB522FU，SM8750 / Snapdragon 8 Elite，Adreno 830，13 GiB 可用内存，BOE NT36536E 3840×2560 120 Hz 双 DSI）。
起点：原厂 Android ZUI 2.5.10.076，B 槽。
终点：Arch Linux ARM64 直接跑在 `userdata`（`/dev/sda16`，ext4）上，niri + Dux Shell 桌面、全硬件补丁内核、中文输入、Android 应用（DroidLoom）、音频与 NPU 可用。

这份教程按 2026-12-21 的最终状态写，只保留能走通的最短路线；踩过的坑集中放在[第 5 节](#5-注意事项与坑)。逐项结论与边界在 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)；原始实机证据保存在作者本机 `/home/kidult226/Y900/`，不随仓库分发。

当前成果（2026-12-21）：

| 层 | 最终状态 |
|---|---|
| 启动 | 解锁 BL，原厂 `boot_a` 留 Android，`boot_b` 跑 Linux；`userdata` 全盘 ext4（441 GiB）挂为 `/`；原厂 `init_boot` 可回退 |
| 内核 | `7.4.0-rc7-tb522fu-loom10`，分支 `y900/loom10` 已到 `e2b20dd48b`（含 EAS 容量权重 #39）；公开发布 `y900-loom10-20261219-1023-gaze` |
| 桌面 | niri `26.04.r3255.g4fb2b944-1` + Dux Shell `2.2.0.r6337.g10fcda48-1` + Dux Files `r307` + Zones / 虚拟键盘 / Quickshell 栈，3840×2560@120，3× HiDPI |
| 硬件 | 显示、触控、磁吸键盘（含 RGB）、触控板、GPU、六路扬声器、三摄、Wi-Fi、蓝牙、SD、传感器、NPU、IRIS 硬解、手电筒、灯环可用；TPM、USB Host/DP、无线充电、触觉等仍未通过 |
| Android | DroidLoom `main`（`9678fad`）运行 Android 17 cell；平板身份、Activity Embedding、微信分栏、Monet、App Freezer、内存压力策略已落地 |
| 音频 | 内核 1023 硬件上限 + Awinic 监测（`awgroup-battery-fix`）；`y900-stockdax.service` 当前 landscape profile；Studio2 保留为回退；EasyEffects STAX SPIRIT S3 AutoEq 预设 |
| 安全/锁屏 | Gaze 前摄刷脸（仅 Dux 锁屏，HWKM 封存），首次密码登录；Passkey/TPM 阻塞 |

## 0. 最短路径

| 步 | 目的 | 做什么 | 用时 | 判据 |
|---|---|---|---|---|
| 1 | 打开 bootloader 校验并留下回退底牌 | 9008 EDL 备份 LUN4 / LUN0，UBL 方案解锁 BL，恢复原厂 LUN4 GPT 与 `boot_a/boot_b` | 30–60 分钟 | `fastboot getvar unlocked` 为 `yes`，Android 能进，原分区备份有 SHA-256 |
| 2 | 让 GPU/音频/Wi-Fi/BT/触控有固件可加载 | 从自己的设备/固件提取 vendor 固件，生成固件 overlay | 10 分钟 | 91 个 vendor 文件对上 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv) |
| 3 | 做出要写进平板的两个镜像 | 做 32 GiB `arch.img` 与 96 MiB `boot_b` 镜像 | 5–15 分钟 | ext4 标签 `arch`、`ANDROID!` 头、AVB 元数据 `c82349c7…` |
| 4 | 把两个镜像放到 UFS 正确位置并首次启动 Arch | 9008 写 `boot_b`（LUN4 LBA 331552）和 `userdata`（LUN0 LBA 6448808），回读校验后重启 | 5 分钟 | 串口 `1d6b:0104` 枚举，`root/arch` 能登录 |
| 5 | 把根卷扩满可用空间并装上桌面 | `resize2fs /dev/sda16`，联网，装桌面栈与运行组件 | 20–40 分钟 | `df -h /` 约 441 GiB，niri + Dux 进入桌面 |
| 6 | 升级到最终可用状态 | 按需更新内核（带 NPU bundle）、音频、DroidLoom、Gaze | 10–30 分钟 | 第 3、4 节各项的最终状态 |

每一步下面会先写「目的」，再给命令；可选步骤（如 2.3）不适用于你的情况可以跳过。下文命令按 Linux / WSL2 / 容器 / macOS 终端写，Windows 原生工具做同一件事，对照 1.1 的表操作即可。

> 只支持当前槽位 `_b` 且固件为 2.5.10.076 的设备。2.0.15.026 的 `gpt_main4` 不是本机的 GPT，不能混用。解锁会清空 Android 数据，且**没有公开回锁路径**。

## 1. 前期准备

### 1.1 设备与主机

- Y900 13（TB522FU）一台，电量 > 60%，USB-C 数据线；能进 9008（EDL）与 fastboot。
- 主机不限系统：Windows、macOS、Linux 都能完成整条刷入流程，不需要单独准备一台 Linux 机器。只是三类操作偏好不同：
  - 原厂 UBL 解锁教程本来就是 Windows 刷机匣流程；
  - 打包镜像的 bash 脚本需要 Linux 用户态，Windows 用 WSL2、macOS 用 Docker/Lima/UTM 里的 Linux 就能跑；
  - 串口登录和 `adb`/`fastboot` 三个系统都原生支持。
- 需要约 15 GB 空闲磁盘：EDL 分区备份约 4.2 GiB、rootfs/镜像约 3 GiB、可选的原厂全字库 13 GB。
- 各系统常用做法：

  | 要做什么 | Windows | macOS | Linux |
  |---|---|---|---|
  | `adb` / `fastboot` | Android SDK Platform Tools（必要时装 Google USB Driver） | `brew install android-platform-tools` | 装 `android-tools` |
  | 9008 EDL 读写 | 刷机匣 / LTBox 等 9008 工具按 UBL 原帖操作；或在 WSL2 里跑 `qdl-rs`（需 usbipd-win 把 9008 设备转进 WSL） | 在 Linux 虚拟机里跑 `qdl-rs` 并直通 USB；原生 macOS 主要用 `adb`/`fastboot` | `qdl-rs`（参考机在 `/tmp/qdlrs/target/release/qdl-rs`） |
  | 打包 rootfs / `boot_b` 镜像 | WSL2 或 Docker Linux 容器运行 [`flash/arch/`](../flash/arch/) 里的脚本 | Docker / Lima / UTM 里的 Linux 运行同样脚本 | 本机直接运行脚本 |
  | 串口控制台 | 设备管理器看 COM 口，PuTTY / Tera Term，115200 8N1 | `/dev/cu.usbmodem*`，`screen /dev/cu.usbmodem* 115200` | `/dev/ttyACM0`，`tio` / `screen` / `minicom`，115200 8N1 |
  | Magisk 修补 `init_boot` | 平板端执行 `boot_patch.sh`，主机只负责 `adb pull/push` | 同左 | 同左 |

- 打包脚本依赖 `fakeroot`、`e2fsprogs`（`mke2fs`/`debugfs`）、`mkbootimg`、`unpack_bootimg`、`avbtool`、`openssl`、`python3`；Linux 参考机的安装命令：
  ```bash
  # Arch Linux 参考机（其他发行版/镜像装齐同名工具即可）
  sudo pacman -S --needed android-tools e2fsprogs fakeroot openssl python3 7zip
  ```
  `make-firmware-overlay.sh`、`make-rootfs.sh`、`make-bootimg.sh` 都是普通 bash 脚本，在任意 Linux 用户态里都能运行；不是要求宿主机本身是 Linux。

### 1.2 需要准备的文件

| 文件 | 来源 | 参考机路径（换成你自己的目录即可） | 是否已推到 repo |
|---|---|---|---|
| `ArchLinuxARM-aarch64-latest.tar.gz` + `.sig` | [Arch Linux ARM 官方](https://archlinuxarm.org/os/ArchLinuxARM-aarch64-latest.tar.gz)，用 `archlinuxarm.gpg` 验签 | `~/Y900/private/build/ArchLinuxARM-aarch64-latest.tar.gz` | 否（官方源，体积 829 MB） |
| UBL 解锁包（`TB522_xbl_s_devprg_ns.melf`、`B_GPT_main4.bin`、`Unlock_8E_UEFI.img` 等） | 酷安 [74842401](https://www.coolapk.com/feed/74842401)（作者 `@啊对对对6`）；哈希见 `~/Y900/private/ubl-restore/README.md` | `~/Y900/TB522_UBL_酷安@啊对对对6/` | 否（第三方文件，按哈希核对） |
| 原厂固件包 | ZUI 全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（仅作恢复/参考，别拿它的 GPT 当 2.5.10.076）；设备实际运行 2.5.10.076 | `~/Y900/TB522_ZUXOS_2.0.15.026_Tool.7z` | 否（13 GB，超过 GitHub 资产限制） |
| 内核 release 资产 | [linux `y900-loom10-20261219-1023-gaze`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze)：`Image`、`modules.tar.gz`、`initramfs.cpio.gz`、DTB、NPU/IRIS/Gaze 模块与脚本 | `~/Y900/private/work/.../kernel-1023-artifacts/`、`~/Y900/private/build/tb522fu-loom7/loom10/artifact-93204/` | 已在 linux release |
| 桌面栈包 | [desktop-env-forks `desktop-2026.12.19.3`](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3)（`y900.db`、14 个 aarch64/x86_64 包） | 下载后 `pacman -U` | 已在 desktop-env-forks release |
| 刷机套件（本教程新增） | 本仓库 [`flash/arch/`](../flash/arch/) 与 release `arch-kit-20261221`：overlay 配置、固件脚本、rootfs/bootimg 构建脚本、板端更新脚本、固件清单、预构建 `boot_b` | `~/Y900/repos/y900-porting/flash/arch/` | 是 |
| vendor 固件（touch/GPU/ADSP/BT/Wi-Fi/ACF/VPU 共 91 个文件） | 从**自己的**设备 dump（`y900-fw.tar`，提取到 `~/Y900/private/firmware/extracted/vendor`）或官方全量包提取；目标清单与 SHA-256 见 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv) | `~/Y900/private/firmware/`、`~/Y900/private/build/arch-overlay/` | **不随仓库分发**（厂商二进制），用脚本从你自己的转储生成；音频拓扑 `TB522FU-tplg.bin` 与 UCM 已随 `flash/arch/overlay` 提供 |
| Magisk v30.7 APK | [topjohnwu/Magisk](https://github.com/topjohnwu/Magisk/releases/tag/v30.7) | `~/Y900/private/magisk/Magisk-v30.7.apk` | 否（第三方） |
| Gaze / 日常应用包 | Gaze 包 `gaze-y900-camera-gui-0.6.2-6-aarch64.pkg.tar.zst` 在本机；其余见第 3、4 节 | `~/Y900/private/build/tb522fu-loom7/cp91/gaze188/` | 否 |

> 说明：仓库和 release 只放我们自己写的脚本、配置、内核与桌面包。Lenovo/Qualcomm/Awinic 的厂商固件、UBL 第三方镜像、13 GB 原厂全量包不上传，教程给出提取脚本和哈希清单；用自己的设备转储同样可用。
> 上游参考仓库（`TB522FU-UEFI`、`tb522fu-debian`、`arkylin/y900-linux` 等）不需要新用户克隆或编译；所需音频拓扑、UCM、内核与桌面包都在本仓库或对应 release 里，这些仓库只在文末「上游参考与致谢」列出。

### 1.3 参考机与板端路径约定

下表的 `~/Y900/...` 是参考机（Linux 主机）上的路径，用来对应本文的命令和日志；你在 Windows/macOS 上可以换成任意工作目录，脚本参数都是显式路径，不依赖这些固定位置。

| 路径 | 内容 |
|---|---|
| `~/Y900/private/build/tb522fu-loom7/` | 全部验收证据、私有脚本与旧候选（`R`） |
| `~/Y900/private/build/arch-overlay/` | 第一版 rootfs overlay（含 UCM、拓扑与 91 个固件） |
| `~/Y900/private/build/arch.img` | 32 GiB 首启 rootfs 镜像 |
| `~/Y900/private/build/bootimg-final/new-boot-final.img` | 首启 boot_b 镜像（旧 7.3 ci0 内核） |
| `~/Y900/evidence/stock-20261213-110929/` | 原厂 EDL 备份（LUN4 分区、LUN0 GPT、日志） |
| `/var/lib/tb522fu/` | 板端内核镜像、回退镜像、NPU/IRIS bundle、内核选择脚本 |
| `/usr/local/libexec/y900-*`、`/usr/local/lib/y900-*` | 板端辅助命令与服务（`y900-npu`、`y900-sound`、`y900-stockdax-switch`、`y900-ambient`、`y900-charge` 等） |
| `~/.config/dms/color-luts/` | Dux 面板 3D LUT 配置 |

## 2. 刷入

### 2.1 进 9008、备份原厂分区

**目的**：在动任何分区前，先把本机 GPT、`boot_a/boot_b`、`init_boot`、`vbmeta`、`pvmfw` 这些原始分区完整拿走。后面解锁、刷 Linux、回退原厂都要靠这份备份；同时确认 `boot_b` 与 `userdata` 在 UFS 上的扇区偏移，2.6 的写入不能靠猜。

进入 9008：关机（长按电源 15 秒），按住音量加（部分机器音量加+减）再插 USB，主机出现 USB 设备 `05c6:9008`。`fastboot oem edl` / `reboot edl` 这台机器不支持。Windows 可以用 UBL 原帖的刷机匣 / LTBox 做同样的分区备份；下面的命令是 Linux/WSL 的 `qdl-rs` 写法。

`LUN4` 是放 boot 系列分区的 UFS boot LUN，`LUN0` 是主 LUN（`userdata` 在里面）。使用 `qdl-rs` 和 loader `TB522_xbl_s_devprg_ns.melf`，按 4096 字节扇区操作：

```bash
Q=/tmp/qdlrs/target/release/qdl-rs
L=~/Y900/TB522_UBL_酷安@啊对对对6/TB522_xbl_s_devprg_ns.melf
D=~/Y900/evidence/stock-20261213-110929/edl-backup

# LUN4 GPT 与分区（boot_a/boot_b/init_boot/vbmeta/pvmfw/...）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 dump-gpt -o "$D/gpt-lun4"
$Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 dump -o "$D/lun4"
# LUN0 GPT（确认 userdata 起始扇区）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 0 --sector-size 4096 dump-gpt -o "$D/gpt-lun0"

sha256sum "$D"/lun4/boot_a "$D"/lun4/boot_b "$D"/lun4/init_boot_b "$D"/lun4/vbmeta_b "$D"/lun4/pvmfw_b \
  > "$D/lun4-SHA256SUMS.txt"
```

参考机原厂值：`boot_a` SHA-256 `0506bd9df9d4abd166b878aeac90d9dc65aacb496343afcc31f5a6000027878a`，`boot_b` `aeb04f967db8d5d35af82b21502824efff39f6016f16e0778cc58484cae3d45a`，两者各 100663296 字节；`boot_b` 在 LUN4 LBA 331552（24576 个 4K 扇区），`init_boot_b` 在 LBA 426244（8 MiB），`userdata` 在 LUN0 LBA 6448808（sysfs 512 字节扇区号 51590464）。

### 2.2 解锁 bootloader（UBL 路线）

**目的**：让 bootloader 接受非原厂签名的 `boot_b`。解锁标志记在设备安全分区里，不在 GPT 或 boot 分区里；所以用临时 UEFI 解锁后，再把 2.1 的原厂 GPT 和 `boot_a/boot_b` 写回去，既保留解锁状态，又让 Android 恢复原样启动、后续系统的启动链不被临时镜像占着。

官方 `sn_*.img` + `fastboot oem unlock` 路线在 2.5.10.076 上没有走通，最终用的是酷安 UBL 方案（Windows 用刷机匣，Linux 用 9008 工具，操作对象相同；严格按原帖，只操作当前 B 槽）：

1. Android 开发者选项里打开「OEM 解锁」，记录当前槽位为 `b`。
2. 进 9008，先按 2.1 备份原厂 LUN4 与 LUN0 GPT。
3. 写解锁 GPT：`B_GPT_main4.bin` 写到 LUN4 的 `gpt_main4`（LBA 0 起 6 个 4K 扇区）。B 版会临时删掉 `vbmeta_b`、`pvmfw_b` 两个条目，让临时 UEFI 能启动。
4. 把 `Unlock_8E_UEFI.img` 写到 `boot_a` 和 `boot_b`。
5. 重启进临时 UEFI / fastboot，执行 `fastboot flashing unlock`（按屏幕提示确认）。
6. 回到 9008，用 2.1 的本机原始备份写回 LUN4 主/备 GPT、`boot_a`、`boot_b`（`restore-stock.sh` 是当时的一次性脚本），逐项回读比对 SHA-256。解锁标志不在这些分区里，写回后仍保持 `unlocked: yes`，Android 可以正常启动。
7. 重启后核对：`fastboot getvar unlocked` 为 `yes`，Android 中 `ro.boot.flash.locked=0`、`verifiedbootstate=orange`。

UBL 包内文件哈希（见 `~/Y900/private/ubl-restore/README.md`）：`TB522_xbl_s_devprg_ns.melf` `ba48ef98…`，`Unlock_8E_UEFI.img` `87f077c1…`，`B_GPT_main4.bin` `c00a16d8…`，官方 `sn_*.img` `414c8a20…`。UBL 方案没有公开回锁路径，`fastboot flashing lock` 不要试。

### 2.3 可选：Magisk root 与从 Android 提取固件

**目的**：临时拿到 root，直接从运行中的原厂 Android 读出本机设备树、固件和传感器配置，比从全量包拼更贴近这台机器。只装 Linux 可以跳过，改用原厂全量包提取；需要核对本机 FDT 或运行态固件时再做。

做移植调研时用 Magisk 30.7 修过 `init_boot_b`（补丁在平板端执行，Windows/macOS 只要能用 `adb` 拉推文件即可）。为什么不改 `boot`：Android boot v4 的通用 ramdisk 在 `init_boot`，`boot` 只放内核。

1. 用 Magisk APK 内的 `boot_patch.sh`（arm64 的 `libmagiskboot.so` / `libmagiskinit.so` 等重命名为 `magiskboot`/`magiskinit`）在设备上修补当前槽 `init_boot_b.img`：
   ```bash
   KEEPVERITY=false KEEPFORCEENCRYPT=false PATCHVBMETAFLAG=false RECOVERYMODE=false sh boot_patch.sh init_boot_b.img
   ```
   输出约 8 MiB。
2. 该 bootloader 的 fastboot 不认 `flash init_boot`（返回 `unknown command`），走 9008 写 LUN4 的 `init_boot_b`（LBA 426244，2048×4K）：
   ```bash
   $Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 --read-back-verify \
     write-raw --start-sector 426244 --sectors 2048 new-boot-b.img
   ```
3. 重启后 `su -c id` 为 uid 0。抓取 `/vendor/firmware`、`/vendor/firmware_mnt/image`、`/vendor/bt_firmware/image` 与 `/proc/device-tree`，参考机产物：`~/Y900/private/firmware/y900-fw.tar`（165 MB，777 个条目）、`fdt.dtb`、`gpt-main.bin`。

### 2.4 制作 Arch rootfs（32 GiB ext4）

**目的**：做出新内核能校验、能挂载的根文件系统。overlay 补的是首启必需的系统配置（fstab、USB 网络、串口登录、模块自动加载、ALSA UCM）；固件 overlay 决定 GPU/音频/Wi-Fi/BT/触控能否加载；`/etc/y900-arch-root` 标记让 `y900/init` 拒绝把别的分区当根挂载。

准备三个输入：官方 ALARM tarball、仓库里已有的 `flash/arch/overlay`（已带 UCM 与音频拓扑，不需要去克隆 UEFI 源码）、按自己设备转储生成的固件 overlay。`make-firmware-overlay.sh` 与 `make-rootfs.sh` 是 bash 脚本，在 Linux、WSL2 或 Docker/Lima 的 Linux 环境里跑，参数换成你自己的路径。

```bash
cd ~/Y900/repos/y900-porting
# 1) 固件 overlay（91 个 vendor 文件，输出目录自己指定）
./flash/arch/make-firmware-overlay.sh \
  ~/Y900/private/firmware/extracted/vendor \
  /tmp/y900-fw-overlay

# 2) 32GiB ext4 镜像（需要 fakeroot）
./flash/arch/make-rootfs.sh \
  ~/Y900/private/build/ArchLinuxARM-aarch64-latest.tar.gz \
  ./flash/arch/overlay \
  /tmp/y900-fw-overlay \
  /tmp/arch.img 32G
```

脚本做的事与首启镜像一致：在 fakeroot 里解压 ALARM、叠加 `flash/arch/overlay`（`etc/fstab`、hostname、networkd USB 口、`modules-load.d/tb522fu.conf`、UCM 两个配置、串口/getty/networkd wants）与固件；把 root 临时口令设为 `arch`；写入根卷标记：

```text
board=lenovo-tb522fu
root=arch
userdata-start=51590464
userdata-start-4k=6448808
```

然后 `truncate -s 32G` + `mke2fs -t ext4 -L arch -d rootfs.tar.gz arch.img`。rootfs 里已经包含 `y900/init` 所需的 `/etc/y900-arch-root` 标记、`/usr/lib/modules` 目录、`/home/alarm`、`pacman` 与固件。

> 参考机的原始工件：`~/Y900/private/build/arch-rootfs.tar.gz`（852 MB）、`arch.img`（稀疏 2 GB / 逻辑 32 GiB）。仓库不直接放含厂商固件的 rootfs tar，按上面脚本用你自己的 dump 生成即可。

### 2.5 制作 boot_b 镜像

**目的**：把内核 `Image` 装进 bootloader 认识的 96 MiB `boot_b` 分区格式。loom10 的 `Image` 已内嵌 initramfs 和匹配的 `modules.tar.gz`，不用另配 ramdisk；保留原厂 `boot_b` 的 AVB 元数据只是维持原有分区布局，让解锁状态下的 bootloader 接受它，不是给新内核做厂商签名。

**最省事：直接用预构建镜像**（不需要任何构建工具，Windows/macOS/Linux 都行）。从 release `arch-kit-20261221` 下载 `boot_b-y900-loom10-20261219-1023-gaze.img`（SHA-256 见 `SHA256SUMS`），用 9008 工具按 2.6 的偏移写入即可。它由公开内核 release 的 `Image` 和参考机原厂 `boot_b` 生成；如果你的原厂 `boot_b` 元数据不是 `c82349c7…`，再用下面的脚本从自己的备份重新生成。

**自己生成时**：loom10 的 `Image` 来自 `y900/build-kernel.sh`（先用 `mkinitramfs.py` 替换参考 initramfs 里的模块包，再 `make Image`）。首启只需把 release 的 `Image` 装进 96 MiB 的 `boot_b`：

```bash
gh release download y900-loom10-20261219-1023-gaze -R KIDult2226/linux -p Image -D /tmp/y900-rel
~/Y900/repos/y900-porting/flash/arch/make-bootimg.sh \
  ~/Y900/evidence/stock-20261213-110929/edl-backup/lun4/boot_b \
  /tmp/y900-rel/Image \
  /tmp/boot_b.img
```

`make-bootimg.sh` 从原厂 `boot_b` 取出 AVB 元数据（参考哈希 `c82349c7…`）和空 ramdisk，用 `mkbootimg --header_version 4 --kernel Image --ramdisk old/ramdisk --cmdline ''` 重打包，再 `avbtool append_vbmeta_image --partition_size 100663296`，并校验 `ANDROID!` 头、`ARM64` 魔数、kernel payload 与 AVB 元数据回读。`fastboot flash boot_b` 在这台 bootloader 上不可用，写入统一走 9008。

参考机首启镜像（7.3 ci0 内核）是 `~/Y900/private/build/bootimg-final/new-boot-final.img`，SHA-256 `332448d4c7eb455efb5dae827c89c7e7fc7fe5abedfa061576d6318a43f344e5`；它的内核已被 loom10 取代，只在需要对照旧日志时用。

### 2.6 9008 写入并重启

**目的**：把 `boot_b` 和 Arch 根镜像写进 UFS 的正确位置，让设备重启后直接进 Arch。为什么写两次后要回读：UFS 写入可能因线材、供电或 EDL 中途断开而出错，写坏 `boot_b` 会进不了系统，只能再回 9008 恢复。这里只写 `boot_b` 和 `userdata`，`boot_a`、`vbmeta`、`super` 等保持原样。

```bash
Q=/tmp/qdlrs/target/release/qdl-rs
L=~/Y900/TB522_UBL_酷安@啊对对对6/TB522_xbl_s_devprg_ns.melf

# 只写 boot_b（LUN4 LBA 331552，24576 个 4K 扇区，96MiB）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 --read-back-verify \
  write-raw --start-sector 331552 --sectors 24576 /tmp/boot_b.img

# 写 Arch 根到 userdata（LUN0 LBA 6448808，8388608 扇区 = 32GiB）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 0 --sector-size 4096 --read-back-verify \
  write-raw --start-sector 6448808 --sectors 8388608 /tmp/arch.img

$Q --backend usb -l "$L" -s ufs reset system
```

写完可 `dump-part boot_b` 回读 SHA-256 核对（Windows 刷机匣里用对应分区的回读/校验功能）。`userdata` 被覆盖后 **Android 应用数据全部丢失**，原厂系统分区还在，DroidLoom 之后从这些分区跑 Android。

### 2.7 首启、串口登录、扩满 userdata

**目的**：确认设备确实从 `userdata` 的 Arch 根启动，并拿到一个 root shell；然后把这个 32 GiB 的根扩到整个 `userdata`，否则约 410 GiB 空间白白浪费。扩盘前先核对分区名、起始扇区、ext4 标签和标记文件，是为了避免对错分区执行 `resize2fs`。

首次启动约 30 秒内出现 USB gadget `1d6b:0104`（Y900 Arch bring-up），115200 8N1。Linux 上是 `/dev/ttyACM0`，macOS 上是 `/dev/cu.usbmodem*`，Windows 上在设备管理器里看到新 COM 口后用 PuTTY/Tera Term 打开。若根卷校验失败会停在 `Y900: ...` 维护 shell，不会写数据。登录后先改密码：

```text
y900-arch login: root
Password: arch
[root@y900-arch ~]# passwd
```

核对根卷身份，然后在线扩到整个 `userdata`（约 448 GiB）：

```bash
cat /sys/class/block/sda16/uevent     # PARTNAME=userdata, MAJOR=259, MINOR=67
cat /sys/class/block/sda16/start      # 51590464
blkid /dev/sda16                      # LABEL="arch" TYPE="ext4"
cat /etc/y900-arch-root               # board=lenovo-tb522fu / root=arch / userdata-start=51590464
resize2fs /dev/sda16
df -hT /                              # /dev/sda16 ext4 ~441G
```

串口在最终系统里仍由 `serial-getty@ttyGS0.service` 提供，登录页 tty1 由 `getty@tty1.service` 提供。

### 2.8 联网与软件安装

**目的**：首启后的系统只有基础 rootfs 和固件，没有联网管理器和桌面；这一步让平板连上网，装上桌面栈、DMS 插件和运行组件，变成能日常使用的系统。先装 NetworkManager 是因为 overlay 只带了 Wi-Fi 固件和 USB 网口配置，还没装扫描/认证 Wi-Fi 的用户态程序。

首启 overlay 默认把 USB gadget 配成 `usb0`（`172.26.52.1/30`），Wi-Fi 固件已装，但用户态 supplicant 需要自己装。参考机的最终系统用 NetworkManager：

```bash
pacman -Syu
pacman -S --needed networkmanager wpa_supplicant iwd wireless-regdb
systemctl enable --now NetworkManager
nmcli device wifi list
nmcli device wifi connect "<SSID>" password "<密码>"
```

`/etc/pacman.d/mirrorlist` 是 USTC/TUNA 的 archlinuxarm 源。桌面栈、额外仓库与 AUR 配置见 [docs/PACMAN-REPO-Y900.md](PACMAN-REPO-Y900.md) 和[第 4 节](#4-软件)。最短安装顺序：

```bash
# /etc/pacman.conf 在 [core] 前加 [y900]（SigLevel = Optional TrustAll）
# Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download
pacman -Sy
yay -S niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-base-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard
# 联想附加功能（键盘 RGB / 灯环 / 手电筒）
git clone https://github.com/KIDult2226/dux-lenovo-extras /tmp/dux-lenovo-extras
cd /tmp/dux-lenovo-extras && ./install.sh --system && ./install.sh
dms ipc call plugins enable lenovoExtras
dms ipc call plugins enable lenovoKbdLight
dms ipc call plugins enable lenovoRingLight
```

为什么用 `[y900]` 源：桌面栈和定制包由 GitHub Actions 预编译，平板只下载安装 aarch64 包，不需要在板上编译源码。其余组件（内核 NPU bundle、DroidLoom、StockDAX、Gaze、应用）按第 3、4 节各自仓库/路径安装。

### 2.9 内核更新与回退

**目的**：把板端内核升级到目标版本，同时保证 NPU、IRIS、Gaze 这些外挂模块和内核 vermagic 一致。内核和模块 ABI 对不上会出现 NPU 不激活、视频硬解失效或启动失败；所以更新前先保留旧镜像，写入前后都回读校验 `boot_b`，出问题能切回上一版。

板端更新脚本在 [`flash/arch/board/`](../flash/arch/board/)：`prepare-boot-loom10.sh`（loom9 → loom10）、`select-kernel.loom10`、`select-kernel.loom9`、`90-y900-zram.conf`、`zram-swap.service`。参考机的完整流程见 [docs/BUILD.md](BUILD.md)：

1. 从 [linux release](https://github.com/KIDult2226/linux/releases) 取 `Image`、`modules.tar.gz`、`initramfs.cpio.gz`、DTB、`tb522fu-cdsp-enable.ko`、`install-npu-bundle.sh`、`activate*` 等。
2. 先停 DroidLoom、卸 microSD、确认电量 ≥ 60%、桌面会话满足 guard，然后 `prepare-boot-loom10.sh` 生成 `/var/lib/tb522fu/boot-loom10/{loom9.img,loom10.img}` 并安装 `/var/lib/tb522fu/npu-loom10` 与 `activate.loom10`。
3. `select-kernel loom10 install --desktop-boot "$(cat /proc/sys/kernel/random/boot_id):$(loginctl show-seat seat0 -p ActiveSession --value)"`，脚本会逐扇区回读校验 `boot_b`。
4. 需要回退时先停 DroidLoom 并卸 SD，再 `select-kernel loom9 install --desktop-boot <boot_id>:<sid>`，重启。板端始终保留上一版镜像。

更新后核对：`uname -r`、`activate.loom10 verify`、`tb522fu-npu-ready@kidult226` active、`y900-npu run` 两轮 PASS、`/dev/fastrpc-cdsp` 权限与 ACL。loom10 早期后的内核构建细节、当前分支与提交以 [linux 仓库](https://github.com/KIDult2226/linux) 和 [BUILD.md](BUILD.md) 为准。

### 2.10 恢复原厂 Android

**目的**：需要回 Android、送修或转手时，把原厂启动链恢复回去。这个操作只恢复 Android 系统，`userdata` 里的 Android 数据已经被 Arch 覆盖，找不回来；解锁标志也不会清除。

- 9008 写回本机备份的 LUN4 主/备 GPT、`boot_a`、`boot_b`、`vbmeta_a/b`、`pvmfw_a/b`（至少 `boot_a`/`boot_b`/GPT），再按需刷回原厂 `super`/`vendor_boot` 等。Windows 可用刷机匣/LTBox，Linux/WSL 用 2.1 的 `qdl-rs`。
- 清除/重建 `userdata`（已被 Arch ext4 覆盖，Android 数据无法恢复）。
- 重启进 Android。`fastboot getvar unlocked` 仍为 `yes`，这不是失败；UBL 没有回锁步骤。
- 不要拿 2.0.15.026 的 `boot`/`init_boot`/GPT 刷到 2.5.10.076 上。

## 3. 硬件

逐项完整验收表见 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)（45 项硬件 + 跨组件），这里只列为了让硬件工作做过什么、依赖哪些文件和最终结果。

| 模块 | 做了什么 / 需要什么 | 关键路径 | 最终结果与边界 |
|---|---|---|---|
| 双 DSI 面板 | `panel-novatek-nt36536`（BOE NT36536E，双 DSI，DSC/PPS）；`keep_panel_on=1` 保持板电；HDR/EDID；`y900/panel` 相关 DT | 内核 `y900/` + DTB；面板模块 `/usr/lib/modules/*/updates/` | 3840×2560@120 3×，30/60/90/120/144 模式可切（D2 长稳未全验）；HDR10 信号通（D6 面板实测未全）；s2idle 面板保电见 PM3 |
| NT36536 触控/笔 | `nt36536` SPI 触控，panel follower；固件 `novatek_ts_38_new_fw.bin`；ESD/唤醒顺序；双击唤醒用固件 `0x13` | 固件在 overlay `usr/lib/firmware/`；`y900/` 内核 | 手指触摸、四角、120 Hz 通过；手写笔无实物未验；双击唤醒已实机（CP281） |
| 磁吸键盘/底座 | UART15 keyboard MCU（921600 8N1）；白色背光 + RGB（`lenovo-yoga-keyboard.c` 的 `rgb`/`mode`/`speed`）；触控板；合盖/底座开关 | 驱动在 linux；Dux 插件 `dux-lenovo-extras` | 键盘白灯、RGB 三模式与速度、触控板、合盖事件通过；独立霍尔 I6 阻塞；电源键/音量键随横竖屏翻转通过 |
| 指示灯/闪光灯 | PM8550 4 通道 torch（0x65 master switch）、AW22127 灯环（i2c8 0x6a，GPIO28–29 释放，`leds-aw22127`）、原厂 ACF | 内核 `y900`/DTS；`dux-lenovo-extras` 的 `lenovo-extras-ctl` 与 udev 规则 | 键盘 RGB、灯环（颜色/亮度/充电/通知自动化）、5 档手电筒已实机通过（L1/L2/I3）；无独立通知 LED |
| GPU/显示管线 | Adreno 830 `a8xx` catalog、GPUCC/GMU/SMMU、Turnip/Mesa 27、UBWC | linux `drivers/gpu`/DTS；Mesa 包 | 桌面 2D/3D、Vulkan、EGL 可用；`glmark2` 性能与帧调度见 UX7/PF2；无外屏 |
| 音频 | AW88461 六路 + `aw88461_acf.bin`（`6cfebc68…`）+ `TB522FU-tplg.bin`（`87ab7a2b…`）+ UCM；q6apm/audioreach 修复；Awinic 监测与 767→1023（CP198/274/277）；Studio2 / StockDAX / EasyEffects EQ | 固件 overlay；`y900/audio`、`y900/fx-reverse` 候选；`audio/loom10-stock`；板端 `y900-studio2.service` / `y900-stockdax.service` | 六路发声、内放五段 MBDRC、1023 上限+超时回 767、StockDAX landscape（VolMax 3 dB）已验证；WCD939x 双麦 A2 部分，原厂保护/声压 A3 未全，3.5mm 无 |
| 摄像头 | CAMSS/CSIPHY、OV13B10 后主摄（AF、BGGR 校正）、OV02B10 后副、SC820ACS 前摄（CCI0/PHY3）；libcamera/PipeWire；DroidLoom camera HAL 仍是 stub | 内核 `y900/camera`、`y900/front-isp`；DT overlay；`tb522fu-camera.service`/`tb522fu-front.service`、`tb522fu-camera-isp` | 三摄枚举、预览/RAW10、前后切换、横竖切换通过；逐机色彩/暗场/EEPROM/录像长稳待补（C1–C3/DL） |
| Wi-Fi | ath12k WCN7861（设备实为 WCN7850/7861 路径共用 PEACH 固件 7 件套）；`board.bin` 从 `bdwlan.elf` 生成；NetworkManager | 固件 overlay；`/etc/NM` 配置；内核 `ath12k`/`ath12k_wifi7` | 5 GHz 关联、DHCP、SSH、重连通过；6 GHz 未验；无蜂窝/GNSS |
| 蓝牙 | qca/brh `brhbtfw20.tlv`/`brhbtnv20.bin`；`tb522fu-bluetooth-address@hci0.service`；BlueZ 启动等待 | 固件 overlay；`/etc/systemd/system` 服务 | 控制/配对/A2DP（aptX HD、STAX SPIRIT S3）、重连通过；HFP/休眠恢复未全 |
| 存储 | UFS 根卷 `userdata`/`sda16` ext4；microSD `tb522fu_sd.ko` 运行时读 live FDT 修 overlay phandle；exFAT + `tb522fu-sd-mount` | 内核 `y900/sd`；板端挂载服务 | 441 GiB 根卷、SD 自动挂载/中文路径读写/删除通过；USB Host/OTG 与 USB-C DP（S4/S5）阻塞 |
| USB/调试 | USB gadget ACM（`1d6b:0104`），`serial-getty@ttyGS0`，USB 网卡 `usb0`；`y900-acm` udev | `flash/arch/overlay`、内核 configfs/UDC | 串口 115200 登录与 root shell 可用；Peripheral 角色通过，Host/OTG 未验证 |
| 传感器 | SSC/IIO（libssc/hexagonrpc 补丁）：加速度、陀螺、ALS、ToF、存在感知；自动亮度服务 | 内核 `hexagonrpc-registry`/IIO 补丁；板端用户服务 | 六轴/ALS/ToF/旋转/自动亮度通过；计步未验，RGB 通道、SAR 部分（X3/X5/SN3）；磁力计/气压计无 |
| 电源/热/休眠 | qcom_battmgr（SM8550 能量属性）、UPower drop-in、PD 旁路供电、s2idle/RTC 唤醒/电源键唤醒、面板保电、PPD 0.30-9 三档、EAS 容量权重、ZRAM 4G LZ4、MGLRU、UCLAMP、THP madvise | 内核 + `/etc/power-profiles-daemon.conf.d/`、`/etc/systemd/system`、`/etc/sysctl.d/90-y900-zram.conf`、`flash/arch/board/` 配置；`/var/lib/tb522fu/boot-loom10` | 充电/旁路/热档/亮屏 561.6 mA、息屏 287.8 mA、电池 RTC s2idle 20/20 等通过；PM3 整机挂起/长循环仍是 P0，TPM/SEC1 阻塞；S8 RTC 断电不持久（无网络时回到 1970） |
| NPU / CDSP | `tb522fu-cdsp-enable.ko`（校验 vermagic/DT/固件后启用 remoteproc）、FastRPC 非安全域 `nsp1000`、`install-npu-bundle.sh` / `activate.<tag>` | linux release 资产；`/usr/local/lib/y900-npu/`、`/usr/local/libexec/y900-npu/`、`/var/lib/tb522fu/npu-<tag>/`；`y900-npu run` | 两轮 HTP matmul PASS、重启自动激活、空闲双域 off；AI1 完全断电冷启待补；AI2 日用 Gaze 仍 CPU 为主；HTP/CPU 图库推理见 G4 |
| 视频编解码 | IRIS H.264/HEVC/VP9/AV1 硬解、H.264/HEVC 编码（`tb522fu-iris-enable`） | linux `y900/iris`；`/usr/local/libexec/y900-npu/` 同套 boot 脚本；PiliPlus/media-kit/Thorium | 28 文件 37 次播放、编码短测通过；Main10 编码无入口；HDR 应用支持见 DL7/G5 |
| 时钟/时间 | RTC 连续走时但没有持久偏移存储；systemd-timesyncd/NTP | `qcom-rpmh`/`rtc` DT；用户态 timesync | 联网后时间正常；断电冷启 S8 问题仍在 |

## 4. 软件

### 4.1 Y900 专用

| 组件 | 仓库 / 发布 | 分支 / 版本 | 安装路径或命令 | 最终成果 |
|---|---|---|---|---|
| Y900 内核与构建 | [KIDult2226/linux](https://github.com/KIDult2226/linux) · [release](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze) | `y900/loom10` @ `e2b20dd48b`（2026-12-20） | `y900/build-kernel.sh`、`y900/mkinitramfs.py`、`y900/npu/`、`y900/iris/`、`y900/gaze/`、`y900/loom10.config`、`y900/droidloom.fragment`；板端 `/var/lib/tb522fu/boot-loom10` | `7.4.0-rc7-tb522fu-loom10` #39；EAS 容量权重 6×1792/2×1894（836/1024）；1023 音频、Gaze HWKM 驱动、双击唤醒、IRIS、相机、SD、NPU 随内核构建 |
| 内核更新/回退脚本 | 本仓库 `flash/arch/board/` | 复制自参考机 `tb522fu-loom7/loom10/` | `prepare-boot-loom10.sh`、`select-kernel.loom10`、`select-kernel.loom9`、`zram-swap.service`、`90-y900-zram.conf` | 写 `boot_b` 前回读校验、保留 `loom9.img` 回退、强制安装同 release NPU bundle |
| rootfs 配置与首启 | 本仓库 `flash/arch/overlay/`、`make-rootfs.sh`、`make-firmware-overlay.sh` | — | `etc/fstab`、`etc/modules-load.d/tb522fu.conf`、`etc/modprobe.d/tb522fu.conf`、`etc/systemd/network/20-usb0.network`、UCM `HiFi.conf`/`TB522FU.conf`、串口/networkd wants | 串口登录、USB gadget、Wi-Fi/BT/音频/相机/GPU 模块随启动加载，32 GiB ext4 标签 `arch` |
| 桌面栈打包与仓库 | [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) · [desktop-2026.12.19.3](https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3) | `main` `452d0efd`（含 3D LUT stack） | `stacks/desktop.json`、`packages/*/PKGBUILD.in`、`.github/workflows/build-all.yml`、`aur/*`；板端 `[y900]` pacman 源 `/etc/pacman.conf` | 14 个 `.pkg.tar.zst`（niri、Dux Shell、Files、dux-qt-base、Quickshell、Zones、虚拟键盘 ×2 架构）+ `y900.db` + `stack.json`；`yay -S niri-dux-touch dux-shell-touch …` 免板上编译 |
| niri（Y900 集成） | [KIDult2226/niri](https://github.com/KIDult2226/niri) | `integration/desktop`（r3255 `4fb2b944` 板端；release `y900-20261218`） | `pacman -U niri-dux-touch-…aarch64.pkg.tar.zst` 或 `[y900]` 源 | 触摸手势、OpenMorph/Genie、最小化、整屏旋转、HDR、3D LUT、text-input-v3 重触；Y900 3× 双 DSI 120 Hz |
| Dux Shell（DankMaterialShell fork） | [KIDult2226/DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell) | `dux-local` / `integration/desktop`（板端 `10fcda48`；release `y900-20261218-r2`） | `dux-shell-touch` 包；`~/.config/dms/`、`~/.local/share/dux-shell*` | Dock/托盘触摸、启动占位与 niri 动画、自动旋转、磁吸键盘检测、锁屏 Gaze、ICC/色温、3D LUT 四档（Off/sRGB/sRGB-PCC/P3/P3-PCC） |
| Dux Files / QML | [dux-files](https://github.com/KIDult2226/dux-files)、[dux-qml-common](https://github.com/KIDult2226/dux-qml-common) | `integration/desktop`（release `y900-20261218-r2`；19.3 包 r307） | `dux-files-touch`、`dux-qml-common-touch` | 触摸选择/拖拽/ghost/边缘中转站、双指菜单、中文 689/689 词条、QML 回归 |
| 插件与桌面部件 | [dux-zones](https://github.com/KIDult2226/dux-zones)、[dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard)、[Network-Indicator](https://github.com/KIDult2226/Network-Indicator)、[quickshell](https://github.com/KIDult2226/quickshell)、[smithay](https://github.com/KIDult2226/smithay) | 各仓库 `integration/desktop` / `main` / `dms-preview-local` | 对应 ARM 包；`smithay` 作为 niri 依赖，无独立包 | 窗口分区；分离数字行虚拟键盘 + Fcitx5 + 磁吸键盘识别；网速卡片/汉化；Quickshell DMS 预览；Smithay 嵌套输出触控/Screenshot/HDR 修复 |
| 联想附加功能 | [KIDult2226/dux-lenovo-extras](https://github.com/KIDult2226/dux-lenovo-extras) | `main` `294baf6`（2026-12-20） | `./install.sh --system && ./install.sh`；`dms ipc call plugins enable lenovoExtras lenovoKbdLight lenovoRingLight` | 键盘 RGB/灯效/速度、AW22127 灯环颜色与充电/通知自动化、5 档手电筒；`lenovo-extras-ctl` + udev 规则；Dux 抽屉拼音排序补丁 |
| 画中画/中转站 | 本地仓库 `~/Y900/repos/dux-transfer-shelf`（尚未单独推 GitHub） | `main` `1b6a140` | 复制为 Dux 插件；插件 r10 | Clipboard 侧栏、拖出/接收 MIME、贴边 peek；依赖 Dux 内置剪贴板 |
| 动画/标题栏/返回键 | [droidloom](https://github.com/KIDult2226/droidloom) `contrib/y900/` | `main` `9678fad` | 见 [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md) | DroidLoom 平板身份、Activity Embedding（Settings 双栏）、微信分栏触摸补丁与可拖动 divider、QQ/微信平板登录、Monet 15s timer、hwrng、wrapper 校验、内存压力策略、THP madvise |
| DroidLoom 运行时 | 同上；板端安装包 `0.1.0-66` + `contrib/y900` 配套 | `contrib/y900/{wrapper,monet,idle-stop,memory-pressure,systemd,fontconfig,network,audit}` | `/usr/local/libexec/tb522fu-droidloomd`、`/usr/local/libexec/tb522fu-droidloom-window`、`~/.local/state/dms/dms-colors.json`、`/etc/droidloom/cell.json`、`/usr/lib/droidloom/` | Android 17 cell 与 Linux 桌面共存，Settings/微信等窗口原生 Wayland；skiavkthreaded 回归已避开（SkiaGL） |
| 音频（Studio2 / StockDAX） | [audio/loom10-stock](../audio/loom10-stock/README.md)（本仓库）；私有输入不入库 | 用户态 `y900-stockdax.service`；内核 `aw88461-group` + 1023（CP275/277） | 私有输入 `~/Y900/private/build/tb522fu-loom7/fx-reverse/` 等；`audio/loom10-stock/stockdax/scripts/{deploy-stockdax,rollback-stockdax}.sh`、`~/.local/lib/y900-stockdax/`、`y900-studio2.service` | 当前 `y900-stockdax.service` active，landscape profile（VolMax 3 dB）；六路 hardware `high=1 raw=0xc016 level=1023`；Studio2 配置保留可回退；EasyEffects STAX AutoEq 预设 |
| Gaze 锁屏 | 本机包 `gaze-y900-camera-gui-0.6.2-6-aarch64` + 补丁源码在 `~/Y900/private/build/tb522fu-loom7/cp91/gaze188/` 等；上游 `gaze` | 板端用户/系统单元 `gazed` | 前摄取帧、HWKM 密钥封装、PAM 会话；`~/.local/state/gaze` 等 | 首次密码登录，之后仅 Dux 锁屏刷脸；注销清除；不用于开机/sudo |
| 应用 | [mark-shot](https://github.com/KIDult2226/mark-shot)、[PiliPlus](https://github.com/KIDult2226/PiliPlus)、[media-kit](https://github.com/KIDult2226/media-kit)、[mpv-dux-y900](https://github.com/KIDult2226/mpv-dux-y900) | release `dux-v0.2.9-3`、`v2.2.1+5705-arm64`、`y900-20261218` | `mark-shot`、PiliPlus arm64 包、mpv 配置/脚本、SPlayer-Next `1.2.1`（`~/Y900/private/installers/splayer-next-1.2.1-aarch64.pacman`）、Thorium 浏览器、WPS、Miyu | 截图/OCR/钉图；B 站 ARM64 + 硬解 + 手势；mpv Dux OSD/触摸/HDR/面板 LUT；日常播放器与浏览器可用 |
| 色彩 | niri `calib-3d-lut`（`integration/desktop`）、Dux `integration/desktop`（`02ce54e1`）；本机原始数据 `~/Y900/private/build/tb522fu-loom7/factory-color/` | CP268 | `~/.config/dms/color-luts/`；mpv `tb522fu.lua`/LUT | 全桌面 SDR 3D LUT 四档、HDR 独立；逐机表已解出；光学/测光未验 |
| 应用商店/构建 | [chromium](https://github.com/KIDult2226/chromium)（`y900-arm64`）、`desktop-env-forks/aur/` | `main` | `chromium-y900-build-kit-20261218.tar.gz`（release-assets）；AUR 配方本地 `yay -Bi` | 浏览器直接用 Thorium；AUR 未发布（缺账号/SSH），用 `[y900]` 源 |

### 4.2 通用（Universal，其他设备也能用）

| 组件 | 仓库 / 发布 | 改了什么 | 在其他设备上的用法 |
|---|---|---|---|
| niri | [KIDult2226/niri](https://github.com/KIDult2226/niri) | 触摸手势与触点归属、OpenMorph/Genie、原生最小化、整屏旋转、HDR 状态同步、text-input-v3 重触、触摸 DnD | 直接 fork/编译；x86_64 包在 `desktop-env-forks` release；Y900 专用手势配置另在 `integration/desktop` |
| smithay | [KIDult2226/smithay](https://github.com/KIDult2226/smithay) | 嵌套输出触控坐标归一化、截图旧帧读取防护、HDR 状态 | 作为 niri 依赖 pin，无独立可执行包 |
| Dux Shell / dux-qml-common / dux-files | [DankMaterialShell](https://github.com/KIDult2226/DankMaterialShell)、[dux-qml-common](https://github.com/KIDult2226/dux-qml-common)、[dux-files](https://github.com/KIDult2226/dux-files) | 触摸/鼠标统一选择与滚动、Dock/托盘触摸、启动动画、Fcitx5 候选、ICC/色温、QML 测试 | `pacman -U` 对应 x86_64/aarch64 包，或 `yay -Bi aur/…`；不依赖 Y900 硬件 |
| 插件 | [dux-zones](https://github.com/KIDult2226/dux-zones)、[dux-virtualkeyboard](https://github.com/KIDult2226/dux-virtualkeyboard)、[Network-Indicator](https://github.com/KIDult2226/Network-Indicator)、[quickshell](https://github.com/KIDult2226/quickshell) | 分区插件、分离键盘/Fcitx5、网速卡片与汉化、DMS 预览异步缩放 | 同样适用于其他 niri/DMS 设备；从各自 release 或 `desktop-env-forks` release 取包 |
| 应用 | [mark-shot](https://github.com/KIDult2226/mark-shot)、[PiliPlus](https://github.com/KIDult2226/PiliPlus)、[media-kit](https://github.com/KIDult2226/media-kit) | mark-shot Wayland 全触摸/拖拽/matugen；PiliPlus Linux ARM64 构建、纯 Wayland/EGL 硬解、触摸手势；media-kit Linux GdkGLContext/EGL 修复 | 从各自 release 取包：mark-shot 有 aarch64/x86_64，PiliPlus 当前发布为 arm64，media-kit 是库补丁 |
| DroidLoom | [KIDult2226/droidloom](https://github.com/KIDult2226/droidloom) | 通用部分：cell `/dev/hw_random`、CSD 返回键/标题栏 hit-box、触摸路由隔离、10-bit 窗口格式偏好、colour dataspace 测试 | 只要运行 DroidLoom 的 Wayland 桌面即可用；Y900 专属 product/identity 在 `contrib/y900` |
| Linux 内核通用修复 | [KIDult2226/linux](https://github.com/KIDult2226/linux) | Linux 7.4；Rust binder 私有 PID namespace freezer 修复（`use_freezer=true`）；ZRAM/UCLAMP/MGLRU/PROC_CHILDREN 配置；EAS 容量权重思路 | 可 cherry-pick 到其他内核；具体 DTS/驱动补丁在 `y900/` 与相关 commit |
| 打包与 AUR | [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) | `stacks/` manifest、双架构 PKGBUILD 模板、GitHub Actions 构建、`y900.db` 仓库、AUR 配方 | 其他 Arch ARM64/桌面机可用 `aur/*` 配方或直接拿 release 包；`yay -S niri-dux-touch` 等 |

x86_64 应用示例（桌面机同栈）：

```bash
sudo pacman -U niri-dux-touch-*.pkg.tar.zst dux-shell-touch-*.pkg.tar.zst \
  dux-files-touch-*.pkg.tar.zst dux-qt-base-git-*.pkg.tar.zst quickshell-git-*.pkg.tar.zst \
  dux-plugin-zones-*.pkg.tar.zst dux-plugin-virtualkeyboard-*.pkg.tar.zst
```

## 5. 注意事项与坑

1. **写入通道只有 9008 EDL**。该 bootloader 的 fastboot 只认 `getvar`/`reboot`/`set_active`/`device-info`；`fastboot flash boot_b`、`fastboot flash init_boot`、`fastboot boot`、`oem edl` 全部 `unknown command`。`boot_a`/`boot_b` 在 UFS boot LUN 上，Linux 里 `dd` 写入会被静默丢弃；所有写入走 `qdl-rs` 并 `--read-back-verify` 回读。
2. **只操作 B 槽**。原厂 `slot-unbootable:a=yes`、`boot_a` 保留；`boot_b` 是 96 MiB（LBA 331552，LUN4）。写 GPT 前确认本机 `current-slot=b`；`A_GPT` 与 `B_GPT` 二选一，不混写。
3. **GPT 版本不能混用**。2.0.15.026 的 `gpt_main4` 和 2.5.10.076 的 GUID/条目不同；只使用本机 EDL 备份的 GPT 恢复。UBL 的 `B_GPT_main4.bin` 会删 `vbmeta_b`/`pvmfw_b` 条目，解锁完成后必须写回原厂 LUN4 GPT 与原始 `boot_a/boot_b`。
4. **解锁不可逆**。没有公开回锁路径；写回原厂分区只恢复 Android 系统，不恢复数据，也不会把 `unlocked` 变回 `no`。
5. **AVB 元数据只是保留，不是签名**。`make-bootimg.sh` 从原厂 `boot_b` 取 `original.avb`（`c82349c7…`）附在 96 MiB 镜像尾部，bootloader 在 unlocked/orange 下接受；这与厂商签名不是一回事，不要用来锁机。
6. **userdata 一次到位**。32 GiB ext4 镜像写到 LBA 6448808 后，首启必须核对 `PARTNAME=userdata`、`LABEL=arch`、`start=51590464`、`/etc/y900-arch-root`，再 `resize2fs /dev/sda16` 到 448 GiB；不要照搬其他机型的多分区方案或建 btrfs。
7. **首启口令是临时的**。镜像 root 口令 `arch`，登录后立刻 `passwd`；该口令只在串口/控制台可见。
8. **initramfs 与内核版本必须配对**。`Image` 已内嵌 initramfs 和对应 `modules.tar.gz`；更新内核必须同时构建/安装 `tb522fu-cdsp-enable.ko`、`tb522fu-iris-enable.ko`、`tb522fu_gaze.ko` 与 NPU/IRIS bundle，`prepare-boot` 会校验。丢失配对会导致 NPU/IRIS/触控或相机模块加载失败。
9. **面板保电是 s2idle 的前提**。`panel-novatek-nt36536` 的 `keep_panel_on=1` 持久模块不能丢；撤回或换面板模块后，真实挂起会黑屏/掉 PPS。不要在用户会话活跃时热卸显示链或音频模块。
10. **Wi-Fi 固件路径**。ath12k 用 PEACH 固件，同时放 `WCN7850/hw2.0` 和 `WCN7861/hw2.0`；`board.bin` 来自 `bdwlan.elf`，不要拿其他机器 BDF。蓝牙需要 `qca/lenovo/tb522fu/brhbtnv20.bin`，还有 `tb522fu-bluetooth-address@hci0.service`；DMS 启动前等 BlueZ 最多 30 秒。
11. **DroidLoom 渲染后端**。不要设置 `debug.renderengine.backend=skiavkthreaded`；在 Turnip 上会导致 `GaneshVkRenderEngine` 析构崩溃、framework 反复重启。保持默认 SkiaGL。
12. **DroidLoom 内存/进程策略**。`droidloomd.service` 不设 `MemoryMax/MemoryHigh`；宿主压力用 `droidloom-memory-pressure.service` 调 `am kill-all`；THP 由 `tb522fu-thp-madvise.service` 持久设为 `madvise`。
13. **音频边界**。日用六路硬件上限 1023，monitor 超时/异常回 767 并 ramp；不要裸写 1023 或提高增益绕过 Awinic 监测。StockDAX 与 Studio2 只保留一个音频路由；切换前停流并备份 `~/.local/state/y900-stockdax/`。
14. **SPlayer/WPS 等应用的已知坑**。WPS 崩溃与 `lastSkin=2018white_dark`/`kconfigcenter` 缓存有关，修复备份在 `~/.local/state/wps-fix-20261220/`；SPlayer-Next 是 ARM64 包，首次启动依赖 Dux 重启后可见。
15. **128G f2fs 方案不要用**。那是 f2fs-tools 的 WIP partial-shrink；本路径直接把整个 userdata 给 ext4，避开风险。
16. **私有材料不外传**。厂商固件、原厂 ACF/XML/ACF、UBL 第三方镜像、个人数据不进公开仓库；需要时从自己的设备或原厂全量包提取并核对 SHA-256。

## 6. 本机文件与这次推入 repo 的内容

已推入 `KIDult2226/y900-porting`（本仓库）：

- `flash/arch/overlay/`：首启 rootfs 配置（fstab、hostname、networkd USB、modules-load/modprobe、UCM、音频拓扑、systemd wants）。
- `flash/arch/make-firmware-overlay.sh`：从自己的 `vendor/` 转储生成 91 个厂商固件的 overlay；音频拓扑与 UCM 已放在 `flash/arch/overlay`，不需要克隆 `TB522FU-UEFI` 源码。
- `flash/arch/make-rootfs.sh`：ALARM + overlay + 固件 → 32 GiB ext4 `arch.img`（含 `/etc/y900-arch-root` 标记和临时 root 口令）。
- `flash/arch/make-bootimg.sh`：原厂 `boot_b` 备份 + kernel release `Image` → 96 MiB `boot_b`（保留 AVB 元数据）。
- `flash/arch/firmware-manifest.tsv`：91 个厂商固件目标路径、大小、SHA-256 与来源。
- `flash/arch/board/`：`prepare-boot-loom10.sh`、`select-kernel.loom10`、`select-kernel.loom9`、`90-y900-zram.conf`、`zram-swap.service`。
- 本教程 `docs/REPRODUCE.md`，以及 README / REPOS / RELEASES 的更新。

已作为 release `arch-kit-20261221` 附件发布：

- `y900-arch-flash-kit-20261221.tar.gz`：上述 `flash/arch/` 与文档打包。
- `boot_b-y900-loom10-20261219-1023-gaze.img`：用公开内核 release `Image` + 参考机原厂 `boot_b` 生成的 96 MiB 镜像（SHA-256 `17d8189e…`；若你的原厂 `boot_b` 元数据不是 `c82349c7…`，请用自己的备份跑 `make-bootimg.sh`）。
- `SHA256SUMS`。

留在本机、未上传的文件：原厂全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（13 GB）、UBL 包（第三方）、`y900-fw.tar` 与 91 个 vendor 固件（厂商二进制）、`arch.img`/`arch-rootfs.tar.gz`（含固件）、Gaze/SPlayer 等本地包。路径见 1.2/1.3 节；复现时按脚本从自己的设备或官方包生成。

## 7. 过程时间线

- 2026-12-09～12：调研公开方案（[tb522fu-debian](https://github.com/yeyebbc/tb522fu-debian)、[TB522FU-UEFI](https://github.com/oxygen-pure/TB522FU-UEFI)、[arkylin/y900-linux](https://github.com/arkylin/y900-linux)），确认 UBL 解锁 / 官方 sn.img / DroidSpaces 等路线的取舍；决定以 UBL + Arch 直接启动为目标。
- 2026-12-13：9008 EDL 备份（LUN4 4.2 GiB、LUN0 GPT）；UBL 解锁（B_GPT + Unlock_8E_UEFI，解锁后恢复原厂 GPT/boot）；Magisk v30.7 修 `init_boot_b` 取得 root；提取 158 MiB 原厂固件/FDT；做 32 GiB Arch rootfs（ALARM + overlay + 固件，root/arch）；用 `tb522fu-debian` 7.3 内核 + 自写 init（先起 USB ACM，后校验 `sda16` 身份）生成 `new-boot-final.img`（`332448d4…`）；9008 写 `boot_b`/`userdata`，首启登录，`resize2fs` 扩到 448 GiB。
- 2026-12-14～17：自建 `KIDult2226/linux` loom 系列（loom1→loom10）：面板/触控/MSM A8xx/GPUCC/SMMU/音频/相机/SSC/USB/电源补丁；NPU CDSP 模块；ZRAM/MGLRU/UCLAMP/Rust binder freezer；桌面栈 fork（niri、Dux、Files、Zones、虚拟键盘、Smithay）；DroidLoom 平板身份与触摸/标题栏；音频、相机、传感器、IRIS、电源旁路与待机；Gaze 前摄锁屏与 HWKM。
- 2026-12-18：所有子仓库上游 rebase、双架构 Actions 构建、release 发布（`y900-loom10-20261218-hw`、`desktop-2026.12.18.1` 等）；新增 `[y900]` pacman 源与 AUR 配方；键盘 RGB、AW22127 灯环、手电筒、SD overlay、DroidLoom 回归（skiavkthreaded 移除）与内存压力策略。
- 2026-12-19～20：1023 音频上限（CP274/275）、Awinic monitor 电池档修复（CP277）、StockDAX landscape 部署（CP278）、全桌面 SDR 3D LUT（CP268）、Gaze/双击唤醒/锁屏旋转（CP281–283）、蓝牙/DMS 启动顺序（CP284）、STAX 连接与 AutoEq（CP285–286）、SPlayer-Next 与拼音排序（CP287）、Dux 提交同步（CP288）、WPS 修复（CP289）、EAS 容量权重 + PPD 0.30-9（CP290）。
- 2026-12-21：仓库文档整理与 `arch-kit-20261221` 发布（本教程）。

原始实机记录（按 CP 编号的完整日志、启动 ID、功耗/音频/相机/电源证据）保存在作者本机：`/home/kidult226/Y900/private/build/tb522fu-loom7/CHECKPOINT.md`、`/home/kidult226/Y900/progress.md`、`/home/kidult226/Y900/硬件能力矩阵.md`。本仓库只保留结论、复现步骤和当前状态。

## 8. 链接汇总

- 本 hub：<https://github.com/KIDult2226/y900-porting>
- 内核：<https://github.com/KIDult2226/linux> · 发布：<https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261219-1023-gaze>
- 桌面构建/仓库：<https://github.com/KIDult2226/desktop-env-forks> · 发布：<https://github.com/KIDult2226/desktop-env-forks/releases/tag/desktop-2026.12.19.3>
- 桌面组件：<https://github.com/KIDult2226/niri>、<https://github.com/KIDult2226/DankMaterialShell>、<https://github.com/KIDult2226/dux-files>、<https://github.com/KIDult2226/dux-qml-common>、<https://github.com/KIDult2226/dux-zones>、<https://github.com/KIDult2226/dux-virtualkeyboard>、<https://github.com/KIDult2226/dux-lenovo-extras>、<https://github.com/KIDult2226/Network-Indicator>、<https://github.com/KIDult2226/quickshell>、<https://github.com/KIDult2226/smithay>
- 应用：<https://github.com/KIDult2226/droidloom>、<https://github.com/KIDult2226/mark-shot>、<https://github.com/KIDult2226/PiliPlus>、<https://github.com/KIDult2226/media-kit>、<https://github.com/KIDult2226/mpv-dux-y900>、<https://github.com/KIDult2226/chromium>
- 上游参考与致谢（只用于来源说明，复现不需要克隆或编译它们）：<https://github.com/yeyebbc/tb522fu-debian>、<https://github.com/oxygen-pure/TB522FU-UEFI>、<https://github.com/arkylin/y900-linux>、<https://xdaforums.com/t/tb522fu-lenovo-legion-y900-13-2026-bootloader-unlock-root-guide.4799717/>、<https://www.coolapk.com/feed/74842401>
