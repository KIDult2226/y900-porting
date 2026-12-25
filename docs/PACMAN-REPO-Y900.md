# Y900 pacman 分发与更新渠道

[返回 Hub](../README.md) · [打包标准](PACKAGING-STANDARD.md) · [打包矩阵](PACKAGING-MATRIX.md)

> **Y900 绝不编译**：平板只安装二进制 pacman 仓库包或预编译 `.pkg.tar.*`，从不运行 `makepkg` 或 AUR 源码构建（不在 Y900 上跑 `yay` 构建源码包）。编译首选 GitHub-hosted Actions，次选本机工作站（测试包推给平板安装测试）。

Y900 的软件通过两个 pacman 二进制源分发：

| 源 | 仓库 / 构建方式 | 内容 | 前端 |
|---|---|---|---|
| `[y900]` | [`desktop-env-forks`](https://github.com/KIDult2226/desktop-env-forks) GitHub-hosted `build-all.yml` 发布的双架构 Release（latest 以 Releases 为准，不写死 tag） | 7 个栈包：`niri-dux-touch`、`dux-shell-touch`、`dux-files-touch`、`dux-qt-runtime-git`、`quickshell-git`、`dux-plugin-zones`、`dux-plugin-virtualkeyboard` | `Server = .../releases/latest/download`，`y900.db` 索引 |
| `[y900-local]` | 私有 [`y900-local-pkgs`](https://github.com/KIDult2226/y900-local-pkgs) GitHub-hosted `build-local.yml` 构建的预编译 GitHub release，由 `sync_release_repo.py` 同步到平板 | 新应用落地、repack、源码/fork 包、硬件 overlay、系统 helper | `Server = file:///srv/y900-local-repo` |

## 板端 `/etc/pacman.conf`

```ini
[y900]
SigLevel = Optional TrustAll
Server = https://github.com/KIDult2226/desktop-env-forks/releases/latest/download

[y900-local]
SigLevel = Optional TrustAll
Server = file:///srv/y900-local-repo
```

> `y900-porting-services` 等包更新到含旁路/充电后端的新版本后，把 `y900-porting-services` 的 `.pkg.tar.zst` 由 `sync_release_repo.py` 放入 `/srv/y900-local-repo` 再 `pacman -S` 安装即可。

## 安装与更新（全部只装预编译包）

```bash
sudo pacman -Sy
sudo pacman -S --needed niri-dux-touch dux-shell-touch dux-files-touch \
  dux-qt-runtime-git quickshell-git dux-plugin-zones dux-plugin-virtualkeyboard

# 本地包按需（[y900-local] 已有预编译包时）
sudo pacman -S --needed kitty niri-screenshare wemeet-bin gnome-clocks \
  dux-gallery dux-camera mark-shot-dux dux-plugin-transfer-shelf \
  dux-handwriting dux-imefocus y900-porting-services \
  cmb-firmbank denial-wine denial-fex-wine wps-office-cn todesk-bin

pacman -Qu                    # 查看待更新
# GUI：CachyOS Package Installer → Updates → Update all
```

不在 `[y900]`/`[y900-local]` 里的包：
- 官方 ALARM 仓库包直接用 `sudo pacman -S <pkg>`（仓库提供预编译 aarch64 包）。
- AUR 源码包**不要在 Y900 上用 `yay`/`makepkg` 编译**；在 GitHub-hosted Action 或本机工作站编成 `.pkg.tar.zst` 后传到平板 `sudo pacman -U`（或登记到 `y900-local-pkgs` 走 release 流程）。AUR `-bin` 包也要先核对有 aarch64 预编译二进制再装。

## `[y900-local]` GitHub-hosted 构建 → 板端同步流水线

仓库：`KIDult2226/y900-local-pkgs`（正式 release 为累积式：继承上一稳定 release 中未重建的包；板端只需同步 `releases/latest`），workflow `.github/workflows/build-local.yml`（`runs-on: ubuntu-24.04-arm`（GitHub-hosted 原生 arm64），**无定时 schedule**）。

- 触发：`workflow_dispatch`，输入 `package`（`auto` 或包名）、`release_tag`（非空才发布 release）、`changelog`（写入 release notes）、`rebuild`、`allow_manual`、`update_upstream`（需要刷新上游配方元数据时才设 `true`）。
- 构建：GPG 校验 ALARM aarch64 rootfs 容器内原生 arm64 `makepkg`（GitHub-hosted `ubuntu-24.04-arm`，无 QEMU）（`scripts/build_container.sh` → `scripts/build_local.py`），缺源时从私有 prerelease `build-inputs` 拉取工作站打包的源码/模型输入；runner 上 `repo-add` 生成 `y900-local.db.tar.gz` 与 `SHA256SUMS`。
- 板端接收（零编译）：
  ```sh
  # 板端（有 token 时直接下载；脚本在 release 资产或 build-inputs release 中）
  sudo --preserve-env=GH_TOKEN python3 ./sync_release_repo.py --tag y900-local-YYYYMMDD
  # 或本机 gh release download 后 scp 到板端：sudo python3 ./sync_release_repo.py --from-dir ./rel
  ```
  `sync_release_repo.py` 校验 `SHA256SUMS`，放入新预编译包、清理同包旧版本（保留 release 之外的 manual 包如 `cmb-firmbank`）并 `repo-add` 索引预编译包（仅建库，不编译），更新 `y900-local.db.tar.gz` 后由 `y900-local-sync.path` 自动 `pacman -Sy` 刷新 `[y900-local]`。

```bash
gh workflow run build-local.yml -R KIDult2226/y900-local-pkgs \
  -f package=kitty -f rebuild=true -f release_tag=y900-local-<date> -f changelog="- kitty 更新"

# 板端核查
systemctl is-active y900-local-sync.path
journalctl -u y900-local-sync.service -n 20 --no-pager -o cat
pacman -Sl y900-local
pacman -Qu
```

## 桌面栈 `[y900]` 发布（`desktop-env-forks`）

`stacks/desktop.json` 是 pin 源。`build-all.yml` 为 GitHub-hosted 手动 `workflow_dispatch`（`ubuntu-24.04` / `ubuntu-24.04-arm`），输入 `stack`/`arch`/`project`/`release_tag`/`changelog`；传非空 `release_tag` 时生成 `y900.db` 并发布包含双架构包、`stack.json`、`SHA256SUMS` 和 changelog 的 GitHub Release。每次 release 包含 `stacks/desktop.json` 当前 pin 对应的 7 个双架构包（具体版本以 release 资产与 `stack.json` 为准，不写死）；旧 dated release 与旧 `arch-kit` 已清理。板端 `[y900]` 用 `releases/latest/download` 自动跟随最新 release，无需在板端编译。

## 板端残留 runner 清理

GitHub 上 Y900 的 self-hosted runner 注册已全部删除。平板联网后执行一次：

```sh
# 从 build-inputs release 或仓库 checkout 获取 remove-y900-runner.sh
sudo bash remove-y900-runner.sh
```
