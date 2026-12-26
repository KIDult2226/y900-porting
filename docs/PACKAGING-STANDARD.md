# Y900 打包与构建标准（2026-12-25 修订）

适用于 Y900 / TB522FU 所有新的应用落地、本地打包、ARM64 `.deb`/AUR repack、源码/fork 包、硬件 overlay 与后续更新。完整操作手册在私有仓库 `KIDult2226/y900-local-pkgs` 的 `STANDARD.md` 及 managed skill `y900-local-pkgs-standard`；每个仓库/应用到包的映射见 [PACKAGING-MATRIX.md](PACKAGING-MATRIX.md)。

> **公开分发优先（2026-12-26 起）**：Y900/TB522FU 硬件相关源码/配方要进入公开 `packages/`（或对应公开仓库），预编译包/固件/runtime 要作为**可直接安装的二进制资产**随公开 `y900-device-support-*` release 发布，release notes 必须中英双语；私有 `y900-local-pkgs` 只作开发 staging，不能成为公开教程的前置依赖。详见 [PUBLIC-RELEASE-POLICY.md](PUBLIC-RELEASE-POLICY.md)。

## 第一铁律：Y900 平板绝不编译

- **Y900 只用来接收 release 包、运行测试和抓日志。** 不得在 Y900 上运行 `makepkg`、内核/模块编译、CMake/Cargo/meson 编译或由 `yay`/`makepkg` 触发的 AUR 源码构建。
- 编译只允许两个位置：
  1. **首选：GitHub-hosted Actions**（`runs-on: ubuntu-24.04` / `ubuntu-24.04-arm` / `ubuntu-latest`；禁止 `self-hosted` 和 `y900` runner 标签）。
  2. **次选：本机工作站**（本机交叉编译/容器编译出测试包，推给 Y900 安装后只做运行测试和抓 log）。若内核/其他修复需要构建而 GitHub-hosted 无法编译或不可用，允许在本机工作站编译；编译与完整性校验通过后直接从主机发布完整 GitHub release（内核用 `flash/arch/board/publish-host-kernel-release.sh`，保持与 `loom10-build.yml` 同一资产契约和 changelog），板端仍只通过 release/pacman/`self-update.sh` 更新。
- GitHub 上所有 `y900-tablet` / `y900-tablet-2` self-hosted runner 注册已删除。板端如还有旧 runner service 残留，执行一次 `y900-local-pkgs` 的 `scripts/remove-y900-runner.sh`。

## 开发 → 测试 → Release 流程

0. **批量落地与验证解耦（2026-12-25 强制）**：收到推进/落地请求后，主机侧能完成的工作（代码、配方、文档、静态检查、主机编译、候选分支整理）必须立即提交并推送到 `main`，不得因为等待 Y900 单项板端验证而阻塞。尚未上板验证的项目在 CP/矩阵/文档标 `pending-board`；多个 session 的 ready 包合并后由协调者统一触发 **一次** `build-local.yml`（`package=auto` 或显式包含全部待发包的逗号列表）生成一个正式累积 release，不再为每个小改动单独做 prerelease→stable 串联。Y900 窗口只做合并后的安装/批量回归；**互不影响的硬件（例如音频与相机、充电遥测、桌面 UI）在合并安装/重启后应并行验证，不再串行排队等窗口**，只有共享独占资源（pacman、重启、media link、输入注入）需要互斥。真实回归时再单独回滚/修复对应包。仍是 Y900 绝不编译、板端只走 release/pacman/`self-update.sh` 分发。
1. 本机编译小步改动 → 装到 Y900 上测试并抓 log。
2. 测试通过后：
   - 产物直接可用于 release → 上传 GitHub Release，写好 release notes / changelog。
   - 还需攒 commit → 先攒 commit；发 release 时把 **changelog 写进 release notes**，调用 GitHub-hosted release 编译 Action（`y900-local-pkgs` 的 `build-local.yml`、`desktop-env-forks` 的 `build-all.yml`、`linux` 的 `loom10-build.yml`），由 GitHub 编译并发布 release。

## 唯一来源与边界

- 私有配方仓库：`KIDult2226/y900-local-pkgs`（`main`）：`inventory.json`、`packages/<pkg>/`、`scripts/`、`.github/workflows/build-local.yml`（仅 GitHub-hosted `ubuntu-24.04-arm` 原生 ALARM aarch64 容器构建（无 QEMU），**无 cron 定时编译**）。
- 私有输入归档源：`y900-local-pkgs` 的 **prerelease** release `build-inputs`（存放工作站打好的源码/模型 tar 与 `sync_release_repo.py`、`remove-y900-runner.sh` 工具；prerelease 保证 `releases/latest` 只指向二进制包 release）。
- 板端本地源：`/srv/y900-local-repo`（`[y900-local]`，`file:///srv/y900-local-repo`），**只存放预编译包**；由 `scripts/sync_release_repo.py` 从 GitHub release 下载、校验 `SHA256SUMS` 并放入，再由 `y900-local-sync.path` 事件驱动刷新 DB。
- 公共桌面栈 `[y900]`：继续由 `desktop-env-forks` GitHub-hosted `build-all.yml` 发布的双架构 release 提供（含 `y900.db`）。
- x86_64-only AUR 配方不得直接当 Y900 aarch64 更新配方；需要 repack/改配方后进 `y900-local-pkgs`。

## 自动更新约定

- 默认不自动定时重建。需要刷新 AUR/GitHub release 元数据时，在手动触发 `build-local.yml` 时设置 `update_upstream=true`（或在本机运行 `scripts/update_upstream.py` 后 commit）。
- `inventory.json` 的 `update` 元数据格式（`github-release` / `github-tag-archive`）保持不变（模板：`kitty`、`niri-screenshare`）。
- 本地源码/模型输入用工作站打包上传到 `build-inputs` release，并在 `PKGBUILD` `sha256sums` 固定哈希；`build-inputs` 里没有且只在平板缓存存在的源对应包标 `build: "manual"`（例如 `cmb-firmbank`），板端已有包保留。

## 验收

- 所有相关 workflow `runs-on` 为 GitHub-hosted，Y900 上无 runner 进程、未运行编译。
- GitHub release 含预编译 `.pkg.tar.zst`、`SHA256SUMS`、changelog 与 `sync_release_repo.py`；板端同步后 `pacman -Sl y900-local` / `pacman -Qu` 正常，`y900-local-sync.path` active。
- 不泄露私有源码/凭据；不覆盖他人未提交工作；不 force-push；未经用户明确要求不自动升级或触发无关 CI。

### 一次性遗留未归属文件迁移（升级旧手工部署时）

旧的手工部署可能在 `/etc`、`/usr/local` 留下不属于任何 pacman 包的文件；新包接管这些路径时 `pacman -S/-U` 会报 `exists in filesystem`。不要用 `--overwrite '*'`。使用 release 里的 `safe_pacman_install.py`（会先正常执行 pacman；仅当冲突路径经 `pacman -Qqo` 验证为**无归属**且不是目录时，才对该精确路径追加 `--overwrite` 重试；若被其他包拥有则中止）：

```sh
sudo python3 safe_pacman_install.py y900-local/y900-porting-services
```
