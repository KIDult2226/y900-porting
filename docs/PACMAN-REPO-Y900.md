# Y900 免板端构建更新渠道（GitHub Release pacman repo）

> **2026-12-23 起的新落地标准**：所有 Y900 新应用落地、本地打包、ARM64 repack、源码/fork 包与后续更新统一走私有仓库 `KIDult2226/y900-local-pkgs`，流程见 [PACKAGING-STANDARD.md](PACKAGING-STANDARD.md)。本页的 `[y900]` 仅保留为 `desktop-env-forks` 双架构桌面栈的既有发布源；新本地包进入 `[y900-local]`。

目标：编译只在 GitHub Actions / 主机完成；平板只 `yay`/`pacman` 同步并安装预编译 `.pkg.tar.zst`。

## 自动流水线

仓库：`KIDult2226/desktop-env-forks`（`main` `49f89aa`）

1. `build-all.yml`（手动 `workflow_dispatch`）接受 `stack`、`arch`、`project`、`release_tag`：
   - `arch=both`/`arm64` 时构建 x86_64/aarch64 包；
   - 传非空 `release_tag` 时在 Actions 内用 Arch 容器 `repo-add` 生成 `y900.db`，创建/更新 GitHub Release 并上传所有包、`stack.json`、`SHA256SUMS`、`y900.db`；
   - 例（仅在自己 fork / 有权限时手动触发，不要日常触发）：
     ```bash
     gh workflow run build-all.yml -R KIDult2226/desktop-env-forks \
       -f stack=desktop -f arch=both -f project=all \
       -f release_tag=desktop-2026.12.22.1
     ```
2. `publish-pacman-repo.yml` 可在不重编译的情况下重建已有 Release 的 `y900.db`（手动 `workflow_dispatch -f tag=...`，或 `release: published` 自动触发）。
3. 已发布 `desktop-2026.12.19.3` 附 `y900.db`；当前 `main` pin（`49f89aa`）已更新到 Dux `8a010c8b` 等，需最新包时按上面手动构建。

## Y900 板端配置

`/etc/pacman.conf`（在 `[core]` 前）：

```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download
```

更新/查询：

```bash
pacman -Sy
yay -Ss niri-dux-touch  # 查看仓库版本（当前 release 为 26.04.r3249.g862eabef-1）
yay -Si niri-dux-touch
```

安装/升级预编译包（优先用当前栈包名；旧 release 的 `dux-qt-base-git` 与 `dux-qt-runtime-git` 提供同一依赖）：

```bash
yay -S niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard
# 若当前仓库包含独立 qml-common 包：
# yay -S dux-qml-common-touch
```

说明：

- `yay -Sy` 只同步数据库；真正安装用 `yay -S <包名>`（或 `pacman -S`；`yay -Syu` 更新全系统）。
- 板端 `/etc/pacman.d/tb522fu.conf` 的 `IgnorePkg` 如保留，用于保护定制桌面栈不被官方源覆盖；显式 `yay -S <包名>` 出现 IgnorePkg 提示按确认即可。
- 当前发布未签名：`SigLevel = Optional TrustAll`；要改 `Required` 需要签名密钥与 `.db.sig`/包签名。
- 本地 AUR 风格配方在 `desktop-env-forks/aur/`（`niri-dux-desktop-bin` 只下载并解包预编译 release；`yay -Bi .` 不编译源码）；日常更新直接用 `[y900]` 仓库即可。
- release `desktop-2026.12.19.3` 的包基于较早 main；当前 `stacks/desktop.json` pin 见 [UNIVERSAL.md](UNIVERSAL.md) 与 [BUILD.md](BUILD.md)。
