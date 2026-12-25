# Y900 porting repository agent entry

For any Y900/TB522FU Linux install, update, verification or rollback task, read the harness playbook first:

- **[.agents/skills/y900-porting/SKILL.md](.agents/skills/y900-porting/SKILL.md)** — Y900/TB522FU 专用移植交接（主机/板端边界、路线 A/B、Y900 硬件/固件/内核、验收与回退）。
- **[.agents/skills/universal-touch-desktop/SKILL.md](.agents/skills/universal-touch-desktop/SKILL.md)** — **非 Y900** 的任意 Linux 平板/触摸屏（aarch64/x86_64）：在其它设备复现 niri + Dux Shell/Files/插件/虚拟键盘/触控交互；含 release 架构核对、源码编译、验证与回退。
- **[docs/REPRODUCE.md](docs/REPRODUCE.md)** — actionable commands (2.1–2.11); **[docs/BUILD.md](docs/BUILD.md)** — maintainer kernel/desktop release contract.
- **[top-level README](./README.md)** — line A (Y900 hardware +专用软件) vs line B (Universal).

Key rules:

- Never run board write/reboot commands from an ordinary host; confirm `uname -m = aarch64`, `/etc/tb522fu/board = lenovo-tb522fu`, and the actual block device before touching `boot_b`/`userdata`.
- Do not hardcode release date tags, userdata LBA/size, PARTUUID/root-id, RAM-size ZRAM thresholds, usernames, or private paths. Use `flash/arch/board/self-update.sh --plan` and parse each device's own GPT.
- **Y900 never compiles**: the Y900 tablet only receives prebuilt releases/packages, runs tests and captures logs. Never run `makepkg`, kernel/compiler builds or GitHub self-hosted runners on Y900. Builds run on GitHub-hosted Actions (preferred for releases; pass `changelog` in release notes) or on the maintainer workstation for small test builds deployed to Y900 for runtime testing. **Host fallback for releases:** if a needed fix (especially a kernel/charging fix) requires a new kernel and the GitHub-hosted build cannot compile or is unavailable, compile on the maintainer workstation; after compilation and integrity checks pass, publish the complete GitHub release from the host with the same contract as `loom10-build.yml` and a changelog, so the board still updates only through `self-update.sh`.
- **Test on Y900 through distribution only**: install/update on Y900 via pacman (`[y900]`/`[y900-local]` or `pacman -U` on release `.pkg.tar.zst`) or release `self-update.sh` for kernel — never scp/rsync over system files to simulate an install. Only after tests pass, delete test-created backups/temp files on Y900, then commit and push the verified changes to remote last.
- Kernel updates must include the same-release NPU/IRIS/camera/AON/PM3 companion assets; `self-update.sh` handles this automatically.
- **Batch landing first (2026-12-25)**: do not hold host-side code, recipes, packages or docs behind a single Y900 board check. Land everything that can be built/static-checked on the host into `main` immediately, mark unverified board items `pending-board` in CP/matrix/docs, and batch all ready packages into one cumulative GitHub-hosted `build-local.yml` release (prefer `package=auto` or one explicit comma list). The Y900 window is for one combined install/regression pass, not sequential per-item gating; after that pass, independent subsystems (audio, camera, charging telemetry, desktop UI) may run their validation in parallel, while only shared exclusive resources (pacman, reboot, media links, input injection) are serialized. Only update/fix a package individually after a real regression is found.
- Only touch `boot_b`/`userdata` on an unlocked B-slot device with verified backups. Never force-push, auto-publish, or trigger CI without explicit user authorization.
- Report unperformed board steps as blocked; never claim board validation without actual board output.
