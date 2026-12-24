# Y900 porting repository agent entry

For any Y900/TB522FU Linux install, update, verification or rollback task, read the harness playbook first:

- **[.agents/skills/y900-porting/SKILL.md](.agents/skills/y900-porting/SKILL.md)** — host/board boundary, route A (existing Arch self-update) vs route B (from stock Android), release/asset verification, SKU invariants, safety gates, rollback and evidence format.
- **[docs/REPRODUCE.md](docs/REPRODUCE.md)** — actionable commands (2.1–2.11); **[docs/BUILD.md](docs/BUILD.md)** — maintainer kernel/desktop release contract.
- **[top-level README](./README.md)** — line A (Y900 hardware +专用软件) vs line B (Universal).

Key rules:

- Never run board write/reboot commands from an ordinary host; confirm `uname -m = aarch64`, `/etc/tb522fu/board = lenovo-tb522fu`, and the actual block device before touching `boot_b`/`userdata`.
- Do not hardcode release date tags, userdata LBA/size, PARTUUID/root-id, RAM-size ZRAM thresholds, usernames, or private paths. Use `flash/arch/board/self-update.sh --plan` and parse each device's own GPT.
- Kernel updates must include the same-release NPU/IRIS/camera/AON/PM3 companion assets; `self-update.sh` handles this automatically.
- Only touch `boot_b`/`userdata` on an unlocked B-slot device with verified backups. Never force-push, auto-publish, or trigger CI without explicit user authorization.
- Report unperformed board steps as blocked; never claim board validation without actual board output.
