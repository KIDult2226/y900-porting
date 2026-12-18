# Y900 免板端构建更新渠道(GitHub Release pacman repo)

目标:编译只在 GitHub Actions 完成;主机和平板都不编译源码。Actions 产物发布为 GitHub Release,并把 `y900.db` 一起上传;Y900 只需 Yay/pacman 同步并安装预编译 `.pkg.tar.zst`。

## 自动流水线

仓库:`KIDult2226/desktop-env-forks`

1. `build-all.yml`(手动 `workflow_dispatch`)接受 `stack`、`arch`、`project`、`release_tag`:
   - `arch=both`/`arm64` 时构建 x86_64/aarch64 包;
   - 传非空 `release_tag` 时在 Actions 内用 Arch 容器 `repo-add` 生成 `y900.db`,创建/更新 GitHub Release 并上传所有包、`stack.json`、`SHA256SUMS`、`y900.db`;
   - 例:
     ```bash
     gh workflow run build-all.yml -R KIDult2226/desktop-env-forks \
       -f stack=desktop -f arch=both -f project=all \
       -f release_tag=desktop-2026.12.19.1
     ```
2. `publish-pacman-repo.yml` 可在不重编译的情况下重建已有 Release 的 `y900.db`(手动 `workflow_dispatch -f tag=...`,或 `release: published` 自动触发)。
3. 当前 `desktop-2026.12.18.1` 的 `y900.db` 已由 Actions run [`50310087407`](https://github.com/KIDult2226/desktop-env-forks/actions/runs/50310087407) 生成并上传(2026-12-18)。

## Y900 板端配置(已写入)

`/etc/pacman.conf`(在 `[core]` 前):

```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download
```

更新/查询:

```bash
pacman -Sy              # 或 sudo yay -Sy
yay -Ss niri-dux-touch  # 查看仓库版本(当前 26.04.r3239.g06e3a5b6-1)
yay -Si niri-dux-touch
```

安装/升级预编译包(不会在板上编译):

```bash
yay -S niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-base-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard
```

说明:
- `yay -Sy` 只同步数据库;真正安装用 `yay -S <包名>`(或 `pacman -S`; `yay -Syu` 更新全系统)。
- 板端 `/etc/pacman.d/tb522fu.conf` 的 `IgnorePkg` 仍保护定制桌面栈不被官方源覆盖;显式 `yay -S <包名>` 如出现 IgnorePkg 提示按确认即可。即使保留 ignore,显式指定的包和依赖会按 y900 仓库版本处理。
- 当前发布未签名:`SigLevel = Optional TrustAll`;要改为 `Required` 需要正式签名密钥及 `.db.sig`/包签名(见 `desktop-env-forks/BUILD-ARM64.md`)。
- 本地备份了 AUR 风格配方:`/home/kidult226/.config/aur-local/y900-desktop/aur/`;其中 `niri-dux-desktop-bin` 只下载并解包预编译 release,`yay -Bi .` 也不编译源码;但日常更新直接用 `[y900]` 仓库即可。
- 旧配置备份:`/etc/pacman.conf.bak-y900-repo-20261218`。
