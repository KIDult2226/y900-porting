# 构建、内核更新与发布流程

[返回 Hub](../README.md) · [Y900 线](Y900.md) · [Universal 线](UNIVERSAL.md)

## 1. 内核 + 模块一起构建（强制）

内核源码在 [`KIDult2226/linux`](https://github.com/KIDult2226/linux) 分支 `y900/loom10`
（2026-12-24 head `4a16c234f`，含相机、ath12k WoWLAN/resume 与原生手写笔分辨率/CPS8601 充电修复）；
`y900/build-kernel.sh` 是一键构建入口；板端联网自更新流程见 [BOARD-SELF-UPDATE.md](BOARD-SELF-UPDATE.md)。当前 fork 仓库的 GitHub Actions 被禁用，
推荐在本机/ARM64 构建机直接构建后上传 release：

```bash
# 本机完整构建（默认参考机 root fs 身份）
cd ~/Y900/private/work/consolidate/linux-loom10-update
OUT=/tmp/y900-kernel-release-$(date +%Y%m%d) bash y900/build-kernel.sh
# 自定义 rootfs 身份（先在本机用 flash/arch/make-root-id.sh 计算）
Y900_ROOT_ID_FILE=/tmp/y900-root-id OUT=/tmp/y900-kernel-release-$(date +%Y%m%d) \
  bash y900/build-kernel.sh
# 若以后 GitHub Actions 恢复，可 workflow_dispatch 输入 root_id=<64位hex>
```

`y900/build-kernel.sh` 关键步骤：

1. `y900/loom10.config` + 裁剪无关大驱动（nouveau/AMDGPU/I915/XE/Mellanox/IWLWIFI/HDA/Btrfs/XFS/USB media）+ `y900/droidloom.fragment` 校验。
2. 编译 `vmlinux` + `modules` + Y900 DTB（`sm8750-lenovo-y900-acm.dtb`）。
3. `modules_install` 到 stage；额外编译并放入 `extra/`：
   - `y900/sd/tb522fu_sd.ko`
   - `y900/npu/tb522fu-cdsp-enable.ko`
   - `y900/iris/tb522fu-iris-enable.ko`
   - `y900/gaze/tb522fu_gaze.ko`
   - **`y900/aon-cam/tb522fu_aon_cam.ko`**（每次内核构建自动重新编译）
   - 相机：`drivers/media/i2c/gt9772b.ko`、`sc820acs.ko` 与
     `y900/camera/rear-main/tb522fu_rear_capture.ko`（head `5d909632b` 起随主线构建）
4. `depmod`、生成 `modules.tar.gz`；打包 initramfs（`initramfs-early-gpucc.py` 在内建
   SMMU 依赖处提前加载 GPUCC，再 `mkinitramfs.py` 写入 `init`/`check-root`/`modules.tar.gz`；
   可用 `Y900_ROOT_ID_FILE=<文件路径>` 覆盖 `etc/y900-root-id` 绑定自己的根卷；文件内容为 `make-root-id.sh` 生成的 `PARTUUID ext4-UUID` sha256sum 行）。
5. 打包 `Image`/`Image.gz`/DTB/`SHA256SUMS` 与 NPU/IRIS/相机/AON service 及脚本。

**每次更新内核必须遵守**：不得跳过 NPU bundle、IRIS、Gaze、AON 模块的构建与安装。
模块 vermagic/DT/固件校验不过会导致 NPU 不激活、视频硬解失效、相机或注视不息屏不可用。

### 根卷身份（root-id）

`y900/check-root` 在首次挂载前离线检查 `/dev/sda16` 分区几何、ext4 身份与
`/etc/y900-root-id`。`etc/y900-root-id` 的格式是一行 `sha256sum`：

```bash
# 在主机上，用自己的 rootfs 镜像 + 平板 userdata 分区 PARTUUID 计算
./flash/arch/make-root-id.sh /tmp/arch.img "<PARTUUID>" > /tmp/y900-root-id
# 本地构建
Y900_ROOT_ID_FILE=/tmp/y900-root-id bash y900/build-kernel.sh
# GitHub Actions workflow_dispatch 输入 root_id=<64 位 hex 哈希>（workflow 自己生成 sha256sum 行文件）
```

板端 PARTUUID 可在已启动 Linux 的平板读取：
`sed -n 's/^PARTUUID=//p' /sys/class/block/sda16/uevent`；首次刷机要直接用最新内核时，
先在主机从 2.1 的 `gpt-lun0/gpt.primary.bin` 解析 userdata 分区条目（见
[REPRODUCE.md](REPRODUCE.md) 2.5），或先用旧 release `arch-kit-20261221` 的
`boot_b-y900-loom10-20261219-1023-gaze.img` 启动一次再升级（旧 initramfs 没有 root
检查，不要求这一步）；最新 `arch-kit-20261224` 的 `boot_b` 对应 `5d909632b`，只适用于
参考 rootfs 或按上面的 `Y900_ROOT_ID_FILE` 重建。

## 2. 板端部署与回退

参考机的 `flash/arch/board/prepare-boot-loom10.sh` 与 `select-kernel.loom9/loom10`
内置了作者机器的会话用户/电量/guard/服务检查，仅作参考；新安装按
[REPRODUCE.md](REPRODUCE.md) 2.10 的通用 `dd`/回读流程。

参考机更新流程（loom9→loom10）：

```bash
# 停 DroidLoom，卸 SD 卡，确认电量/会话/guard；artifact 目录含 Image 与 NPU 文件
sudo bash /path/to/prepare-boot-loom10.sh /path/to/artifacts/Image
sudo /var/lib/tb522fu/boot-loom10/select-kernel loom10 install --desktop-boot \
  "$(cat /proc/sys/kernel/random/boot_id):$(loginctl show-seat seat0 -p ActiveSession --value)"
sudo systemctl reboot
```

回退：用更新前备份的 `boot_b` 镜像写回 `/dev/disk/by-partlabel/boot_b`（回读 SHA-256）或
9008 恢复，重启；参考机保留 `/var/lib/tb522fu/boot-loom10/loom9.img` 与 `select-kernel`。

板端服务安装（每次内核更新后核对）：

```bash
# NPU bundle（同 release 的模块必须存在）
sudo install -d -m755 /usr/local/libexec/y900-npu /usr/local/lib/y900-npu
sudo bash /usr/local/libexec/y900-npu/install-npu-bundle.sh \
  --release 7.4.0-rc7-tb522fu-loom10 --dir /path/to/artifacts
# IRIS / 相机 / AON
sudo install -Dm755 artifacts/activate-iris.sh /usr/local/libexec/tb522fu-iris-activate
sudo install -Dm644 artifacts/tb522fu-iris-loom10.service /etc/systemd/system/
sudo install -Dm644 artifacts/tb522fu-camera-loom10.service /etc/systemd/system/
sudo install -Dm644 artifacts/tb522fu-aon-cam.service /etc/systemd/system/
sudo install -Dm644 artifacts/70-tb522fu-aon-cam.rules /etc/udev/rules.d/
sudo systemctl daemon-reload && sudo udevadm control --reload && sudo udevadm trigger
sudo systemctl enable --now tb522fu-camera-loom10.service tb522fu-iris-loom10.service tb522fu-aon-cam.service
```

板型门禁文件 `/etc/tb522fu/board` 内容为 `lenovo-tb522fu`（模板在 `configs/y900/system/`）。

## 3. 模块激活路径

- **NPU/CDSP**：`activate` 按 `uname -r` 后缀分发到 `activate.<tag>`；
  `install-npu-bundle.sh --release REL --dir DIR` 生成 `/var/lib/tb522fu/npu-<tag>/`
  （0600/0700）与 `activate.<tag>`，更新 `/usr/local/lib/y900-npu/INSTALLED.sha256`。
  登录时由 `tb522fu-npu-ready@<user>.service`（参考机 helper）验证模块/固件/DT 后加载
  一次性模块并给 `/dev/fastrpc-cdsp` 加 ACL。新内核后确认
  `/usr/local/libexec/y900-npu/activate.<tag> verify`、`tb522fu-npu-ready@<user>` active、
  `y900-npu run` 两轮 PASS。
- **IRIS**：`tb522fu-iris-loom10.service` 调 `/usr/local/libexec/tb522fu-iris-activate`
  （即 `activate-iris.sh`），加载 `qcom-iris`/`tb522fu-iris-enable` 并等待解码/编码节点。
- **相机**：`tb522fu-camera-loom10.service` 加载 `camcc/cambistmclkcc/i2c_qcom_cci/
  phy_qcom_mipi_csi2/v4l2-cci/sc820acs/ov02b10/qcom_camss` 并等待 CAMSS media 设备。
- **AON 注视不息屏**：`tb522fu-aon-cam.service` 启动时 modprobe 相机依赖与
  `tb522fu_aon_cam`；`/dev/tb522fu-aon-cam` 由 udev 设 `root:video 0660`；用户态
  `tb522fu-gaze-awake`（`dux-lenovo-extras`）按需打开设备并订阅 SSC `camera_gaze`。
  验证：`lenovo-extras-ctl attention apply 1 3`、`lenovo-extras-ctl attention status`。
- **Gaze**：内核 `y900/gaze/tb522fu_gaze.ko` 提供 HWKM 绑定；Gaze/PAM 包为参考机
  私有构建，不在公开 release。

## 4. 桌面栈 ARM64 包（线 B 通用 + Y900 打包）

- 栈清单/构建配方在 [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks)：
  `stacks/desktop.json`（当前 `main` `c03ab8e`）、`packages/*/PKGBUILD.in`、
  `.github/workflows/build-all.yml`（仅手动触发）、`aur/*`。
- 当前 pin：smithay `9d669a11`、niri `04c58655`、Dux Shell `433abc6a`、qml-common `bcbf973`、
  dux-files `4fd25ca`、dux-qt-runtime `9de2683`、upstream quickshell `9b0f339b`、
  dux-zones `8c16a42`、dux-virtualkeyboard `e09d36d`。
- 目标包：`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`、`dux-plugin-zones`、
  `dux-plugin-virtualkeyboard`、`dux-qt-runtime-git`、`quickshell-git`（旧 release 中
  dux-qt-base-git 与 dux-qt-runtime-git 为同一依赖提供）。
- `[y900]` 的 `releases/latest/download` 已更新为 `desktop-2026.12.23.1`（含 `y900.db`、`stack.json`、7 个 aarch64 包；与本地 `release-20261223` 一致）；`desktop-2026.12.19.3` 只作旧版留档。改 pin 后需用 `gh workflow run build-all.yml`（需自己 fork/权限，手动）或本地按 PKGBUILD 构建并发布；遵循“不触发 Actions 除非明确要求”。
- 内核/面板/触控/音频/相机等硬件专属代码不进桌面包；只通过 linux 内核、DTB、
  板端 rootfs 与固件生效。

## 5. 发布规范

- 每个子仓库 release 至少包含一个当前可用产物 + `SHA256SUMS`；release notes 链接本 hub 与具体分支/commit。
- README 顶部固定分列 **通用（Universal）** 与 **Y900 / 8E（SM8750）专用** 改动。
- 内核更新后同步更新本仓库 [RELEASES.md](RELEASES.md) 与对应子仓库 README 的 release 链接。
