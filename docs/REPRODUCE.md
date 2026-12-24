# Y900 / TB522FU Arch Linux 复现教程（最短路径）

对象：联想拯救者 Y900 13（Lenovo TB522FU，SM8750 / Snapdragon 8 Elite，Adreno 830，13 GiB 可用内存，BOE NT36536E 3840×2560 120 Hz 双 DSI）。
起点：原厂 Android ZUI 2.5.10.076，B 槽。
终点：Arch Linux ARM64 跑在 `userdata`（`/dev/sda16`，ext4）上，niri + Dux Shell 桌面、全硬件补丁内核（含 AON 注视、Gaze 模块、NPU/IRIS/相机）、中文输入、Android 应用（DroidLoom）、音频与 Y900 实机配置模板可用。

本教程是 **Y900 线** 的端到端步骤：刷入、硬件与 Y900 专用软件（[Y900.md](Y900.md)）；通用桌面软件线与各仓库修改见 [UNIVERSAL.md](UNIVERSAL.md)。逐项验收边界在 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)。原始实机证据保存在作者本机，不随仓库分发。

当前成果（2026-12-24）：

| 层 | 最终状态 |
|---|---|
| 启动 | 解锁 BL，原厂 `boot_a` 留 Android，`boot_b` 跑 Linux；`userdata` 全盘 ext4（441 GiB）挂 `/`；原厂 `init_boot` 可回退 |
| 内核 | `7.4.0-rc7-tb522fu-loom10`，分支 `y900/loom10` head `4a16c234f`（相机 + ath12k WoWLAN/s2idle 修复 + 原生手写笔分辨率/CPS8601 充电/UPower）；最新 release [`y900-loom10-20261224-stylus`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-stylus)（前版 `y900-loom10-20261224-wifi-fix`/`camera`）；本机 `y900/build-kernel.sh` 构建，GitHub fork 的 Actions 当前被禁用 |
| 桌面 | 线 B 栈：niri `04c58655` + Dux Shell `433abc6a` + Dux Files `4fd25ca` + qml-common `bcbf973` + qt-runtime `9de2683` + Zones `8c16a42` + 虚拟键盘 `e09d36d`；3840×2560@120，3× HiDPI；实机配置模板在 `configs/y900/` |
| 硬件 | 显示、触控、磁吸键盘（含 RGB）、触控板、GPU、六路扬声器、三摄（含公开主线 OV13B10+GT9772B+SC820ACS）、Wi-Fi、蓝牙、SD、传感器、NPU、IRIS 硬解、手电筒、灯环、AON 注视可用；磁吸手写笔物理分辨率/CPS8601 充电与 UPower 实现已合入（待新镜像复验）；TPM/触觉等仍未通过；USB-C DP/USB Host 见 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md) 最新回执 |
| Android | DroidLoom `main` `0b5a9d8`（上游 release 67 基线）运行 Android 17 cell；平板身份、Activity Embedding、微信分栏、Monet、App Freezer、内存压力策略、UnifiedPush 配套已落地 |
| 音频 | 内核 1023 硬件上限 + Awinic 监测（`awgroup-battery-fix`）；参考机 `y900-stockdax.service` landscape profile，`y900-studio2` 回退；EasyEffects STAX SPIRIT S3 AutoEq 模板 |
| 安全/锁屏 | Gaze 前摄刷脸（仅 Dux 锁屏，HWKM 封存），首次密码登录；AON 眼动注视不息屏按需供电；Passkey/TPM 阻塞 |

## 0. 最短路径

| 步 | 目的 | 做什么 | 用时 | 判据 |
|---|---|---|---|---|
| 1 | 打开 bootloader 校验并留下回退底牌 | 9008 EDL 备份 LUN4 / LUN0，UBL 方法解锁，恢复原厂 LUN4 GPT 与 `boot_a/boot_b` | 30–60 分钟 | `fastboot getvar unlocked` 为 `yes`，Android 能进，分区备份有 SHA-256 |
| 2 | 让 GPU/音频/Wi-Fi/BT/触控有固件可加载 | 从自己的设备/固件提取 vendor 固件，生成固件 overlay | 10 分钟 | 87 个 vendor 文件对上 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv) |
| 3 | 做出要写进平板的两个镜像 | 做 32 GiB `arch.img` 与 96 MiB `boot_b` 镜像 | 5–15 分钟 | ext4 标签 `arch`、`ANDROID!` 头、AVB 元数据 `c82349c7…` |
| 4 | 写入 UFS 正确位置并首次启动 Arch | 9008 写 `boot_b`（LUN4 LBA 331552）和 `userdata`（LUN0 LBA 6448808），回读校验后重启 | 5 分钟 | 串口 `1d6b:0104` 枚举，`root/arch` 能登录 |
| 5 | 扩满根卷并装基础系统与桌面栈 | `resize2fs /dev/sda16`，联网，建用户，装 `[y900]` 桌面包、插件与配置模板 | 20–40 分钟 | `df -h /` 约 441 GiB；`niri-session` + DMS 进入桌面，`niri validate` 通过 |
| 6 | 更新到最新内核并安装 Y900 模块 | 生成 `root-id`，构建/下载最新 `Image` 与 boot_b，安装 NPU/IRIS/相机/AON 服务与 `dux-lenovo-extras` | 15–30 分钟 | `uname -r` 为 loom10；`tb522fu_aon_cam`、`tb522fu_gaze`、NPU/IRIS 可用；`lenovo-extras-ctl status` 正常 |
| 7 | 可选：DroidLoom、音频 profile、Gaze、应用 | 按 2.9 安装 Android 运行时/音频/锁屏/应用 | 20–60 分钟 | DroidLoom 窗口与平板身份正常；音频路由/监听可通过回滚脚本恢复 |

每一步先写“目的”，再给命令；不适用于你的情况的可选步骤可以跳过。命令按 Linux / WSL2 / 容器 / macOS 终端写，Windows 原生工具做同一件事，对照 1.1 表操作即可。

> 只支持当前槽位 `_b` 且固件为 2.5.10.076 的设备。2.0.15.026 的 `gpt_main4` 不是本机的 GPT，不能混用。解锁会清空 Android 数据，且**没有公开回锁路径**。

## 1. 前期准备

### 1.1 设备与主机

- Y900 13（TB522FU）一台，电量 > 60%，USB-C 数据线；能进 9008（EDL）与 fastboot。
- 主机不限系统：Windows、macOS、Linux 都能完成整条刷入流程；打包镜像的 bash 脚本需要 Linux 用户态（Windows 用 WSL2、macOS 用 Docker/Lima/UTM，Linux 直接跑）。
- 约 15 GB 空闲磁盘：EDL 分区备份约 4.2 GiB、rootfs/镜像约 3 GiB、可选原厂全量包 13 GB。

| 要做什么 | Windows | macOS | Linux |
|---|---|---|---|
| `adb` / `fastboot` | Android SDK Platform Tools（必要时装 Google USB Driver） | `brew install android-platform-tools` | 装 `android-tools` |
| 9008 EDL 读写 | 刷机匣 / LTBox 等按 UBL 原帖操作；或 WSL2 里跑 `qdl-rs`（usbipd-win 把 9008 设备转进 WSL） | Linux 虚拟机里跑 `qdl-rs` 并直通 USB；原生 macOS 用 `adb`/`fastboot` | `qdl-rs`（参考机在 `/tmp/qdlrs/target/release/qdl-rs`） |
| 打包 rootfs / `boot_b` 镜像 | WSL2/Docker Linux 运行 [`flash/arch/`](../flash/arch/) 脚本 | Docker/Lima/UTM 的 Linux 运行同样脚本 | 本机直接运行脚本 |
| 串口控制台 | 设备管理器看 COM 口，PuTTY/Tera Term，115200 8N1 | `/dev/cu.usbmodem*`，`screen /dev/cu.usbmodem* 115200` | `/dev/ttyACM0`，`tio`/`screen`/`minicom`，115200 8N1 |
| Magisk 修补 `init_boot` | 平板端执行 `boot_patch.sh`，主机 `adb pull/push` | 同左 | 同左 |

- 打包脚本依赖：`debugfs` 等 e2fsprogs、`fakeroot`、`mkbootimg`、`unpack_bootimg`、`avbtool`、`openssl`、`python3`、`blkid`（算 `root-id`）。参考机（Arch）：
  ```bash
  sudo pacman -S --needed android-tools e2fsprogs fakeroot openssl python3 7zip util-linux
  ```
- 构建内核（如果不用现成 Image）：Linux 主机 + clang/lld/llvm、bc/bison/flex、libssl-dev/libelf-dev、cpio/gzip/xz-utils/kmod、python3、libclang-dev、Rust stable + `rust-src`、`bindgen-cli`；或使用 `linux` 仓库的 GitHub Actions `loom10-build.yml`。

### 1.2 需要准备的文件

| 文件 | 来源 | 参考机路径（换成自己的目录即可） | 是否已推到 repo |
|---|---|---|---|
| `ArchLinuxARM-aarch64-latest.tar.gz` + `.sig` | [Arch Linux ARM 官方](https://archlinuxarm.org/os/ArchLinuxARM-aarch64-latest.tar.gz)，用 `archlinuxarm.gpg` 验签 | `~/Y900/private/build/ArchLinuxARM-aarch64-latest.tar.gz` | 否（官方源，829 MB） |
| UBL 解锁包（`TB522_xbl_s_devprg_ns.melf`、`B_GPT_main4.bin`、`Unlock_8E_UEFI.img` 等） | 酷安 [74842401](https://www.coolapk.com/feed/74842401)（作者 `@啊对对对6`）；哈希见 `~/Y900/private/ubl-restore/README.md` | `~/Y900/TB522_UBL_酷安@啊对对对6/` | 否（第三方文件，按哈希核对） |
| 原厂固件包 | ZUI 全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（仅作恢复/参考，别拿它的 GPT 当 2.5.10.076）；设备实际运行 2.5.10.076 | `~/Y900/TB522_ZUXOS_2.0.15.026_Tool.7z` | 否（13 GB，超过 GitHub 限制） |
| 内核 Image / 模块 / 脚本 | [linux](https://github.com/KIDult2226/linux) 分支 `y900/loom10` head `4a16c234f`；最新 release [`y900-loom10-20261224-stylus`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-stylus)（含 Image/modules/DTB/NPU/IRIS/Gaze/AON/rear-capture 与 `SHA256SUMS`；含手写笔驱动/DT，前版为 `y900-loom10-20261224-wifi-fix`/`camera`）；旧 release `y900-loom10-20261219-1023-gaze` 仅历史 | 从最新 release 下载，或本机 `y900/build-kernel.sh` 构建 | 是；Actions 在 fork 被禁用，故用本机构建后发布 |
| 桌面栈包 | [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) `releases/latest/download`（release `desktop-2026.12.23.1`，含 `y900.db` 与 7 个 aarch64 包）或按 `stacks/desktop.json` 当前 pin（`main` `c03ab8e` / `release/tablet-ux-20261223` `bc91c94`）构建 | 配 `[y900]` 后 `pacman -S`，或下载后 `pacman -U` | 最新版已进 release；需要更新栈时手动 `workflow_dispatch` 或本地构建 |
| 刷机套件 | 本仓库 [`flash/arch/`](../flash/arch/) 与新 release [`arch-kit-20261224`](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261224)（更新脚本/overlay/manifest + 参考 rootfs 的 `boot_b`）；含 `flash/arch/make-root-id.sh` | 下载 release 或 `~/Y900/repos/y900-porting/flash/arch/` | 是；新 rootfs 首启仍建议先用旧 `arch-kit-20261221` 的 1023-gaze `boot_b`，或自定义 root-id 重建 |
| 配置模板 | 本仓库 [`configs/y900/`](../configs/y900/README.md)：niri/DMS/EasyEffects/ambient/system | 同上 | 是 |
| vendor 固件（87 个文件） | 从**自己的**设备 dump（`y900-fw.tar`，提取到 `~/Y900/private/firmware/extracted/vendor`）或官方全量包提取；目标清单与 SHA-256 见 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv) | `~/Y900/private/firmware/`、`~/Y900/private/build/arch-overlay/` | **不随仓库分发**（厂商二进制），用脚本从自己的转储生成；音频拓扑 `TB522FU-tplg.bin` 与 UCM 已随 `flash/arch/overlay` 提供 |
| Magisk v30.7 APK | [topjohnwu/Magisk](https://github.com/topjohnwu/Magisk/releases/tag/v30.7) | `~/Y900/private/magisk/Magisk-v30.7.apk` | 否（第三方） |
| `dux-lenovo-extras` | <https://github.com/KIDult2226/dux-lenovo-extras> `main` `4d91541` | git clone | 是 |
| 其它应用包 | `mark-shot` / `PiliPlus` / `mpv-dux-y900` / `media-kit` release；SPlayer-Next、Thorium、WPS、Gaze 等 | 按第 2.9 节 | 部分在各自 release；Gaze/SPlayer 等为参考机本地包 |

> 最新刷机套件为 [`arch-kit-20261224`](https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261224)：附件 `y900-arch-flash-kit-20261224.tar.gz` 的 `flash/arch/` 含 PEACH Wi-Fi、BT `qca/`、UCM 1023、panel/SD 配置、manifest 自动校验与 `make-root-id.sh`；新 `boot_b-y900-loom10-20261224-camera.img` 对应 head `5d909632b`。旧 `arch-kit-20261221` 仅作为“无 root-check 的旧 boot_b 首启回退”历史保留（其附件脚本过时，不要使用）。

### 1.3 参考机与板端路径约定

`~/Y900/...` 是参考机（Linux 主机）的路径，用来对应本文命令和日志；你在 Windows/macOS 上可以换成任意工作目录，脚本参数都是显式路径，不依赖这些固定位置。

| 路径 | 内容 |
|---|---|
| `~/Y900/private/build/tb522fu-loom7/` | 参考机验收证据、私有脚本与旧候选（`R`） |
| `~/Y900/private/firmware/` | 原厂固件与提取目录 |
| `~/Y900/evidence/stock-20261213-110929/` | 原厂 EDL 备份（LUN4 分区、LUN0 GPT、日志） |
| `/var/lib/tb522fu/` | 板端内核镜像、回退镜像、NPU/IRIS/AON bundle、内核选择脚本 |
| `/usr/local/libexec/y900-*`、`/usr/local/lib/y900-*` | 板端辅助命令与服务（`y900-npu`、`y900-stockdax-switch`、`y900-ambient` 等） |
| `~/.config/niri/`、`~/.config/dms/` | 桌面与 Shell 配置（模板见 `configs/y900/`） |
| `~/.local/share/easyeffects/`、`~/.config/easyeffects/` | STAX AutoEq 预设与 EasyEffects 配置 |
| `/etc/tb522fu/board` | 内容 `lenovo-tb522fu`，多个 Y900 服务和 helper 的板型门禁 |

## 2. 刷入

### 2.1 进 9008、备份原厂分区

**目的**：动任何分区前先拿走本机 GPT、`boot_a/boot_b`、`init_boot`、`vbmeta`、`pvmfw`；确认 `boot_b` 与 `userdata` 的 UFS 扇区偏移。

进入 9008：关机（长按电源 15 秒），按住音量加（部分机器音量加+减）再插 USB，主机出现 `05c6:9008`。`fastboot oem edl` / `reboot edl` 不支持。Windows 可用刷机匣/LTBox；下面为 Linux/WSL 的 `qdl-rs`。

`LUN4` 放 boot 系列分区，`LUN0` 是主 LUN（`userdata` 在其中）。使用 `qdl-rs` 和 loader `TB522_xbl_s_devprg_ns.melf`，4096 字节扇区：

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

参考机原厂值：`boot_a` SHA-256 `0506bd9df9d4abd166b878aeac90d9dc65aacb496343afcc31f5a6000027878a`，`boot_b` `aeb04f967db8d5d35af82b21502824efff39f6016f16e0778cc58484cae3d45a`，各 100663296 字节；`boot_b` 在 LUN4 LBA 331552（24576 个 4K 扇区），`init_boot_b` 在 LBA 426244（8 MiB），`userdata` 在 LUN0 LBA 6448808（sysfs 512 字节扇区号 51590464）。

### 2.2 解锁 bootloader（UBL 路线）

**目的**：让 bootloader 接受非原厂签名的 `boot_b`。解锁标志在设备安全分区里；用临时 UEFI 解锁后写回原厂 GPT 与 `boot_a/boot_b`，保持解锁又让 Android 能正常启动。

官方 `sn_*.img` + `fastboot oem unlock` 路线在 2.5.10.076 未走通，使用酷安 UBL 方案（只操作当前 B 槽）：

1. Android 开发者选项打开「OEM 解锁」，记录当前槽位为 `b`。
2. 进 9008，按 2.1 备份原厂 LUN4 与 LUN0 GPT。
3. 把 `B_GPT_main4.bin` 写到 LUN4 的 `gpt_main4`（LBA 0 起 6 个 4K 扇区）；B 版临时删掉 `vbmeta_b`、`pvmfw_b` 条目。
4. 把 `Unlock_8E_UEFI.img` 写到 `boot_a` 和 `boot_b`。
5. 重启进临时 UEFI / fastboot，执行 `fastboot flashing unlock`（按屏幕提示确认）。
6. 回 9008，用 2.1 的本机原始备份写回 LUN4 主/备 GPT、`boot_a`、`boot_b`，逐项回读比对 SHA-256。解锁标志保持，Android 正常启动。
7. 重启后核对：`fastboot getvar unlocked` 为 `yes`，Android 中 `ro.boot.flash.locked=0`、`verifiedbootstate=orange`。

UBL 包内文件哈希（参考机）：`TB522_xbl_s_devprg_ns.melf` `ba48ef98…`，`Unlock_8E_UEFI.img` `87f077c1…`，`B_GPT_main4.bin` `c00a16d8…`，官方 `sn_*.img` `414c8a20…`。UBL 没有公开回锁路径，不要试 `fastboot flashing lock`。

### 2.3 可选：Magisk root 与从 Android 提取固件

**目的**：临时拿到 root，从运行中的原厂 Android 读出本机设备树、固件和传感器配置。只装 Linux 可跳过，改用原厂全量包提取。

1. 用 Magisk APK 内 `boot_patch.sh`（arm64 的 `libmagiskboot.so`/`libmagiskinit.so` 重命名为 `magiskboot`/`magiskinit`）修补当前槽 `init_boot_b.img`：
   ```bash
   KEEPVERITY=false KEEPFORCEENCRYPT=false PATCHVBMETAFLAG=false RECOVERYMODE=false sh boot_patch.sh init_boot_b.img
   ```
2. bootloader 的 fastboot 不认 `flash init_boot`（`unknown command`），走 9008 写 LUN4 `init_boot_b`（LBA 426244，2048×4K）：
   ```bash
   $Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 --read-back-verify \
     write-raw --start-sector 426244 --sectors 2048 new-boot-b.img
   ```
3. 重启后 `su -c id` 为 uid 0。抓取 `/vendor/firmware`、`/vendor/firmware_mnt/image`、`/vendor/bt_firmware/image` 与 `/proc/device-tree`，参考机产物：`~/Y900/private/firmware/y900-fw.tar`（165 MB）、`fdt.dtb`、`gpt-main.bin`。

### 2.4 制作 Arch rootfs（32 GiB ext4）

**目的**：做出新内核能校验、能挂载的根文件系统。overlay 补首启配置（fstab、串口登录、模块自动加载含 `tb522fu_sd`、面板 `keep_panel_on=1`、UCM/音频拓扑）；固件 overlay 决定 GPU/音频/Wi-Fi/BT/触控能否加载；`/etc/y900-arch-root` 标记让 `y900/init` 拒绝把别的分区当根挂载。

```bash
cd ~/Y900/repos/y900-porting
# 1) 固件 overlay（87 个 vendor 文件，输出目录自己指定）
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

脚本在 fakeroot 里解压 ALARM、叠加 `flash/arch/overlay` 与固件；root 临时口令 `arch`；写入标记：

```text
board=lenovo-tb522fu
root=arch
userdata-start=51590464
userdata-start-4k=6448808
```

`make-rootfs.sh` 已经在 fakeroot 内完成 `truncate -s 32G`、`mke2fs -t ext4 -L arch -d rootfs.tar.gz arch.img`，并校验 `LABEL=arch`、`/etc/y900-arch-root` 与 userdata 起点；`rootfs.tar.gz` 是临时文件，不会留在当前目录。只需记录生成的 `/tmp/arch.img` 的 ext4 UUID（后面算 `root-id` 用）：

```bash
blkid -p -o value -s UUID /tmp/arch.img
```

> 参考机原始工件：`~/Y900/private/build/arch-rootfs.tar.gz`、`arch.img`。仓库不直接放含厂商固件的 rootfs tar，按上面脚本用你自己的 dump 生成即可。

### 2.5 制作 boot_b 镜像

**目的**：把内核 `Image` 装进 bootloader 认识的 96 MiB `boot_b` 分区格式。loom10 `Image` 已内嵌 initramfs 和匹配的 `modules.tar.gz`，不用另配 ramdisk；保留原厂 `boot_b` 的 AVB 元数据只是维持布局，不是厂商签名。

**首启最省事**：用旧 release `arch-kit-20261221` 的 `boot_b-y900-loom10-20261219-1023-gaze.img`（旧 1023-gaze Image）首次启动任意自己生成的 rootfs；它没有 root-check 绑定。启动后从 `/sys/class/block/sda16/uevent` 读出 PARTUUID，再按 2.10 升级最新内核。`arch-kit-20261224` 的 `boot_b-y900-loom10-20261224-camera.img` 是带相机/DP/USB 提交和 root-check 的新镜像，默认绑定参考机 rootfs；已有匹配 rootfs/参考机或自行指定 root-id 重建后可用。

**或直接用最新内核**（`y900/loom10` head `4a16c234f`，含相机合并 + ath12k WoWLAN 修复 + 原生手写笔分辨率/CPS8601 充电 + AON/GPUCC/蓝牙/DP/USB/HIDRAW）：最新 `y900/check-root` 会把根卷绑定到 `/etc/y900-root-id`（`PARTUUID + ext4-UUID` 的 sha256sum 行），所以必须在**刷机前**先拿到 userdata 的 PARTUUID；用 `arch-kit-20261224` 的参考 `boot_b` 仅适用于参考 rootfs，其他 rootfs 请用旧 boot_b 首启后升级或按下面的 root-id 重新构建。可在主机从 2.1 的 LUN0 GPT 备份解析（`gpt-lun0/gpt.primary.bin` 是 qdl-rs 的 4096 字节扇区 dump；路径换成你自己的备份）：

```bash
python3 - <<'PY'
import uuid
from pathlib import Path
d = (Path.home() / 'Y900/evidence/stock-20261213-110929/edl-backup/gpt-lun0/gpt.primary.bin').read_bytes()
off = d.find(b'EFI PART')
for i in range(32):
    e = d[off + 4096 + i * 128 : off + 4096 + (i + 1) * 128]
    if e[:16] != b'\0' * 16 and e[56:128].decode('utf-16le', 'ignore').rstrip('\0') == 'userdata':
        print(uuid.UUID(bytes_le=e[16:32]))
PY
```

然后：

```bash
./flash/arch/make-root-id.sh /tmp/arch.img "<PARTUUID>" > /tmp/y900-root-id
cat /tmp/y900-root-id     # "64位hex  -"（脚本会把 blkid UUID 去掉连字符，与 initramfs check-root 的 hexdump 格式一致）

# 最新 Image 的两种来源：
# A) GitHub Actions：fork KIDult2226/linux，push 分支 y900/loom10，
#    用 workflow_dispatch 填 root_id=<上面64位hex>（或推一个改好的 root-id 文件）
# B) 本机交叉编译（依赖见 1.1）：
#    在 y900/loom10 源码根：Y900_ROOT_ID_FILE=/tmp/y900-root-id bash y900/build-kernel.sh
#    产物在 artifacts/: Image、modules.tar.gz、DTB、tb522fu_*.ko、服务脚本等

# 用原厂 boot_b 备份和 Image 打包 96 MiB boot_b
./flash/arch/make-bootimg.sh \
  ~/Y900/evidence/stock-20261213-110929/edl-backup/lun4/boot_b \
  /path/to/artifacts/Image \
  /tmp/boot_b.img
```

`make-bootimg.sh` 从原厂 `boot_b` 取 AVB 元数据（参考哈希 `c82349c7…`）和空 ramdisk，用 `mkbootimg --header_version 4 --kernel Image --ramdisk old/ramdisk --cmdline ''` 重打包，再 `avbtool append_vbmeta_image --partition_size 100663296`，校验 `ANDROID!` 头、`ARM64` 魔数、kernel payload 与 AVB 元数据回读。如果你的原厂 `boot_b` 元数据哈希不同，脚本会警告但仍用自己的元数据；也可以 9008 直接按 2.6 写。

参考机首启镜像（旧 7.3 ci0 内核）是 `~/Y900/private/build/bootimg-final/new-boot-final.img`，SHA-256 `332448d4…`，已被 loom10 取代，仅作对照。

### 2.6 9008 写入并重启

**目的**：把 `boot_b` 与 Arch 根镜像写进 UFS 正确位置。写两次后回读：UFS 写入可能因线材/供电/EDL 断开出错，写坏 `boot_b` 进不了系统，只能再回 9008。只写 `boot_b` 和 `userdata`。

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

写完可 `dump-part boot_b` 回读 SHA-256 核对。`userdata` 被覆盖后 **Android 应用数据全部丢失**，原厂系统分区还在，DroidLoom 之后从这些分区跑 Android。

### 2.7 首启、串口登录、扩满 userdata

**目的**：确认设备从 `userdata` 的 Arch 根启动并拿到 root shell；把 32 GiB 根扩到整个 `userdata`。扩盘前先核对分区名、起始扇区、ext4 标签和标记文件。

首次启动约 30 秒内出现 USB gadget `1d6b:0104`，115200 8N1。Linux 是 `/dev/ttyACM0`，macOS 是 `/dev/cu.usbmodem*`，Windows 在设备管理器里看新 COM 口后用 PuTTY/Tera Term。若根卷校验失败会停在 `Y900: ...` 维护 shell，不会写数据。登录后先改密码：

```text
y900-arch login: root
Password: arch
[root@y900-arch ~]# passwd
```

核对根卷身份，在线扩到整个 `userdata`（约 448 GiB），并记录 `PARTUUID`（2.5 算 `root-id` 用）：

```bash
cat /sys/class/block/sda16/uevent | grep -E 'PARTNAME=userdata|PARTN=16|PARTUUID='
cat /sys/class/block/sda16/start      # 51590464
blkid /dev/sda16                      # LABEL="arch" TYPE="ext4"
cat /etc/y900-arch-root               # board=lenovo-tb522fu / root=arch / userdata-start=51590464
resize2fs /dev/sda16
df -hT /                              # /dev/sda16 ext4 ~441G
```

串口在最终系统里仍由 `serial-getty@ttyGS0.service` 提供，tty1 由 `getty@tty1.service` 提供。

### 2.8 联网、基础系统与桌面栈

**目的**：让平板连上网，建普通用户，装桌面栈（线 B 的包）+ 插件 + 配置模板，能进入 niri + Dux 桌面。

首启 USB gadget 只提供 ACM 串口（`1d6b:0104`，`/dev/ttyACM0`），不提供 `usb0` 网卡；Wi-Fi 固件已装但用户态 supplicant 需要自己装。参考机用 NetworkManager：

```bash
pacman -Syu
pacman -S --needed networkmanager wpa_supplicant iwd wireless-regdb
systemctl enable --now NetworkManager
nmcli device wifi list
nmcli device wifi connect "<SSID>" password "<密码>"
```

建日常用户（与 greetd/服务门禁兼容，示例用户名 `y900`，自己换成需要的名字）：

```bash
useradd -m -G wheel,video,render,input,audio -s /bin/bash y900
passwd y900
# 需要 sudo 时编辑 visudo 给 wheel 组；串口仍可用 root 恢复
```

`/etc/pacman.conf` 在 `[core]` 前加两个源（`SigLevel = Optional TrustAll`）：
```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download

[y900-local]
SigLevel = Optional TrustAll
Server = file:///srv/y900-local-repo
```
`[y900]` 是 `desktop-env-forks` 双架构桌面栈；`[y900-local]` 是本机/参考机上的私有 `y900-local-pkgs` 构建产物（由 Y900 自托管 runner 用 `repo-add` 写入 `/srv/y900-local-repo`，`y900-local-sync.path` 事件刷新）。没有该本地源的全新机器可先跳过 `[y900-local]`，按各仓库 `PKGBUILD` 构建或从各自 GitHub Release 安装；不要从临时目录找旧包。
并参考 [PACMAN-REPO-Y900.md](PACMAN-REPO-Y900.md) 安装 `base-devel git` 与 `yay`（或直接 `pacman -U` 下载的包）：

```bash
sudo pacman -S --needed base-devel git
git clone https://aur.archlinux.org/yay-bin.git /tmp/yay-bin
(cd /tmp/yay-bin && makepkg -sir --noconfirm)
```

安装桌面栈：

```bash
sudo pacman -Sy
yay -S --needed niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard
systemctl --user enable --now niri-rotate.service
# 若当前 release/本地 AUR 含独立 dux-qml-common-touch 包可另行安装；
# 旧 release 的 dux-qt-base-git 与 dux-qt-runtime-git 提供同一依赖

# [y900-local] 常用本地包（按你的本地源实际可用的包安装）
sudo pacman -S --needed kitty niri-screenshare wemeet-bin gnome-clocks \
  dux-gallery dux-plugin-transfer-shelf dux-handwriting dux-imefocus \
  y900-porting-services cmb-firmbank denial-wine denial-fex-wine \
  wps-office-cn todesk-bin
# 相机/其它本地缓存包：dux-camera mark-shot-dux（相机 session 合并/缓存刷新后）

# 中文输入、音频/主题/系统服务等常用依赖
yay -S --needed fcitx5 fcitx5-chinese-addons fcitx5-gtk fcitx5-qt \
  easyeffects python3-dbus python3-gobject power-profiles-daemon
```

> 桌面栈的 pin 以 `desktop-env-forks/stacks/desktop.json`（当前 `main` `c03ab8e`，发布分支 `release/tablet-ux-20261223` `bc91c94`）为准；`[y900]` 的 `releases/latest/download` 已更新为 `desktop-2026.12.23.1`（niri `04c58655`、Dux `433abc6a`、虚拟键盘 `e09d36d3` 等）。需要改 pin 时用 `desktop-env-forks` 手动 `workflow_dispatch`（`build-all.yml`）或按 `packages/*/PKGBUILD.in` 自行构建 aarch64 包后发布；AUR 配方在 `desktop-env-forks/aur/`。

**插件**（在 `~/.config/dms/plugins/`）：

```bash
# 1) 联想附加功能（键盘 RGB/灯环/手电筒/AON 注视）+ 电源策略
git clone https://github.com/KIDult2226/dux-lenovo-extras /tmp/dux-lenovo-extras
cd /tmp/dux-lenovo-extras && sudo ./install.sh --system && ./install.sh && cd -
# 1b) 电源策略 helper（config.kdl 的 sidekey/cover 绑定与 porting-services 都依赖）
POWER=/tmp/dux-lenovo-extras/power
install -Dm755 "$POWER/tb522fu-power" ~/.local/libexec/tb522fu-power
install -Dm755 "$POWER/tb522fu-media-key" ~/.local/libexec/tb522fu-media-key
sudo install -Dm755 "$POWER/tb522fu_display.py" /usr/local/libexec/tb522fu_display.py
ln -sf /usr/local/libexec/tb522fu_display.py ~/.local/libexec/tb522fu_display.py
sudo install -Dm755 "$POWER/tb522fu-greeter-light" /usr/local/libexec/tb522fu-greeter-light
sudo install -Dm644 "$POWER/niri_overrides.kdl" /etc/greetd/niri_overrides.kdl
install -Dm644 "$POWER/tb522fu-lock-idle.service" ~/.config/systemd/user/tb522fu-lock-idle.service
install -Dm644 "$POWER/tb522fu-blank.service" ~/.config/systemd/user/tb522fu-blank.service
systemctl --user daemon-reload
systemctl --user enable tb522fu-lock-idle.service
# 若未使用本仓库的 configs/y900/niri/config.kdl，则把 power/niri-user-binds.kdl 合并到自己的 config.kdl

# 2) 中转站（复合插件目录，直接复制）
git clone https://github.com/KIDult2226/dux-transfer-shelf ~/.config/dms/plugins/transferShelf

# 3) Wi-Fi 二维码扫描插件（需当前 Dux main 的 plugin capability）
git clone https://github.com/KIDult2226/dms-wifi-qr-scanner ~/.config/dms/plugins/wifiQRScanner

# 4) 其它 Dux 插件（如 Network-Indicator、dmsThemeSync、easyEffects、chineseCalendar、
#    powerUsagePlugin、systemMonitorPlus 等）从各自仓库或 Dux 插件商店安装；
#    插件开关模板见 configs/y900/dms/plugin_settings.json。
```

**Y900 配置模板**（关键：先备份，再把占位替换成自己的家目录/设备）：

```bash
# 复制前先备份现有 ~/.config/niri 和 ~/.config/dms
cp -a ~/.config/niri ~/.config/niri.bak-$(date +%Y%m%d-%H%M%S) 2>/dev/null || true
cp -a ~/.config/dms ~/.config/dms.bak-$(date +%Y%m%d-%H%M%S) 2>/dev/null || true
cp -a ~/Y900/repos/y900-porting/configs/y900/niri/. ~/.config/niri/
cp -a ~/Y900/repos/y900-porting/configs/y900/dms/. ~/.config/dms/
sed -i "s#/home/USER#$HOME#g" ~/.config/niri/config.kdl ~/.config/niri/cfg/gestures.kdl
chmod +x ~/.config/niri/scripts/*
niri validate
```

系统级模板（板型文件、AON 服务/规则、蓝牙等待、modprobe 示例）与自动亮度/EasyEffects 模板见
[`configs/y900/README.md`](../configs/y900/README.md)：

```bash
cd ~/Y900/repos/y900-porting
# root: 板型文件 + 系统服务/udev（AON 模块与服务在 2.10 安装后 enable）
sudo install -Dm644 configs/y900/system/etc/tb522fu/board /etc/tb522fu/board
sudo install -Dm644 configs/y900/system/etc/pacman.d/tb522fu.conf /etc/pacman.d/tb522fu.conf
sudo install -Dm644 configs/y900/system/etc/y900-local-sync.conf /etc/y900-local-sync.conf
sudo install -Dm644 configs/y900/system/etc/systemd/system/y900-local-sync.path /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/systemd/system/y900-local-sync.service /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/systemd/system/tb522fu-aon-cam.service /etc/systemd/system/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/70-tb522fu-aon-cam.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/70-tb522fu-dma-heap.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/81-mojito-ssc-accel.rules /etc/udev/rules.d/
sudo install -Dm644 configs/y900/system/etc/udev/rules.d/90-y900-charge.rules /etc/udev/rules.d/
sudo systemctl daemon-reload && sudo udevadm control --reload && sudo udevadm trigger
sudo systemctl enable --now y900-local-sync.path
# user: DMS 等待 BlueZ（可选，CP284）、键盘重扫与 ambient/easyeffects 模板
install -Dm755 configs/y900/system/usr/local/libexec/y900-wait-bluez ~/.local/libexec/y900-wait-bluez
install -Dm644 configs/y900/system/etc/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf \
  ~/.config/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf
install -Dm644 configs/y900/system/etc/systemd/user/tb522fu-keyboard-rescan.service \
  ~/.config/systemd/user/tb522fu-keyboard-rescan.service
systemctl --user daemon-reload
# 移植辅助服务包（SD 自动挂载、键盘灯、侧键、y900-sound、手写笔 UPower/udev 通知等；按需启用 units）
# 已配置 [y900-local] 时优先从本地源安装(当前 1.0.0-4,含 ath12k WoWLAN 规避与手写笔通知/状态脚本):
sudo pacman -S --needed y900-porting-services
# 若不用本地源,手动安装 ISSUE-1/手写笔模板:
# sudo install -Dm644 configs/y900/system/etc/modprobe.d/90-y900-ath12k.conf /etc/modprobe.d/
# sudo install -Dm755 configs/y900/system/usr/lib/systemd/system-sleep/00-y900-ath12k-wowlan-disable /usr/lib/systemd/system-sleep/
# sudo install -Dm644 configs/y900/system/etc/udev/rules.d/90-tb522fu-stylus-notify.rules /etc/udev/rules.d/
# sudo install -Dm755 configs/y900/system/usr/local/libexec/tb522fu-stylus-notify /usr/local/libexec/
# sudo install -Dm755 configs/y900/system/usr/local/bin/pen-charge-status /usr/local/bin/
# sudo rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb && sudo systemd-hwdb update
# 仅本地源不可用时才按 configs/y900/system/porting-services 模板构建；正式配方以 y900-local-pkgs 为准
sudo systemctl enable --now tb522fu-keyboard-light.service
systemctl --user enable tb522fu-sd-mount.service tb522fu-sidekeys.service
# y900-lid-accept.service 在物理验收后保持 disabled；y900-cinema.service 按需手动启用
# 磁吸手写笔自检（吸附后应出现 power_supply / UPower 设备；无需 Python 守护进程）:
pen-charge-status
cat /sys/class/power_supply/tb522fu_stylus/capacity 2>/dev/null
ls /sys/module/tb522fu_pen_charger/parameters/
grep -A12 'NVTCapacitivePen' /proc/bus/input/devices 2>/dev/null || true
./configs/y900/ambient/install.sh --enable
# EasyEffects 见 configs/y900/easyeffects/README.md（替换耳机 MAC 后复制）
```

如需使用 Dux greeter 登录页：安装 `greetd` 与 Dux greeter（`duxlabs-dev/dux-greeter`，或 `desktop-env-forks/aur/dux-greeter-git` 构建的包），创建 greeter 用户并启用 greetd（模板 `config.toml.example` 引用 `/etc/greetd/niri/config.kdl`，该文件及其 `dms.kdl` 在 `configs/y900/system/etc/greetd/niri/`）：

```bash
sudo pacman -S --needed greetd
sudo groupadd -f greeter
sudo useradd --system --gid greeter --home-dir /var/lib/greeter --shell /usr/bin/nologin greeter 2>/dev/null || true
sudo install -d -m755 -o greeter -g greeter /var/lib/greeter /var/cache/dms-greeter
sudo install -Dm644 configs/y900/system/etc/greetd/config.toml.example /etc/greetd/config.toml
sudo install -Dm644 configs/y900/system/etc/greetd/niri/config.kdl /etc/greetd/niri/config.kdl
sudo install -Dm644 configs/y900/system/etc/greetd/niri/dms.kdl /etc/greetd/niri/dms.kdl
sudo install -Dm644 /tmp/dux-lenovo-extras/power/niri_overrides.kdl /etc/greetd/niri_overrides.kdl
sudo systemctl enable --now greetd.service
```

没有 greeter 时也可以直接 tty 登录后运行 `niri-session`：

```bash
systemctl --user enable dms.service
niri-session        # 从 tty1 普通用户会话启动 niri + DMS（或 greetd 登录）
```

**蓝牙地址（可选但推荐）**：把原厂地址写入 `/etc/modprobe.d/90-tb522fu-bluetooth.conf`（`root:root 0600`），
内容照 `configs/y900/system/etc/modprobe.d/90-tb522fu-bluetooth.conf.example` 填。没有原厂地址也可以跳过，
新内核仍能初始化蓝牙，只是可能多一次固件 setup。

### 2.9 Y900 专用功能与模块

**目的**：在内核/桌面已经能启动的基础上，装上 Y900 专有模块、服务、音频配置和 Android 运行时。

#### 2.9.1 内核模块与服务（NPU / IRIS / 相机 / AON / Gaze）

从 2.5 的内核 artifact 目录（或 `gh run download` 的 `loom10-kernel`）取文件，在板端：

```bash
# 记录 uname -r 应为 7.4.0-rc7-tb522fu-loom10
REL=7.4.0-rc7-tb522fu-loom10

# 模块由 initramfs 在启动时解包到 /usr/lib/modules；确认 extra/ 下有
# tb522fu-cdsp-enable/tb522fu-iris-enable/tb522fu_gaze/tb522fu_aon_cam/tb522fu_sd 等 .ko
ls /usr/lib/modules/$REL/extra/

# -- NPU bundle（每次内核更新必须）
sudo install -d -m755 /usr/local/libexec/y900-npu /usr/local/lib/y900-npu
sudo install -m644 /path/to/artifacts/{activate,activate.template,install-npu-bundle.sh} \
  /usr/local/libexec/y900-npu/
sudo bash /usr/local/libexec/y900-npu/install-npu-bundle.sh \
  --release "$REL" --dir /path/to/artifacts
# 参考机还有 y900-npu / y900-npu-ready 系统 helper（见 Y900.md 边界）

# -- IRIS 硬解
sudo install -Dm755 /path/to/artifacts/activate-iris.sh /usr/local/libexec/tb522fu-iris-activate
sudo install -Dm644 /path/to/artifacts/tb522fu-iris-loom10.service /etc/systemd/system/

# -- 相机枚举服务
sudo install -Dm644 /path/to/artifacts/tb522fu-camera-loom10.service /etc/systemd/system/

# -- 原厂 AON 相机模块（服务/规则见 configs/y900/system/）
sudo install -Dm644 /path/to/artifacts/tb522fu-aon-cam.service /etc/systemd/system/
sudo install -Dm644 /path/to/artifacts/70-tb522fu-aon-cam.rules /etc/udev/rules.d/

sudo systemctl daemon-reload && sudo udevadm control --reload && sudo udevadm trigger
sudo systemctl enable --now tb522fu-camera-loom10.service tb522fu-iris-loom10.service tb522fu-aon-cam.service
```

> **边界**：AON 注视依赖参考机私有的 SSC `tb522fu-hexagonrpcd` 与传感器配置（未随公开仓库分发）；仅按公开仓库/本教程无法保证 AON 验收通过。装好这些私有组件后，`dux-lenovo-extras` 的 `install.sh --system` 安装 AON daemon 与 user unit；在 Dux 设置页或命令行启用注视不息屏（1/2/3/5/10 秒延迟；与 `[y900-local]` 的 `y900-porting-services` 的 `tb522fu-gaze-awake` 为同一文件，安装后用 `pacman -Qo /usr/local/libexec/tb522fu-gaze-awake` 核对归属，避免版本漂移）：

```bash
lenovo-extras-ctl status
lenovo-extras-ctl attention apply 1 3
lenovo-extras-ctl attention status
```

Gaze 锁屏（可选）：Gaze/PAM 包（`gaze-y900`、`gaze-y900-camera-gui`）为参考机私有构建，上游在
`gaze.gundulabs.com`，Dux 锁屏 PAM 配置 `gaze-dux-face` 随 Dux Shell 提供；内核 `tb522fu_gaze.ko` 已在 artifact 中。Gaze/HWKM 服务（参考机上的 `gaze-hwkm.service`）不在本仓库模板内；未装 Gaze 时使用密码登录即可。

#### 2.9.2 音频

- 内核 `y900/audio` 已在 Image 中；DTB 六路最大音量 1023，UCM/拓扑在 `flash/arch/overlay`（首启已装）。
- 用户态 StockDAX（可选，会替换默认内放路由）：

  ```bash
  # 需要私有输入（原厂 DAX XML、IR 等，参见 audio/loom10-stock/README.md）
  export Y900_AUDIO_PRIVATE=/path/to/private/tb522fu-loom7
  cd ~/Y900/repos/y900-porting/audio/loom10-stock/stockdax
  ./build-pack.sh
  ./scripts/deploy-stockdax.sh "$PWD/pack"
  systemctl --user enable --now y900-stockdax.service
  ```

  失败或要回到参考机默认路由时按 `audio/loom10-stock/ROLLBACK-STOCKDAX.md` 恢复 `y900-studio2`。`y900-studio2` 的原始 profile 为参考机私有配置。
- 蓝牙耳机 EQ（STAX SPIRIT S3）：按 `configs/y900/easyeffects/README.md` 复制预设、替换 autoload 设备 MAC、合并 `easyeffectsrc.snippet`。

#### 2.9.3 DroidLoom 与 Android 应用

1. 按上游安装预览包（aarch64 Arch 仓库，含 Android 17 cell 镜像）：

   ```bash
   curl -fLO https://denialwm.github.io/droidloom/install.sh
   less install.sh
   sh install.sh --gapps
   ```

2. Y900 fork 源码（`KIDult2226/droidloom` `main` `0b5a9d8`）提供平板身份（`/etc/machine-info` 的 `HARDWARE_MODEL`）、
   Activity Embedding、presenter 返回键/10-bit、hwrng 修复和 `contrib/y900/` 运行时配套。
   用 fork 的 `docs/BUILDING.md` 在 aarch64 构建 supervisor/presenter 后，按 `contrib/y900/README.md`
   安装到 `/usr/local/libexec/` 并部署 wrapper、systemd drop-in、Monet overlay、memory-pressure、
   THP madvise、字体配置等；wrapper 内的 SHA-256 需替换为你自己构建的二进制哈希（不匹配会回退 stock）。
   `/etc/machine-info` 写 `HARDWARE_MODEL=TB522FU`（或由 DroidLoom 包识别）后，cell 自动启用平板属性。
3. 微信分栏 `libinputflinger.so` 4 字节补丁、`androidx.window.extensions.jar` v4 override 见
   [DROIDLOOM-Y900.md](DROIDLOOM-Y900.md)（只影响带 ActivityEmbedding 规则的应用；QQ 无规则）。
4. UnifiedPush（可选）：使用 upstream `denialwm/phonewave` 构建 `phonewave-pushd`（参考机 release 67 配套），
   安装用户级 unit 后即可在 DroidLoom 休眠中接收推送；推送后端与设备注册不包含任何账号/密钥在仓库中。

#### 2.9.4 应用（可选）

- 浏览器：Thorium（包/源按当前 Arch ARM64 取得）。
- 截图/OCR：优先 `[y900-local]` 的 `mark-shot-dux`（含 Y900 VAAPI/GIF/尺寸修复；`sudo pacman -S mark-shot-dux`）；上游 release `mark-shot` `dux-v0.2.9-3` 仅作 x86_64/兼容回退。
- 视频：`PiliPlus` release `v2.2.1+5705-arm64`（纯 Wayland + IRIS 硬解）；`mpv-dux-y900` release（mpv 配置 + Dux OSD + 面板 LUT）。
- 参考机本地包：SPlayer-Next 1.2.1 aarch64、WPS、Miyu 等不随仓库分发；WPS 崩溃修复见第 5 节。
- 音频调音：EasyEffects 模板；STAX AutoEq 已在 `configs/y900/easyeffects/`。

#### 2.9.5 快速核对

```bash
uname -r                                   # 7.4.0-rc7-tb522fu-loom10
cat /proc/cmdline | grep -o deferred_probe_timeout=30
systemctl --failed --no-legend
systemctl --user status dms.service niri-rotate.service 2>/dev/null
niri msg outputs                           # 3840x2560@120 / scale / HDR
ls /dev/tb522fu-aon-cam                    # root:video 0660
lenovo-extras-ctl status
lenovo-extras-ctl attention status
y900-npu run --json 2>/dev/null | head     # 若已装 NPU helper
```

### 2.10 内核更新与回退（通用步骤）

> 参考机/联网平板可直接使用板端自更新流程：[BOARD-SELF-UPDATE.md](BOARD-SELF-UPDATE.md)（从 `y900-loom10-20261224-stylus` release 拉取并校验 `Image`/`modules.tar.gz`/DTB/`boot_b`/userspace tar，脚本 `flash/arch/board/self-update-stylus.sh` 自动备份、安装、回读校验）。

**目的**：把板端内核升级到最新 `y900/loom10`（如 CP293/294/299–301），同时保证 NPU/IRIS/AON/Gaze 模块与 vermagic 一致。参考机 `flash/arch/board/prepare-boot-loom10.sh` 与 `select-kernel.loom10` 内置了作者机器的会话/电量/guard 检查，**新机器不要直接照抄**；用下面的通用流程：

1. 在主机按 2.5 用你自己的 `PARTUUID`/rootfs UUID 生成 `root-id`，构建或从 CI 拿到最新 artifact（`Image` 已内嵌对应 initramfs；如果用了旧 root-id 会拒绝挂载，`root_id` 输入别填错）。
2. 在主机重新打包 `boot_b`：`./flash/arch/make-bootimg.sh <原厂 boot_b 备份> artifacts/Image /tmp/boot_b-new.img`。
3. 传到平板后（root）：

   ```bash
   # 备份当前 boot_b（回退用）
   sudo dd if=/dev/disk/by-partlabel/boot_b of=/var/lib/tb522fu/boot_b-backup-$(date +%Y%m%d).img \
     bs=4M iflag=direct status=none
   # 写入新 boot_b 并逐字节回读
   sudo dd if=/tmp/boot_b-new.img of=/dev/disk/by-partlabel/boot_b \
     bs=4M oflag=direct conv=fsync status=none
   sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
   sha256sum /tmp/boot_b-new.img
   ```

   只有两个 SHA-256 一致才重启。失败时可回写备份，或重新进 9008 用 2.6 写回原镜像。
4. 新内核启动后执行 2.9.1 的 NPU/IRIS/相机/AON 安装步骤（每次内核更新都要重建同 release 的模块与 NPU bundle）。
5. 回退：用上一步备份的 `boot_b-backup-*.img` 同样 `dd` 写回 `boot_b`（或 9008），重启；旧内核的 modules 仍在 initramfs 内嵌包中，旧 root 检查会按旧身份通过。

核对：`uname -r`、`lsmod | grep -E 'tb522fu|aw88461|qcom_iris'`、`/usr/local/libexec/y900-npu/activate.loom10 verify`（若已装）、NPU bundle 文件、`/dev/tb522fu-aon-cam`、`systemctl --failed` 为空。

**参考机实测（2026-12-24）**：从 `KIDult2226/y900-loom10-20261224-camera` 与 `arch-kit-20261224` release 下载并核对 SHA-256 后写入 `boot_b` 与 `/boot/Image`，参考机成功启动 `7.4.0-rc7-tb522fu-loom10 #86`（`boot_id=db757025…`）；`gt9772b`/`sc820acs`/`tb522fu_rear_capture`/`tb522fu_aon_cam`/`tb522fu_vi`/`tb522fu_sd`/`qcom_iris` 模块加载，`tb522fu-camera-loom10.service` 与 `braun.service` active；`duxcamera photo` 三摄实拍成功（OV13B10 4208×3120、SC820ACS 3264×2448、OV02B10 1600×1200）。板端全量 `pacman -Syu` 后在 `y900`/`y900-local` 上待更新为 0（仅 `IgnorePkg` 的 3 个包保留）；`niri` 3840×2560@120 scale 3、`dms` user service active。注意 `make-root-id.sh` 已在 `arch-kit-20261224` 资产中修复 UUID 去连字符格式；其它 rootfs 仍应按 2.5 重新生成 root-id。无需重复执行刷机或重启，除非更换内核/rootfs。

### 2.11 恢复原厂 Android

**目的**：需要回 Android、送修或转手时把原厂启动链恢复。此操作只恢复 Android 系统，`userdata` 里的 Android 数据已被 Arch 覆盖，找不回来；解锁标志不会清除。

- 9008 写回本机备份的 LUN4 主/备 GPT、`boot_a`、`boot_b`、`vbmeta_a/b`、`pvmfw_a/b`（至少 `boot_a`/`boot_b`/GPT），再按需刷回原厂 `super`/`vendor_boot` 等。Windows 用刷机匣/LTBox，Linux/WSL 用 2.1 的 `qdl-rs`。
- 清除/重建 `userdata`（已被 Arch ext4 覆盖）。
- 重启进 Android；`fastboot getvar unlocked` 仍为 `yes`，不是失败；UBL 没有回锁步骤。
- 不要拿 2.0.15.026 的 `boot`/`init_boot`/GPT 刷到 2.5.10.076 上。

## 3. 硬件与 Y900 专用软件

完整的硬件启用方式、Y900 专用软件仓库/服务/边界已经合并到 **[Y900.md](Y900.md)**（硬件能力矩阵见 [HARDWARE-MATRIX.md](HARDWARE-MATRIX.md)）。通用桌面软件与在其它机器上的安装见 [UNIVERSAL.md](UNIVERSAL.md)。

## 4. 注意事项与坑

1. **写入通道**：首次刷入只有 9008 EDL 可靠；该 bootloader fastboot 只认 `getvar`/`reboot`/`set_active`/`device-info`，`fastboot flash boot_b` 等是 `unknown command`。运行中的 Arch Linux 上更新 `boot_b` 可用 `dd ... of=/dev/disk/by-partlabel/boot_b` 并回读校验（参考机 CP294 已验证）；所有写入都要回读 SHA-256。
2. **只操作 B 槽**。原厂 `slot-unbootable:a=yes`、`boot_a` 保留；`boot_b` 是 96 MiB（LBA 331552，LUN4）。写 GPT 前确认 `current-slot=b`，A/B GPT 不混写。
3. **GPT 版本不能混用**。2.0.15.026 的 `gpt_main4` 和 2.5.10.076 的 GUID/条目不同；用本机 EDL 备份恢复。UBL 的 `B_GPT_main4.bin` 会临时删 `vbmeta_b`/`pvmfw_b`，解锁后必须写回原厂 GPT 与原始 `boot_a/boot_b`。
4. **解锁不可逆**。没有公开回锁路径；写回原厂分区只恢复 Android 系统，不恢复数据，也不会把 `unlocked` 变回 `no`。
5. **AVB 元数据只是保留**。`make-bootimg.sh` 取原厂 `boot_b` 的 `original.avb` 附在 96 MiB 镜像尾部，unlocked/orange 下接受；不是厂商签名。
6. **userdata 一次到位**。32 GiB ext4 写到 LBA 6448808 后，首启核对 `PARTNAME=userdata`、`LABEL=arch`、`start=51590464`、`/etc/y900-arch-root`，再 `resize2fs /dev/sda16`。
7. **首启口令是临时的**。镜像 root 口令 `arch`，登录后立刻 `passwd`；只在串口/控制台可见。
8. **initramfs 与内核版本必须配对**，且最新 initramfs 的 `/etc/y900-root-id` 绑定你的根卷身份。用最新 `y900/loom10` 构建时务必按 2.5 传入 `Y900_ROOT_ID_FILE`/workflow `root_id`；`check-root` 在挂载前离线检查分区几何、ext4 身份、恢复日志/错误，检查失败会停在维护 shell。旧 release `1023-gaze` 没有这个绑定，可直接首启。
9. **每次内核更新必须重建/安装 NPU、IRIS、Gaze、AON 模块与 bundle**；vermagic/DT/固件校验不过 NPU 不激活、IRIS 失效或相机模块加载失败。不要把全部模块塞进 initramfs：只提前内建 SMMU 依赖的 `gpucc_sm8750`，其余由 systemd/udev 加载。
10. **面板保电是 s2idle 的前提**。`panel-novatek-nt36536` 的 `keep_panel_on=1` 持久模块不能丢；`flash/arch/overlay/etc/modprobe.d/tb522fu-panel-retained.conf` 会写入 `options panel_novatek_nt36536 keep_panel_on=1`，换面板模块后也要保留该参数；撤回或换面板模块后，真实挂起会黑屏/掉 PPS。不要在用户会话活跃时热卸显示链或音频模块。
11. **Wi-Fi / 蓝牙固件路径**。`y900/loom10` 的 ath12k `peach hw2.0` entry 用 `.dir = "PEACH/hw2.0"` 且 `.board_api1_only = true`，固件放 `ath12k/PEACH/hw2.0/`（不是 `WCN7850/hw2.0` 或 `WCN7861/hw2.0`）：`amss.bin`、`m3.bin`、`aux_ucode.bin`、`tmel.bin`、`regdb.bin`、`qdss_trace_config.bin`（由 `qdss_trace_config_v2.cfg` 改名）和 `board.bin`。驱动只读 `board.bin`；dmesg 报错里出现的 `board-2.bin` 只是 `core.c` 的报错字符串，不用找。`board.bin` 是 `bdwlan.elf` 的 `.data` LOAD 段（文件偏移 0x400，长度 0x1e2d0 = 123600 B），不是 ELF 本身，也不是 `bdwlan.bin`；`make-firmware-overlay.sh` 会自动抽出。蓝牙 `btqca`/`hci_qca` 会给 DTS 的 `firmware-name` 加 `qca/` 前缀，所以需要 `qca/brhbtfw20.tlv`、`qca/lenovo/tb522fu/brhbtnv20.bin`、`qca/brhperifw20.tlv`、`qca/brhperinv20.bin`、`qca/tmel_peach_20.elf`；原厂地址写 `/etc/modprobe.d/90-tb522fu-bluetooth.conf`（0600）可让 `hci_qca` 单次 setup；DMS 启动前 `~/.local/libexec/y900-wait-bluez` 等待 org.bluez（最多 30 s）。
12. **DroidLoom 渲染后端**。不要设置 `debug.renderengine.backend=skiavkthreaded`；在 Turnip 上会导致 `GaneshVkRenderEngine` 析构崩溃、framework 反复重启。保持默认 SkiaGL。
13. **DroidLoom 内存/进程策略**。`droidloomd.service` 不设 `MemoryMax/MemoryHigh`；宿主压力用 `droidloom-memory-pressure.service` 调 `am kill-all`；THP 由 `tb522fu-thp-madvise.service` 持久设为 `madvise`。
14. **音频边界**。日用六路硬件上限 1023，monitor 超时/异常回 767 并 ramp；不要裸写 1023 或提高增益绕过 Awinic 监测。StockDAX 与 Studio2 只保留一个音频路由；切换前停流并备份 `~/.local/state/y900-stockdax/`。
15. **配置模板占位符**。`configs/y900/` 中 `/home/USER`、蓝牙 MAC（`XX_XX_XX_XX_XX_XX`）必须替换；`dms/plugin_settings.json` 不含个人设备 ID/局域网主机；逐机 ICC/3D LUT/Gaze 包/原厂固件不公开分发。
16. **AON 注视不息屏**。模块按需上电，daemon 仅在解锁+亮屏时打开 `/dev/tb522fu-aon-cam`；停止/锁屏/关屏会下电。`lenovo-extras-ctl attention status` 可查状态；后台模块常驻约 20 KB 但不持电。
17. **SPlayer/WPS 等应用已知坑**。WPS 崩溃与 `lastSkin=2018white_dark`/`kconfigcenter` 缓存有关，清理 `~/.config/Kingsoft/Office.conf` 里的皮肤键及配置中心缓存（参考机备份 `~/.local/state/wps-fix-20261220/`）；SPlayer-Next 是 ARM64 包，首次启动依赖 Dux 重启后可见。
18. **128G f2fs 方案不要用**。那是 f2fs-tools 的 WIP partial-shrink；本路径直接把整个 userdata 给 ext4。
19. **私有材料不外传**。厂商固件、原厂 ACF/XML、UBL 第三方镜像、个人数据不进公开仓库；需要时从自己的设备或原厂全量包提取并核对 SHA-256。

## 5. 本机文件与这次推入 repo 的内容

已推入 `KIDult2226/y900-porting`（本仓库 `main`）：

- `flash/arch/overlay/`：首启 rootfs 配置（fstab、hostname、modules-load/modprobe、UCM/音频拓扑、systemd wants；含 `tb522fu_sd` 自动加载与 `keep_panel_on=1`）。
- `flash/arch/make-firmware-overlay.sh`、`make-rootfs.sh`、`make-bootimg.sh`、`make-root-id.sh`。
- `flash/arch/firmware-manifest.tsv`：87 个厂商固件目标路径、大小、SHA-256 与来源。
- `flash/arch/board/`：参考机内核更新/回退脚本（含个人 guard 检查，仅作参考）。
- `configs/y900/`：niri、DMS、EasyEffects、ambient daemon、systemd/udev/modprobe、greetd niri 模板（已脱敏）。
- `audio/loom10-stock/`：StockDAX 用户态源码、profile 打包/部署/回滚脚本（私有输入经 `Y900_AUDIO_PRIVATE` 传入）。
- 文档：`README.md`、`docs/Y900.md`、`docs/UNIVERSAL.md`、`docs/REPRODUCE.md`、`docs/REPOS.md`、`docs/BUILD.md`、`docs/RELEASES.md` 等。

最新 release `arch-kit-20261224` 附件：`y900-arch-flash-kit-20261224.tar.gz`（更新版 `flash/arch`）、`boot_b-y900-loom10-20261224-camera.img`（参考 rootfs，head `5d909632b`）、`SHA256SUMS`；旧 `arch-kit-20261221` 仅保留历史首启 boot_b。内核 release [`y900-loom10-20261224-camera`](https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-camera) 提供 Image/modules/DTB/服务/模块与 `SHA256SUMS`。

留在本机、未上传的文件：原厂全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（13 GB）、UBL 包（第三方）、`y900-fw.tar` 与 87 个 vendor 固件、`arch.img`/`arch-rootfs.tar.gz`（含固件）、Gaze/SPlayer/WPS 等本地包、原厂 DAX/IR/3D LUT 数据。复现时按脚本从自己的设备或官方包生成。

## 6. 过程时间线

- 2026-12-09～12：调研公开方案（`tb522fu-debian`、`TB522FU-UEFI`、`y900-linux`）；决定以 UBL + Arch 直接启动。
- 2026-12-13：9008 EDL 备份；UBL 解锁；Magisk 取 root；提取固件；做 32 GiB Arch rootfs；首启登录并扩到 448 GiB。
- 2026-12-14～17：自建 `KIDult2226/linux` loom 系列（loom1→loom10）：面板/触控/MSM A8xx/GPUCC/SMMU/音频/相机/SSC/USB/电源补丁；NPU CDSP；ZRAM/MGLRU/UCLAMP/Rust binder freezer；桌面栈 fork；DroidLoom 平板身份；Gaze 锁屏与 HWKM。
- 2026-12-18：子仓库上游 rebase、双架构 Actions 构建、release 发布；`[y900]` pacman 源与 AUR 配方；键盘 RGB、AW22127 灯环、手电筒、SD overlay、DroidLoom 回归与内存压力策略。
- 2026-12-19～20：1023 音频上限、Awinic monitor 电池档修复、StockDAX landscape、全桌面 SDR 3D LUT、Gaze/双击唤醒/锁屏旋转、蓝牙/DMS 启动顺序、STAX 连接与 AutoEq、SPlayer-Next 与拼音排序、Dux 提交同步、WPS 修复、EAS 容量权重 + PPD。
- 2026-12-21～22：CP293–301（GPUCC 提前、蓝牙单次初始化、DroidLoom 标题栏/HDR、UnifiedPush、s2idle 长稳、原厂 AON 注视不息屏与插件接入）；仓库整理为两条线、统一 `main`、脱敏配置模板 `configs/y900/`、root-id 可重建 initramfs。

原始实机记录（按 CP 编号的完整日志、启动 ID、功耗/音频/相机/电源证据）保存在作者本机：`/home/kidult226/Y900/private/build/tb522fu-loom7/CHECKPOINT.md`、`/home/kidult226/Y900/progress.md`、`/home/kidult226/Y900/硬件能力矩阵.md`。本仓库只保留结论、复现步骤和当前状态。

## 7. 链接汇总

- 本 hub：<https://github.com/KIDult2226/y900-porting>
- Y900 线：[docs/Y900.md](Y900.md) · Universal 线：[docs/UNIVERSAL.md](UNIVERSAL.md) · 配置模板：[configs/y900/README.md](../configs/y900/README.md)
- 内核：<https://github.com/KIDult2226/linux>（`y900/loom10`，当前 `4a16c234f`）· 最新发布：<https://github.com/KIDult2226/linux/releases/tag/y900-loom10-20261224-stylus> · 刷机套件：<https://github.com/KIDult2226/y900-porting/releases/tag/arch-kit-20261224>
- 桌面构建/仓库：<https://github.com/KIDult2226/desktop-env-forks> · 最新发布（pacman 源）：<https://github.com/KIDult2226/desktop-env-forks/releases/latest>
- 桌面组件：<https://github.com/KIDult2226/niri>、<https://github.com/KIDult2226/DankMaterialShell>、<https://github.com/KIDult2226/dux-files>、<https://github.com/KIDult2226/dux-qml-common>、<https://github.com/KIDult2226/dux-qt-runtime>、<https://github.com/KIDult2226/dux-zones>、<https://github.com/KIDult2226/dux-virtualkeyboard>、<https://github.com/KIDult2226/dux-transfer-shelf>、<https://github.com/KIDult2226/dms-wifi-qr-scanner>、<https://github.com/KIDult2226/dux-lenovo-extras>、<https://github.com/KIDult2226/Network-Indicator>、<https://github.com/KIDult2226/quickshell>、<https://github.com/KIDult2226/smithay>
- 应用：<https://github.com/KIDult2226/droidloom>、<https://github.com/KIDult2226/mark-shot>、<https://github.com/KIDult2226/PiliPlus>、<https://github.com/KIDult2226/media-kit>、<https://github.com/KIDult2226/mpv-dux-y900>
- 依赖上游：<https://github.com/denialwm/phonewave>、<https://github.com/denialwm/droidloom>、<https://github.com/duxlabs-dev/dux-greeter>
- 上游参考与致谢（只用于来源说明，复现不需要克隆或编译它们）：<https://github.com/yeyebbc/tb522fu-debian>、<https://github.com/oxygen-pure/TB522FU-UEFI>、<https://github.com/arkylin/y900-linux>、<https://xdaforums.com/t/tb522fu-lenovo-legion-y900-13-2026-bootloader-unlock-root-guide.4799717/>、<https://www.coolapk.com/feed/74842401>
