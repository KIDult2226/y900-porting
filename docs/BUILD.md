# 构建、内核更新与发布流程

[返回 Hub](../README.md) · [Y900 线](Y900.md) · [Universal 线](UNIVERSAL.md) · **板端安装/更新统一见 [REPRODUCE.md](REPRODUCE.md) 2.5–2.10（Release 优先，不需编译）**

## 1. 内核 + 模块一起构建（强制）

内核源码在 [`KIDult2226/linux`](https://github.com/KIDult2226/linux) 分支 `y900/loom10`（**当前默认分支**；具体 head 随提交更新，不写死 commit）；`y900/build-kernel.sh` 是构建入口。**普通用户/板端更新不需要本文件，直接按 [REPRODUCE.md](REPRODUCE.md) 2.10 拉 release**。

**编译铁律**：内核只在 **GitHub-hosted Action**（首选发版）或**本机工作站交叉编译**（次选小步测试，或 GitHub 无法构建时的正式发布回退）构建，**绝不在 Y900 平板上编译**，也不使用 self-hosted runner。`linux` fork 的 GitHub Actions 已启用，`loom10-build.yml` 为仅 `workflow_dispatch` 的发版 workflow（普通 push 不触发构建）。

**GitHub 无法编译时（强制回退路径）**：充电修复或未来其他修复需要新内核而 GitHub-hosted workflow 不可用/无法编译时，在维护者工作站运行 `y900/build-kernel.sh` 交叉编译；编译通过与产物校验通过后，必须直接从主机发布完整 release 供板端 `self-update.sh` 更新。使用 `flash/arch/board/publish-host-kernel-release.sh`（会生成 portable `boot_b`、安全 `userspace` tar、`self-update.sh`，合并校验 `SHA256SUMS`、写 changelog 并上传完整资产，契约与 `loom10-build.yml` 相同）。不得把主机编译产物以手工覆盖方式塞给平板，也不得在 Y900 上编译。

```bash
# 首选：GitHub-hosted Action 发版编译（ubuntu-latest，带 changelog 发布完整 release）
gh workflow run loom10-build.yml -R KIDult2226/linux --ref y900/loom10 \
  -f release_tag=y900-loom10-$(date +%Y%m%d)-universal \
  -f changelog="- 内核更新说明 1\n- 内核更新说明 2"
# 可选严格 root-id：追加 -f root_id=<64位hex>（默认留空为 portable root-id，全 SKU 通用）
# 也可只编译不建 release：release_tag 留空，产物上传到 workflow artifact loom10-kernel。

# 本机工作站交叉编译（小步测试，或 GitHub-hosted 无法编译时的发布回退）
cd ~/Y900/private/work/consolidate/linux-loom10-update   # 或你自己的 KIDult2226/linux y900/loom10 clone
OUT="$PWD/artifacts" bash y900/build-kernel.sh
# 编译通过并校验产物后，直接打包并发布完整 GitHub release（板端只走 self-update.sh）：
bash ~/Y900/repos/y900-porting/flash/arch/board/publish-host-kernel-release.sh \
  --linux-repo "$PWD" --artifacts "$PWD/artifacts" \
  --release-tag "y900-loom10-$(date +%Y%m%d)-universal" \
  --changelog "- 内核/充电修复说明"
# 发布脚本会调用 flash/arch/make-bootimg.sh、make-userspace-release.sh 与 self-update.sh，
# 生成 portable boot_b、安全 userspace tar（无目录条目、0:0 属主）、self-update.sh，
# 合并校验 SHA256SUMS，写 changelog 并上传完整 release；可在测试时加 --dry-run 只打包不发布。
```

GitHub-hosted `loom10-build.yml` 在 `y900/build-kernel.sh` 之外还会自动调用 `y900-porting` 的 `make-bootimg.sh` 与 `make-userspace-release.sh`，生成 `boot_b-<tag>.img`、`y900-userspace-<tag>.tar.gz` 和 `self-update.sh`，把它们的哈希并入 `SHA256SUMS`（`sha256sum -c` 自检）后发布 release 并写入 changelog，因此 release 一定能被板端 `self-update.sh` 完整消费。主机回退脚本 `publish-host-kernel-release.sh` 使用同一资产契约；GitHub-hosted 能编译时仍优先使用 Action。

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
4. `depmod`、生成 `modules.tar.gz`；打包 initramfs（`initramfs-early-gpucc.py` 在内建 SMMU 依赖处提前加载 GPUCC，再 `mkinitramfs.py` 写入 `init`/`check-root`/`modules.tar.gz`）。默认写入 `portable` root-id（跳过 PARTUUID+ext4 UUID 绑定，但仍校验 `PARTNAME=userdata`、ext4 标签 `arch`、`/etc/y900-arch-root` 的 board/root 行与文件系统健康）；`Y900_PORTABLE_ROOT_ID=0` + `Y900_ROOT_ID_FILE=<文件路径>` 才写强制绑定行。
   - 音频：`y900/audio/private/sp-bank.bin`、`sp-re.bin` 已随公开仓库提交（Y900/TB522FU 专用），`build-kernel.sh` 默认 `Y900_AUDIO_INPUTS=$ROOT/y900/audio/private` 即可编译自定义 `snd-q6apm.ko`/`q6apm-dai.ko`（不再需要私有包）；运行时固件 `TB522FU-skt-tplg.bin`/`aw88461_acf.bin` 在 `y900-porting/audio/firmware/` 或公开 release `y900-device-support-20261226`。
5. 打包 `Image`/`Image.gz`/DTB/`SHA256SUMS` 与 NPU/IRIS/相机/AON service 及脚本。

**每次更新内核必须遵守**：不得跳过 NPU bundle、IRIS、Gaze、AON 模块的构建与安装。
模块 vermagic/DT/固件校验不过会导致 NPU 不激活、视频硬解失效、相机或注视不息屏不可用。

### 根卷身份（root-id / SKU 通用）

`y900/init` 启动时按 `/sys/class/block/*/uevent` 的 `PARTNAME=userdata` **动态发现根分区**，`y900/check-root` 不再写死 `sda16`、`PARTN=16`、起始扇区或 userdata 大小；它检查:
- 分区 `PARTNAME=userdata`、block 设备存在、未挂载、无 holders、有 PARTUUID；
- ext4 魔数、卷标 `arch`、`/etc/y900-arch-root` 含 `board=lenovo-tb522fu` 与 `root=arch` 两行；
- 文件系统健康（离线 e2fsck/debugfs 检查）；
- 若 `/etc/y900-root-id` 不是 `portable`，再校验 `sha256(PARTUUID ext4-UUID)`。

**发布用默认 portable**：一个 `Image`/`boot_b` 通用 8+128、12+256 与 16+512 及任意自建 rootfs，不再要求为新机器重编译内核。只有需要防止挂错卷的严格部署才用：

```bash
# 在主机上用自己的 rootfs 镜像 + userdata PARTUUID 计算
./flash/arch/make-root-id.sh /tmp/arch.img "<PARTUUID>" > /tmp/y900-root-id
Y900_PORTABLE_ROOT_ID=0 Y900_ROOT_ID_FILE=/tmp/y900-root-id bash y900/build-kernel.sh
```

板端可从 `/sys/class/block/<userdata>/uevent` 读取 `PARTUUID`；**8+128、12+256 与 16+512 的分区起点/大小可能不同**，安装/写入必须用 `flash/arch/gpt-part-info.py` 解析本机 GPT（见 REPRODUCE 2.1/2.6）。早期 `arch-kit-*` 的非通用 root-id `boot_b` release 已清理废弃；统一使用 `linux` release 的 portable `boot_b`。

## 2. 板端安装、更新与回退（只给维护者核对，用户看 REPRODUCE）

板端安装/首启/自更新/回退统一在 **[REPRODUCE.md](REPRODUCE.md)**：2.5 获取 release `boot_b`，2.6 按本机 GPT 写入，2.10 release 自更新脚本（含 `boot_b` 回读校验与备份）。本节不再重复命令。

维护者发布新内核时必须同步核对：
- Release 同时上传 core：`Image`、`modules.tar.gz`、`sm8750-lenovo-y900-acm.dtb`、`boot_b-<tag>.img`（portable）、`y900-*userspace-*.tar.gz`；以及 companion：`activate`、`activate.template`、`install-npu-bundle.sh`、`cdsp-session.sh`、`fw.sha256`、`tb522fu-cdsp-enable.ko/.note`、`activate-iris.sh`、`tb522fu-iris-loom10.service`、`tb522fu-camera-loom10.service`、`tb522fu-aon-cam.service`、`70-tb522fu-aon-cam.rules`、`tb522fu-gaze-awake`、`y900-pm3-read-pon`、`y900-pm3-pon.service` 与覆盖全部资产的 `SHA256SUMS`；
  - **userspace tar 用 `flash/arch/board/make-userspace-release.sh OUTPUT.tar.gz` 生成**（`DROIDLOOM_MEMORY_PRESSURE=...` 可指定 DroidLoom 源文件）。脚本只打包普通文件、全部 `--owner=0 --group=0 --numeric-owner`、不写 `./`/目录条目，禁止再用 `tar -czf ... .` 或从普通用户目录打包；发布前确认 `tar -tvzf` 中无目录条目且 `uid/gid` 为 `0/0`。
  - `self-update.sh` 对内核模块仍用 `tar --no-same-owner --no-overwrite-dir -xzf ... -C /`；userspace tar 先解到临时 staging 目录，逐 regular file 与目标 `cmp -s`：相同内容跳过以保留 `y900-porting-services` 等包归属文件的 pacman mtime，内容不同则 `install -Dm <原 mode>` 覆盖，缺失则补齐；拒绝非普通文件或 `..`/绝对路径；companion/unit 在内容相同时同样跳过覆盖（`install_if_changed`）。
- `y900-porting` 的 `flash/arch/board/self-update.sh` 通过 `--plan` 按上述资产完整性自动选择最新 release（不写死日期 tag；可用 `RELEASE_TAG` 固定）；全量更新自动安装 companion 与 NPU bundle，`--companions-only` 只补与当前内核匹配的 companion；发布时核对 [RELEASES.md](RELEASES.md)；
- 发布前做本机 `y900/build-kernel.sh` 构建和 DTB/模块/alias 静态校验；板端 `boot_b` 回读与功能验收完成前在 release notes 标注「待板端复验」。

## 3. 模块激活路径

- **NPU/CDSP**：`activate` 按 `uname -r` 后缀分发到 `activate.<tag>`；
  `install-npu-bundle.sh --release REL --dir DIR` 生成 `/var/lib/tb522fu/npu-<tag>/`
  （0600/0700）与 `activate.<tag>`，更新 `/usr/local/lib/y900-npu/INSTALLED.sha256`。
  固件（20 个 `cdsp*`）在公开仓库 `firmware/npu/`，用户态脚本在 `npu/`，二进制
  artifacts 在公开 release `y900-device-support-20261226` 的 `y900-npu-runtime.tar.zst`；
  设备系列约束/哈希见 [DEVICE-SPECIFIC-ASSETS.md](DEVICE-SPECIFIC-ASSETS.md)。
  参考机 `tb522fu-npu-ready@<user>.service` 仅作登录便利自动激活；没有它时可在
  需要时运行 `y900-npu enable`（经 `y900-npu-activate@$USER`）并核对
  `/usr/local/libexec/y900-npu/activate.<tag> verify`、`y900-npu run` 两轮 PASS。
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
  `stacks/desktop.json`（pin 源，不写死 commit）、`packages/*/PKGBUILD.in`、
  `.github/workflows/build-all.yml`（仅手动触发）、`aur/*`。
- 当前 pin 以 `stacks/desktop.json` 为准；2026-12-26 收口时：smithay `9d669a11`、niri `1edef727`、Dux Shell `1bd3f236`、qml-common `a04d0ec2`、
  dux-files `e98b15ae`、dux-qt-runtime `8c96c388`、upstream quickshell `9b0f339b`、
  dux-zones `8c16a423`、dux-virtualkeyboard `6284c072`。
- 目标包：`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`、`dux-plugin-zones`、
  `dux-plugin-virtualkeyboard`、`dux-qt-runtime-git`、`quickshell-git`（旧 release 中
  dux-qt-base-git 与 dux-qt-runtime-git 为同一依赖提供）。
- `[y900]` 的 `releases/latest/download` 跟随最新桌面栈 release（含 `y900.db`、`stack.json`、aarch64 7 个 + x86_64 7 个包；具体 tag/pin 以 release 与 `stacks/desktop.json` 为准，不写死）；旧 dated release 已清理废弃。改 pin 后需用 `gh workflow run build-all.yml`（需自己 fork/权限，手动）或本地按 PKGBUILD 构建并发布；遵循“攒 commit 不自动发 release，发 release 时带 changelog 触发 GitHub-hosted Action（`build-all.yml`/`loom10-build.yml`/`build-local.yml`）”。普通 push 不应触发 kernel/desktop release 构建。
- 内核/面板/触控/音频/相机等硬件专属代码不进桌面包；只通过 linux 内核、DTB、
  板端 rootfs 与固件生效。

## 5. 发布规范

- 每个子仓库 release 至少包含一个当前可用产物 + `SHA256SUMS`；release notes 链接本 hub 与具体分支/commit。
- README 顶部固定分列 **通用（Universal）** 与 **Y900 / 8E（SM8750）专用** 改动。
- 内核更新后同步更新本仓库 [RELEASES.md](RELEASES.md) 与对应子仓库 README 的 release 链接。
