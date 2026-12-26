# 公开发布策略 / Public release policy

适用于 `KIDult2226/y900-porting` 以及与其配套的 Y900/TB522FU 公开 release。

1. **release 必须带可直接安装的二进制资产**，不能只给源码。
   - 至少包含：预编译 `.pkg.tar.zst`（pacman 包）、固件/runtime/模型 tar、
     安装或自更新脚本、`SHA256SUMS`。
   - 源码同时放在公开仓库（`packages/`、`flash/arch/`、`audio/`、`npu/` 等）
     或公开源码 release 资产中；源码不是唯一交付物。
2. **release notes 必须中英双语**：中文说明在前或并列，包含版本、资产清单、
   安装/回退命令、适用范围/许可证/不担保声明、已知限制。
3. **硬件相关资源不留在私有仓库**：Y900/TB522FU 专用驱动、服务、固件、
   runtime、硬件集成包（相机、音频、NPU、充电/旁路、手写笔、电源/PPD、传感器、
   systemd/udev/内核 companion 等）必须进入公开仓库或公开 release；私有
   `y900-local-pkgs` 只允许作为临时开发/待发布 staging，不能成为公开教程的必需
   依赖。
4. **标注设备系列与隐私边界**：每个资产/文档标明适用设备（如 Lenovo Y900 13 /
   TB522FU / SM8750）及约束；禁止包含逐机序列号、单机校准、人脸模板、密钥、
   API key、聊天/位置等隐私数据；原厂/第三方二进制注明原权利人许可与不担保。
5. **Y900 平板绝不编译**：release 资产由工作站或 GitHub-hosted runner 预编译；
   平板只下载、校验、安装、测试、抓 log。
6. **安装路径必须跟教程一致**：`docs/REPRODUCE.md` 的公开教程步骤只能依赖公开
   repo/release 资产；`[y900-local]` 只能作为已有私有源的缓存/开发便利，不能作为
   全新公共机器的前置条件。
7. **发布前检查**：`SHA256SUMS` 全资产校验、安装脚本语法/`--help`、release notes
   中英完整、资产名与教程命令一致、在至少一台 Y900 上以 release/pacman 方式验收
   并清理测试文件。

English summary: every public Y900 release must ship ready-to-install binary assets
(prebuilt pacman packages, firmware/runtime tarballs, scripts, SHA256SUMS), bilingual
Chinese/English release notes, and source in public repositories. Hardware-specific
resources must not remain private-only; `y900-local-pkgs` is staging only. Never build
on the Y900 tablet; annotate device-series scope and exclude per-unit serials,
calibration, credentials and personal data.
