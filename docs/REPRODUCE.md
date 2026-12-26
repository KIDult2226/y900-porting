# Y900 / TB522FU Arch Linux 复现教程（Release 优先 / 最短路径）

对象：联想拯救者 Y900 13（Lenovo TB522FU，SM8750 / Snapdragon 8 Elite，Adreno 830，BOE NT36536E 3840×2560 120 Hz 双 DSI）。**8+128、12+256、16+512 等所有 SKU 均适用（仅 RAM/UFS 容量不同）**：SoC/屏幕/外设相同，仅 RAM/UFS 容量不同；所有内存、userdata 起点/大小与 rootfs 身份都按设备实际值动态处理，不再写死 16+512 参考值。

起点：原厂 Android ZUI 2.5.10.076，B 槽。
终点：Arch Linux ARM64 运行在 `userdata`（ext4）上，niri + Dux Shell 桌面、全硬件补丁内核（含 AON 注视、Gaze、NPU/IRIS/相机/手写笔/ath12k 修复）、中文输入、Android 应用（DroidLoom）、音频与 Y900 配置模板可用。

## 0. 最短路径（先看这里）

**两条路线，优先使用 Release，不需要编译内核/应用源码：**

- **A. 已经有 Arch 系统的平板升级/修复** → 直接执行 [2.10 板端自更新](#210-板端自更新release-直装与回退)。从 `KIDult2226/linux` 的最新合适 Release 下载 `Image`、`modules.tar.gz`、DTB、portable `boot_b` 与 userspace tar；脚本按资产自动发现 release（可用 `RELEASE_TAG` 固定）并自动校验 SHA-256、备份、安装及回读核验 `boot_b`。
- **B. 全新安装** → 按 2.1–2.9；内核、`boot_b`、模块、DTB 直接取自 `KIDult2226/linux` 的最新合适 Release（资产名见 [2.10](#210-板端自更新release-直装与回退)；脚本自动选择），桌面栈取自 `[y900]` Release 包；本机只需要从**自己的原厂转储**生成固件 overlay 和拼装 rootfs（`make-rootfs.sh`，不编译），不再需要交叉编译内核或应用。只有维护者改内核/发新 release 时才看 [BUILD.md](BUILD.md)。
- **C. 只更新用户态（不换内核）**：Release 的 userspace tar（`y900-*userspace-*.tar.gz`，文件名随 release 变化）与 `configs/y900/` 模板可直接安装；`y900-porting-services` 也可从 `[y900-local]`/模板更新。

| 步 | 目的 | 做什么 | 判据 |
|---|---|---|---|
| 1 | 解锁并留回退底牌 | 9008 EDL 备份 LUN4/LUN0，UBL 解锁，恢复原厂 LUN4 GPT 与 `boot_a/boot_b` | `fastboot getvar unlocked` 为 `yes` |
| 2 | 准备固件 | 从自己的设备/原厂包提取 vendor 固件，生成 firmware overlay | 107 个文件对上 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv)（其中 20 个 CDSP 与 1 个 ACF 来自公开仓库） |
| 3 | 生成 rootfs（不编译） | `make-rootfs.sh` 拼装 Arch base + overlay + 固件；`boot_b` 直接下载 Release 的 universal 镜像 | ext4 标签 `arch`、`/etc/y900-arch-root` 含 board/root 标记 |
| 4 | 写入并首启 | 从**本机 GPT** 解析 `boot_b` 与 `userdata` 的 LBA，9008 写入并回读核验 | 串口 `1d6b:0104`，`root/arch` 登录，`resize2fs` 扩满 |
| 5 | 桌面与 Y900 配置 | 联网，配 `[y900]` Release 源，装预编译桌面包/插件/模板；安装自适应 ZRAM 与内存策略 | `niri-session` + DMS 进入桌面；`niri validate` 通过；`df -h /` 显示实际 userdata 大小 |
| 6 | 后续更新/验收 | 之后用 2.10 的板端自更新脚本/请求；无需再编译 | `uname -r` 为 loom10；模块/服务/UPower/输入设备正常 |

每一步先写“目的”，再给命令；不适用于你的情况的可选步骤可以跳过。命令按 Linux / WSL2 / 容器 / macOS 终端写，Windows 原生工具做同一件事，对照 1.1 表操作即可。

> 只支持当前槽位 `_b` 且固件为 2.5.10.076 的设备。2.0.15.026 的 `gpt_main4` 不是本机的 GPT，不能混用。解锁会清空 Android 数据，且**没有公开回锁路径**。
> **SKU 差异**：参考机是 16+512（文档里的示例 LBA `userdata=6448808`、`boot_b=331552` 和 `~448 GiB` 仅为参考）；8+128/12+256 必须跑 `flash/arch/gpt-part-info.py` 用自己的 GPT dump 取实际起点/大小，不要复制参考数字。内存策略（ZRAM、`vm.min_free_kbytes`、DroidLoom memory-pressure）按 `MemTotal` 自动缩放。


### 0.1 SKU 平衡策略（8+128 / 12+256 / 16+512 等）

所有 SKU 共用同一套内核/桌面/Release；只有 RAM/UFS 容量不同，以下均由脚本按实际设备值计算，而不是写死：

| 项 | 实现 | 8GB 级 | 12GB 级 | 16GB 级 |
|---|---|---|---|---|
| userdata 起点/大小 | `flash/arch/gpt-part-info.py` 读本机 GPT；`y900/init` 按 `PARTNAME=userdata` 动态发现；32GiB 初始 rootfs 后 `resize2fs` 扩满 | 128GB SKU 实际值（通常远大于 32GiB） | 256GB SKU 实际值 | 512GB 参考机约 441GiB |
| `boot_b` | portable root-id + 96MiB 分区（不绑定参考 rootfs）；脚本检查分区大小并回读 SHA-256 | 同 | 同 | 同 |
| ZRAM | `y900-zram-setup`：`MemTotal` 50%，上限 8GiB，下限 1GiB | 约 3.6–4.0GiB（取决于实际 MemTotal） | 约 5.5–6.0GiB | 约 7.5–8.0GiB（上限） |
| `vm.min_free_kbytes` | `MemTotal/250`（0.4%），32–64MiB | 32MiB 下限 | 约 45–50MiB | 64MiB 上限 |
| DroidLoom memory-pressure | 按 `MemTotal`：11% / 4% / 8%，下限 768/256/512MiB，上限 1536/512/1024MiB | 约 768/256/512MiB（实际值按 MemTotal） | 约 1.1–1.3GiB / 0.4–0.5GiB / 0.9–1.0GiB | 1536/512/1024MiB |

32GiB 是初始 rootfs 镜像大小（所有 ≥128GB 存储 SKU 均足够，首启扩满）；实际 `df -hT /` 必须匹配本机 userdata 容量。`boot_b` 仍要求 96MiB 分区（脚本拒绝其它 size，不会误写）。以上数值可用 `y900-zram-setup` 输出和 `droidloom-memory-pressure` 启动日志核对；8+128 尚未在实机跑过，但代码路径与 8+128/12+256/16+512 完全相同。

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
- 内核只在**工作站交叉编译**或 **`linux` 仓库 GitHub-hosted `loom10-build.yml`**（手动 `workflow_dispatch`，`ubuntu-latest`）构建，**绝不在 Y900 平板上编译**。发版时给 `loom10-build.yml` 传 `release_tag` 和 `changelog`，Action 自动产出 `Image`/`modules.tar.gz`/DTB/companion/portable `boot_b`/`userspace` tar（`0:0`、无目录条目）和 `SHA256SUMS` 并发布 release。若 GitHub-hosted 无法编译（Actions 不可用或内核构建失败），则在工作站编译，校验通过后用 `flash/arch/board/publish-host-kernel-release.sh` 直接发布同一资产契约的完整 GitHub release，板端仍只走 `self-update.sh`。

### 1.2 需要准备的文件

| 文件 | 来源 | 参考机路径（换成自己的目录即可） | 是否已推到 repo |
|---|---|---|---|
| `ArchLinuxARM-aarch64-latest.tar.gz` + `.sig` | [Arch Linux ARM 官方](https://archlinuxarm.org/os/ArchLinuxARM-aarch64-latest.tar.gz)，用 `archlinuxarm.gpg` 验签 | `~/Y900/private/build/ArchLinuxARM-aarch64-latest.tar.gz` | 否（官方源，829 MB） |
| UBL 解锁包（`TB522_xbl_s_devprg_ns.melf`、`B_GPT_main4.bin`、`Unlock_8E_UEFI.img` 等） | 酷安 [74842401](https://www.coolapk.com/feed/74842401)（作者 `@啊对对对6`）；哈希见 `~/Y900/private/ubl-restore/README.md` | `~/Y900/TB522_UBL_酷安@啊对对对6/` | 否（第三方文件，按哈希核对） |
| 原厂固件包 | ZUI 全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（仅作恢复/参考，别拿它的 GPT 当 2.5.10.076）；设备实际运行 2.5.10.076 | `~/Y900/TB522_ZUXOS_2.0.15.026_Tool.7z` | 否（13 GB，超过 GitHub 限制） |
| 内核 Image / 模块 / 脚本 / boot_b | [linux](https://github.com/KIDult2226/linux) 默认分支 `y900/loom10`（head 随提交更新）；最新合适 release 从 [Releases](https://github.com/KIDult2226/linux/releases) 按资产自动选择（选最新含 `Image`、`modules.tar.gz`、`sm8750-lenovo-y900-acm.dtb`、`boot_b-*.img`、`y900-*userspace-*.tar.gz` 与 `SHA256SUMS` 的非草稿 release；具体 tag/资产名会变） | 板端联网用 `flash/arch/board/self-update.sh` 直接拉取并选择（见 2.10），或维护者本机 `y900/build-kernel.sh` 编译后用 `flash/arch/board/publish-host-kernel-release.sh` 发布 | 板端安装/更新不需要编译；发版优先 GitHub-hosted `loom10-build.yml`，GitHub 无法编译时主机编译通过后直接发布完整 release |
| 桌面栈包 | [desktop-env-forks](https://github.com/KIDult2226/desktop-env-forks) `releases/latest/download`（latest 以 Releases 为准，不写死 tag；含 `y900.db` 与 aarch64/x86_64 各 7 个包）或按 `stacks/desktop.json` 当前 pin 构建 | 配 `[y900]` 后 `pacman -S`，或下载后 `pacman -U` | 最新版已进 release；需要更新栈时手动 `workflow_dispatch` 或本地构建 |
| 刷机套件 | 本仓库 [`flash/arch/`](../flash/arch/)（overlay/manifest、`make-rootfs.sh`、`gpt-part-info.py`、`board/self-update.sh`）；portable `boot_b` 从 `KIDult2226/linux` 最新合适 release 取（脚本自动选择） | 克隆本仓库；或下载 release | 是；旧 `arch-kit-*` release 已清理废弃，不再使用 |
| 配置模板 | 本仓库 [`configs/y900/`](../configs/y900/README.md)：niri/DMS/EasyEffects/ambient/system | 同上 | 是 |
| 固件（107 文件，vendor 转储 + 公开 CDSP/ACF） | 从**自己的**设备 dump（`y900-fw.tar`，提取到 `~/Y900/private/firmware/extracted/vendor`）或官方全量包提取；目标清单与 SHA-256 见 [firmware-manifest.tsv](../flash/arch/firmware-manifest.tsv)；20 个 CDSP 固件在 `firmware/npu/`、`aw88461_acf.bin` 在 `audio/firmware/`，直接由脚本复制 | `~/Y900/private/firmware/`、`~/Y900/private/build/arch-overlay/` | 其余厂商二进制不随仓库分发，按脚本从自己的转储生成；音频拓扑 `TB522FU-skt-tplg.bin`、`aw88461_acf.bin` 与 UCM 已随公开仓库 (`audio/firmware/` + `flash/arch/overlay`) 提供，并随 release `y900-device-support-20261226` 发布 |
| Magisk v30.7 APK | [topjohnwu/Magisk](https://github.com/topjohnwu/Magisk/releases/tag/v30.7) | `~/Y900/private/magisk/Magisk-v30.7.apk` | 否（第三方） |
| `dux-lenovo-extras` | <https://github.com/KIDult2226/dux-lenovo-extras> `main` `4d91541` | git clone | 是 |
| 其它应用包 | `dux-gallery` / `mark-shot` / `PiliPlus` / `mpv-dux-y900` / `media-kit` release；Y900 硬件/服务包从公开 `y900-device-support-*` release 直装（2.9.0）；SPlayer、WPS 等按各自来源 | 按第 2.9 节 | Y900 硬件/服务（相机、音频、NPU、PPD、充电旁路等）已公开 release；Gaze 为第三方可选件；SPlayer/WPS 等为应用侧来源 |

> 刷机脚本以本仓库 `main` 为准；内核/`boot_b`/DTB/modules/userspace 统一从 `KIDult2226/linux` 最新合适 Release（脚本按资产自动发现，或用 `RELEASE_TAG` 固定）下载。旧 `arch-kit-*` release 已清理废弃，不再使用。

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

### 2.4 制作 Arch rootfs（不编译，按自己设备生成）

**目的**：做出新内核能校验、能挂载的根文件系统。overlay 补首启配置（fstab、串口登录、模块自动加载含 `tb522fu_sd`、面板 `keep_panel_on=1`、UCM/音频拓扑）；固件 overlay 决定 GPU/音频/Wi-Fi/BT/触控能否加载；`/etc/y900-arch-root` 的 `board=lenovo-tb522fu` / `root=arch` 标记让 `y900/init` 拒绝把别的分区当根挂载。

```bash
cd ~/Y900/repos/y900-porting
# 1) 固件 overlay（107 个目标；CDSP/ACF 取自公开仓库，其余来自自己的 vendor 转储）
./flash/arch/make-firmware-overlay.sh \
  ~/Y900/private/firmware/extracted/vendor /tmp/y900-fw-overlay

# 2) Arch rootfs 镜像（默认 32GiB 便于先写入，首启后 resize2fs 扩满 userdata）
./flash/arch/make-rootfs.sh \
  ~/Y900/private/build/ArchLinuxARM-aarch64-latest.tar.gz \
  ./flash/arch/overlay /tmp/y900-fw-overlay /tmp/arch.img 32G
```

`make-rootfs.sh` 在 fakeroot 内完成解压、叠加与 `mke2fs -L arch`，校验 `LABEL=arch`、`/etc/y900-arch-root`；root 临时口令 `arch`。写入标记为：

```text
board=lenovo-tb522fu
root=arch
```

（如果你的 GPT 已知 `userdata` 起点，可额外 `USERDATA_START=… USERDATA_START_4K=…` 让脚本写进诊断行；initramfs 只核对前两行。）`rootfs.tar.gz` 是临时文件，不会留在当前目录。**Release 的 portable `boot_b` 不再要求预先计算 root-id**；只有维护者显式做严格绑定构建时才使用 `Y900_ROOT_ID_FILE`（见 [BUILD.md](BUILD.md)）。参考机原始工件在 `~/Y900/private/build/arch-rootfs.tar.gz`、`arch.img`；仓库不分发含厂商固件的 rootfs。

### 2.5 获取 `boot_b`（优先直接下载 Release）

**目的**：把内核 `Image` 装进 bootloader 认识的 96 MiB `boot_b` 分区格式。Release 镜像已经内置 initramfs 和匹配的 `modules.tar.gz`，**不需要编译内核，也不需要自己打包**。

**推荐（Release 直装/升级）**：从 [`KIDult2226/linux` Releases](https://github.com/KIDult2226/linux/releases) 选择最新且同时含下列资产的 Release（`cd y900-porting && sudo bash flash/arch/board/self-update.sh --plan` 会自动发现并打印实际 tag 与资产名）：

- `boot_b-*.img`（96 MiB，可直接写入 `boot_b`；具体文件名含 release tag）
- `Image`、`modules.tar.gz`、`sm8750-lenovo-y900-acm.dtb`、`y900-*userspace-*.tar.gz`
- `SHA256SUMS`

验证后即可在 2.6 写入；`boot_b` 的 initramfs 使用 `portable` root-id，**8+128、12+256、16+512 等 SKU 与任意自建 rootfs 都可首启**（仍校验 `PARTNAME=userdata`、ext4 标签 `arch`、`/etc/y900-arch-root`、文件系统健康）。其它发行/自定义内核可用：

```bash
# 仅维护者/自定义严格绑定需要：
# Y900_PORTABLE_ROOT_ID=0 Y900_ROOT_ID_FILE=/tmp/y900-root-id bash y900/build-kernel.sh
# 或从原厂 boot_b 备份 + 任意 Image 重打包：
./flash/arch/make-bootimg.sh \
  <原厂 boot_b 备份> /path/to/Image /tmp/boot_b.img
```

`make-bootimg.sh` 从原厂 `boot_b` 取 AVB 元数据（参考哈希 `c82349c7…`）和空 ramdisk，保留布局，不是厂商签名；详见 [BUILD.md](BUILD.md)。旧 `arch-kit-*` 非通用 root-id `boot_b` 已清理废弃，不再使用。

### 2.6 9008 写入并重启（LBA 从本机 GPT 解析）

**目的**：把 `boot_b` 与 Arch 根镜像写进 UFS 正确位置。**不同容量 SKU 的 GPT 起点/大小可能不同**：不要复制示例数字；在 2.1 已 dump 本机 LUN0/LUN4 GPT，用 `gpt-part-info.py` 读取自己的 LBA：

```bash
cd ~/Y900/repos/y900-porting
python3 flash/arch/gpt-part-info.py ~/Y900/evidence/stock-20261213-110929/edl-backup/gpt-lun4/gpt.primary.bin boot_b
python3 flash/arch/gpt-part-info.py ~/Y900/evidence/stock-20261213-110929/edl-backup/gpt-lun0/gpt.primary.bin userdata
# 设置上面命令输出的变量（下面以 16+512 参考值举例，8+128/12+256 必须用自己输出）
BOOT_START=331552; BOOT_SECTORS=24576
USERDATA_START=6448808
# 镜像只有 32GiB = 8388608 个 4K 扇区；确认自己的 userdata 足够大
```

```bash
Q=/tmp/qdlrs/target/release/qdl-rs
L=~/Y900/TB522_UBL_酷安@啊对对对6/TB522_xbl_s_devprg_ns.melf

# 只写 boot_b（LUN4，96MiB = 24576 个 4K 扇区）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 4 --sector-size 4096 --read-back-verify \
  write-raw --start-sector "$BOOT_START" --sectors "$BOOT_SECTORS" /tmp/boot_b.img

# 写 32GiB rootfs 到自己的 userdata（LUN0，8388608 个 4K 扇区；首启后扩满）
$Q --backend usb -l "$L" -s ufs --phys-part-idx 0 --sector-size 4096 --read-back-verify \
  write-raw --start-sector "$USERDATA_START" --sectors 8388608 /tmp/arch.img

$Q --backend usb -l "$L" -s ufs reset system
```

写完用 `dump-part boot_b` 回读 SHA-256 核对。`userdata` 被覆盖后 **Android 应用数据全部丢失**；原厂系统分区仍在，之后由 DroidLoom 使用。

### 2.7 首启、串口登录、扩满 userdata

**目的**：确认设备动态找到 `userdata` 并挂载 Arch，拿到 root shell 后把 32 GiB 根扩到整个分区。**不写死 `/dev/sda16`/起始扇区**；用 `PARTNAME=userdata` 查实际设备（8+128、12+256、16+512 等起点/大小可能不同）。

首次启动约 30 秒内出现 USB gadget `1d6b:0104`，115200 8N1。登录后先改密码：

```text
y900-arch login: root
Password: arch
[root@y900-arch ~]# passwd
```

```bash
# 动态找 userdata 设备（例如 /dev/sda16 或其它分区号）
USERDATA=$(for u in /sys/class/block/*/uevent; do
  grep -qx 'PARTNAME=userdata' "$u" && basename "$(dirname "$u")"; done | head -1)
echo "/dev/$USERDATA"
cat "/sys/class/block/$USERDATA/uevent" | grep -E 'PARTNAME=userdata|PARTN=|PARTUUID='
cat "/sys/class/block/$USERDATA/start"    # 实际 512B 起始扇区（不要照抄参考值）
blkid "/dev/$USERDATA"                    # LABEL="arch" TYPE="ext4"
cat /etc/y900-arch-root                   # 至少含 board=lenovo-tb522fu / root=arch
resize2fs "/dev/$USERDATA"
df -hT /                                  # 应显示本机 userdata 大小：512GB 参考机 ~441G；256GB 机型按实际值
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

`/etc/pacman.conf` 在 `[core]` 前加公共桌面栈源（全新公共安装只需要这一段）：
```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download
```
`[y900]` 是 `desktop-env-forks` 双架构桌面栈的公共 Release 源（当前 release 见 [RELEASES.md](RELEASES.md)）。`[y900-local]` 是私有 `y900-local-pkgs` 由 GitHub-hosted `build-local.yml` 构建预编译 GitHub release，再由 `sync_release_repo.py` 下载同步到 `/srv/y900-local-repo` 的本地源（由 `y900-local-sync.path` 事件刷新；**Y900 绝不编译**）。**公开机器不需要配置 `[y900-local]`**：Y900 硬件/服务包由下文 2.9.0 的公开 `y900-device-support-*` release 直接安装；只有你的机器已有 `/srv/y900-local-repo`（开发机/参考机）时才把下面这段作为可选缓存源：

```ini
# 可选：仅已有 /srv/y900-local-repo 时加入
[y900-local]
SigLevel = Optional TrustAll
Server = file:///srv/y900-local-repo
```
**Y900 平板绝不编译**：本节全部使用二进制 `pacman` 包或预编译 `.pkg.tar.*`，**不在 Y900 上跑 `makepkg`、`yay` 构建 AUR 源码包或编译内核**。需要的 AUR/本地源码包在本机工作站（或 GitHub-hosted Action）编成 `.pkg.tar.zst` 后发布到公开 `y900-device-support-*` release / 其它公开 release，再在平板 `sudo pacman -U` 安装（2.9.0 已给出直装命令）。

安装桌面栈与官方仓库依赖（只装二进制包）：

```bash
sudo pacman -Sy
sudo pacman -S --needed niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard
systemctl --user enable --now niri-rotate.service

if [ -d /srv/y900-local-repo ] && grep -q '^\[y900-local\]' /etc/pacman.conf; then
  # 可选缓存源（开发机/参考机）；公开机器已用 2.9.0 release 直装 Y900 包，可跳过此段
  sudo pacman -S --needed kitty niri-screenshare wemeet-bin gnome-clocks \
    dux-gallery dux-plugin-transfer-shelf dux-handwriting dux-imefocus \
    cmb-firmbank denial-wine denial-fex-wine wps-office-cn todesk-bin
fi

# 中文输入、音频/主题/系统服务等（ALARM 官方仓库预编译 aarch64 包）
sudo pacman -S --needed fcitx5 fcitx5-chinese-addons fcitx5-gtk fcitx5-qt \
  easyeffects python3-dbus python3-gobject
```

其余不在上述源中的包，在工作站或 GitHub-hosted Action 构建好 `.pkg.tar.zst` 后传到平板执行 `sudo pacman -U ./<pkg>-*.pkg.tar.zst`；平板只负责运行测试和抓日志。

> 从旧手工部署升级若 `pacman` 报 `exists in filesystem`（旧文件原先不归属任何包），不要用 `--overwrite '*'`。从 release 下载 `safe_pacman_install.py` 后执行 `sudo python3 safe_pacman_install.py y900-local/y900-porting-services`（或对应包/本地 `.pkg.tar.zst`）：它先正常调用 pacman，仅对经 `pacman -Qqo` 验证为无归属且非目录的精确冲突路径追加 `--overwrite <path>`；被其他包拥有则中止。一次性迁移后这些路径归属新包，后续 `pacman -S`/GUI 更新不再冲突。

> 桌面栈的 pin 以 `desktop-env-forks/stacks/desktop.json`（pin 源为 `main` 的 `stacks/desktop.json`，具体 commit 随提交更新，不写死分支哈希）为准；`[y900]` 的 `releases/latest/download` 跟随最新桌面栈 release（aarch64 7 个 + x86_64 7 个包，具体 pin 以该 release 的 `stack.json` 为准）。需要改 pin 时用 `desktop-env-forks` 手动 `workflow_dispatch`（`build-all.yml`）或按 `packages/*/PKGBUILD.in` 自行构建对应架构桌面包后发布；AUR 配方在 `desktop-env-forks/aur/`。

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
#
# 4b) powerUsagePlugin 的 Y900 旁路供电 overlay：先安装上游插件，再覆盖本仓库文件。
#     需要 polkit（pkexec）与 inotify-tools（inotifywait）。
mkdir -p ~/.config/dms/plugins/powerUsagePlugin
cp -a ~/Y900/repos/y900-porting/configs/y900/dms/plugins/powerUsagePlugin/. \
  ~/.config/dms/plugins/powerUsagePlugin/
sudo systemctl enable --now y900-bypass-bar.socket
# 旁路资格不只看 PD：驱动暴露 lenovo_usb_identity 后，PD/PD_DRP/PD_PPS 沿用 ≥7 V 规则，
# DCP/CDP/BrickID/HVDCP/QC2/3/3.5 按协商电压/能力下限放行，unknown/Type-C 需 2A/12W，
# SDP/ACA 拒绝；无 identity 的旧驱动仅保留已实测的 PD ≥7 V 路径。
# 1.0.0-15 移除 1.0.0-13/14 实验性的满电自动旁路保持（hold-auto/y900-charge-auto.service/
# /etc/y900-charge-auto.conf 及 auto-* 运行标记）；保留手动旁路与 1.0.0-14 reacquire 零电流修复；
# 1.0.0-10 已移除非原厂阈值 helper/unit；原厂充电策略由 ADSP 固件权威决定，
# 主线内核仅暴露完整 stock Lenovo 属性面（lenovo_settings/usb_identity/charging_enable/
# charge_control_en/maintenance*/recharge/protection*/input_suspend/probe/charge_behaviour）。
# CP516 已捕获真实事件：重连后 PE 初选 PPS PDO#6 5V/5A(bPPS=1)→bSinkPowerStandby=1→
# USBIN collapse→回切 9V PDO#2；现有 Lenovo/ADSP 属性无可写的 standby/PPS-policy 开关。
# 满电 PPS 重协商循环 firmware 根因仍 pending，S7 保持部分；不要自动写 thresholds/
# maintenance/recharge。
# 不会改 Lenovo 旁路持有状态。
# 只有完成物理 PM5 验收后才创建 /etc/y900-bypass-pm5；在此之前弹窗显示 locked 是设计行为。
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
# 本地同步/本地包服务只在 /srv/y900-local-repo 存在时启用
[ -d /srv/y900-local-repo ] && sudo systemctl enable --now y900-local-sync.path || true
# user: DMS 等待 BlueZ（可选，CP284）、键盘重扫与 ambient/easyeffects 模板
install -Dm755 configs/y900/system/usr/local/libexec/y900-wait-bluez ~/.local/libexec/y900-wait-bluez
install -Dm644 configs/y900/system/etc/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf \
  ~/.config/systemd/user/dms.service.d/90-y900-bluetooth-wait.conf
install -Dm644 configs/y900/system/etc/systemd/user/tb522fu-keyboard-rescan.service \
  ~/.config/systemd/user/tb522fu-keyboard-rescan.service
systemctl --user daemon-reload
# 移植辅助服务包（SD 自动挂载、键盘灯、侧键、y900-sound、手写笔 UPower/udev 通知、
# y900-charge 旁路控制器与 y900-bypass-bar 只读 socket 等；按需启用 units）
# 预编译包已随公开 release `y900-device-support-*` 发布，由 2.9.0 的
# install-y900-public-support.sh 安装（不需要私有 [y900-local]）。
# 只有开发机/参考机已配置 [y900-local] 时可用 pacman -S --needed y900-porting-services 直接更新；
# 配方/源码在公开仓库 packages/y900-porting-services/。
if [ -d /srv/y900-local-repo ] && grep -q '^\[y900-local\]' /etc/pacman.conf; then
  sudo pacman -S --needed y900-porting-services
fi
# 若用公开 release 直装（所有其它 Y900 设备），在 2.9.0 下载目录执行：
#   sudo ./install-y900-public-support.sh --assets-dir . --enable-services
# 首次从手工安装迁移若 pacman 报 exists in filesystem，用 release 内 safe_pacman_install.py。
sudo systemctl enable --now y900-bypass-bar.socket 2>/dev/null || true
# 内存/存储 SKU 通用：ZRAM 大小与 vm.min_free_kbytes 按 /proc/meminfo 自动缩放（8+128/12+256 不再套 16+512 的固定值）
sudo install -Dm755 configs/y900/system/usr/local/libexec/y900-zram-setup /usr/local/libexec/y900-zram-setup
sudo install -Dm644 configs/y900/system/etc/systemd/system/zram-swap.service /etc/systemd/system/zram-swap.service
sudo install -Dm644 configs/y900/system/etc/sysctl.d/90-y900-zram.conf /etc/sysctl.d/90-y900-zram.conf
# Y900 PPD 0.30-10 配置（公开 release 已带预编译 power-profiles-daemon；2.9.0 安装后改配置）
if pacman -Q power-profiles-daemon >/dev/null 2>&1; then
  sudo install -Dm644 configs/y900/system/etc/power-profiles-daemon.conf.d/90-y900-power.conf.example /etc/power-profiles-daemon.conf.d/90-y900-power.conf
  sudo systemctl restart power-profiles-daemon
  powerprofilesctl list   # 三档应显示 CpuDriver: cpufreq / PlatformDriver: y900-adreno
fi
sudo systemctl daemon-reload
sudo systemctl enable --now zram-swap.service
# 已有 droidloom-memory-pressure 时，用 Release userspace tar 或 droidloom 最新 contrib/y900/memory-pressure 更新
# （阈值按 MemTotal 自动缩放，12GB 机型不再使用 16GB 固定阈值）。
# 以下 units 由 y900-porting-services 提供；未安装该包时跳过
if [ -f /usr/lib/systemd/system/tb522fu-keyboard-light.service ]; then
  sudo systemctl enable --now tb522fu-keyboard-light.service
fi
if [ -f /usr/lib/systemd/user/tb522fu-sd-mount.service ]; then
  systemctl --user enable tb522fu-sd-mount.service tb522fu-sidekeys.service
fi
# y900-lid-accept.service 在物理验收后保持 disabled；y900-cinema.service 按需手动启用
# 磁吸手写笔自检（吸附后应出现 power_supply / UPower 设备；无需 Python 守护进程）:
pen-charge-status
cat /sys/class/power_supply/tb522fu_stylus/capacity 2>/dev/null
ls /sys/module/tb522fu_pen_charger/parameters/
sysctl vm.min_free_kbytes vm.swappiness vm.page-cluster
zramctl; free -h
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

#### 2.9.0 公开 release 硬件/服务包直装（推荐；无需私有 `[y900-local]`）

**其它 Y900 设备按公开教程安装时，从这里直接拿预编译资产，不在平板上编译。**
每个 `KIDult2226/y900-porting` 的 `y900-device-support-*` release 同时提供中英文
notes、`SHA256SUMS`、预编译 aarch64 pacman 包、固件/NPU runtime tar、修复后的相机
unit 和安装脚本；源码/配方在公开仓库 `packages/`。

```bash
# 1) 下载最新 y900-device-support-* 全部资产到同一目录（示例用当前 release tag；也可在 Releases 页面下载）
mkdir -p ~/y900-support && cd ~/y900-support
TAG=y900-device-support-20261226   # 实际以 releases/latest 或页面为准
gh release download "$TAG" -R KIDult2226/y900-porting -D . --clobber
# 或手动下载：SHA256SUMS、install-y900-public-support.sh、
#   *.pkg.tar.zst、y900-{audio,cdsp}-firmware.tar.zst、y900-npu-runtime.tar.zst、
#   tb522fu-camera-loom10.service、safe_pacman_install.py

# 2) 校验并安装（预编译包 + 音频/CDSP 固件 + NPU runtime + 相机 unit）
sha256sum -c SHA256SUMS
chmod +x install-y900-public-support.sh
sudo ./install-y900-public-support.sh --assets-dir . --enable-services
```

Release 中包含的 Y900 硬件/服务包（版本随 release 更新，可用 `pacman -Q` 核对）：
`braun`、`dux-camera`、`y900-fd-3a`、`y900-porting-services`、
`power-profiles-daemon`、`y900-dolby-dap`、`y900-audio-firmware`、
`tb522fu-desktop-policy`、`dux-lenovo-extras`；以及 `y900-cdsp-firmware.tar.zst`、
`y900-npu-runtime.tar.zst`、`y900-audio-firmware.tar.zst`、`tb522fu-camera-loom10.service`。
这些包默认把相机 broker 切到 FD 后端（`y900-fd-3a` 的 modprobe/broker drop-in）；
不需要私有 `y900-local-pkgs`、`[y900-local]` 源或 `build-inputs`。若已有旧手工文件
导致 `pacman -U` 报 `exists in filesystem`，用 release 内 `safe_pacman_install.py`：

```bash
sudo python3 ~/y900-support/safe_pacman_install.py ~/y900-support/y900-porting-services-*.pkg.tar.zst
```

#### 2.9.1 内核模块与服务（NPU / IRIS / 相机 / AON / Gaze）

**做法（推荐：由同一 release 的 companion 资产安装，不编译）**：模块/DTB 与 NPU/IRIS/相机/AON/PM3 脚本和服务都随 `KIDult2226/linux` release 发布；**`self-update.sh` 全量更新会自动安装这些 companion**。全新安装首启后，在板端以 root 运行一次（要求 release 的内核 release 与当前 `uname -r` 相同，否则脚本拒绝）：

```bash
# 使用当前运行内核对应的 release；不固定 tag 时自动选最新完整 release
sudo bash flash/arch/board/self-update.sh --companions-only
# 或明确固定：sudo RELEASE_TAG=<release-tag> bash flash/arch/board/self-update.sh --companions-only
```

脚本会下载并校验 `SHA256SUMS`，安装：

- userspace 模板（`90-y900-ath12k.conf`、`90-tb522fu-stylus-notify.rules`、`90-y900-zram.conf`、`zram-swap.service`、`00-y900-ath12k-wowlan-disable`、`tb522fu-stylus-notify`、`pen-charge-status`、`y900-zram-setup`、`droidloom-memory-pressure`）；
- **NPU/CDSP 固件与 helper**：固件 20 文件在公开 `firmware/npu/`，并随公开 release `y900-device-support-20261226` 的 `y900-cdsp-firmware.tar.zst` 直接解包到 `/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/`（2.9.0 安装脚本已做；`make-firmware-overlay.sh` 在重做 rootfs 时也会复制）。**已有系统只跑 `self-update.sh` 时不会自动补装 CDSP 固件**，请从该 release 解包一次：
  `sudo tar --no-same-owner --no-overwrite-dir --zstd -xf y900-cdsp-firmware.tar.zst -C /`
  用户态 `y900-npu` / `y900-npu-app` / `npu-run` / `npu-status` 源码在 `npu/`；二进制 artifacts（`htpctl`/`htp-check`、`libcdsprpc.so*`、`libggml-htp-v79.so`、`fastrpc_shell_unsigned_3`）与 activation units 在公开 release 的 `y900-npu-runtime.tar.zst`，解包到 `/`（仅 Y900/TB522FU，哈希由 release `SHA256SUMS` 校验）。验证：
  `sudo /usr/local/libexec/y900-npu/activate.<tag> verify --no-install`（root 运行时显示 `firmware: ok (20 files)`）、`y900-npu status`；`/dev/fastrpc-cdsp` 存在且对用户有 rw ACL、`remoteproc* name=cdsp state=running` 才算真正可用。
- NPU：`/usr/local/libexec/y900-npu/{activate,activate.template,install-npu-bundle.sh}` → `install-npu-bundle.sh --release "$KREL" --dir <下载目录>` → `/var/lib/tb522fu/npu-<tag>/` 与 `activate.<tag>`；
- IRIS/相机/AON/PM3：`activate-iris.sh` → `/usr/local/libexec/tb522fu-iris-activate`；`tb522fu-gaze-awake` → `/usr/local/libexec/tb522fu-gaze-awake`；`y900-pm3-read-pon` + `y900-pm3-pon.service`（诊断按需启用）；`tb522fu-aon-cam.service`、`tb522fu-camera-loom10.service`、`tb522fu-iris-loom10.service` → `/etc/systemd/system/`；`70-tb522fu-aon-cam.rules` → `/etc/udev/rules.d/`；
- 对 camera/IRIS/AON 三个 unit 做 `systemctl enable`（不启动，重启后生效）并 reload systemd/udev。`y900-pm3-pon.service` 保持 disabled，只有写入 `/var/lib/tb522fu/pm3-pon/armed` 才按需运行。

**手动等价清单**（只在无法运行脚本/审计时使用）：从目标 release 下载全部 companion 资产并在板端按上述路径安装；NPU 必须用 `install-npu-bundle.sh` 生成通过哈希校验的 `npu-<tag>`，不要把 `.ko` 单独塞进 `/lib/modules`；IRIS 服务的 `ExecStart=/usr/local/libexec/tb522fu-iris-activate` 必须有可执行文件。检查：

```bash
uname -r
ls /usr/lib/modules/$(uname -r)/extra/
ls -l /usr/local/libexec/y900-npu/activate.* /var/lib/tb522fu/npu-*/cdsp-session.sh
systemctl status tb522fu-camera-loom10.service tb522fu-iris-loom10.service tb522fu-aon-cam.service --no-pager
ls -l /dev/tb522fu-aon-cam 2>/dev/null || true
ls /dev/video* 2>/dev/null | head
```

> **相机服务开机修复（2026-12-26）**：旧 release companion 中 `tb522fu-camera-loom10.service` 在早期 boot 用
> `ExecCondition` 检查 `card1-DSI-1/dpms=On` 与 `enabled=enabled`，显示未就绪时会直接跳过整台相机服务，
> 表现为“重新装完什么驱动都缺”。公开仓库的 `configs/y900/system/etc/systemd/system/tb522fu-camera-loom10.service`
> 和 `flash/arch/overlay/`、`linux/y900/camera/` 已改为 `ExecStartPre` 最多等待 60 秒并保留板型检查；
> 如果当前已安装 release 的 companion 仍是旧单元，直接安装公开 release 资产或仓库模板：
>
> ```bash
> sudo install -Dm644 tb522fu-camera-loom10.service /etc/systemd/system/tb522fu-camera-loom10.service
> # 或从 y900-porting 仓库：
> sudo install -Dm644 configs/y900/system/etc/systemd/system/tb522fu-camera-loom10.service /etc/systemd/system/tb522fu-camera-loom10.service
> sudo systemctl daemon-reload
> sudo systemctl enable --now tb522fu-camera-loom10.service
> ```
>
> `flash/arch/board/zram-swap.service` 的 `Before=swap.target` ordering cycle（曾导致 NetworkManager
> 开机不自启）也已移除；与 `configs/y900/.../zram-swap.service` 和 `[y900-local]` 包保持一致。

> 参考机另有 `y900-npu` / `y900-npu-ready@` 用户 helper 和私有 SSC 服务（见 [Y900.md](Y900.md) 边界）；`y900-npu`/`y900-npu-app` 与 runtime 现已公开在 `npu/` 与 release `y900-device-support-20261226`，`y900-npu-ready@` 仅作可选自动登录便利，不是公开 release 的必要条件。

> **边界**：AON 注视依赖参考机私有的 SSC `tb522fu-hexagonrpcd` 与传感器配置（未随公开仓库分发）；仅按公开仓库/本教程无法保证 AON 验收通过。装好这些私有组件后，`dux-lenovo-extras` 的 `install.sh --system` 安装 AON daemon 与 user unit；在 Dux 设置页或命令行启用注视不息屏（1/2/3/5/10 秒延迟；与 `[y900-local]` 的 `y900-porting-services` 的 `tb522fu-gaze-awake` 为同一文件，安装后用 `pacman -Qo /usr/local/libexec/tb522fu-gaze-awake` 核对归属，避免版本漂移）：

```bash
lenovo-extras-ctl status
lenovo-extras-ctl attention apply 1 3
lenovo-extras-ctl attention status
```

Gaze 锁屏（可选，第三方）：`gaze-y900`、`gaze-y900-camera-gui` 的上游基础包在
`gaze.gundulabs.com`，不随本公开 release 分发；本仓库 `packages/gaze-y900/` 公开了
PAM/HWKM 配方、`pam_gaze_session.c`、`pam_gaze_hwkm.c`、`gaze-hwkm.service`、
`30-hwkm.conf`，内核 `tb522fu_gaze.ko` 已在 `linux` release artifact 中。Dux 锁屏
PAM 配置 `gaze-dux-face` 随 Dux Shell 提供；未安装 Gaze 或 HWKM 基础件时使用密码
登录即可，不影响相机/音频/NPU/充电等硬件功能。

#### 2.9.2 音频

- 内核 `y900/audio` 已在 Image 中；DTB 六路最大音量 1023，UCM/拓扑在 `flash/arch/overlay`（首启已装）。
- 用户态原厂 Dolby DAP2（公开 release `y900-device-support-*` 已带
  `y900-dolby-dap-*.pkg.tar.zst`，2.9.0 安装脚本会安装；也可从仓库
  `packages/y900-dolby-dap/` + `audio/dolby-dap/` 了解/重建）：提供
  `y900-dolby.service`，保留 `y900.internal.stockdax` 节点；源码/桥接/参数/回退见
  [`audio/dolby-dap/README.md`](../audio/dolby-dap/README.md)。当前参考机
  `y900-dolby.service` enabled、`y900-stockdax.service` disabled（保留回退）；最终桌面
  登录听感与旋转 profile 联动待用户验收。回退：

  ```bash
  systemctl --user disable --now y900-dolby.service
  systemctl --user enable --now y900-stockdax.service
  cp ~/.local/share/y900-dolby/nirirotate-stockdax.rollback \
     ~/.local/bin/y900-niri-rotate-stockdax
  # 可选：pacman -R y900-dolby-dap
  ```

- 用户态 StockDAX（回退，会替换默认内放路由）：

  ```bash
  # 需要私有输入（原厂 DAX XML、IR 等，参见 audio/loom10-stock/README.md）
  export Y900_AUDIO_PRIVATE=/path/to/private/tb522fu-loom7
  cd ~/Y900/repos/y900-porting/audio/loom10-stock/stockdax
  ./build-pack.sh
  ./scripts/deploy-stockdax.sh "$PWD/pack"
  systemctl --user enable --now y900-stockdax.service
  ```

  从 DAP 回到 StockDAX 或再恢复 `y900-studio2`，按 `audio/loom10-stock/ROLLBACK-STOCKDAX.md`；`y900-studio2` 的原始 profile 为参考机私有配置。
- 蓝牙耳机 EQ（STAX SPIRIT S3）：按 `configs/y900/easyeffects/README.md` 复制预设、替换 autoload 设备 MAC、合并 `easyeffectsrc.snippet`。

#### 2.9.3 DroidLoom 与 Android 应用

1. 按上游安装预览包（aarch64 Arch 仓库，含 Android 17 cell 镜像）：

   ```bash
   curl -fLO https://denialwm.github.io/droidloom/install.sh
   less install.sh
   sh install.sh --gapps
   ```

2. Y900 fork 源码（`KIDult2226/droidloom` `main` `c7e183f`）提供平板身份（`/etc/machine-info` 的 `HARDWARE_MODEL`）、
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
- 视频：`PiliPlus` release `v2.2.1+5705`（含 amd64 + arm64 双架构包，纯 Wayland + IRIS 硬解）；`mpv-dux-y900` release（mpv 配置 + Dux OSD + 面板 LUT）。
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

### 2.10 板端自更新（Release 直装与回退）

**目的**：平板联网时直接从 GitHub Release 安装/更新最新内核、DTB、手写笔/ath12k/memory 用户态模板与 `boot_b`；**不编译内核/应用**。适用于 8+128、12+256、16+512 等所有 SKU；Release 的 portable `boot_b` 使用 portable root-id，不要求预先计算/重建 root-id。

脚本从 [`KIDult2226/linux` Releases](https://github.com/KIDult2226/linux/releases) **自动选择最新且同时带齐以下资产的非草稿 release**；日期/版本 tag 和 userspace 文件名会随发布变化，文档与脚本不应写死：

| 资产（模式；实际文件名以 `--plan` 输出为准） | 用途 |
|---|---|
| `boot_b-*.img`（通常 `boot_b-<release-tag>.img`） | 96 MiB portable `boot_b`（任意 Y900 rootfs） |
| `Image`、`modules.tar.gz`、`sm8750-lenovo-y900-acm.dtb` | 新内核、模块树（含 `tb522fu_pen_charger.ko`/`nt36536_ts.ko`）、DTB |
| `y900-*userspace-*.tar.gz` | 手写笔 udev/UPower 通知、`pen-charge-status`、ath12k WoWLAN 配置、自适应 `y900-zram-setup`/zram unit/sysctl、自适应 `droidloom-memory-pressure` |
| companion 资产：`activate`、`activate.template`、`install-npu-bundle.sh`、`cdsp-session.sh`、`fw.sha256`、`tb522fu-cdsp-enable.ko/.note`、`activate-iris.sh`、`tb522fu-{iris,camera}-loom10.service`、`tb522fu-aon-cam.service`、`70-tb522fu-aon-cam.rules`、`tb522fu-gaze-awake`、`y900-pm3-{read-pon,pon.service}` | NPU bundle、IRIS 激活、相机/AON 服务与 udev、PM3 诊断 helper；`--plan` 会列出全部实际文件名 |
| `SHA256SUMS` | 所有资产校验 |

> 不能直接用 `releases/latest`：最新的 release 可能只带内核、没有 `boot_b`/userspace/companion 资产（例如修复版 kernel-only release）；脚本会按上述完整资产条件筛选。可用 `RELEASE_TAG=<tag>` 固定历史/指定版本，`REPO=<owner/repo>` 覆盖仓库。

**一键脚本（板端，root，需要联网、curl、python3）：**

```bash
rm -rf /tmp/y900-porting
git clone https://github.com/KIDult2226/y900-porting.git /tmp/y900-porting
cd /tmp/y900-porting
sudo bash flash/arch/board/self-update.sh --plan   # 可选：只打印自动选中的 release / boot_b / userspace / companion 资产
sudo bash flash/arch/board/self-update.sh          # 校验、备份、安装 companion 与内核、回读核验；默认不自动重启
# 确认输出 SELF-UPDATE STAGED AND VERIFIED 后：
sudo reboot
# 也可一次完成并重启：sudo bash flash/arch/board/self-update.sh --reboot
# 需要固定 release：sudo RELEASE_TAG=<release-tag> bash flash/arch/board/self-update.sh --plan
# 已有正确内核、只补/更新 companion：sudo bash flash/arch/board/self-update.sh --companions-only
```

脚本执行：解析 GitHub Release API 并选出最新完整 release（固定 `RELEASE_TAG` 时只取该 tag）→ 下载并校验 `SHA256SUMS`（包括 companion 资产）→ 备份当前 `boot_b`/`Image`/DTB/旧内核模块/userspace/companion 到 `/var/lib/tb522fu/self-update-<release-tag>/` → 从 `modules.tar.gz` 自动识别内核 release 并 `depmod -a` → 安装模块/DTB/Image/userspace → 生成并校验 NPU bundle、安装 IRIS/相机/AON/PM3 helper 与服务 → 写 `boot_b` 并逐字节回读 SHA-256 → 输出 `SELF-UPDATE STAGED AND VERIFIED`，并把实际 tag、资产名、内核 release 与哈希写入 `$BK/INSTALLED`。默认不自动重启；确认后 `sudo reboot`。`--reboot` 会在核验通过后直接重启（重启后需本人在平板解锁/登录）。`--companions-only` 只安装与当前运行内核匹配的 release userspace+companion（不写 `boot_b`/`Image`/模块）。

> **自更新后补齐公开硬件包（所有 Y900，包括其它设备）**：`self-update.sh` 只更新内核/companion/userspace；
> 它不会自动装 `y900-porting-services`、`y900-fd-3a`、`dux-camera`、`braun`、`power-profiles-daemon`、
> `y900-dolby-dap`、CDSP 固件/NPU runtime（旧 rootfs 上尤其缺 CDSP），也不会替换旧的相机 service unit。
> 在 2.9.0 下载的 `~/y900-support` 目录执行一次：
>
> ```bash
> cd ~/y900-support
> sha256sum -c SHA256SUMS
> sudo ./install-y900-public-support.sh --assets-dir . --enable-services
> sudo reboot   # 新内核模块/DTB/固件生效后
> ```
>
> 只有需要固定历史内核时才用 `RELEASE_TAG`；平时按 `self-update.sh --plan` 自动选择最新完整 release。

**手动步骤（仅在无法运行脚本时参考；务必同时装 companion）：**

> 手动路径至少先下载并校验全部 core+companion 资产；NPU/IRIS/AON 服务必须随内核更新。**任何 root 解包都必须使用 `tar --no-same-owner --no-overwrite-dir -xzf ... -C /`**：归档中的 uid/gid 绝不能覆盖 `/`、`/usr`、`/etc` 等系统目录（历史上 userspace tar 曾由普通用户打包，直接 `tar -xzf -C /` 导致 `kidult226:kidult226` 覆盖系统目录使 DroidLoom 拒绝启动；现 Release tar 已重建为仅含文件、0:0 属主）。没有脚本的情况下，可在手动装完内核并重启进入新内核后运行 `sudo RELEASE_TAG="$TAG" bash flash/arch/board/self-update.sh --companions-only` 补齐 companion（不要在旧内核上强行安装新 release 的 NPU bundle）。下面的命令只覆盖内核/DTB/userspace/boot_b，不能单独作为完整更新。

```bash
# 先从 `self-update.sh --plan` 输出或 Releases 页面填入实际值；资产名随 release 变化：
TAG=<release-tag>
BOOT_IMG=<boot_b-asset-name>
USERSPACE=<y900-userspace-asset-name>
REPO=KIDult2226/linux
BASE="https://github.com/$REPO/releases/download/$TAG"
BK="/var/lib/tb522fu/self-update-$TAG"
WORK="/tmp/y900-self-update-$TAG"
sudo install -d -m700 "$BK"
mkdir -p "$WORK" && cd "$WORK"
curl -fLO "$BASE/SHA256SUMS"
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$BOOT_IMG" "$USERSPACE"; do
  curl -fLO "$BASE/$f"
done
# 校验所需资产（用 SHA256SUMS 中与这些文件名匹配的条目）
for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$BOOT_IMG" "$USERSPACE"; do
  esc=${f//./\\.}
  grep -Eq "  (\\./)?${esc}\$" SHA256SUMS || { echo "missing checksum: $f"; exit 1; }
done
sha256sum --strict --check <(for f in Image modules.tar.gz sm8750-lenovo-y900-acm.dtb "$BOOT_IMG" "$USERSPACE"; do
  esc=${f//./\\.}; grep -E "  (\\./)?${esc}\$" SHA256SUMS
done)

# 备份当前 boot_b / Image / DTB / 旧模块 / 旧 userspace
[ -f "$BK/boot_b.old.img" ] || sudo dd if=/dev/disk/by-partlabel/boot_b of="$BK/boot_b.old.img" bs=4M iflag=direct status=none
sudo cp -a /boot/Image "$BK/Image.old"
sudo cp -a /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb "$BK/dtb.old"
sudo tar -czf "$BK/modules-old.tar.gz" -C / "usr/lib/modules/$(uname -r)" 2>/dev/null || true

# 模块 tar 自带的目录名就是内核 release（不写死版本；读完整个流，避免 pipefail SIGPIPE）
KREL=$(tar -tzf modules.tar.gz | awk -F/ '{i=($1=="."?2:1)} krel=="" && $i=="usr" && $(i+1)=="lib" && $(i+2)=="modules" && $(i+3)!="" {krel=$(i+3)} END{print krel}')
[[ -n $KREL ]] || { echo 'cannot determine kernel release'; exit 1; }
# 必须带 --no-same-owner --no-overwrite-dir：禁止 tar 用归档 uid/gid 覆盖 /、/usr、/etc
sudo tar --no-same-owner --no-overwrite-dir -xzf modules.tar.gz -C /
sudo depmod -a "$KREL"
sudo install -Dm644 sm8750-lenovo-y900-acm.dtb /boot/dtbs/qcom/sm8750-lenovo-y900-acm.dtb
sudo install -m644 Image /boot/Image
sudo tar --no-same-owner --no-overwrite-dir -xzf "$USERSPACE" -C /
sudo rm -f /etc/udev/hwdb.d/61-y900-nvt-pen.hwdb
sudo systemd-hwdb update
sudo udevadm control --reload-rules
sudo systemctl daemon-reload
sudo systemctl enable zram-swap.service
sudo systemctl try-restart droidloom-memory-pressure.service 2>/dev/null || true

# 写 boot_b 并回读核验，两者 SHA-256 一致后才重启
sudo dd if="$BOOT_IMG" of=/dev/disk/by-partlabel/boot_b bs=4M oflag=direct conv=fsync status=none
sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
sha256sum "$BOOT_IMG"
sudo reboot
```

**重启后验收：**

```bash
uname -a
modinfo tb522fu_pen_charger | grep -E 'alias|parm|vermagic'
cat /sys/module/tb522fu_pen_charger/parameters/*
cat /sys/class/power_supply/tb522fu_stylus/{present,capacity,status,model_name} 2>/dev/null || true
pen-charge-status
upower -e | grep -i stylus || true
grep -A16 NVTCapacitivePen /proc/bus/input/devices || true   # ABS_X/Y res≈140, TILT res=57
grep -iE 'tb522fu|pen|hall|cps' /proc/interrupts | head -20 || true
dmesg | grep -iE 'tb522fu|pen_charger|cps8601|och1909' | tail -80
# 内存自适应（8+128 / 12+256 / 16+512）：
zramctl; free -h; sysctl vm.min_free_kbytes vm.swappiness vm.page-cluster
systemctl status zram-swap.service droidloom-memory-pressure.service --no-pager
systemctl --failed --no-legend
```

**回退**（失败时先恢复旧 `boot_b`；不要反复覆盖）：

```bash
# TAG 用本次 --plan / $BK/INSTALLED 中的实际 release tag；目录名随 tag 变化
TAG=<release-tag>
BK="/var/lib/tb522fu/self-update-$TAG"
sudo dd if="$BK/boot_b.old.img" of=/dev/disk/by-partlabel/boot_b bs=4M oflag=direct conv=fsync status=none
sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
sudo reboot
```

旧模块/DTB/Image/userspace/companion 备份在 `$BK/modules-old.tar.gz`、`Image.old`、`sm8750-lenovo-y900-acm.dtb.old`、`userspace-old.tar.gz`、`companions-old.tar.gz`；实际 release/资产/哈希见 `$BK/INSTALLED`。回滚内核只恢复 `boot_b.old.img` 并重启；若 companion/NPU 也需回退，从 `companions-old.tar.gz` 恢复并 `systemctl daemon-reload`。

**给板端会话的请求**（也可直接从仓库复制 [BOARD-SELF-UPDATE-REQUEST.md](BOARD-SELF-UPDATE-REQUEST.md)）：

```text
请阅读 y900-porting 仓库 docs/REPRODUCE.md 的 2.10 节，并在本机（Y900 平板，联网）按
flash/arch/board/self-update.sh 从 KIDult2226/linux 最新合适 release 执行板端自更新：
先运行 --plan 核对自动选中的 release/资产（必要时用 RELEASE_TAG=<tag> 固定），再以 root
运行脚本：下载并校验 SHA256SUMS（含 companion 资产），备份当前 boot_b/Image/DTB/旧模块/
userspace/companion，安装新模块/DTB/Image/userspace，生成 NPU bundle、安装 IRIS/相机/AON/PM3
helper 与服务，回读核验 boot_b 后重启。重启后检查
uname -a、modinfo tb522fu_pen_charger、/sys/module/tb522fu_pen_charger/parameters/、
tb522fu_stylus/UPower、pen-charge-status、NVTCapacitivePen 分辨率(140/57)、三路 GPIO IRQ、
camera/IRIS/AON services、NPU activate verify、zramctl/free/内存压力服务、systemctl --failed、dmesg，
回报实际 tag/资产名与结果；失败按 2.10 回退。只有内核已匹配但缺 companion 时用 --companions-only。
```

**参考机实测历史（旧 tag 仅供追溯，不作为当前版本）**：2026-12-24 参考机从当时 release 下载并核对 SHA-256 后写入 `boot_b` 与 `/boot/Image`，成功启动 `7.4.0-rc7-tb522fu-loom10 #86`；三摄、`braun`/camera 服务、niri 3840×2560@120 通过。当前/后续 release 请用 2.10 的 `--plan` 自动解析；便携 `boot_b` + userspace 整合镜像尚待板端实机复验，验收命令见上。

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
6. **userdata 按本机 GPT 写入**。32 GiB ext4 写到自己 GPT 解析出的 `userdata` 起点后，首启动态查找 `PARTNAME=userdata`，核对 `LABEL=arch` 与 `/etc/y900-arch-root` 的 `board=lenovo-tb522fu` / `root=arch` 两行，再 `resize2fs` 扩满；8+128 / 12+256 / 16+512 的起点/大小可能不同，不能照抄 16+512 的 LBA/441GiB。
7. **首启口令是临时的**。镜像 root 口令 `arch`，登录后立刻 `passwd`；只在串口/控制台可见。
8. **initramfs 与内核版本必须配对**。官方 Release 使用 `portable` root-id：不再绑定某台机器的 `userdata` 起点/大小/PARTUUID，但仍校验 `PARTNAME=userdata`、ext4 标签 `arch`、`/etc/y900-arch-root` 标记与文件系统健康，因此 8+128、12+256 与 16+512 都能直接用同一个 portable `boot_b` 首启/更新。维护者若需要严格绑定某台 rootfs，可用 `Y900_ROOT_ID_FILE`/workflow `root_id` 并设 `Y900_PORTABLE_ROOT_ID=0` 构建（见 BUILD.md）；`check-root` 检查失败会停在维护 shell。
9. **每次内核更新必须重建/安装 NPU、IRIS、Gaze、AON 模块与 bundle**；vermagic/DT/固件校验不过 NPU 不激活、IRIS 失效或相机模块加载失败。不要把全部模块塞进 initramfs：只提前内建 SMMU 依赖的 `gpucc_sm8750`，其余由 systemd/udev 加载。
10. **面板保电是 s2idle 的前提**。`panel-novatek-nt36536` 的 `keep_panel_on=1` 持久模块不能丢；`flash/arch/overlay/etc/modprobe.d/tb522fu-panel-retained.conf` 会写入 `options panel_novatek_nt36536 keep_panel_on=1`，换面板模块后也要保留该参数；撤回或换面板模块后，真实挂起会黑屏/掉 PPS。不要在用户会话活跃时热卸显示链或音频模块。
11. **Wi-Fi / 蓝牙固件路径**。`y900/loom10` 的 ath12k `peach hw2.0` entry 用 `.dir = "PEACH/hw2.0"` 且 `.board_api1_only = true`，固件放 `ath12k/PEACH/hw2.0/`（不是 `WCN7850/hw2.0` 或 `WCN7861/hw2.0`）：`amss.bin`、`m3.bin`、`aux_ucode.bin`、`tmel.bin`、`regdb.bin`、`qdss_trace_config.bin`（由 `qdss_trace_config_v2.cfg` 改名）和 `board.bin`。驱动只读 `board.bin`；dmesg 报错里出现的 `board-2.bin` 只是 `core.c` 的报错字符串，不用找。`board.bin` 是 `bdwlan.elf` 的 `.data` LOAD 段（文件偏移 0x400，长度 0x1e2d0 = 123600 B），不是 ELF 本身，也不是 `bdwlan.bin`；`make-firmware-overlay.sh` 会自动抽出。蓝牙 `btqca`/`hci_qca` 会给 DTS 的 `firmware-name` 加 `qca/` 前缀，所以需要 `qca/brhbtfw20.tlv`、`qca/lenovo/tb522fu/brhbtnv20.bin`、`qca/brhperifw20.tlv`、`qca/brhperinv20.bin`、`qca/tmel_peach_20.elf`；原厂地址写 `/etc/modprobe.d/90-tb522fu-bluetooth.conf`（0600）可让 `hci_qca` 单次 setup；DMS 启动前 `~/.local/libexec/y900-wait-bluez` 等待 org.bluez（最多 30 s）。
12. **DroidLoom 渲染后端**。不要设置 `debug.renderengine.backend=skiavkthreaded`；在 Turnip 上会导致 `GaneshVkRenderEngine` 析构崩溃、framework 反复重启。保持默认 SkiaGL。
13. **DroidLoom 内存/进程策略（8+128/12+256 等注意）**。`droidloomd.service` 不设 `MemoryMax/MemoryHigh`；宿主压力用 `droidloom-memory-pressure.service` 调 `am kill-all`；脚本阈值按 `MemTotal` 自动缩放（16GB 参考值约 1536/1024/512MB，12GB 相应降低），也可用 `DROIDLOOM_MP_*` 覆盖；THP 由 `tb522fu-thp-madvise.service` 持久设为 `madvise`。ZRAM 与 `vm.min_free_kbytes` 由 `y900-zram-setup` 按内存计算（ZRAM 50%，上限 8GiB，下限 1GiB；不再固定 4G/64MB）。
14. **音频边界**。日用六路硬件上限 1023，monitor 超时/异常回 767 并 ramp；不要裸写 1023 或提高增益绕过 Awinic 监测。DAP（`y900-dolby.service`）与 StockDAX/Studio2 只保留一个音频路由；当前参考机 DAP 启用、StockDAX 保留回退，切换前停流并备份 `~/.local/state/y900-stockdax/`，DAP 回退见 `audio/dolby-dap/README.md`。
15. **配置模板占位符**。`configs/y900/` 中 `/home/USER`、蓝牙 MAC（`XX_XX_XX_XX_XX_XX`）必须替换；`dms/plugin_settings.json` 不含个人设备 ID/局域网主机；逐机 ICC/3D LUT/Gaze 包/原厂固件不公开分发。
16. **AON 注视不息屏**。模块按需上电，daemon 仅在解锁+亮屏时打开 `/dev/tb522fu-aon-cam`；停止/锁屏/关屏会下电。`lenovo-extras-ctl attention status` 可查状态；后台模块常驻约 20 KB 但不持电。
17. **SPlayer/WPS 等应用已知坑**。WPS 崩溃与 `lastSkin=2018white_dark`/`kconfigcenter` 缓存有关，清理 `~/.config/Kingsoft/Office.conf` 里的皮肤键及配置中心缓存（参考机备份 `~/.local/state/wps-fix-20261220/`）；SPlayer-Next 是 ARM64 包，首次启动依赖 Dux 重启后可见。
18. **128G f2fs 方案不要用**。那是 f2fs-tools 的 WIP partial-shrink；本路径直接把整个 userdata 给 ext4。
19. **私有材料不外传**。厂商固件、原厂 ACF/XML、UBL 第三方镜像、个人数据不进公开仓库；需要时从自己的设备或原厂全量包提取并核对 SHA-256。
20. **SKU 排查（8+128 / 12+256 卡顿）**：先看 `free -h`、`zramctl`、`sysctl vm.min_free_kbytes vm.swappiness vm.page-cluster`、`systemctl status zram-swap.service droidloom-memory-pressure.service`、`df -hT /` 与 `/proc/pressure/memory`；确认已装自适应 zram/memory-pressure（2.8/2.10）、rootfs 已扩满、未使用 16+512 的固定阈值。

## 5. 本机文件与这次推入 repo 的内容

已推入 `KIDult2226/y900-porting`（本仓库 `main`）：

- `flash/arch/overlay/`：首启 rootfs 配置（fstab、hostname、modules-load/modprobe、UCM/音频拓扑、systemd wants；含 `tb522fu_sd` 自动加载与 `keep_panel_on=1`）。
- `flash/arch/make-firmware-overlay.sh`、`make-rootfs.sh`、`make-bootimg.sh`、`make-root-id.sh`。
- `flash/arch/firmware-manifest.tsv`：107 个固件目标路径、大小、SHA-256 与来源（20 个 `cdsp*` 为公开 `firmware/npu/`，`aw88461_acf.bin` 为公开 `audio/firmware/`，其余来自自有转储）。
- `flash/arch/board/`：`self-update.sh`（板端 release 自更新、companion 安装/回退）与 zram 模板；旧 `prepare-boot-loom10.sh`/`select-kernel.loom*` 因绑定个人路径/用户名与缺失脚本已移除。
- `configs/y900/`：niri、DMS、EasyEffects、ambient daemon、systemd/udev/modprobe、greetd niri 模板（已脱敏）。
- `audio/dolby-dap/`：原厂 Dolby DAP2 精确复刻的 LADSPA bridge、Bionic helper 启动器、systemd 用户服务/profile 切换（私有 runtime 不随仓库分发）。
- `audio/loom10-stock/`：StockDAX 用户态源码、profile 打包/部署/回滚脚本（私有输入经 `Y900_AUDIO_PRIVATE` 传入；当前保留为 DAP 回退）。
- 文档：`README.md`、`docs/Y900.md`、`docs/UNIVERSAL.md`、`docs/REPRODUCE.md`、`docs/REPOS.md`、`docs/BUILD.md`、`docs/RELEASES.md` 等。

最新合适内核 release 由 [Releases](https://github.com/KIDult2226/linux/releases) 按资产发现（见 2.10；portable `boot_b`、Image/modules/DTB、userspace tar（含自适应 zram/memory-pressure 与手写笔/ath12k 模板）和 `SHA256SUMS`）；板端自更新见 2.10。旧 `arch-kit-*` 非通用 root-id `boot_b` release 已清理废弃，不再使用。

留在本机、未上传的文件：原厂全量包 `TB522_ZUXOS_2.0.15.026_Tool.7z`（13 GB）、UBL 包（第三方）、`y900-fw.tar` 与其余 vendor 固件（公开仓库已直接提供音频固件/驱动输入与 CDSP 20 文件）、`arch.img`/`arch-rootfs.tar.gz`（含固件）、Gaze/SPlayer/WPS 等本地包、原厂 DAX/IR/3D LUT 数据。复现时按脚本从自己的设备或官方包生成。

## 6. 过程时间线

- 2026-12-09～12：调研公开方案（`tb522fu-debian`、`TB522FU-UEFI`、`y900-linux`）；决定以 UBL + Arch 直接启动。
- 2026-12-13：9008 EDL 备份；UBL 解锁；Magisk 取 root；提取固件；做 32 GiB Arch rootfs；首启登录并扩到 448 GiB。
- 2026-12-14～17：自建 `KIDult2226/linux` loom 系列（loom1→loom10）：面板/触控/MSM A8xx/GPUCC/SMMU/音频/相机/SSC/USB/电源补丁；NPU CDSP；ZRAM/MGLRU/UCLAMP/Rust binder freezer；桌面栈 fork；DroidLoom 平板身份；Gaze 锁屏与 HWKM。
- 2026-12-18：子仓库上游 rebase、双架构 Actions 构建、release 发布；`[y900]` pacman 源与 AUR 配方；键盘 RGB、AW22127 灯环、手电筒、SD overlay、DroidLoom 回归与内存压力策略。
- 2026-12-19～20：1023 音频上限、Awinic monitor 电池档修复、StockDAX landscape、全桌面 SDR 3D LUT、Gaze/双击唤醒/锁屏旋转、蓝牙/DMS 启动顺序、STAX 连接与 AutoEq、SPlayer-Next 与拼音排序、Dux 提交同步、WPS 修复、EAS 容量权重 + PPD。
- 2026-12-21～22：CP293–301（GPUCC 提前、蓝牙单次初始化、DroidLoom 标题栏/HDR、UnifiedPush、s2idle 长稳、原厂 AON 注视不息屏与插件接入）；仓库整理为两条线、统一 `main`、脱敏配置模板 `configs/y900/`、root-id 可重建 initramfs。
- 2026-12-23～24：相机合并与 release；ath12k WoWLAN/s2idle 修复；手写笔物理分辨率 + CPS8601/OCH1909 原生驱动/UPower；Release-first 板端自更新；移除 16+512 硬编码（portable root-id、动态 GPT/userdata、自适应 ZRAM/memory-pressure，覆盖 8+128/12+256/16+512 等 SKU），支持 12+256。

原始实机记录（按 CP 编号的完整日志、启动 ID、功耗/音频/相机/电源证据）保存在作者本机：`/home/kidult226/Y900/private/build/tb522fu-loom7/CHECKPOINT.md`、`/home/kidult226/Y900/progress.md`、`/home/kidult226/Y900/硬件能力矩阵.md`。本仓库只保留结论、复现步骤和当前状态。

## 7. 链接汇总

- 本 hub：<https://github.com/KIDult2226/y900-porting>
- Y900 线：[docs/Y900.md](Y900.md) · Universal 线：[docs/UNIVERSAL.md](UNIVERSAL.md) · 配置模板：[configs/y900/README.md](../configs/y900/README.md)
- 内核：<https://github.com/KIDult2226/linux>（`y900/loom10`，当前 `e2539e91c`）· 最新合适发布（portable，含 `boot_b`/userspace）：<https://github.com/KIDult2226/linux/releases> · 刷机套件发布：<https://github.com/KIDult2226/y900-porting/releases>
- 桌面构建/仓库：<https://github.com/KIDult2226/desktop-env-forks> · 最新发布（pacman 源）：<https://github.com/KIDult2226/desktop-env-forks/releases/latest>
- 桌面组件：<https://github.com/KIDult2226/niri>、<https://github.com/KIDult2226/DankMaterialShell>、<https://github.com/KIDult2226/dux-files>、<https://github.com/KIDult2226/dux-qml-common>、<https://github.com/KIDult2226/dux-qt-runtime>、<https://github.com/KIDult2226/dux-zones>、<https://github.com/KIDult2226/dux-virtualkeyboard>、<https://github.com/KIDult2226/dux-transfer-shelf>、<https://github.com/KIDult2226/dms-wifi-qr-scanner>、<https://github.com/KIDult2226/dux-lenovo-extras>、<https://github.com/KIDult2226/Network-Indicator>、<https://github.com/KIDult2226/quickshell>、<https://github.com/KIDult2226/smithay>
- 应用：<https://github.com/KIDult2226/droidloom>、<https://github.com/KIDult2226/mark-shot>、<https://github.com/KIDult2226/PiliPlus>、<https://github.com/KIDult2226/media-kit>、<https://github.com/KIDult2226/mpv-dux-y900>
- 依赖上游：<https://github.com/denialwm/phonewave>、<https://github.com/denialwm/droidloom>、<https://github.com/duxlabs-dev/dux-greeter>
- 上游参考与致谢（只用于来源说明，复现不需要克隆或编译它们）：<https://github.com/yeyebbc/tb522fu-debian>、<https://github.com/oxygen-pure/TB522FU-UEFI>、<https://github.com/arkylin/y900-linux>、<https://xdaforums.com/t/tb522fu-lenovo-legion-y900-13-2026-bootloader-unlock-root-guide.4799717/>、<https://www.coolapk.com/feed/74842401>
