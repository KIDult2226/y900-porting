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
FLAGS = '-gfxhardware -forceskia'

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

def prelude(name):
    return ("if [ \"${WPS_GPU_WRAPPED:-0}\" != 1 ] && [ \"${WPS_NO_GPU:-0}\" != 1 ] "
            "&& command -v bwrap >/dev/null 2>&1 && [ -d " + '/usr/local/share/wps-gpu-drm' + " ]; then\n"
            "    export WPS_GPU_WRAPPED=1\n"
            "    exec bwrap --dev-bind / / --bind /usr/local/share/wps-gpu-drm /sys/class/drm -- /usr/bin/" + name + " \"$@\"\n"
            "fi\n")

def patch_wrapper(name, text):
    if 'WPS_GPU_WRAPPED' in text:
        return None, 'already-patched'
    lines = text.splitlines(keepends=True)
    if not lines or not lines[0].startswith('#!'):
        raise RuntimeError('not a script: ' + name)
    body = lines[0] + prelude(name) + ''.join(lines[1:])
    if name in ('wps', 'et', 'wpp'):
        if '#gOptExt=-multiply' in body:
            body = body.replace('#gOptExt=-multiply', 'gOptExt="' + FLAGS + '"', 1)
        elif 'gOptExt=' in body:
            # replace a line assigning gOptExt
            out = []
            done = False
            for line in body.splitlines(keepends=True):
                if not done and line.startswith('gOptExt='):
                    out.append('gOptExt="' + FLAGS + '"\n')
                    done = True
                else:
                    out.append(line)
            body = ''.join(out)
        else:
            log('warning: no gOptExt line in /usr/bin/' + name + '; child wrapper still forced')
    elif name == 'wpspdf':
        if 'office6/${gApp} /prometheus "$@"' in body:
            body = body.replace('office6/${gApp} /prometheus "$@"',
                                'office6/${gApp} /prometheus ' + FLAGS + ' "$@"')
        if 'office6/${gApp} "$@"' in body:
            body = body.replace('office6/${gApp} "$@"',
                                'office6/${gApp} ' + FLAGS + ' "$@"')
    return body, 'patched'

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
