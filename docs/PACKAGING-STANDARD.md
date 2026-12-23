# Y900 打包标准（2026-12-24 起持续适用）

适用于 Y900 / TB522FU 所有新的应用落地、本地打包、ARM64 `.deb`/AUR repack、源码/fork 包、硬件 overlay 与后续更新。详细操作手册在私有仓库 `KIDult2226/y900-local-pkgs` 的 `STANDARD.md` 及 managed skill `y900-local-pkgs-standard`；每个仓库/应用到包的映射与更新路径见 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。

## 边界

- 私有配方/构建仓库：`KIDult2226/y900-local-pkgs`（`main`）；清单 `inventory.json`；配方 `packages/<pkg>/`；脚本 `scripts/`；workflow `.github/workflows/build-local.yml`。
- 板端发布源：`/srv/y900-local-repo`，`[y900-local]`，数据库 `y900-local.db.tar.gz`；桌面栈 `[y900]` 继续由 `desktop-env-forks` 双架构 release 提供。
- `KIDult2226/desktop-env-forks` 的 `[y900]` 继续只作为双架构桌面栈的既有发布源，不重复搬移；新落地包仍登记到私有仓库。
- x86_64-only AUR 配方不得直接作为 Y900 aarch64 更新配方；必须改配方/repack 后进私有仓库。

## 自动更新约定

- AUR/官方 `.deb` repack 走 `scripts/update_upstream.py` 的既有逻辑。
- 指向 GitHub release 资产的配方，在 `inventory.json` 条目加：
  ```json
  "update": {
    "type": "github-release",
    "repo": "KIDult2226/<repo>",
    "tag_regex": "^y900-.*",
    "asset_regex": "^<asset>-.*\\.tar\\.xz$",
    "pkgver_group": 1,
    "tag_var": "_release_tag",
    "asset_var": "_release_asset"
  }
  ```
  并在 PKGBUILD 用 `_release_tag`/`_release_asset` 构造 release URL；更新器下载到 `~/.cache/y900-daily/apps/<pkg>/`、算 SHA-256、更新 PKGBUILD/`inventory.json`。当前模板：`kitty`。
- 跟随 GitHub tag 源码包的配方用 `"type": "github-tag-archive"`（模板：`niri-screenshare`）。
- 缓存源/私有硬件包（`local_sources`、`build: manual`）不能伪装自动更新；按各 `BUILD.md` 刷新缓存、版本和 hash 后手工/带 `allow_manual` 构建。
- 网络操作必须带超时/有限重试；网络失败保留旧配方和旧包；更新器失败不能让 workflow 发布半更新。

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
