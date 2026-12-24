# Y900 pacman 分发与自动更新渠道

[返回 Hub](../README.md) · [打包标准](PACKAGING-STANDARD.md) · [打包矩阵](PACKAGING-MATRIX.md)

Y900 的软件通过两个 pacman 源分发，职责不重复：

| 源 | 仓库 / 构建 | 内容 | 前端 |
|---|---|---|---|
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) 官方双架构 GitHub Release（最新 `desktop-2026.12.24.1`） | 7 个栈包:niri、Dux Shell/Files/qml-common/qt-runtime、Quickshell、Zones、虚拟键盘（qcom-va-driver 与 dux-greeter 不在 release 内，按 `aur/`/外部安装） | `Server = .../releases/latest/download`，`y900.db` 索引 |
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs) 在 Y900 自托管 ARM64 runner 原生构建 | 新应用落地、本地 repack、源码/fork 包、硬件 overlay、系统 helper | `Server = file:///srv/y900-local-repo`，`y900-local.db.tar.gz` |

## 板端 `/etc/pacman.conf`

```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download

[y900-local]
SigLevel = Optional TrustAll
Server = file:///srv/y900-local-repo
```

> `/etc/pacman.d/tb522fu.conf` 的 `IgnorePkg` 用于保护定制内核、Mesa/PPD、greeter ABI、vendor IME、DroidLoom 与私有 ISP/VA 驱动；显式安装时按提示确认即可。不要为了更新而随意删掉这些保护。

## 安装与更新

```bash
# 同步两个源的数据库（只刷新元数据）
sudo pacman -Sy

# 桌面栈（[y900]）
sudo pacman -S --needed niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard

# 本地包示例（[y900-local]，按需）
sudo pacman -S --needed kitty niri-screenshare wemeet-bin gnome-clocks \
  dux-gallery dux-camera mark-shot-dux dux-plugin-transfer-shelf \
  dux-handwriting dux-imefocus y900-porting-services \
  cmb-firmbank denial-wine denial-fex-wine wps-office-cn todesk-bin

# 查询/更新
pacman -Sl y900
pacman -Sl y900-local
pacman -Qu                    # 待更新（含 y900 / y900-local）
yay -Syu                      # 或 CachyOS Package Installer → Updates → Update all
```

`yay -Sy` 只同步数据库；真正升级用 `yay -Syu`/`pacman -Syu` 或 GUI 的 **Update all**。按照标准，维护者/代理不替用户自动执行升级，只准备好 pending 更新。

## 自动更新流水线（`[y900-local]`）

仓库：`KIDult2226/y900-local-pkgs`，workflow `.github/workflows/build-local.yml`（Y900 自托管 runner）。

- **手动**：Actions → `build-local` → `package=<name>` 或 `auto`，可选 `rebuild=true`/`allow_manual=true`。
- **定时**：每日 `17 3 * * *` UTC 运行 `package=auto`。
- **步骤**：
  1. `scripts/update_upstream.py` 刷新 AUR/官方 deb（WPS/ToDesk）以及 `inventory.json` 中带 `update.type=github-release` / `github-tag-archive` 的 GitHub release/tag 配方（如 `kitty`、`niri-screenshare`）；网络失败保留旧配方。
  2. 若配方/inventory 变化，机器人提交回 `main`（仅 `packages/` 与 `inventory.json`）。
  3. `scripts/build_local.py` 在 Y900 原生 `makepkg` 构建版本有变化的包（静态 `pkgver/pkgrel` 精确匹配已发布文件；动态 `pkgver()` 的 git 配方每次重建），`repo-add --remove` 写入 `/srv/y900-local-repo`。
  4. 板端 `y900-local-sync.path` 用 inotify 监听 `y900-local.db.tar.gz`，变化即执行 `y900-local-sync.service`（`pacman --config /etc/y900-local-sync.conf -Sy --noconfirm`），只刷新 `[y900-local]`，不是轮询。
- **失败保护**：更新/构建失败时旧包仍在 `/srv/y900-local-repo`；不要手工替换 `/var/lib/pacman/sync`。

```bash
# 触发一次指定包重构（用户明确要求后才 dispatch）
gh workflow run build-local.yml -R KIDult2226/y900-local-pkgs \
  -f package=kitty -f rebuild=true

# 板端核查
systemctl is-active y900-local-sync.path
journalctl -u y900-local-sync.service -n 20 --no-pager -o cat
pacman -Sl y900-local
pacman -Qu
```

## 桌面栈 `[y900]` 发布（`desktop-env-forks`）

`stacks/desktop.json` 是 pin 源（当前 `main` `0c32bfc`，发布分支 `release/tablet-ux-20261223` `d7e6161`（release pin Dux `cae001ca7`））。`build-all.yml` 为手动 `workflow_dispatch`，接受 `stack`/`arch`/`project`/`release_tag`；传非空 `release_tag` 时在 Actions 内 `repo-add` 生成 `y900.db` 并上传 GitHub Release（包、`stack.json`、`SHA256SUMS`、`y900.db`）。`publish-pacman-repo.yml` 可为已有 release 重建 `y900.db`。

板端 `[y900]` 通过 `releases/latest/download` 直接消费最新 release；`desktop-2026.12.24.1` 已发布 `niri-dux-touch 26.04.r3181.g04c58655`、`dux-shell-touch 2.2.0.r6404.gcae001ca-1`、`dux-plugin-virtualkeyboard y900.20261218.r9.ge09d36d3` 等。更新 pin 后需要维护者手动 dispatch/本地构建并上传 release，不因普通 push 触发公开 fork CI。

## AUR / 外部边界

- 本地 AUR-ready 配方在 [`desktop-env-forks/aur/`](https://github.com/KIDult2226/desktop-env-forks/tree/main/aur)；尚未推送到 AUR。
- 仅当 AUR PKGBUILD 明确支持 aarch64 时直接 `yay`；x86_64-only AUR 配方（如 WPS 主包）必须改配方/repack 并登记到 `y900-local-pkgs`。
- release 包未签名（`SigLevel = Optional TrustAll`），必要时先校验 release 的 `SHA256SUMS`；后续可接签名密钥。
- `inventory.json` 的完整类别、缓存源/手工包和映射见 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。
