# DroidLoom Y900 / TB522FU 修改汇总

Fork: [`KIDult2226/droidloom`](https://github.com/KIDult2226/droidloom)(fork 自 `denialwm/droidloom`,当前 `main` `ee5bcc5`,基于上游 release 67 `7fc42b5`;板端安装包仍是 0.1.0-66,运行时 helper 按 66/67 ABI 以 wrapper 校验哈希)。

## 源码修改(已提交到 fork)

| 提交 | 文件 | 修改 |
|---|---|---|
| `626df09` | `runtime/droidloom-supervisor/src/development.rs` | cell `/dev` 中按 `/sys/class/misc/hw_random/dev` 创建 `/dev/hw_random`(c 10:183, 0400, uid/gid 1092),修复 Android `prng_seeder` 在主线 `/dev/hwrng` 下永远 hang;无 hw_random 时跳过。 |
| `626df09` | `runtime/droidloom-supervisor/src/identity.rs` | Y900 tablet identity:优先 `/etc/machine-info` 的 `HARDWARE_MODEL`;`chassis=tablet`+model TB522FU+device y900 时 product/device codename 用 `y900`、marketname `Lenovo Legion Y900 13`、`ro.build.characteristics=tablet`/`ro.product.characteristics=tablet`;补 `ro.sf.lcd_density=400`、`vendor.display.lcd_density=400`、`debug.mesa.vk.enable.submit.thread=false`、Activity Embedding `activity_embedding_guard_with_android_15=false`、`persist.settings.large_screen_opt.enabled=true`、`persist.sys.app.layout=tablet`。其他主机不变，附单元测试。 |
| `0073d39` | `graphics/droidloom-wayland/src/title_bar.rs` | 修复 `sctk-adwaita` focus 更新把按钮 hit-box 清零;加入 CSD 返回按钮(标题栏左侧 32×32,独立 shm subsurface,evdev `KEY_BACK=158`,仅 focused task 生效,press/release/drag/cancel/多指状态机)。 |
| `0073d39` | `graphics/droidloom-wayland/src/main.rs` | 返回按钮触摸路由:第二指被吞掉/取消;返回按钮 motion/cancel 消费。 |
| `0073d39` | `graphics/droidloom-wayland/src/main.rs` | 10-bit 窗口格式优先线性 `ABGR2101010`/`XRGB2101010`(SurfaceFlinger 已有 AB30/XB30/AB4H 路径),8-bit 兜底;附单元测试。 |
| `0073d39` | `graphics/droidloom-wayland/src/colour.rs` | 增加 SDR dataspace 不得带 HDR transfer、仅 PQ/HLG 属于 HDR 的回归测试。 |
| `ee5bcc5` | `contrib/y900/` | 运行时配套:校验哈希 wrapper(`tb522fu-droidloomd`/`tb522fu-droidloom-window`)、Monet bridge、idle-stop、systemd drop-in、font config、网络 route/tun、audit/acceptance 工具及说明。 |

主目录文档见 fork 的 `contrib/y900/README.md`；平行视界/分栏触摸补丁细节见 `contrib/y900/wechat-split/README.md`。

## 平行视界 / QQ·微信平板登录 / 截图

实机截图已随 fork 提交到 `contrib/y900/screenshots/`（取自平板 `Pictures/screenshots/2026-12`）：

- **总览**：`overview.png` — DroidLoom Android Settings 与 PiliPlus 作为两个独立 Wayland 窗口并排（个人头像已模糊）。
- **平行视界**：`parallel-settings.png` — AOSP Settings 双栏（`SettingsHomepageActivity` + `Settings$NetworkDashboardActivity` 均 `isEmbedded=true`）；`parallel-wechat.png` — 微信平板界面 + 可拖动分栏。
  - supervisor `identity.rs` 已提交 `persist.wm.extensions.activity_embedding_guard_with_android_15=false`、`persist.settings.large_screen_opt.enabled=true`、`persist.sys.app.layout=tablet`。
  - 微信分栏左栏触摸修复：`/usr/lib/droidloom/runtime/lib64/libinputflinger.so` 文件偏移 `0x3cd670` 的 4 字节补丁 `c4 fa 04 94`(`bl injectInputEventToApplication@plt`) → `11 af 01 94`(`bl injectInputEvent`)，改走 display hit-testing；原/补丁 sha256 `c01c0ad9…`/`3b51b58b…`。
  - 可拖动 divider：`/etc/droidloom/cell.json` override `/system_ext/framework/androidx.window.extensions.jar` 到 `/usr/lib/droidloom/current/framework-ext/androidx.window.extensions.jar`；smali 补丁 jar v4 sha256 `312db5ea…`（draggable 默认、interactive divider flag 强制开、4dp 线内 handle、24dp 触控条、decor surface owner 改 secondary container）。
  - 边界：只对自带 ActivityEmbedding 规则的应用（Settings、微信等）生效；QQ 9.3.95 无规则，系统级 ZUI 式平行视窗未实现（需改 `services.jar`/oat）。
- **QQ / 微信平板登录**：`qq-tablet-login.png` — QQ 登录设备管理显示 `TB522FU` 本机、手机 `PLG110` 与 Linux `CachyOS-GPD` 当前在线（标识已打码）；微信平板界面见上方平行视界截图。Y900 tablet 身份属性见 `identity.rs` 提交 `626df09`；不保存二维码/账号/聊天内容。
- **Monet 取色**：root `cmd overlay fabricate` 覆盖 98 个 `system_<role>_light/dark`（49 角色×light/dark）与 `colors_dynamic.xml`；Android 17 镜像无 ThemeManagerService，故 overlay 路线为现用；15s timer 在 cell 重启后 15s 内重放。验证值：`system_primary_light` 由 `#ff4c5e8b` → Dux `#ff91453b`（dark `#fffd9c8e`，surface `#fffff4f2`/`#ff130d0b`）。

## 运行时配套(板端已装 / fork `contrib/y900/` 收录)

- **Monet 取色**:`droidloom-monet-overlay` root 服务从 `~/.local/state/dms/dms-colors.json` 生成 overlay XML,经 `cmd overlay fabricate --name DroidloomMonet` / `enable` 应用到 Android framework;`droidloom-matugen-theme` 用户脚本/单元用于 ThemeManager.
  - 修复:cell 完整重启后 fabricated overlay 会短时丢失,原 timer 间隔 120s 导致取色消失约 2 分钟。板端 `droidloom-monet-overlay.timer` 已改为 `OnUnitActiveSec=15s` 并收录到 fork;重启后 15s 内自动重建,实机已确认 `[x] com.android.shell:DroidloomMonet` 恢复且 Settings 颜色/图标 tint 回来。
- **wrapper**:`/usr/local/libexec/tb522fu-droidloomd` 校验 stock binary + patched supervisor + Vulkan layer 哈希后 exec 本地 supervisor;`tb522fu-droidloom-window` 同样校验 custom presenter;包升级时自动退回 stock。
- **idle-stop**:无 Android 窗口 300s 后停止 cell,MPRIS 活跃时不停止;默认未启用。
- **网络**:`tb522fu-droidloom-route` + `droidloom-tun.json` 把 cell (`10.177.0.2`/`dlh1001`) 隔离到 `dlproxy0` TUN,经 `clashtui` socks 7892。
- **工具**:`audit.sh`, `acceptance.py`, `title-fonts.conf`, systemd drop-in `50-tb522fu-hwrng.conf`/`55-tb522fu-titlebar.conf`.

## 2026-12-18 渲染颜色异常 + App 卡死/退出排查

### 日志根因

- 原因:自定义实验在 `/usr/lib/droidloom/runtime/overrides/vendor/build.prop` 与 `droidloom-identity221/.../droidloom_arm64.mk` 写了 `debug.renderengine.backend=skiavkthreaded`。
- 结果:SurfaceFlinger 使用 `Threaded RenderEngine with SkiaVk Backend (Ganesh)`;在 Turnip/msm 上析构时崩溃:
  `FORTIFY: pthread_mutex_lock called on a destroyed mutex` → `vulkan.freedreno.so` → `GrAHardwareBufferUtils::delete_vk_image` → `GaneshBackendTexture::~GaneshBackendTexture` → `SkiaRenderEngine::~SkiaRenderEngine` → `GaneshVkRenderEngine::~GaneshVkRenderEngine` → `RenderEngineThreaded::threadMain`(SIGABRT)。
- crash buffer 累计 **38 次** SurfaceFlinger `RenderEngine` 崩溃(约每 2 分钟一次),导致 framework 反复重启、App 被冻结/退出,以及合成颜色异常。
- 修复:从 `runtime/overrides/vendor/build.prop` 删除该行(备份 `build.prop.bak-skiavk-20261218`),并从源码 `.mk` 恢复无该行的 upstream 版本(备份 `droidloom_arm64.mk.bak-current-skiavk-20261218`)。重启 cell 后确认 `debug.renderengine.backend` 为空、RenderEngine 为 `Threaded RenderEngine with SkiaGL Backend (Ganesh)`;重启后 6 分钟新 `RenderEngine` crash 计数为 **0**,无 framework restart;Settings 截图中文字、图标与 Monet 配色正常。fork 不包含 `skiavkthreaded` 并在 `contrib/y900/README.md` 写明此回归。

## 验证摘要

- fork 源码:`cargo test -p droidloom-supervisor identity::tests` 6 passed;`cargo test -p droidloom-wayland --bin droidloom-wayland` 144 passed(相关 title-bar back/touch/10-bit/colour 测试全部通过;仅 3 个既有 D-Bus 本地环境测试因本机 dbus 配置路径失败,与本次修改无关)。
- 板端:移除 `skiavkthreaded` 后 `RenderEngine` crash 0、Monet overlay 恢复且 timer 15s 生效、Settings 双栏/中文/图标 tint 正常。
