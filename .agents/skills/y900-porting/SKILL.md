---
name: y900-porting
description: Start or resume a Lenovo Y900 (TB522FU / SM8750) Linux port from the current host, either upgrading an existing Arch installation from releases or porting from stock Android. Covers board preflight, release/asset verification, rootfs/boot_b safety, SKU portability, desktop/config deployment, verification, rollback and evidence handoff.
compatibility: Designed for Claude Code, omp, Codex and similar coding harnesses
metadata:
  author: KIDult2226/y900-porting
  version: "1.0"
  domain: y900-linux-porting
  hardware: Lenovo Y900 13 (TB522FU, SM8750)
---

# Y900 / TB522FU 移植交接技能

这是 `KIDult2226/y900-porting` 的 harness 入口。目标：**从当前主机开始，以可验证的方式让一台 Y900 进入或更新到 Arch Linux ARM64 + Y900 定制栈**；不要求编译内核或桌面应用。先读本页，再按需打开 `docs/REPRODUCE.md`、`docs/BUILD.md`、`docs/Y900.md`、`docs/HARDWARE-MATRIX.md`。

## 0. 先分清主机与目标板

- **主机**：运行当前 harness 的机器（参考机为 Linux/x86_64，也可为 Windows/WSL2/macOS 配合 Linux 容器）。主机负责下载、校验、生成 rootfs/固件 overlay（可选）、执行 9008/fastboot 命令、保存证据。**不要在普通主机上执行板端写分区/重启命令。**
- **目标板**：Y900 平板，必须满足 `/etc/tb522fu/board` 内容为 `lenovo-tb522fu`，且已运行目标发行版时才可执行板端 `self-update.sh` 的写入模式。
- **Y900 绝不编译（铁律）**：平板只用来接收 release 包/预编译镜像、安装预编译 `.pkg.tar.*`、运行测试和抓 log。严禁在 Y900 上运行 `makepkg`、内核/模块编译、`yay`/`cargo`/`cmake` 构建或启动 GitHub self-hosted runner 编译任务。编译首选 GitHub-hosted Actions（`ubuntu-latest`/`ubuntu-24.04`/`ubuntu-24.04-arm`），次选本机工作站编小进程后推给平板测试；发 release 时带 `changelog` 触发 GitHub-hosted release 编译 Action。**若内核/其他修复需要构建而 GitHub-hosted 无法编译或不可用**，在本机工作站编译，编译与完整性校验通过后直接从主机发布完整 GitHub release（资产契约同 `loom10-build.yml`，含 portable `boot_b`/安全 userspace/`self-update.sh`/`SHA256SUMS` 和 changelog；可用 `flash/arch/board/publish-host-kernel-release.sh`），板端仍只通过 `self-update.sh` 更新。
- **板端安装测试必须走发行 / pacman 分发（永久纪律）**：在 Y900 上做任何软件更新/安装/验收测试，必须通过 pacman 源（`[y900]`、`[y900-local]` 经 `sync_release_repo.py` 同步 release 包后 `pacman -S`）或对 release 的 `.pkg.tar.zst` 执行 `pacman -U`（内核走 release 的 `self-update.sh` 分发路径）。严禁用 `scp`/`rsync` 直接覆盖 `/usr`、`/etc`、`/boot` 下的二进制/`.so`/QML/service 来冒充安装验证——那会绕过 pacman 依赖、`.install`、hook 与文件归属，测不出打包/部署 Action 的隐含问题。**顺序固定：release/pacman 安装测试 → 测试通过后删除本次测试产生的备份/回滚目录与临时文件（未通过前不删） → 若通过再 commit 推送到远端**。尚未推 `main` 的候选包用临时候选分支触发 GitHub-hosted 构建（`.pkg.tar.zst` 或 `prerelease=true` 候选 release）给 Y900 pacman 安装验证。
- 先核对当前上下文：`uname -m`、`ssh`/串口/9008/fastboot 可达性、目标设备的启动槽与板型；不要把 SSH 主机或 x86 主机误认为平板。
- 板端操作必须由板端联网会话或以 root 身份执行；如果只在主机侧，不要声称设备已经更新、刷入或重启。

## 1. 选择路线（决策树）

1. **平板已有 Arch Linux，想更新内核/服务/用户态** → [路线 A](#2-路线-a已有-arch-板端自更新)。
2. **平板还是原厂 Android，或准备从零安装** → [路线 B](#3-路线-b从原厂-android-从零移植)。
3. **只想补 IRIS/相机/AON/NPU companion，不改内核** → 路线 A 的 `--companions-only`，要求运行内核与目标 release 匹配。
4. **只想给别的 Linux 机器装通用桌面包** → 不要套用本流程；看 `docs/UNIVERSAL.md`。

## 2. 路线 A：已有 Arch 板端自更新

### 2.1 预检

在板端（联网、root）或用户指定会话：

```bash
set -e
[ "$(uname -m)" = aarch64 ]
[ "$(cat /etc/tb522fu/board)" = lenovo-tb522fu ]
cat /etc/tb522fu/board /etc/y900-arch-root 2>/dev/null || true
findmnt -nro SOURCE /
ls -l /dev/disk/by-partlabel/boot_b
systemctl is-active NetworkManager sshd 2>/dev/null || true
```

先克隆/更新本仓库（路径任意，以下用 `$Y900_PORTING`）：

```bash
Y900_PORTING=/tmp/y900-porting
rm -rf "$Y900_PORTING"
git clone https://github.com/KIDult2226/y900-porting.git "$Y900_PORTING"
cd "$Y900_PORTING"
```

### 2.2 先预览 release（绝不写死日期 tag）

```bash
sudo bash flash/arch/board/self-update.sh --plan
```

脚本通过 GitHub Release API 选择**最新非草稿且资产完整**的 `KIDult2226/linux` release；它要求同时包含：

- `Image`、`modules.tar.gz`、`sm8750-lenovo-y900-acm.dtb`、`SHA256SUMS`
- `boot_b-*.img`（portable 96 MiB `boot_b`）
- `y900-*userspace-*.tar.gz`
- companion：`activate`、`activate.template`、`install-npu-bundle.sh`、`cdsp-session.sh`、`fw.sha256`、`tb522fu-cdsp-enable.ko/.note`、`activate-iris.sh`、`tb522fu-iris-loom10.service`、`tb522fu-camera-loom10.service`、`tb522fu-aon-cam.service`、`70-tb522fu-aon-cam.rules`、`tb522fu-gaze-awake`、`y900-pm3-read-pon`、`y900-pm3-pon.service` 中的实际资产名（以 `--plan` 输出为准）。

不要用 `releases/latest` 猜测：最新 release 可能是只有内核的修复版。需要复现或固定版本时：

```bash
sudo RELEASE_TAG=<release-tag> bash flash/arch/board/self-update.sh --plan
# REPO=<owner/repo> 可覆盖仓库；传入不存在的 tag 必须明确失败，不得回退到别的 tag
```

### 2.3 执行并看守失败门

确认 `--plan` 输出正确后，任选其一：

```bash
# 推荐：先完成，人工确认输出后再重启
sudo bash flash/arch/board/self-update.sh
sudo reboot

# 或验证通过后自动重启（重启后需用户在平板解锁/登录）
sudo bash flash/arch/board/self-update.sh --reboot
```

脚本依次：下载全部 core+companion 资产并校验 `SHA256SUMS` → 备份当前 `boot_b.old.img`、`Image.old`、DTB、旧模块、userspace、companions 到 `/var/lib/tb522fu/self-update-<tag>/` → 从 `modules.tar.gz` 识别内核 release 并安装模块/DTB/Image → 安装 userspace 模板 → 生成并校验 `/var/lib/tb522fu/npu-<tag>/` 与 `activate.<tag>` → 安装 IRIS/相机/AON/PM3 helper、服务、udev 规则 → 写 `boot_b` 并回读 SHA-256 → 打印 `SELF-UPDATE STAGED AND VERIFIED`。

**必须看到 `SELF-UPDATE STAGED AND VERIFIED` 才允许重启。** 如果脚本在写 `boot_b` 之前失败，不要手动重启，保留 `$BK` 和日志；如果读回不一致，脚本会尝试恢复 `boot_b.old.img`，不要反复覆盖 `boot_b`。脚本对 root 解包使用 `tar --no-same-owner --no-overwrite-dir -xzf ... -C /`；不得用裸 `tar -xzf ... -C /` 解包含目录条目或普通用户属主的归档，否则会覆盖 `/`、`/usr`、`/etc` 的属主/权限。发行 userspace tar 必须由 `flash/arch/board/make-userspace-release.sh` 生成（仅普通文件、0:0 属主、无目录条目）。

### 2.4 只补 companion（已有匹配内核）

当 `uname -r` 已等于目标 release 的内核 release，但缺少 NPU/IRIS/相机/AON/PM3 helper 时：

```bash
sudo bash flash/arch/board/self-update.sh --companions-only
# 或固定匹配的 release：
sudo RELEASE_TAG=<matching-release-tag> bash flash/arch/board/self-update.sh --companions-only
```

若 release 的 `modules.tar.gz` 内核 release 与 `uname -r` 不同，脚本会拒绝；此时应执行完整自更新，不要强行安装不匹配的 NPU bundle。

### 2.5 重启后验收

```bash
uname -a
cat /etc/tb522fu/board /etc/y900-arch-root 2>/dev/null || true
ls /usr/lib/modules/$(uname -r)/extra/
modinfo tb522fu_pen_charger | grep -E 'alias|parm|vermagic'
cat /sys/module/tb522fu_pen_charger/parameters/* 2>/dev/null || true
cat /sys/class/power_supply/tb522fu_stylus/{present,capacity,status,model_name} 2>/dev/null || true
pen-charge-status 2>/dev/null || true
grep -A16 NVTCapacitivePen /proc/bus/input/devices || true   # ABS_X/Y ≈140, TILT=57
ls -l /dev/tb522fu-aon-cam 2>/dev/null || true
ls /dev/video* 2>/dev/null | head
systemctl status tb522fu-camera-loom10.service tb522fu-iris-loom10.service tb522fu-aon-cam.service --no-pager
ls -l /var/lib/tb522fu/npu-*/cdsp-session.sh /usr/local/libexec/y900-npu/activate.*
/usr/local/libexec/y900-npu/activate.$(uname -r | sed 's/.*-tb522fu-//') verify 2>/dev/null || true
zramctl; free -h; sysctl vm.min_free_kbytes vm.swappiness vm.page-cluster
df -hT /
systemctl --failed --no-legend
dmesg | grep -iE 'tb522fu|pen_charger|cps8601|och1909|ath12k|iris|camera' | tail -80
```

SKU 重点（8+128、12+256、16+512 一律按本机值）：

- `df -hT /` 应匹配本机实际 `userdata` 容量；根卷 `LABEL=arch`，`/etc/y900-arch-root` 含 `board=lenovo-tb522fu`、`root=arch`。
- `zramctl`、`vm.min_free_kbytes`、`droidloom-memory-pressure` 阈值应随 `MemTotal` 缩放；不要使用 16GB 固定值。
- 默认 portable `boot_b` 不需要先计算本机 PARTUUID/root-id；只有维护者显式做严格绑定构建时才使用 `Y900_ROOT_ID_FILE`。

### 2.6 回退

```bash
TAG=<release-tag-from-plan-or-INSTALLED>
BK=/var/lib/tb522fu/self-update-$TAG
ls -l "$BK"; cat "$BK/INSTALLED" 2>/dev/null || true
# 只恢复 boot_b；不要写 boot_a/vbmeta/其它分区
sudo dd if="$BK/boot_b.old.img" of=/dev/disk/by-partlabel/boot_b bs=4M oflag=direct conv=fsync status=none
sudo dd if=/dev/disk/by-partlabel/boot_b bs=4M iflag=direct status=none | sha256sum
sudo reboot
```

如果 companion/NPU 也要回退，按 `$BK/companions-old.tar.gz` 恢复并 `systemctl daemon-reload`；内核模块/DTB/Image 备份在 `$BK/modules-old.tar.gz`、`Image.old`、`sm8750-lenovo-y900-acm.dtb.old`。不要用已移除的旧 `select-kernel` 或 `prepare-boot-loom10.sh`。

## 3. 路线 B：从原厂 Android 从零移植

完整命令在 **[`docs/REPRODUCE.md`](../../../docs/REPRODUCE.md)** 2.1–2.10；下面是 harness 的执行顺序与门禁，不能跳过备份/校验：

1. **前置条件**：Y900（TB522FU）当前槽 `_b`、原厂 Android 2.5.10.076；电量 >60%；USB 数据线；主机有 EDL/fastboot/解压/镜像工具。解锁会清空 Android 数据且**无公开回锁路径**；不要尝试 `fastboot flashing lock`。
2. **9008 备份**：进 EDL，按 `docs/REPRODUCE.md` 2.1 备份 LUN4（boot/a/b/init_boot/vbmeta/pvmfw）和 LUN0 GPT。记录每个分区 SHA-256；把备份目录当只读证据保存。
3. **UBL 解锁**：按 2.2，只使用当前 `_b` 槽的原厂备份与第三方 UBL 文件；写回后逐项回读核对。不要把 2.0.15.026 的 `gpt_main4` 当本机 2.5.10.076 GPT。
4. **从自己的设备取固件**：按 2.3 可选 Magisk root 抓 vendor 固件，或从原厂全量包提取。固件属于私有材料，**不提交到公开仓库**；目标清单见 `flash/arch/firmware-manifest.tsv`（87 个文件、大小与 SHA-256）。
5. **生成本机 rootfs（不编译）**：
   ```bash
   cd "$Y900_PORTING"
   ./flash/arch/make-firmware-overlay.sh <vendor-dir> /tmp/y900-fw-overlay
   ./flash/arch/make-rootfs.sh \
     <ArchLinuxARM-aarch64-latest.tar.gz> ./flash/arch/overlay \
     /tmp/y900-fw-overlay /tmp/arch.img 32G
   ```
   预期：`firmware manifest verified: 87 files`；rootfs `LABEL=arch`、`/etc/y900-arch-root` 含 board/root 标记。rootfs 初始 32 GiB，首启后 `resize2fs` 扩满 userdata；root 初始口令 `arch`，首次登录立即改。
6. **解析本机 GPT 并写入**：用 `flash/arch/gpt-part-info.py` 从**本机** LUN0 GPT 取 `userdata` 的 4K 起始扇区/大小，从 LUN4 取 `boot_b`；严禁照抄 16+512 的 LBA/448GiB。写 `boot_b` 与 `userdata` 前后都做回读 SHA-256；只操作 B 槽与 userdata，不动 `boot_a`/其它分区。
7. **取 release `boot_b`（优先）**：在板端或主机用 `self-update.sh --plan` 找到最新合适 release 的 `boot_b-*.img` 与 `SHA256SUMS`；严格校验 SHA-256。需要自行拼装时才用 `flash/arch/make-bootimg.sh`（从原厂 `boot_b` 备份保留 AVB 元数据与空 ramdisk）。
8. **首启**：串口 `115200 8N1`（参考机 `/dev/ttyACM0` / `1d6b:0104`），登录 `root`，确认 `uname -r` 为目标内核、`PARTNAME=userdata` 动态发现、`resize2fs` 扩满；不要把串口未出现当成可跳过校验的理由。
9. **联网与桌面栈**：按 `docs/REPRODUCE.md` 2.8 配置 `[y900]`（公共 `desktop-env-forks` Release 源）并安装 7 个桌面栈包；`[y900-local]` 只有本机已有 `/srv/y900-local-repo` 时才配置，**全新公共安装不要伪造或强制加入本地源**。网络/账号/代理信息必须由用户填写，不写进仓库。
10. **Y900 专用模块/服务**：首启后执行 `sudo bash flash/arch/board/self-update.sh --companions-only`（或完整自更新）以安装 NPU bundle、IRIS/相机/AON/PM3 helper 与服务；若设备原本已是最新内核也可直接完整自更新。随后按 2.8 安装 `dux-lenovo-extras`、插件与 `configs/y900/` 模板；替换 `/home/USER`、蓝牙 MAC `XX:XX:XX:XX:XX:XX` 等占位符。链接/验证命令见 `configs/y900/README.md` 与 `REPRODUCE.md` 2.8–2.9。
11. **验收**：按 `REPRODUCE.md` 2.9.5/2.10 执行内核、模块、服务、zram、UPower、手写笔、网络、相机、桌面、`niri validate`、`systemctl --failed` 检查；保存证据和实际版本。

**公开仓库无法保证的边界**：原厂固件（87 文件）、全量包、UBL 镜像、DAX/音频私有 XML、Gaze/PAM 包、SSC `tb522fu-hexagonrpcd` 与传感器配置、部分参考机 helper 二进制不公开分发；需要用户自己的转储/私有输入或另行构建。公开 release 可完成内核/组件/桌面与大部分硬件启用，但 AON 私有注视验收、逐机 ICC/3D LUT 等不能仅靠本仓库完成。

## 4. 不可违反的移植约束

- **SKU 通用**：8+128 / 12+256 / 16+512 共享 release；动态处理 RAM/存储，不写死 `sda16`、LBA、PARTUUID、441 GiB、ZRAM 4G、`vm.min_free_kbytes=64MB` 或 16GB memory-pressure 阈值。
- **版本通用**：文档与脚本不得把 release 日期 tag 或 userspace 文件名写死为当前值；先 `--plan`，需要固定才传 `RELEASE_TAG`。资产校验失败/缺资产即停止。
- **只碰可控分区**：解锁 BL 后仅写本机 GPT 解析出的 `boot_b` 与 `userdata`；不要写 `boot_a`/`vbmeta`/分区表，除非严格按解锁/恢复教程并有备份。保留备份与 `SHA256SUMS`。
- **先备份再写，先校验再重启**：`boot_b` 写后必须回读 SHA-256；失败从 `boot_b.old.img` 恢复；不要反复覆盖损坏的启动分区。
- **内核更新必须带 companion**：NPU bundle（`install-npu-bundle.sh`）、IRIS、相机、AON、PM3 helper 与内核同 release；不要只替换 `Image`/`boot_b` 而留下旧服务或旧 NPU bundle。
- **配置模板脱敏**：`/home/USER`、蓝牙 MAC、设备 ID、局域网主机、原厂密钥/固件、逐机 LUT 不提交；不要复制个人 `~/.config` 到公开仓库。
- **不自动发布/不触发 CI**：普通修改不 `workflow_dispatch`、不 `git push --force`、不创建/删除 release，除非用户明确要求。打包规范与私有源见 `docs/PACKAGING-STANDARD.md` / `y900-local-pkgs`。
- **不伪造板端结果**：没有板端会话/网络/设备时只能报告阻塞和已完成的静态/主机验证，不能写“已重启/已实机通过”。

## 5. 仓库边界与维护

- `KIDult2226/y900-porting`（本仓库）：教程、模板、`flash/arch/` rootfs/固件/boot_b/自更新脚本、硬件矩阵、发布索引。
- `KIDult2226/linux`：内核/DTB/模块与 release companion；`y900/loom10` 分支（默认分支）；正式 release 用 GitHub-hosted `loom10-build.yml`（`workflow_dispatch` 传 `release_tag` 和 `changelog`）编译发布；小步测试可在本机交叉编译 `y900/build-kernel.sh` 后推板验证。
- `KIDult2226/y900-local-pkgs`（私有）：本地应用/服务 Arch 包、`inventory.json`、`packages/`；新落地包按 `docs/PACKAGING-STANDARD.md` 和 `y900-local-pkgs/STANDARD.md` 走 **GitHub-hosted** `build-local.yml`（`runs-on: ubuntu-24.04-arm` 原生 ALARM 容器（无 QEMU），绝不在 Y900 编译），不在临时目录造包；板端升级若遇旧手工文件 `exists in filesystem`，用 release 里的 `safe_pacman_install.py` 只对 `pacman -Qqo` 验证无归属的精确路径追加 `--overwrite`，禁止 `--overwrite '*'`。
- `KIDult2226/desktop-env-forks`：公共 `[y900]` 桌面栈 Release 包；通用软件修改放各自 fork/上游仓库，不混入 Y900 固件/板端服务。
- 脚本/文档改动后至少做：`bash -n flash/arch/**/*.sh`、`python3 -m py_compile flash/arch/gpt-part-info.py`、`git diff --check`；涉及 release 解析时运行 `self-update.sh --plan` 和固定 tag/缺失 tag 边界测试；涉及 rootfs/bootimg 时用临时目录做合成/实际备份回读测试，不触碰真实平板。
- 每次修改同步检查 `README.md`、`docs/REPRODUCE.md`、`docs/BUILD.md`、`docs/BOARD-SELF-UPDATE-REQUEST.md` 与本 skill，避免再次出现“文档写死旧 tag / 旧脚本 / 旧 root-id”的矛盾。

## 6. 交回报告（给下一个 harness/用户）

按以下字段交付即可继续接单，不要省略未执行项：

```text
目标: Y900 TB522FU / 主机 or 板端 / 日期
路线: A 自更新 | A companions-only | B 从零移植
设备/启动: board marker, uname -r, boot slot, userdata实际容量 (不要填个人敏感信息)
release/资产: 实际 tag (来自 --plan/INSTALLED), 校验结果
已执行命令/门禁: 备份路径, 写入的分区, 回读结果, 是否重启
验收: 内核/模块/服务/NPU/IRIS/相机/AON/手写笔/UPower/zram/内存/桌面/失败的units
阻塞: 主机/板端不可达, 缺私有材料, 未验项
回退: 备份位置与是否需要恢复
未完成/不得声称: 未实机验证项
```
