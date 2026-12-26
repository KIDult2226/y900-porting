#!/usr/bin/python3 -I
"""Regression: an owned hold stays held across PPS attachment renumbering."""
import pathlib
import runpy
import tempfile

SCRIPT = pathlib.Path(__file__).resolve().parents[1] / 'usr/local/libexec/y900-bypass-bar'
ns = runpy.run_path(str(SCRIPT))
g = ns['snapshot'].__globals__

with tempfile.TemporaryDirectory() as d:
    b = pathlib.Path(d)
    for name in ('module', 'usb', 'glink', 'partner', 'typec', 'ucsi', 'bat'):
        (b / name).mkdir()
    (b / 'arch-root').write_text('board=lenovo-tb522fu\n')
    (b / 'module' / 'initstate').write_text('live\n')
    ctl = b / 'ctl'
    ctl.write_text('#!/bin/sh\nexit 0\n')
    ctl.chmod(0o755)
    (b / 'usb' / 'online').write_text('1\n')
    (b / 'glink' / 'lenovo_charge_behaviour').write_text('auto [inhibit-charge]\n')
    (b / 'glink' / 'lenovo_probe').write_text('ack inhibit-charge input_suspend=0\n')

    real_path = pathlib.Path

    def fake_path(value):
        if str(value) == '/etc/y900-arch-root':
            return b / 'arch-root'
        return real_path(value)

    class Result:
        returncode = 0

    class Subprocess:
        @staticmethod
        def run(*args, **kwargs):
            return Result()

    old_key = '100085-94204811e6a8428e846d5f96b4f01b51'
    g.update(
        Path=fake_path,
        MODULE=b / 'module',
        CTL=ctl,
        GLINK=b / 'glink',
        USB=b / 'usb',
        PARTNER=b / 'partner',
        TYPEC=b / 'typec',
        UCSI=b / 'ucsi',
        BAT=b / 'bat',
        ownership=lambda: (f'y900-charge-hold@connected-{old_key}-49087.service', 'held', 0, old_key),
        service_state=lambda unit: 'active',
        attachment_key=lambda ino: '100120-7bf4b2e790244aeea1c2d91fbd304e93',
        installed=lambda: True,
        supply=lambda ino: '',
        subprocess=Subprocess,
    )

    state = ns['snapshot']()
    assert state['state'] == 'held', state
    assert state['action'] == 'off', state

    # During the 1-2 s PPS outage the snapshot reports changing, not held.
    (b / 'usb' / 'online').write_text('0\n')
    state = ns['snapshot']()
    assert state['state'] == 'changing', state

print('PASS: bypass snapshot keeps owned hold visible across attachment renumbering')
