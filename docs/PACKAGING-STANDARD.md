# Y900 新落地打包标准（2026-12-23 起强制）

适用于 Y900 / TB522FU 所有新的应用落地、本地打包、ARM64 `.deb`/AUR repack、源码/fork 包、硬件 overlay 与后续更新。详细操作手册在私有仓库 `KIDult2226/y900-local-pkgs` 的 `STANDARD.md` 及 managed skill `y900-local-pkgs-standard`。

## 边界

- 私有配方/构建仓库：`KIDult2226/y900-local-pkgs`（`main`）；清单 `inventory.json`；配方 `packages/<pkg>/`；脚本 `scripts/`；workflow `.github/workflows/build-local.yml`。
- 板端发布源：`/srv/y900-local-repo`，`[y900-local]`，数据库 `y900-local.db.tar.gz`。
- `KIDult2226/desktop-env-forks` 的 `[y900]` 继续只作为双架构桌面栈的既有发布源，不重复搬移；新落地包仍登记到私有仓库。
- x86_64-only AUR 配方不得直接作为 Y900 aarch64 更新配方；必须改配方/repack 后进私有仓库。

## 标准流程

1. **盘点并登记**：查 `inventory.json`，确定 `repack` / `local-source` / `fork-source` / `local-overlay` / `manual` / `aur` / `upstream-release` / `desktop-env-forks`；记录 upstream、pin、补丁和私有产物路径。
2. **配方**：`packages/<pkg>/` 放 `PKGBUILD`、补丁、`.install`、桌面项/systemd 单元；同步 `inventory.json`。大二进制/私有源码不进 git；不可在 runner 重建的硬件包标 `build: "manual"`。
3. **自动更新**：官方 `.deb`/AUR 镜像配方用 `scripts/update_upstream.py`；先查 AUR RPC 版本，未变不 clone；网络操作必须有超时/重试；失败保留旧配方和旧包。
4. **ARM64 构建发布**：只在 Y900 自托管 runner（`self-hosted,linux,aarch64,y900`）原生 `makepkg`；`build-local.yml` 手动/auto 构建；`repo-add --remove` 发布到 `/srv/y900-local-repo`。不得用主机 x86 冒充 ARM64 包；失败不得污染已发布包。更新元数据由 workflow 提交并 `git push origin HEAD:main`。
5. **板端同步**：`[y900-local]` 使用 `Server = file:///srv/y900-local-repo`。`y900-local-sync.path` 用 inotify 监听 `y900-local.db.tar.gz`（事件驱动，不是轮询），触发 `y900-local-sync.service` 执行 `pacman --config /etc/y900-local-sync.conf -Sy --noconfirm`，只刷新 `y900-local` sync DB。不要手动替换 `/var/lib/pacman/sync` 数据库；失败看 `journalctl -u y900-local-sync.service`。
6. **GUI 更新**：CachyOS Package Installer → Updates → Update all；`pacman -Qu <pkg>` 验证更新 pending。除用户明确要求外不自动升级。

## 验收

- workflow success；`pacman -Sl y900-local` 列出新版本；`pacman -Qu <pkg>` 显示预期 pending。
- `y900-local-sync.path` active 且触发日志成功；旧失败包仍可用。
- `inventory.json`/配方/README/notes 同步；不泄露私有源码/凭据；不覆盖他人未提交工作；不 force-push；不为普通改动触发无关公开 fork CI。
