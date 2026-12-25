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

包 `y900-fd-3a 0.1.1-1`（`local-source`，配方内直接 vendor C 源码、推导的标定头文件、脚本和文档，无 vendor `.so`/模型）：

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
- `ife980_fd_hw.c` + `fd_route.sh` → `/usr/lib/y900-fd-3a/ife980-fd-hw`（0.1.1 实验 provider）
  - 通过继承的 `SOCK_SEQPACKET` fd 实现 Braun session 协议（Open/Focus/Shoot/Release/Controls/Close），复用 `ife980_fd_3a.c` 的 3A/标定核心，把 NV12 转 BGRA（前摄镜像、OV02B10 旋转 180°）写入 4 槽共享帧环，仍照片用 libjpeg-turbo 按 FD 预览分辨率编码
  - `y900-camera-broker` 新增 `Y900_BROKER_HW_CMD=/usr/lib/y900-fd-3a/ife980-fd-hw` 实验开关（默认仍连 Braun）；打开后 Dux Camera / DroidLoom Camera2 / broker v4l2loopback 全部走 FD 3A 路径；**provider 尚未板端验证，默认不启用**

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

### 已完成（合并内核 `y900-loom10-20261225-batch` / `cda53d2e4` + `y900-fd-3a 0.1.0-1`；CP474）

- 单次 batch：release `y900-loom10-20261225-batch` 经 `self-update.sh` staging + 单次重启落板（Image `838942d2…`、boot `4eada02f…`）；`y900-local-2026-12-25.21` 经 `sync_release_repo.py --from-dir` + pacman 安装 `y900-fd-3a 0.1.0-1`、`droidloom-gui 0.1.0-71`（Qkk 0 altered）。
- 临时 `90-y900-camera-fd.conf` 开启 `ife980_fd=1`/`y900_bggr=1` 后：`run_fd_multicam_smoke.sh` 四段全 PASS（front sc820acs / rear_main ov13b10 / rear_sub ov02b10 rotate180 / front2 sc820acs，每段动态 media link=0，三服务 active）。
- `ov13b10 AF=1 FRAMES=130`：AF 单峰 `best=360`（coarse 720.55 / fine 722.76）；FINAL y=1983.1、exp=4762、gain=422、awb 1.607/1.751、ct=4211、lsc=1。
- `sc820acs` 负 lift/对比度/ABF 扫描（20 帧）：A(default) grad 6.40、B(-0.1/0.5/32) 5.19、C(-0.1/0.5/0) 5.87、D(0/1.0/16) 6.64 最优。
- 清理：删除 `/tmp/fd-*`、`/tmp/rel21`、临时 modprobe 配置；动态 link=0，三服务 active。证据 `private/build/tb522fu-loom7/cp91/camera-multicam/merged-batch/`。

### 已完成（候选内核 `y900-loom10-20261225-camera-multicam`；CP455-CP472）

- **明亮场景实拍（CP472）**：后主 OV13B10 4208×3120→1402×1040 `AF=1` 130 帧：AF 曲线单峰 `best=368`（coarse 343.69 / fine 351.81），Y mean/std 112.8/13.8，RGB 110.7/113.0/113.1，CCT 4192/lsc1，画面明亮清晰、色彩自然；前摄 SC820ACS 45 帧 Y 105.4/43.6、RGB 105.6/105.1/102.6、CCT 4315/lsc2，画面正常；后副 OV02B10 45 帧 `rotate=180` Y 105.3/12.3、RGB 105.3/105.1/102.4、CCT 3865/lsc1，画面明亮但约 30 cm 处仍散焦（固定微距，需 5–15 cm 复验）。同场景 Braun `duxcamera photo ov13b10` 仍欠曝（RGB mean≈50，p99 73），排除 FD media link 残留，需后续复测 Braun AE。
- 三摄 CSIPHY/CSID/VFE 路由与出帧：前摄 45 帧、后主全分辨率 130 帧 + GT9772B AF 曲线单峰、后副 45 帧。
- 前摄抬机/暗光实拍：LSC502 `G_EXT_CTRLS` 尺寸探测警告修复，S_EXT_CTRLS + mesh 启用成功，AWB/CCT 收敛。
- 低光 VBLANK 曝光扩展（SC820ACS `exp_max` 2496→3864，OV13B10 4762，OV02B10 1843）。
- OV02B10 物理倒装 180° 旋转输出正确。
- 四段三摄切换 smoke 全 PASS，每段退出后无动态 media link 残留；修复 `ov02b10` 视频节点为 `msm_vfe2_video3`。
- 前摄固定曲线扫描：`lift=-0.1/contrast=0.5` 对比度约 +10%；ABF clamp 0..100 修正；离线评估 `unsharp sigma=1.2 amt=0.8` 中心梯度 +42%（仅 provider 锐化参数候选）。
- 主机单测：`SELFTEST PASS` / `AARCH64_BUILD_OK` / `NV12_BPL_FULLRANGE_OK` / `HOST_TEST_PASS`。

### pending-board

- **后副近摄**：OV02B10 约 30 cm 仍散焦，需 5–15 cm 近摄验 `back_macro_pmic_flash` 固定微距焦段。
- **FD provider 板端验证**：`y900-fd-3a 0.1.1-1`（`ife980-fd-hw` + broker `Y900_BROKER_HW_CMD` 开关）尚未出正式包/未通过 broker 服务验证；独立二进制在 Y900 上测试通过：三摄各 20 帧 BGRA、still JPEG（SOI/EOI）、连续 Open/Close 切换和 OV13B10 Focus 回复（best=368）。仍需验证 `.22` 包安装、broker 拉起 provider 后 `org.braun` 三摄名单、Dux Camera 预览/拍照/对焦、v4l2loopback（WeMeet）、DroidLoom Camera2、以及切回 Braun 默认的回退；当前 still 为 FD 预览分辨率，缺全分辨率 still、ASF/GTM/LTM/锐化（需要 IPE 或 provider 后处理）。
- **按用户 2026-12-25 决策**：不再做 Braun 明亮外景 AE 复测；生产路线直接采用 IFE980 FD 硬件 ISP（降低 CPU/GPU 占用）。
