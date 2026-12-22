#!/usr/bin/python3
"""Apply/refresh WPS Skia GPU wrapper after WPS package updates."""
import glob
import os
import shutil
import stat
import sys
import time

ROOT = os.environ.get("WPS_GPU_TEST_ROOT", "")
def R(path):
    return (ROOT + path) if ROOT else path

FAKE = R('/usr/local/share/wps-gpu-drm')
BACKUP = R('/usr/local/share/wps-gpu-rollback')
LOG = R('/var/log/wps-gpu-apply.log')
WRAPPERS = ['wps', 'et', 'wpp', 'wpspdf']
COMPONENTS = ['wps', 'et', 'wpp', 'wpspdf']
FLAGS = '-gfxhardware -forceskia'  # for document component processes only
ASSOCHECK = '/opt/kingsoft/wps-office/office6/resource/config/assocheck.sh'
ASSOCHECK_MARK = 'WPS_GPU_ASSOCHECK_CACHE'

def log(msg):
    line = time.strftime('%Y-%m-%d %H:%M:%S ') + msg + '\n'
    try:
        os.makedirs(os.path.dirname(LOG), exist_ok=True)
        with open(LOG, 'a') as f:
            f.write(line)
    except Exception:
        pass

def make_fake_drm():
    dev = os.path.join(FAKE, 'renderD128', 'device')
    os.makedirs(dev, exist_ok=True)
    for name, value in [
        ('vendor', '0x1002\n'),
        ('device', '0x1900\n'),
        ('uevent', 'DRIVER=freedreno\nPCI_ID=1002:1900\n'),
    ]:
        with open(os.path.join(dev, name), 'w') as f:
            f.write(value)
    for root, dirs, files in os.walk(FAKE):
        os.chmod(root, 0o755)
        for name in files:
            os.chmod(os.path.join(root, name), 0o644)

def assocheck_wrapper():
    return r'''#!/bin/bash
# WPS_GPU_ASSOCHECK_CACHE v1
# Cache a successful WPS association check.  The stock script spawns
# ~200 gio/grep/awk processes (39 template suffixes) on every component start.
unset XDG_DATA_HOME
appdir="${1:-}"
templatedir="$appdir/asso_template"
if [ ! -d "$templatedir" ]; then
    echo "asso_template not found"
    exit 1
fi
orig="/usr/local/share/wps-gpu-rollback/assocheck.sh.orig"
if [ ! -f "$orig" ]; then
    echo "assocheck original missing" >&2
    exit 1
fi
mimelist=(".pptx" ".ppt" ".pptm" ".pps" ".pot" ".potm" ".potx" ".ppsx" ".dps" ".dpsx" ".dpt" ".dptx" ".dpss" ".dpso" ".xlsx" ".xls" ".xlsm" ".xlt" ".xltm" ".xltx" ".et" ".etx" ".ett" ".ettx" ".ets" ".eto" ".docx" ".docm" ".doc" ".dot" ".dotm" ".dotx" ".wps" ".wpsx" ".wpss" ".wpso" ".wpt" ".wptx" ".rtf")

fushion=""
confpath="$HOME/.config/Kingsoft/Office.conf"
if [ -r "$confpath" ]; then
    while IFS= read -r line || [ -n "$line" ]; do
        if [[ $line == *AppComponentMode=* ]]; then
            fushion="${line##*AppComponentMode=}"
            fushion="${fushion%$'\r'}"
            break
        fi
    done < "$confpath"
fi

marker_dir="${XDG_STATE_HOME:-$HOME/.local/state}/wps-gpu"
marker="$marker_dir/assocheck.ok"
cache_ok=0
if [ -r "$marker" ]; then
    marker_val=$(<"$marker")
    if [ "$marker_val" = "v1|$fushion" ]; then
        cache_ok=1
        paths=(
            "$HOME/.config/mimeapps.list"
            "$HOME/.local/share/applications/mimeapps.list"
            "$HOME/.local/share/applications/mimeinfo.cache"
            "$HOME/.local/share/applications/defaults.list"
            "$HOME/.local/share/applications"
            "$HOME/.local/share/mime/mime.cache"
            "/etc/xdg/mimeapps.list"
            "/usr/share/applications/mimeapps.list"
            "/usr/share/applications/mimeinfo.cache"
            "/usr/share/applications/defaults.list"
            "/usr/share/mime/mime.cache"
            "/usr/share/mime/packages/custom-wps-office.xml"
            "/usr/local/share/applications"
            "/usr/share/applications"
            "/usr/share/mime"
            "/usr/share/mime/packages"
            "$templatedir"
        )
        IFS=: read -r -a data_dirs <<< "${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
        for d in "${data_dirs[@]}"; do
            [ -n "$d" ] || continue
            paths+=("$d/applications" "$d/applications/mimeapps.list" "$d/applications/mimeinfo.cache" "$d/applications/defaults.list" "$d/mime/mime.cache" "$d/mime" "$d/mime/packages")
            for f in wps-office-prometheus.desktop wps-office-wps.desktop wps-office-et.desktop wps-office-wpp.desktop wps-office-pdf.desktop; do
                paths+=("$d/applications/$f")
            done
        done
        IFS=: read -r -a config_dirs <<< "${XDG_CONFIG_DIRS:-/etc/xdg}"
        for d in "${config_dirs[@]}"; do
            [ -n "$d" ] || continue
            paths+=("$d" "$d/mimeapps.list" "$d/defaults.list")
        done
        for f in wps-office-prometheus.desktop wps-office-wps.desktop wps-office-et.desktop wps-office-wpp.desktop wps-office-pdf.desktop; do
            paths+=("$HOME/.local/share/applications/$f")
        done
        for desk in ${XDG_CURRENT_DESKTOP//:/ }; do
            desk="${desk,,}"
            paths+=("$HOME/.config/${desk}-mimeapps.list" "/etc/xdg/${desk}-mimeapps.list")
        done
        for p in "${paths[@]}"; do
            if [ -e "$p" ] && [ "$p" -nt "$marker" ]; then
                cache_ok=0
                break
            fi
        done
        if [ "$cache_ok" -eq 1 ]; then
            for suffix in "${mimelist[@]}"; do
                if [ ! -f "$templatedir/wps${suffix}" ]; then
                    cache_ok=0
                    break
                fi
            done
        fi
    fi
fi
if [ "$cache_ok" -eq 1 ]; then
    exit 0
fi

out=$(bash "$orig" "$@")
rc=$?
if [ -n "$out" ]; then
    printf '%s\n' "$out"
fi
if [ "$rc" -eq 0 ] && [ -z "$out" ]; then
    mkdir -p "$marker_dir" 2>/dev/null
    tmp="${marker}.tmp.$$"
    if printf 'v1|%s\n' "$fushion" > "$tmp" 2>/dev/null; then
        mv -f "$tmp" "$marker" 2>/dev/null || rm -f "$tmp"
    fi
fi
exit "$rc"
'''

def apply_assocheck():
    path = R(ASSOCHECK)
    orig = os.path.join(BACKUP, 'assocheck.sh.orig')
    if not os.path.exists(path):
        log('missing assocheck ' + path)
        return
    try:
        current = open(path, 'rb').read().decode('utf-8', 'replace')
    except Exception as exc:
        log('read failed ' + path + ': ' + str(exc))
        return
    desired = assocheck_wrapper()
    if ASSOCHECK_MARK not in current:
        # Fresh package original: preserve it for cache misses and rollback.
        shutil.copy2(path, orig)
        os.chmod(orig, stat.S_IMODE(os.stat(path).st_mode))
    elif not os.path.exists(orig):
        log('assocheck wrapper without original backup: ' + path)
        return
    elif current == desired:
        log('assocheck wrapper up to date')
        return
    tmp = path + '.wps-gpu-new'
    with open(tmp, 'w') as f:
        f.write(desired)
    os.chmod(tmp, stat.S_IMODE(os.stat(path).st_mode))
    os.replace(tmp, path)
    log('patched assocheck ' + path)

def clear_assocheck_markers():
    if ROOT:
        return
    for pat in ('/home/*/.local/state/wps-gpu/assocheck.ok', '/root/.local/state/wps-gpu/assocheck.ok'):
        for p in glob.glob(pat):
            try:
                os.remove(p)
                log('cleared assocheck cache ' + p)
            except OSError:
                pass

def prelude(name):
    return ("if [ \"${WPS_GPU_WRAPPED:-0}\" != 1 ] && [ \"${WPS_NO_GPU:-0}\" != 1 ] "
            "&& command -v bwrap >/dev/null 2>&1 && [ -d " + '/usr/local/share/wps-gpu-drm' + " ]; then\n"
            "    export WPS_GPU_WRAPPED=1\n"
            "    exec bwrap --dev-bind / / --bind /usr/local/share/wps-gpu-drm /sys/class/drm -- /usr/bin/" + name + " \"$@\"\n"
            "fi\n")

def patch_wrapper(name, text):
    # Only enter the fake-DRM mount namespace here.  The fusion host
    # (wpsoffice /prometheus) stays on Raster so its window opens immediately;
    # the document component wrappers below force Skia GPU per child process.
    if 'WPS_GPU_WRAPPED' in text:
        return None, 'already-patched'
    lines = text.splitlines(keepends=True)
    if not lines or not lines[0].startswith('#!'):
        raise RuntimeError('not a script: ' + name)
    return lines[0] + prelude(name) + ''.join(lines[1:]), 'patched'

def apply_usr_wrappers():
    bindir = os.path.join(BACKUP, 'bin')
    os.makedirs(bindir, exist_ok=True)
    for name in WRAPPERS:
        path = R('/usr/bin/' + name)
        if not os.path.exists(path):
            log('missing wrapper ' + path)
            continue
        current = open(path, 'rb').read().decode('utf-8', 'replace')
        backup = os.path.join(bindir, name)
        if 'WPS_GPU_WRAPPED' in current:
            if not os.path.exists(backup):
                # cannot safely reconstruct originals; leave current in place
                log('already patched without backup: ' + path)
                continue
            source = open(backup, 'rb').read().decode('utf-8', 'replace')
        else:
            # fresh package version: preserve it as the rollback original
            shutil.copy2(path, backup)
            os.chmod(backup, stat.S_IMODE(os.stat(path).st_mode))
            source = current
        try:
            new_text, reason = patch_wrapper(name, source)
        except Exception as exc:
            log('skip ' + path + ': ' + str(exc))
            continue
        if new_text is None:
            log('wrapper ' + name + ': ' + reason)
            continue
        mode = stat.S_IMODE(os.stat(path).st_mode)
        tmp = path + '.wps-gpu-new'
        with open(tmp, 'w') as f:
            f.write(new_text)
        os.chmod(tmp, mode)
        os.replace(tmp, path)
        log('patched wrapper /usr/bin/' + name)

def component_wrapper(name):
    return ('#!/bin/bash\n'
            'exec -a "$0" /opt/kingsoft/wps-office/office6/' + name + '.real "$@" ' + FLAGS + '\n')

def apply_components():
    base = R('/opt/kingsoft/wps-office/office6')
    for name in COMPONENTS:
        path = os.path.join(base, name)
        real = path + '.real'
        orig = os.path.join(BACKUP, name + '.bin.orig')
        if not os.path.exists(path):
            log('missing component ' + path)
            continue
        try:
            data = open(path, 'rb').read(256)
        except Exception as exc:
            log('read failed ' + path + ': ' + str(exc))
            continue
        is_wrapper = data.startswith(b'#!/bin/bash')
        if is_wrapper:
            # ensure the wrapper points at the .real binary and has current flags
            if os.path.exists(real):
                desired = component_wrapper(name)
                current = open(path, 'rb').read().decode('utf-8', 'replace')
                if current != desired:
                    mode = stat.S_IMODE(os.stat(path).st_mode)
                    tmp = path + '.wps-gpu-new'
                    open(tmp, 'w').write(desired)
                    os.chmod(tmp, mode)
                    os.replace(tmp, path)
                    log('refreshed component wrapper ' + name)
            else:
                log('component wrapper without real binary: ' + path)
            continue
        # Fresh ELF from package update (or upstream binary). Back it up, move to .real, wrap it.
        shutil.copy2(path, orig)
        os.chmod(orig, stat.S_IMODE(os.stat(path).st_mode))
        if os.path.lexists(real):
            os.remove(real)
        os.replace(path, real)
        mode = stat.S_IMODE(os.stat(real).st_mode)
        with open(path, 'w') as f:
            f.write(component_wrapper(name))
        os.chmod(path, 0o755)
        log('wrapped component ' + path)

def write_restore():
    restore = os.path.join(BACKUP, 'restore.sh')
    content = '''#!/bin/sh
set -e
for f in wps et wpp wpspdf; do
    if [ -f /usr/local/share/wps-gpu-rollback/bin/$f ]; then
        install -m755 /usr/local/share/wps-gpu-rollback/bin/$f /usr/bin/$f
    fi
done
for f in wps et wpp wpspdf; do
    if [ -f /usr/local/share/wps-gpu-rollback/$f.bin.orig ]; then
        rm -f /opt/kingsoft/wps-office/office6/$f
        install -m755 /usr/local/share/wps-gpu-rollback/$f.bin.orig /opt/kingsoft/wps-office/office6/$f
        rm -f /opt/kingsoft/wps-office/office6/$f.real
    fi
done
if [ -f /usr/local/share/wps-gpu-rollback/assocheck.sh.orig ]; then
    install -m755 /usr/local/share/wps-gpu-rollback/assocheck.sh.orig /opt/kingsoft/wps-office/office6/resource/config/assocheck.sh
fi
echo restored WPS wrappers and component binaries
'''
    with open(restore, 'w') as f:
        f.write(content)
    os.chmod(restore, 0o755)

def main():
    try:
        os.makedirs(BACKUP, exist_ok=True)
        make_fake_drm()
        apply_usr_wrappers()
        apply_components()
        apply_assocheck()
        clear_assocheck_markers()
        write_restore()
        log('apply complete')
        print('WPS GPU wrapper applied')
        return 0
    except Exception as exc:
        log('apply failed: ' + repr(exc))
        print('WPS GPU wrapper apply failed: ' + str(exc), file=sys.stderr)
        return 1

if __name__ == '__main__':
    sys.exit(main())
