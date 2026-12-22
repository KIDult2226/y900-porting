# WPS Skia GPU compatibility wrapper (Y900/aarch64)

WPS Office's Linux ARM64 build skips GPU acceleration on Qualcomm Adreno because
`/sys/class/drm/renderD128/device` has no PCI vendor/device IDs. On Y900,
`apply.py` wraps WPS in a private `bwrap` mount namespace that exposes a fake
DRM PCI identity (`1002:1900`, an AMD ID present in WPS's bundled
`kpaintconfig`), and passes `-gfxhardware -forceskia` to both the
`wpsoffice /prometheus` launcher and the `wps`/`et`/`wpp`/`wpspdf` component
processes.

This is an unofficial workaround. It makes WPS choose `skia_egl` and map
`/dev/dri/renderD128`, `libEGL` and `libskia`, but WPS has no official Adreno
support; keep the rollback path in mind for heavy documents, exports or crashes.

## Install

Requires `wps-office-cn`, `bubblewrap` and `python3` on the tablet. Run as root:

```bash
sudo ./configs/y900/system/wps-gpu/install.sh
```

The installer:

- installs `/usr/local/share/wps-gpu-apply/apply.py`;
- installs `/etc/pacman.d/hooks/wps-gpu.hook` (Install/Upgrade/Reinstall on
  `wps-office-cn` re-applies the wrappers automatically);
- creates `/usr/local/share/wps-gpu-drm/renderD128/device/{vendor,device,uevent}`;
- backs up and patches `/usr/bin/{wps,et,wpp,wpspdf}` and
  `/opt/kingsoft/wps-office/office6/{wps,et,wpp,wpspdf}`, keeping originals in
  `/usr/local/share/wps-gpu-rollback/`.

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

This restores the original package-owned `/usr/bin` wrappers and component
binaries. Exit and reopen WPS afterwards. The user config backup made before
the first GPU test is `~/.config/Kingsoft/Office.conf.before-wps-gpu` if needed.

## After a WPS update

The pacman hook automatically re-applies the wrappers after
`wps-office-cn` install/upgrade/reinstall. If WPS updates itself outside
pacman or the hook does not match a future package layout, run:

```bash
sudo python3 /usr/local/share/wps-gpu-apply/apply.py
```

and inspect `/var/log/wps-gpu-apply.log`. If the wrapper layout changed, WPS
should remain launchable in its normal Raster mode.
