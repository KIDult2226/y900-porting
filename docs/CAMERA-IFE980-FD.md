# Y900 IFE980 FD 硬件 ISP 与三摄 3A 工具

[返回 Y900 线](Y900.md) · [硬件能力矩阵](HARDWARE-MATRIX.md)

SM8750 的 IFE0/1/2 Full 路径（`qcom_camss` IFE980 FD）已经在 `KIDult2226/linux` 分支 `y900/loom10` 合入，配套用户态 3A/标定工具与三摄切换 smoke 放在私有配方仓库
`KIDult2226/y900-local-pkgs` 的 `packages/y900-fd-3a/`（`y900-fd-3a` 包）。

## 内核侧（`y900/loom10`）

- **`qcom-jenc`**：SM8750 硬件 JPEG M2M 编码器驱动（`CONFIG_VIDEO_QCOM_JENC=m`，`/dev/video0` `qcom-jpeg-enc`），独立于 IFE980 FD，不打开时无副作用。
- **IFE980 FD 捕获路径**（`camss-vfe-gen4.c` / `camss-vfe-980-fd.c`）：VFE0/1/2 的 PIX 输出经 CSID IPP pad、动态 NV12 写主；前端支持 LSC502、ABF451、CC131、GLUT160、CST120（BT.601 full-range）。没有 ASF/GTM/LTM（属于 IPE），锐化需 provider/GPU 后处理或未来 IPE 路径。
- **OV13B10 原厂 BGGR 相位**：驱动通过 `V_WIN_OFFSET+1` 暴露 `SBGGR10`，匹配原厂标定与 FD 固定 BGGR 前端；可回退到原 GRBG。

### 实验开关与安全默认

合并后的 `y900/loom10` **默认不启用**实验性 IFE980 FD / BGGR 相位，保持原 Braun RDI（GRBG）路径不变：

| 模块参数 | 默认 | 启用 IFE980 FD 时 |
|---|---|---|
| `qcom_camss.ife980_fd` | `0`（关闭） | `1` |
| `ov13b10.y900_bggr` | `0`（GRBG） | `1`（SBGGR10 + 行偏移） |

启用方式（写 modprobe 配置后重启，模块在启动时加载）：

```sh
printf '%s\n' \
  'options qcom_camss ife980_fd=1' \
  'options ov13b10 y900_bggr=1' \
  | sudo tee /etc/modprobe.d/90-y900-camera-fd.conf
sudo reboot

cat /sys/module/qcom_camss/parameters/ife980_fd   # Y
cat /sys/module/ov13b10/parameters/y900_bggr      # Y
```

三摄路由（媒体链接由 `run_fd_calib.sh` 按需建立，退出时恢复默认禁用）：

| 摄像头 | 角色 | CSIPHY → CSID → VFE | 输入 → 输出 |
|---|---|---|---|
| `sc820acs` | 前摄 | CSIPHY3 → CSID1 → VFE1 (`/dev/video8`) | 3264×2448 → 1632×1224 |
| `ov13b10` | 后主（`tb522fu_rear_capture`） | CSIPHY2 → CSID0 → VFE0 (`/dev/video4`) | 4208×3120 → 1402×1040，GT9772B VCM AF 0..512 |
| `ov02b10` | 后副 / 微距 | CSIPHY5 → CSID2 → VFE2 (`/dev/video12`) | 1600×1200 → 800×600，物理倒装默认 `ROTATE=180` |

## 用户态工具（`y900-local-pkgs/packages/y900-fd-3a`）

包 `y900-fd-3a 0.1.0-1`（`local-source`，配方内直接 vendor C 源码、推导的标定头文件、脚本和文档，无 vendor `.so`/模型）：

- `ife980_fd_3a.c` + `y900_fd_calib.h` → `/usr/bin/ife980-fd-3a`
  - 原厂 tuned 推导的 AWB locus、8 档 CCM、4 档 17×13 LSC mesh（150 K LSC 滞回）
  - AE + AWB 闭环、`V4L2_CID_VBLANK` 低光曝光扩展（默认上限 50 ms）、10 ms 半周期对齐
  - GT9772B CDAF 粗/细扫描，逐点 FOM 日志
  - NV12 输出、`--rotate 180`（Y 与交织 UV 都正确旋转）
- `run_fd_calib.sh` → `/usr/lib/y900-fd-3a/run_fd_calib.sh`
  - 单摄媒体路由、格式/链接建立与退出清理；检查两个模块参数已启用，未启用时明确报错
  - 环境变量：`FRAMES`、`AF`、`MAX_EXP_MS`、`Y_TARGET`、`LIFT`、`CONTRAST`、`ABF`、`ROTATE`、`IN_W/IN_H/OUT_W/OUT_H` 等
- `run_fd_multicam_smoke.sh` → `/usr/lib/y900-fd-3a/run_fd_multicam_smoke.sh`
  - `sc820acs → ov13b10(AF) → ov02b10 → sc820acs` 四段各自新进程，校验输出与每段退出后无动态 `[ENABLED]` 媒体链接
- `compare_frames.py` → `/usr/lib/y900-fd-3a/compare_frames.py`
  - 主机侧 padded NV12 自动 bpl（1664/1408/832）与 YUYV 对比、full/limited range、`--rotate 180`、离线 `--sharpen/--sigma` 评估；需要 Python `numpy`/`Pillow`
- `test_host.sh`（源码树）：host 编译 + `--selftest` + aarch64 交叉编译 + padded NV12 回归

### 板端命令

```sh
# 所有相机客户端空闲后：
sudo /usr/lib/y900-fd-3a/run_fd_multicam_smoke.sh
sudo /usr/lib/y900-fd-3a/run_fd_calib.sh sc820acs
sudo env AF=1 /usr/lib/y900-fd-3a/run_fd_calib.sh ov13b10
sudo /usr/lib/y900-fd-3a/run_fd_calib.sh ov02b10
```

每份输出包含 `<sensor>.nv12`、`run.log`、`media-after-cleanup.txt`。测试结束应确认 `media-after-cleanup.txt` 内无动态 `[ENABLED]` 行，且 `braun`、`y900-camera-broker`、`tb522fu-camera-loom10` 均 active。

## 验证状态

### 已完成（Y900 候选内核 `y900-loom10-20261225-camera-multicam`；对应 CP455-CP472）

- **明亮场景实拍（CP472）**：后主 OV13B10 4208×3120→1402×1040 `AF=1` 130 帧：AF 曲线单峰 `best=368`（coarse 343.69 / fine 351.81），Y mean/std 112.8/13.8，RGB 110.7/113.0/113.1，CCT 4192/lsc1，画面明亮清晰、色彩自然；前摄 SC820ACS 45 帧 Y 105.4/43.6、RGB 105.6/105.1/102.6、CCT 4315/lsc2，画面正常；后副 OV02B10 45 帧 `rotate=180` Y 105.3/12.3、RGB 105.3/105.1/102.4、CCT 3865/lsc1，画面明亮但约 30 cm 处仍散焦（固定微距，需 5–15 cm 复验）。同场景 Braun `duxcamera photo ov13b10` 仍欠曝（RGB mean≈50，p99 73），排除 FD media link 残留，需后续复测 Braun AE。
- 三摄 CSIPHY/CSID/VFE 路由与出帧：前摄 45 帧、后主全分辨率 130 帧 + GT9772B AF 曲线单峰、后副 45 帧。
- 前摄抬机/暗光实拍：LSC502 `G_EXT_CTRLS` 尺寸探测警告修复，S_EXT_CTRLS + mesh 启用成功，AWB/CCT 收敛。
- 低光 VBLANK 曝光扩展（SC820ACS `exp_max` 2496→3864，OV13B10 4762，OV02B10 1843）。
- OV02B10 物理倒装 180° 旋转输出正确。
- 四段三摄切换 smoke 全 PASS，每段退出后无动态 media link 残留；修复 `ov02b10` 视频节点为 `msm_vfe2_video3`。
- 前摄固定曲线扫描：`lift=-0.1/contrast=0.5` 对比度约 +10%；ABF clamp 0..100 修正；离线评估 `unsharp sigma=1.2 amt=0.8` 中心梯度 +42%（仅 provider 锐化参数候选）。
- 主机单测：`SELFTEST PASS` / `AARCH64_BUILD_OK` / `NV12_BPL_FULLRANGE_OK` / `HOST_TEST_PASS`。

### pending-board（待一次 batch 安装/重启后统一验证）

- **opt-in 模块参数启动路径**：合并后的 mainline 默认 `ife980_fd=0` / `y900_bggr=0`；需写 `/etc/modprobe.d/90-y900-camera-fd.conf` 后重启验证参数生效、三摄路由与 FD 出帧。
- **后主/后副明亮场景 IQ 与 Braun 对照**：后主/前摄已通过（见上）；后副 OV02B10 约 30 cm 仍散焦，需 5–15 cm 近摄验 `back_macro_pmic_flash` 固定微距焦段；Braun 同场照片欠曝（mainline/candidate 一致）需明亮外景复测。
- **固定 IQ 扫描**：负 `LIFT`（sentinel 已修复）、`CONTRAST=1.0`、`ABF=0/16/32/64` 的最终默认值。
- **系统链路整合**：接入 Dux Camera / `y900-camera-broker` / `v4l2loopback` / DroidLoom 调用链，并提供 provider/GPU 端锐化评估。
- **正式分发**：`y900-local-pkgs` GitHub-hosted `build-local.yml` 构建 `y900-fd-3a`，板端 pacman 安装复验，与内核 batch release 一次性回归。
