> **警告：以下命令只允许在本机工作站（非 Y900）执行，严禁在 Y900 平板上运行 `makepkg` 编译。** 正式包请走 GitHub-hosted `build-local.yml` 发布预编译 release 后在板端 `sync_release_repo.py` 同步安装。

# dux-handwriting local D-Bus service

Local Zinnia + Tegaki Simplified Chinese handwriting recognizer used by the
Dux virtual keyboard (`org.fcitx.Fcitx5.Handwriting1.Recognize`).

The service is D-Bus activated on first use. It now exits after an idle
period so the ~42 MiB PSS model/process is released; the next recognition
call starts it again:

- default idle timeout: `120` seconds;
- override for testing: `DUX_HANDWRITING_IDLE_TIMEOUT=2 /usr/libexec/dux-handwriting-service`.

`PKGBUILD` expects the local `zinnia-0.07.tar.gz` and
`tegaki-zinnia-simplified-chinese-0.3.zip` source files alongside it (not
redistributed in this repository). Install with:

```bash
LC_ALL=C.UTF-8 LANG=C.UTF-8 makepkg -d -f --nocheck
LC_ALL=C.UTF-8 sudo pacman -U dux-handwriting-0.1.1-1-aarch64.pkg.tar.zst
```

The installed D-Bus service file is
`/usr/share/dbus-1/services/org.fcitx.Fcitx5.Handwriting.service`.
