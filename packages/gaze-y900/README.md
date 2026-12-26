# Gaze / HWKM 硬件集成源码（Y900 / TB522FU，可选）

本目录公开 Y900 侧与硬件绑定的 Gaze/PAM/HWKM 源码与配方，避免把硬件集成逻辑留在
私有仓库：

- `pam_gaze_session.c`、`pam_gaze_hwkm.c` — PAM 会话与 HWKM 模板绑定实现
- `gaze-hwkm.service`、`30-hwkm.conf` — 加载公开内核模块 `tb522fu_gaze.ko` 的 systemd 配置
- `PKGBUILD` — `gaze-y900` 本地配方（依赖上游 Gaze 基础包）
- `hexagonrpc-gaze-camera.patch` — SSC/hexagonrpc 适配补丁（sensors/state 可写、apps_std_fwrite 等）
- `tb522fu-hexagonrpcd.service.example` — SSC registry 服务单元样例（使用从自有设备
  Android 固件提取的 `/usr/share/qcom/sm8750/Lenovo/TB522FU` 配置）

**未包含 / 边界**：
- Gaze 上游基础二进制来自第三方 `gaze.gundulabs.com`，不属于本仓库/本 release 的
  再分发内容；未安装时使用密码登录即可，不影响相机、音频、NPU、充电等硬件功能。
- SSC 传感器配置、`sns_reg.conf`、registry 状态来自设备固件，可能含设备校准数据，
  请按自有设备提取并自行审查，不随公开 release 分发逐机/逐设备转储。
- 内核模块源码/构建在公开 `KIDult2226/linux` `y900/gaze/`；release companion 已带
  匹配内核的 `tb522fu_gaze.ko`。
