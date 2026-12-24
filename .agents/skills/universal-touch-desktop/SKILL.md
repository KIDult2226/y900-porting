---
name: universal-touch-desktop
description: Reproduce KIDult2226's universal touch-first Wayland desktop stack (niri + Dux Shell + Dux Files + plugins + virtual keyboard) on a non-Y900 Linux tablet or touchscreen device, arm64 or x86_64. Use this for any Wayland machine with a touchscreen; do not apply Y900 kernel, firmware, DTB or Y900-specific configs.
compatibility: Designed for Claude Code, omp, Codex and similar coding harnesses
metadata:
  author: KIDult2226/y900-porting
  version: "1.0"
  domain: universal-touch-desktop
  hardware: any Linux touchscreen / 2-in-1 / tablet (aarch64 or x86_64)
---

# Universal 触摸屏 Linux 桌面栈（非 Y900）

这是 `KIDult2226/y900-porting` **通用线（line B）** 的 harness 入口。目标：在一台**不是 Y900/TB522FU** 的 Linux 平板或触摸屏电脑上复现 Dux 桌面交互（niri 触控合成器、Dux Shell/Files、Dock/托盘、虚拟键盘与 Fcitx5、触摸文件选择、窗口分区等）。适用于 `aarch64` 和 `x86_64`；**不要**把 Y900 的内核、DTB、固件、`[y900-local]` 包、`DSI-1` 输出或 `tb522fu-*` 配置带过来。

## 0. 先确认范围

- **只装用户态桌面组件**。不刷机、不改 bootloader、不换内核/固件、不写分区。
- **设备前提**：Wayland 会话、可用的触摸屏/触摸板、支持 `touch` 输入的 niri fork、至少 Qt 6.8（本栈测试到 Qt 6.12）。
- **非 Y900 设备不需要**：`flash/arch/`、`y900/` 内核分支、`DroidLoom` Y900 product、Gaze/AON/相机/手写笔、`y900-porting-services`、`[y900-local]`。
- **可选的通用应用**：`mark-shot`（截图/钉图/OCR）、`PiliPlus`、Transfer Shelf、Network-Indicator、Wi-Fi QR 扫描等；都不是 niri 桌面的启动前置条件。

先看清机器和现状：

```bash
uname -m                       # x86_64 或 aarch64
cat /etc/os-release
echo "$XDG_CURRENT_DESKTOP $WAYLAND_DISPLAY"
loginctl show-session "$XDG_SESSION_ID" -p Type -p Active -p Remote
command -v niri dms dfiles pacman yay paru cargo go cmake ninja pkg-config
libinput list-devices 2>/dev/null | sed -n '1,160p'
niri msg outputs 2>/dev/null || true
```

决定路线：

1. **Arch Linux 系（x86_64/aarch64）**：优先同架构 release 包；没有同架构完整包就从源码/本仓库 PKGBUILD 构建。
2. **Debian/Ubuntu/Fedora/openSUSE/NixOS 等**：不要装 Arch `.pkg.tar.zst`；按第 3 节从源码构建并用发行版原生方式打包。
3. **只想试部分功能**：可单独装 `dux-virtualkeyboard`、`dux-zones`、`transferShelf`、`Network-Indicator` 等插件，但仍需要一个可用的 Wayland 合成器和 Dux Shell。

## 1. 当前 release 的真实情况（每次都要重新核对）

仓库：<https://github.com/KIDult2226/desktop-env-forks/releases>。release 的 tag、包名和 pin 会变化，**不要写死日期版本**；先查资产再决定：

```bash
gh release list -R KIDult2226/desktop-env-forks --limit 8
TAG=$(gh release view -R KIDult2226/desktop-env-forks --json tagName --jq .tagName)
gh release view "$TAG" -R KIDult2226/desktop-env-forks --json assets \
  --jq '.assets[].name'
```

截至 2026-12-24 的观察（只作判断依据，不是永久保证）：

- 最新 `desktop-2026.12.23.1` **只有 aarch64** 的 7 个桌面包 + `SHA256SUMS` + `stack.json` + `y900.db`，**没有 x86_64 包**。
- `desktop-2026.12.19.3`（及之前的若干版本）同时发布 **x86_64 与 aarch64 各 7 个包**、`SHA256SUMS`、`stack.json`（以及 `y900.db`）；但它们是较早的 pin，不要混进最新 release 的包。
- 其它仓库并非都双架构：例如 `KIDult2226/mark-shot` 的 `dux-v0.2.9-3` 有 `x86_64` 与 `aarch64` 两个 tarball；`PiliPlus` 当前 release 只有 arm64；`mpv-dux-y900`、插件仓库的 release 往往只有 aarch64。**逐个 release 看资产，按 `uname -m` 选。**

若最新 tag 没有你的架构：

- 用最近一个**同时有 x86_64/aarch64 完整 7 包的 tag**（确认 `stack.json`/`SHA256SUMS` 内部一致）；或
- 按第 2/3 节从源码构建当前 `stacks/desktop.json` pin（x86_64 推荐在源码/本地构建机执行，不要误装 aarch64 包）；或
- 维护者用 `build-all.yml` 手动构建并发布双架构（该 workflow 是 `workflow_dispatch`，未经明确授权不得触发 Actions；fork 的 Actions 亦可能不可用）。**不要为了凑 x86 包把不同 tag 的包混装。**

## 2. Arch Linux：release 安装（最快）

前提：贴到**同一 release**、**同一架构**的一整套 7 个包；先把所有包下载到临时目录并验证 SHA-256。不要只装 `niri` 而不装配套的 Dux/运行时/QML。

```bash
ARCH=$(uname -m)                 # x86_64 或 aarch64
TAG=<从第 1 节选出的 release-tag>
DIR=$(mktemp -d)
gh release download "$TAG" -R KIDult2226/desktop-env-forks \
  --pattern '*.pkg.tar.zst' --pattern SHA256SUMS --pattern stack.json \
  --dir "$DIR"
( cd "$DIR" && sha256sum -c SHA256SUMS )
ls "$DIR"/*-"$ARCH".pkg.tar.zst
# 必须正好是同一 release 的完整一套（通常 7 个）
sudo pacman -U "$DIR"/*-"$ARCH".pkg.tar.zst
```

安装注意：

- `pacman -U` 可能替换现有 `niri`、`dux-shell`/`dms-shell`、`dux-files` 等包；先读事务列表，遇到移除系统关键包/冲突时停下。**不要加 `--overwrite` 或 `--nodeps`**。
- 依赖从系统配置的 Arch 仓库安装（Qt 6、Wayland、Fcitx5、`fcitx5` 组件等）；离线机器先按 `packages/*/deps` 与 PKGBUILD 的依赖备齐。
- 不要混装 `desktop-2026.12.23.1` 的 aarch64 包和旧 release 的 x86_64 包。不要在非 Y900 上配置 `[y900-local]`。`y900.db` 是参考机 aarch64 仓库索引，不是通用 x86_64 仓库。
- 安装完成后从**普通桌面用户**启动 `niri-session`（或显示管理器里的 niri 会话），不要让 root 启动用户态桌面；Dux 服务按发行版/包的 systemd user unit 启动。

## 3. 从源码构建（所有架构；非 Arch 必须走这里）

### 3.1 固定版本：以 `stacks/desktop.json` 为准

`desktop-env-forks/stacks/desktop.json` 是 niri、Smithay、Dux Shell、Dux Files、dux-qml-common、dux-qt-runtime、Quickshell、Zones、VirtualKeyboard 的 pin 源。先克隆并读取，不要凭记忆写分支/提交：

```bash
cd ~/src
git clone https://github.com/KIDult2226/desktop-env-forks.git
cd desktop-env-forks
cat stacks/desktop.json
python3 build/matrix.py --stack desktop --arch x86_64 | jq .    # 或 --arch arm64
```

`matrix.py` 的 `arm64` 对应实际包架构 `aarch64`；“当前 release”和“当前 `main`”可能不是同一个 commit，先决定要发布包还是最新 pin。

### 3.2 Arch 系：用仓库的 PKGBUILD 模板

`packages/<name>/PKGBUILD.in` 是双架构模板，占位符 `@SRC_URL@`、`@SRC_KIND@`、`@SRC_REF@`、`@QML_URL@`、`@QML_COMMIT@` 由 `build/makepkg-in-arch.sh` 或你替换后交给 `makepkg`。`packages/<name>/deps` 列出 Arch 构建依赖；`build/makepkg-in-arch.sh` 在 Arch 容器内安装这些依赖并执行 `makepkg --nodeps --cleanbuild --nocheck`。本地 x86_64 机器可以直接在对应 Arch 环境运行同脚本/按矩阵渲染后 `makepkg`；构建产物只装在你的架构上。单包装完不代表整套，务必按 stack 顺序补齐同 pin 的 7 个组件。

构建顺序（从底层到上层）：

1. `dux-qt-runtime`（`libdux-qt-runtime.so`，所有 Dux 应用共享运行时）；
2. `quickshell`（当前 stack 用 `quickshell-mirror/quickshell`，**不要**用旧 `KIDult2226/quickshell` ClavisShell 1.x）；
3. `niri`（其 `Cargo.toml` 已通过 git rev pin 到 `KIDult2226/smithay`，无需另建 smithay 包；构建前 `cargo fetch --locked`）；
4. `dux-shell`（内含 Dux Shell Go 二进制；需把 `dux-qml-common` submodule 对到 stack pin）；
5. `dux-files`（Go + 内嵌 QML；同样使用 pin 的 `dux-qml-common`）；
6. `dux-plugin-zones`、`dux-plugin-virtualkeyboard`（后两项可选，但属于完整触屏体验）。

### 3.3 非 Arch（Debian/Ubuntu/Fedora/openSUSE 等）：手工源码构建

依赖名随发行版变化；按 `desktop-env-forks/packages/*/deps` 与各 PKGBUILD 的 `depends/makedepends` 对照安装。通用需求：

- 构建工具：`git`、`cmake`、`ninja`、`pkg-config`、C/C++ 编译器、`make`、Go、Rust/Cargo；
- Qt 6.8+ 开发包：`Qt6Base`、`Qt6Declarative`、`Qt6WaylandClient`、`Qt6Svg`、`Qt6ShaderTools`、Qt 私有头（Qt >= 6.9 需 `QuickPrivate`/`WaylandClientPrivate`）；
- Wayland/图形：`wayland`、`wayland-protocols >= 1.41`、`wayland-scanner`、`libdrm`、`libxkbcommon`、`libxcb`、`libpipewire`、`mesa`/EGL/Vulkan headers、`libdisplay-info`、`cairo`、`pango`、`pixman`、`seatd`；
- 运行时/可选：`pam`、`polkit`、`glib2`、`cpptrace`（可关 crash handler）、`jemalloc`（Quickshell 需要）、`fcitx5`（含 `Fcitx5Core/Fcitx5Module/Fcitx5Utils` 开发头，仅虚拟键盘输入法 addon 必需）、`python3-gobject`、`at-spi2-core`、`python-evdev`、`inotify-tools`、`ydotool`（无虚拟键盘 capability 时的备用注入）。

按顺序构建并安装（以下命令在源码根目录执行；每个仓库先 checkout `stacks/desktop.json` 对应 commit）：

```bash
# 1) dux-qt-runtime
cmake -S . -B build -GNinja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
  -DCMAKE_INSTALL_LIBDIR=lib \
  -DDISTRIBUTOR="local" -DGIT_REVISION="$(git rev-parse --short=8 HEAD)"
cmake --build build
sudo cmake --install build

# 2) quickshell（使用上游 quickshell-mirror/quickshell 的 stack pin）
cmake -S . -B build -GNinja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
  -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_TESTING=OFF -DDISTRIBUTOR="local"
cmake --build build
sudo cmake --install build

# 3) niri（Cargo.toml 已指向 Smithay pin）
cargo fetch --locked
cargo build --release
sudo install -Dm755 target/release/niri /usr/bin/niri
sudo install -Dm755 resources/niri-session /usr/bin/niri-session
# 完整安装还请按 PKGBUILD 复制 niri.desktop、niri-portals.conf、systemd user units
```

**Dux Shell**：初始化 QML submodule 到 stack pin，然后构建 Go 二进制；`make sync-shell` 会把 `quickshell/` 复制到 embedded 目录，二进制带 `withshell` tag 内嵌 UI：

```bash
cd DankMaterialShell
git submodule update --init --recursive dux-qml-common
# 用 stack/desktop.json 的 dux-qml-common commit 校验/checkout（或 PKGBUILD 的 prepare 逻辑）
cd core
make sync-shell
CGO_ENABLED=1 GOFLAGS="-buildmode=pie -trimpath -mod=readonly -modcacherw" \
  go build -tags 'distro_binary withshell' \
  -ldflags "-s -w -X main.Version=local -X main.buildTime=$(date -u +%FT%TZ) -X main.commit=$(git rev-parse --short HEAD)" \
  -o dms ./cmd/dms
sudo install -Dm755 dms /usr/bin/dms
# 并按 PKGBUILD package() 安装 assets/systemd/dms.service、desktop 文件、niri-gesture/niri-rotate（若存在）
```

**Dux Files**：Go 二进制 `dfiles`，同样先用 pin 的 `dux-qml-common`，然后 `cd core && make sync-shell`，按 `packages/dux-files/PKGBUILD.in` 的 `go build -tags withshell` 命令生成二进制，并安装 `assets/` 下的 desktop、polkit、DBus、portal、systemd user 文件（`dfiles` 不只是单一可执行文件）。`dux-files` 与 `dux-shell` 都必须能找到已安装的 `libdux-qt-runtime.so`。

**插件**（不是独立桌面，安装后到 DMS 设置里启用）：

```bash
# 系统级目录（需要 root；推荐打包时用）
# virtualKeyboard -> /etc/xdg/quickshell/dms-plugins/virtualKeyboard
# duxZones       -> /etc/xdg/quickshell/dms-plugins/duxZones
# 用户级目录（复制后重启 DMS 或重新登录）
install -d ~/.config/dms/plugins
cp -a dux-virtualkeyboard ~/.config/dms/plugins/virtualKeyboard
cp -a dux-zones          ~/.config/dms/plugins/duxZones
cp -a dux-transfer-shelf  ~/.config/dms/plugins/transferShelf
# Network-Indicator / dms-wifi-qr-scanner 同样复制到 plugins/<id>/；
# 逐个读取 plugin.json/README 的 id、依赖与 DMS capability 要求。
```

`dux-plugin-virtualkeyboard` 除 QML 外还编译 Fcitx5 addon：用 `pkg-config --cflags --libs Fcitx5Core Fcitx5Module Fcitx5Utils` 编译 `fcitx-addon/duximefocus.cpp` 为 `libduximefocus.so`，并安装 `duximefocus.conf` 到 `/usr/share/fcitx5/addon/`；否则候选栏/IME 桥接不工作。`dms-wifi-qr-scanner` 需要支持相关 capability 的 Dux Shell；普通上游 DMS 不支持时要改用本仓库 fork。插件只提供 `virtualKeyboard` capability 时不需要 `ydotool`。

## 4. 启动并配置触摸交互

不要照搬 `y900-porting/configs/y900/niri/` 的全部内容；只参考通用片段（`no-kitty-ssd.kdl`、`dms/` 模板等）。输出名 `DSI-1`、`map-to-output "DSI-1"`、Y900 磁吸键盘/拍摄/注视配置都要删掉，换成本机 `niri msg outputs` 看到的输出名。

最小 niri 设置要点：

```kdl
layout {
    touch-resize-handles   // 触屏可抓边角调整窗口大小
}
gestures {
    touchscreen-edge-zone-width 13
    touchscreen-swipe {
        fingers 3
        horizontal-swipe "resize-column"
        // tap / tap-more / swipe-more-up/down 可按需绑定
    }
    // touchscreen-edge-swipe / touchscreen-corner-swipe 按本机习惯设置
}
```

- 会话：从显示管理器选择 `niri`，或在 TTY 由普通用户执行 `niri-session`；确保 `XDG_SESSION_TYPE=wayland`。然后启动 `dms`（或发行版的 `dms.service` user unit）；如果已有别的 shell（bar/锁屏），先停用以免抢 layer-shell/输入法。
- 触屏设备安全：可以先在一个嵌套 Wayland 会话或可切换 TTY 中测试 `niri --config`，确认能恢复再设为默认。不要直接替换唯一的系统显示管理器会话而不保留回退。
- 虚拟键盘：DMS 设置中启用 virtualKeyboard，选择停靠/悬浮；Fcitx5 必须运行，输入法候选栏由插件转发。没有 `virtualkeyboard` 输入协议/能力时按插件 README 安装 `ydotool`；连接实体键盘时插件可抑制自动弹出（是否可靠识别取决于驱动的 `keyboard_online`；不支持时仍按普通输入设备计数处理）。
- 触控逻辑分布：
  - **niri**：触摸手势、触点归属/取消、窗口启动/关闭 OpenMorph/Genie、最小化、整屏旋转；
  - **Dux Shell**：Dock 短点/长按/拖动排序、托盘滑动、手势 OSD、启动占位、控制中心触摸编辑、锁屏；
  - **Dux Files + dux-qml-common**：触屏文件选择/多选、单指滚动与长按阈值、拖拽中转；
  - **虚拟键盘 / Zones / Transfer Shelf**：悬浮键盘与 Fcitx5 候选、比例窗口分区、侧边剪贴板中转；
  - **可选 Network-Indicator、Wi-Fi QR、mark-shot**：按各自 README 装，不要求设备是 Y900。

## 5. 验证与回退

- 版本与依赖：`niri --version`、`dms version`、`dfiles version`、`dms doctor`（可用时）、`pacman -Qo /usr/bin/niri`、`pkg-config --modversion dux-qt-runtime`（若安装了 `.pc`）。
- 配置：`niri validate -c ~/.config/niri/config.kdl`；`niri msg outputs` 确认输出名；`dms ipc call` 检查 shell 活着。
- 触屏实机检查：单指滚动/点击、长按多选与取消、三指/边缘手势不泄漏到应用、Dock 短点/长按/拖动、虚拟键盘弹出/手动收起后不弹回、悬浮/停靠切换、Fcitx5 候选栏翻页、Dux Files 拖拽到 Transfer Shelf、Zones 拖动松手吸附、锁屏/恢复。没有触摸设备时只能用嵌套合成器做有限验证，**不要声称实机触控通过**。
- 日志：`journalctl --user -u dms -b`（若使用 unit）、`journalctl -u niri -b` 或会话日志；Wayland 协议错误优先看 `WAYLAND_DEBUG=1` 的有限片段，不要长时间全量刷屏。
- 回退：保留发行版原 `niri`/`dux-shell`/`dux-files` 包或 rootfs 快照；出问题先卸载自定义包/恢复原包并切换回原会话。不要覆盖系统仅有的启动路径；源码安装可先用 `cmake --install --prefix ~/.local` 试装，稳定后再装系统目录。

## 6. 给 harness 的交接格式

报告时写清：设备/内核（`uname -a`）、架构、发行版、桌面会话、选用的 release tag（或 `stack/desktop.json` commit）、每个安装包/源码仓的版本和 SHA-256、实际执行的命令、通过/失败的触控项目、回退是否可用。若某步因无触摸屏、非 Wayland、权限或架构缺包无法执行，明确写**阻塞**，不要用静态推理代替实机验收。
