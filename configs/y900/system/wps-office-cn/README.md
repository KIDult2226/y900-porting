# WPS Office CN aarch64 local package recipe

`PKGBUILD` repackages the official WPS 365 ARM64 `.deb` into a single
`wps-office-cn` package for Y900. The proprietary `.deb` is not stored in this
repository; `makepkg` downloads the pinned URL and verifies its SHA-256.

Build on the tablet/ARM64 host (or in an aarch64 container) with a UTF-8 locale
so Chinese resource paths are preserved:

```bash
LC_ALL=C.UTF-8 LANG=C.UTF-8 makepkg -d -f --nocheck
LC_ALL=C.UTF-8 LANG=C.UTF-8 sudo pacman -U wps-office-cn-12.1.2.30327-1-aarch64.pkg.tar.zst
```

The recipe keeps Writer/Sheets/Slides/PDF, removes the bundled xiezuo component
and old bundled `libstdc++`, libjpeg, freetype and `cef/libm`, injects
`XMODIFIERS=@im=fcitx`, `QT_IM_MODULE=fcitx`, `QT_QPA_PLATFORM=xcb` into the
four `/usr/bin` wrappers, and adds `custom-wps-office.xml` MIME associations.

For GPU acceleration on Y900 see the sibling [`../wps-gpu/`](../wps-gpu/README.md)
wrapper and pacman hook.
