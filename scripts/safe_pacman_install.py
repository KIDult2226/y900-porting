#!/usr/bin/env python3
"""Safely install/upgrade y900-local packages with pacman.

One-time migration helper: when a package now ships files that existed as
unowned leftovers from older manual installs, pacman refuses the transaction
("exists in filesystem"). This helper runs pacman normally first and only
re-runs with --overwrite for exact conflicting paths that are:
  1. unowned by every package (verified with `pacman -Qqo`), and
  2. not directories.
Any conflict owned by another package aborts without overwriting.

Usage:
  sudo python3 safe_pacman_install.py y900-local/y900-porting-services
  sudo python3 safe_pacman_install.py /srv/y900-local-repo/pkg-1.0-1-aarch64.pkg.tar.zst
"""
import os
import re
import subprocess
import sys

CONFLICT_RE = re.compile(r"^(?:[^:\s]+:\s+)?(/.*?) exists in filesystem(?: \(owned by ([^)]+)\))?$")
PKG_EXTS = (".pkg.tar.zst", ".pkg.tar.xz", ".pkg.tar.gz", ".pkg.tar")


def owner(path: str) -> str | None:
    r = subprocess.run(
        ["pacman", "-Qqo", path], capture_output=True, text=True,
        env={**os.environ, "LC_ALL": "C"},
    )
    return r.stdout.strip() if r.returncode == 0 else None


def main() -> int:
    if os.geteuid() != 0:
        print("run as root (sudo python3 safe_pacman_install.py ...)", file=sys.stderr)
        return 2
    specs = sys.argv[1:]
    if not specs:
        print(__doc__)
        return 2
    local_files = all(s.endswith(PKG_EXTS) or s.endswith(".pkg.tar.*") for s in specs)
    base = ["pacman", "-U" if local_files else "-S", "--noconfirm", "--needed"]
    env = {**os.environ, "LC_ALL": "C"}

    def invoke(extra: list[str]):
        return subprocess.run(base + extra + specs, text=True, capture_output=True, env=env)

    r = invoke([])
    if r.returncode == 0:
        sys.stdout.write(r.stdout)
        return 0
    out = r.stdout + r.stderr

    conflicts = []
    for line in out.splitlines():
        m = CONFLICT_RE.match(line.strip())
        if m:
            conflicts.append((m.group(1), m.group(2)))

    if not conflicts:
        sys.stdout.write(r.stdout)
        sys.stderr.write(r.stderr)
        return r.returncode

    unowned: list[str] = []
    for path, owned in conflicts:
        if owned:
            print(f"ERROR: {path} exists and is owned by package {owned}; refusing to overwrite", file=sys.stderr)
            sys.stdout.write(r.stdout)
            sys.stderr.write(r.stderr)
            return 1
        actual_owner = owner(path)
        if actual_owner:
            print(f"ERROR: {path} is owned by package {actual_owner}; refusing to overwrite", file=sys.stderr)
            return 1
        if os.path.isdir(path) and not os.path.islink(path):
            print(f"ERROR: {path} is a directory; refusing to overwrite", file=sys.stderr)
            return 1
        unowned.append(path)

    print(f"adopting {len(unowned)} unowned leftover path(s) into package ownership:")
    for path in unowned:
        print(f"  {path}")
    extra: list[str] = []
    for path in unowned:
        extra += ["--overwrite", path]
    r2 = invoke(extra)
    if r2.returncode != 0:
        sys.stdout.write(r2.stdout)
        sys.stderr.write(r2.stderr)
        return r2.returncode
    sys.stdout.write(r2.stdout)
    for path in unowned:
        if not owner(path):
            print(f"WARNING: {path} is still unowned after install", file=sys.stderr)
    print("installed:", " ".join(specs))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
