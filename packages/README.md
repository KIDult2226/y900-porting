# 公开硬件/服务包源码（Y900 / TB522FU）

本目录把此前只放在私有 `y900-local-pkgs` 的 Y900 硬件/服务包配方、补丁和源码
直接放进公开仓库；对应的**预编译 aarch64 pacman 包**发布在公开 release
[`y900-device-support-20261226`](https://github.com/KIDult2226/y900-porting/releases/tag/y900-device-support-20261226)
（以后每个 `y900-device-support-*` release 都会带可直接安装的二进制资产）。

**适用范围**：所有内容仅适用于 Lenovo Y900 13（TB522FU，SM8750）；不含逐机
序列号、校准、人脸模板或用户数据。原厂固件/库/算法版权归原权利人，按原厂许可
使用，不提供担保。

| 包/目录 | 内容 | 公开 release 资产 |
|---|---|---|
| `y900-porting-services/` | 手写笔 UPower/udev 通知、`pen-charge-status`、自适应 ZRAM、协议感知手动 `y900-charge`/`y900-bypass-bar` 旁路、键盘灯/侧键/SD 挂载等 systemd units | `y900-porting-services-1.0.0-15-aarch64.pkg.tar.zst` |
| `y900-fd-3a/` | IFE980 FD 3A/标定 helper、`ife980-fd-hw` 相机 provider（0.1.9：VFE dma-buf→EGL 预览、多 context 修复）、FD 默认 modprobe/broker drop-in、镜头切换 smoke 脚本（本目录为 0.1.9 源码；公开 release 仍为 0.1.5 预编译包，需按新源码重建） | `y900-fd-3a-0.1.5-1-aarch64.pkg.tar.zst` |
| `dux-camera/` | Dux 原生相机、异步 broker、Iris 录像、qcom-jenc 拍照、FD/Braun provider hook（含 `dux-camera-src.tar.zst`） | `dux-camera-0.1.0.r46.gcd138e8-1-aarch64.pkg.tar.zst` |
| `braun/` | 原厂相机管线服务、GPU demosaic/降噪、对焦与多帧拍照（含 `tb522fu-braun-r26.tar.gz`） | `braun-2026.12.25.r26-1-aarch64.pkg.tar.zst` |
| `power-profiles-daemon/` | Y900 SCMI cpufreq、Adreno/thermal、三档配置补丁与源码 tarball | `power-profiles-daemon-0.30-10-aarch64.pkg.tar.zst` |
| `y900-dolby-dap/` | 原厂 Dolby DAP2 用户态包配方（源码/桥接见 `audio/dolby-dap/`） | `y900-dolby-dap-1.0.0-4-aarch64.pkg.tar.zst` |
| `y900-audio-firmware/` | 音频拓扑/ACF 固件配方（源文件在 `audio/firmware/`） | `y900-audio-firmware-1.0.0-1-aarch64.pkg.tar.zst` |
| `tb522fu-desktop-policy/` | 升级/ABI 策略与 `/etc/pacman.d/tb522fu.conf` | `tb522fu-desktop-policy-20261225-1-aarch64.pkg.tar.zst` |
| `gaze-y900/` | Gaze/HWKM 的 PAM、HWKM service/conf 源码与配方（Gaze 上游基础包为第三方可选件，不在本仓库；不装 Gaze 时使用密码登录） | 可选，自行按上游 `gaze.gundulabs.com` 基础包构建 |

## 公开 release 资产

- 公共 release：<https://github.com/KIDult2226/y900-porting/releases>
  - 每个 `y900-device-support-*` release 同时提供中文/English notes、预编译
    `.pkg.tar.zst`、固件/runtime tar、安装脚本与 `SHA256SUMS`。
  - 平板/其它 Y900 设备只需下载 release 资产并校验 `SHA256SUMS`，不编译、不依赖
    私有 `y900-local-pkgs`；**Y900 平板绝不编译**（构建只在工作站或 GitHub-hosted
    Actions 完成）。
  - 安装：把 release 资产放同一目录后执行
    `sudo ./install-y900-public-support.sh --assets-dir . --enable-services`，
    或按 [docs/REPRODUCE.md](../docs/REPRODUCE.md) 2.9 节逐项 `pacman -U`/解包。
- 发布规则见 [docs/PUBLIC-RELEASE-POLICY.md](../docs/PUBLIC-RELEASE-POLICY.md)。

## 从源码构建（仅工作站/CI）

不要在本机 Y900 平板编译；在工作站或 GitHub-hosted arm64 runner 上按各子目录
`PKGBUILD` 构建（`makepkg`），产物放到 release 资产。`dux-camera`、`braun` 的源码
tarball 已随目录提交，无需私有 `build-inputs`。
