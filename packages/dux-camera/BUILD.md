# dux-camera local package

`dux-camera` source tree is maintained at `~/Y900/repos/dux-camera` (local git repo).
Source snapshots are hosted as `dux-camera-src.tar.zst` on the private prerelease
release **`build-inputs`** in `KIDult2226/y900-local-pkgs`; `PKGBUILD` pins its
SHA-256 and `scripts/stage_sources.py` downloads it on the build machine.

**NEVER build on the Y900 tablet.** Y900 only installs built packages, runs tests
and captures logs. Release builds run on GitHub-hosted Actions
(`build-local.yml`, `ubuntu-24.04` + QEMU ALARM aarch64 container).

## Regenerate source archive after a dux-camera commit (on the workstation, no compilation)

```sh
# Run on the workstation. Packages source + dux-qml-common submodule at commit $COMMIT.
python3 - <<'PY'
import subprocess, tarfile, io, shutil, tempfile, hashlib
from pathlib import Path

COMMIT = "9a662ca"  # set to target git commit (pkgver uses rev-list --count and short hash)
repo = Path.home() / "Y900/repos/dux-camera"
full = subprocess.check_output(["git", "-C", str(repo), "rev-parse", COMMIT], text=True).strip()
count = subprocess.check_output(["git", "-C", str(repo), "rev-list", "--count", full], text=True).strip()
short = subprocess.check_output(["git", "-C", str(repo), "rev-parse", "--short", full], text=True).strip()
tmp = Path(tempfile.mkdtemp(prefix="dux-camera-src-"))
raw = tmp / "raw"; raw.mkdir()
subprocess.run(f"git -C {repo} archive --format=tar {full} | tar -xf - -C {raw}", shell=True, check=True)
tree = tmp / "dux-camera"; raw.rename(tree)
# submodule dux-qml-common at recorded gitlink
sub = repo / "dux-qml-common"
gitlink = subprocess.check_output(["git", "-C", str(repo), "ls-tree", full, "dux-qml-common"], text=True).split()[2]
dst = tree / "dux-qml-common"
shutil.rmtree(dst, ignore_errors=True); dst.mkdir()
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(["git", "-C", str(sub), "archive", "--format=tar", gitlink]))) as tf:
    tf.extractall(dst, filter="data")
out = Path("/tmp/dux-camera-src.tar.zst")
subprocess.run(["tar", "--zstd", "-cf", str(out), "-C", str(tmp), "dux-camera"], check=True)
print("sha256:", hashlib.sha256(out.read_bytes()).hexdigest())
print("pkgver:", f"0.1.0.r{count}.g{short}")
PY

# Upload updated input archive to the private prerelease (prerelease so releases/latest is unaffected).
gh release upload build-inputs -R KIDult2226/y900-local-pkgs --clobber /tmp/dux-camera-src.tar.zst
```

Then update `sha256sums` and `pkgver`/`pkgrel` in `PKGBUILD`, and `pkgver`/`pkgrel` in
`inventory.json` (run `python3 scripts/validate_inventory.py`).

## Release build & install on Y900

Build on GitHub-hosted Action (with changelog in release notes):

```sh
gh workflow run build-local.yml -R KIDult2226/y900-local-pkgs \
  -f package=dux-camera -f rebuild=true -f release_tag=y900-local-<date> \
  -f changelog="- dux-camera: <变更说明>"
```

Or small test build on the workstation (non-tablet ARM64 build environment), push the
`.pkg.tar.zst` to Y900 to install and run tests. Y900 receives a released build with:

```sh
sudo --preserve-env=GH_TOKEN python3 ./sync_release_repo.py --tag y900-local-<date>
# then CachyOS Package Installer → Updates → Update all
```

Runtime needs `braun`, `dux-qt-runtime` and Qt6 Quick; Iris hardware recording auto-detects `/dev/videoN` by sysfs name `qcom-iris-encoder` (override with `DUXCAMERA_ENCODER_DEVICE`); IFE980 FD adds VFE nodes and can shift the node number. Proprietary stock camera algorithm libraries are not
packaged (stock Meishe helper `native/meishe.c` loads user-provided stock libs
under `~/.local/share/dux-camera/stock` only if prepared by the user).

`plugins/duxcameraplugin/Makefile` includes Qt6 private headers (`QtQuick/$(QT_VER)`,
etc.) because `CameraPreview` uses `QSGPlainTexture` to keep one persistent
`QRhiTexture` updated from the SHM ring; Qt6 development headers from
`qt6-declarative` provide them on the board/container.

r31 (commit 9a662ca) changes: latest-only frame consumption with async
single-slot effects; GPU-ISP preview by default (CPU denoise/beauty/bokeh off,
legacy schema-1 settings migrated to off); `CameraPreview` polls the SHM ring
on a timer and reuses one `QSGPlainTexture`; broker frame sends are
non-blocking and photos decode/Meishe run off the hardware reader thread;
hardware JPEG reads stop at EOI; v4l2 YUY2 / NV12 / Meishe NV21 conversions
run in parallel; DroidLoom clients without `Configure` never receive the
unknown `Focused` reply.
