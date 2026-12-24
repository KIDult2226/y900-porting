# WPS Skia GPU compatibility wrapper (Y900/aarch64)

WPS Office's Linux ARM64 build skips GPU acceleration on Qualcomm Adreno because
`/sys/class/drm/renderD128/device` has no PCI vendor/device IDs. On Y900,
`apply.py` wraps WPS in a private `bwrap` mount namespace that exposes a fake
DRM PCI identity (`1002:1900`, an AMD ID present in WPS's bundled
`kpaintconfig`), and forces `-gfxhardware -forceskia` only in the document
component wrappers (`office6/{wps,et,wpp,wpspdf}`). The fusion host
`wpsoffice /prometheus` stays on Raster.

This is an unofficial workaround. The `/usr/bin` wrappers only enter the
`bwrap` mount namespace; they do not force flags on `wpsoffice /prometheus`.
WPS's fusion host therefore starts on Raster, while the per-document component
wrappers inject `-gfxhardware -forceskia`. Those document engines choose
`skia_egl` and map `/dev/dri/renderD128`, `libEGL` and `libskia`, without
paying the roughly 1 s EGL startup delay in the fusion host. WPS has no
official Adreno support; keep the rollback path in mind for heavy documents,
exports or crashes.

`apply.py` also replaces
`office6/resource/config/assocheck.sh` with a cached wrapper. The stock script
runs `gio info`, `gio mime`, `grep` and `awk` for 39 template suffixes on every
component start (about 200 processes / 0.5 s on Y900). After one successful
full check, the wrapper reuses `~/.local/state/wps-gpu/assocheck.ok` until a
relevant MIME/desktop association file, template directory or
`AppComponentMode` changes, then runs the saved original check again. The
original is kept as `/usr/local/share/wps-gpu-rollback/assocheck.sh.orig`.

## Install (package-managed)

Primary deployment is the private local recipe `packages/wps-office-cn` in
`KIDult2226/y900-local-pkgs` (pkgrel 2+). It embeds this overlay, builds on the
on GitHub-hosted `build-local.yml` (never on Y900), to a GitHub release; the tablet syncs prebuilt packages via `sync_release_repo.py` into
`/srv/y900-local-repo`; install/update through CachyOS Package Installer →
Updates → Update all. Do not run `install.sh` for normal deployment.

`install.sh` below is kept only as an emergency recovery path if package-owned
files are overwritten outside pacman. It requires `wps-office-cn`, `bubblewrap`
and `python3` and must run as root:

```bash
sudo ./configs/y900/system/wps-gpu/install.sh
```

The installer:

- installs `/usr/local/share/wps-gpu-apply/apply.py`;
- installs `/etc/pacman.d/hooks/wps-gpu.hook` (Install/Upgrade on
  `wps-office-cn` re-applies the wrappers automatically);
- creates `/usr/local/share/wps-gpu-drm/renderD128/device/{vendor,device,uevent}`;
- backs up and patches `/usr/bin/{wps,et,wpp,wpspdf}` to enter the `bwrap`
  namespace;
- backs up and wraps `/opt/kingsoft/wps-office/office6/{wps,et,wpp,wpspdf}` so
  document components receive `-gfxhardware -forceskia`;
- caches `assocheck.sh` after a successful association check (invalidated when
  MIME/desktop files, template files or `AppComponentMode` change);
- keeps all originals in `/usr/local/share/wps-gpu-rollback/`.

Logs: `/var/log/wps-gpu-apply.log`.

## Disable one launch

```bash
WPS_NO_GPU=1 /usr/bin/wps
```

The wrapper skips `bwrap` and WPS falls back to Raster rendering.

## Rollback

```bash
sudo /usr/local/share/wps-gpu-rollback/restore.sh
```

This restores the original package-owned `/usr/bin` wrappers, component
binaries and `assocheck.sh`. Exit and reopen WPS afterwards. Remove
`~/.local/state/wps-gpu/assocheck.ok` if needed. The user config backup made
before the first GPU test is `~/.config/Kingsoft/Office.conf.before-wps-gpu`
if needed.

## After a WPS update

The pacman hook automatically re-applies the wrappers after
`wps-office-cn` install/upgrade. If WPS updates itself outside
pacman or the hook does not match a future package layout, run:

```bash
sudo python3 /usr/local/share/wps-gpu-apply/apply.py
```

and inspect `/var/log/wps-gpu-apply.log`. If the wrapper layout changed, WPS
should remain launchable in its normal Raster mode.
