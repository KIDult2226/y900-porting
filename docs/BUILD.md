# 构建、内核更新与发布流程

## 1. 内核 + NPU 一起构建（强制）

内核源码在 [`KIDult2226/linux`](https://github.com/KIDult2226/linux) 分支 `y900/loom10`；`y900/build-kernel.sh` 是一键构建入口。

```bash
# GitHub Actions: Y900 loom10 kernel（push y900/loom10 或手动 workflow_dispatch）
# 产物 artifacts/:
#   Image Image.gz modules.tar.gz initramfs.cpio.gz
#   sm8750-lenovo-y900-acm.dtb Module.symvers System.map SHA256SUMS
#   tb522fu-cdsp-enable.ko tb522fu-cdsp-enable.note
#   cdsp-session.sh fw.sha256 activate activate.template install-npu-bundle.sh
```

`y900/build-kernel.sh` 关键步骤：

1. `y900/loom10.config` + 裁剪无关大驱动（nouveau/AMDGPU/I915/XE/Mellanox/IWLWIFI/HDA/Btrfs/XFS/USB media）+ `y900/droidloom.fragment` 校验。
2. 编译 `vmlinux` + `modules` + Y900 DTB。
3. `modules_install` 到 stage；额外编译两个外部模块并放入 `extra/`：
   - `y900/sd/tb522fu_sd.ko`
   - **`y900/npu/tb522fu-cdsp-enable.ko`**（每次内核构建自动重新编译，vermagic 与新内核一致）
4. `depmod`、生成 `modules.tar.gz`、内嵌 initramfs、打包 Image/DTB 和 NPU bundle 文件。
5. `SHA256SUMS` 校验产物。

**每次更新内核必须遵守**：不得跳过 NPU 模块/ bundle 的构建与安装。`prepare-boot-loom10.sh` 在写 `boot_b` 前强制调用 `install-npu-bundle.sh`，缺 NPU 文件会直接失败。

## 2. 板端部署与回退

在旧内核运行、用户桌面会话 active 时，把构建产物放到板端候选目录（例如 `/home/kidult226/.cache/y900-daily/android-linux/loom10/candidate/`），然后：

```bash
# 停止 DroidLoom，卸 SD 卡，确认 USB/电量/会话和 guard 通过
droidloomctl stop
sudo umount /run/media/kidult226/SDCard 2>/dev/null || true
sudo bash /path/to/prepare-boot-loom10.sh /path/to/candidate/Image
# 成功后会：
# - 校验旧 boot 与新镜像，生成 /var/lib/tb522fu/boot-loom10/{loom9.img,loom10.img}
# - 调用 install-npu-bundle.sh --release 7.4.0-rc7-tb522fu-loom10 --dir candidate
# - 安装 /var/lib/tb522fu/npu-loom10 与 /usr/local/libexec/y900-npu/activate.loom10
# - 更新 /usr/local/lib/y900-npu/INSTALLED.sha256 中 activate 条目
sudo /var/lib/tb522fu/boot-loom10/select-kernel loom10 install --desktop-boot \
  "$(cat /proc/sys/kernel/random/boot_id):$(loginctl show-seat seat0 -p ActiveSession --value)"
sudo systemctl reboot
```

`select-kernel` 会逐扇区回读校验 `boot_b` 与 `/var/lib/tb522fu/boot-loom10/loom10.img`。回退：

```bash
droidloomctl stop
sudo umount /run/media/kidult226/SDCard 2>/dev/null || true
sudo /var/lib/tb522fu/boot-loom10/select-kernel loom9 install --desktop-boot \
  "$(cat /proc/sys/kernel/random/boot_id):$(loginctl show-seat seat0 -p ActiveSession --value)"
sudo systemctl reboot
```

## 3. NPU 激活路径（内核更新后自动）

- `activate`：按 `uname -r` 后缀自动分发到 `/usr/local/libexec/y900-npu/activate.<tag>`（`7.4.0-rc7-tb522fu-loom10` → `activate.loom10`）。
- `install-npu-bundle.sh --release REL --dir DIR`：
  - 生成 `/var/lib/tb522fu/npu-<tag>/`：`tb522fu-cdsp-enable.ko`、`.note`、`cdsp-session.sh`、`kernel-release`、`fw.sha256`、`modules.sha256`（0600，目录 0700）。
  - 用 `activate.template` 写入 `EXPECT_KERNEL`、`BUNDLE`、模块 SHA-256 pin，生成 `activate.<tag>`。
  - 更新 `activate` 分发器与 `/usr/local/lib/y900-npu/INSTALLED.sha256`。
- `tb522fu-npu-ready@<user>.service` 在 user 登录时调用 `gate grant`，验证模块/固件/DT 后加载一次性模块并给 `/dev/fastrpc-cdsp` 加 ACL。
- 新内核构建后必须确认：`activate.<tag> verify` 通过、`tb522fu-npu-ready@kidult226` active、`/dev/fastrpc-cdsp` 660 root:root + ACL、`y900-npu run` 两轮 PASS。

## 4. 桌面栈 ARM64 包

- 栈清单/构建配方在 [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks)：`stacks/desktop.json`、`packages/*/PKGBUILD.in`、`.github/workflows/build-all.yml`（仅手动触发）。
- 目标包：`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard`、`quickshell-git`、`dux-qt-base-git`（依赖库）。
- 各子 repo release 应附当前可用 aarch64 包（插件/QML 类用 `.pkg.tar.zst`/tar.gz；库/源码类用源码或构建包并在 release 说明中注明用途）。
- 内核/面板/触控/音频/相机等硬件专属代码不进桌面包；只通过 linux 内核、DTB、板端 rootfs 与固件生效。

## 5. 发布规范

- 每个子仓库 release 至少包含一个当前可用产物 + `SHA256SUMS`（如果是一个仓库的 bundle，则附 bundle 清单）。
- 新 release 的 notes 链接本 hub 与具体分支/commit；README 顶部固定两栏：**通用（Universal）** 与 **Y900 / 8E（SM8750）专用**。
- 内核更新后同步更新本仓库 [RELEASES.md](RELEASES.md) 与对应子仓库 README 的 release 链接。
