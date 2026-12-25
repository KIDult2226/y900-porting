#!/usr/bin/env python3
"""Generate a stock-XML DAX3 speaker candidate for host/offline testing."""
from hashlib import sha256
from math import cos, exp, sin, pi
from pathlib import Path
import json
import os
import shutil
import struct
import sys
import xml.etree.ElementTree as ET

import numpy as np

HERE = Path(__file__).resolve().parent
# Private Y900 project root (contains factory-audio-76/ and cp91/). The vendor
# XML, DAX graph, IR fixtures and speaker130 helpers are not redistributed.
PRIVATE = Path(os.environ.get('Y900_AUDIO_PRIVATE', str(HERE.parent / 'private')))
PROJECT = PRIVATE
CP91 = PRIVATE / 'cp91'
FX = CP91 / 'fx-reverse'
XML = Path(os.environ.get('Y900_DAX_XML', str(PROJECT / 'factory-audio-76/etc/dolby/dax-default.xml')))
XML_SHA = 'dbbc298f890bf928e42c569c358cd4e1b3460deaf245af6a93ee76d1c9da324b'
BASE_GRAPH = Path(os.environ.get('Y900_STUDIO2_JSON', str(CP91 / 'studio2/build/studio2.json')))
RATE, SIZE, HOP = 48000, 1024, 256
SINK = 'alsa_output.platform-sound.HiFi__Speaker__sink'
NODE = 'y900.internal.stockdax'
PLUGIN = 'y900_stockdax'
LV2 = 'http://lsp-plug.in/plugins/lv2/'
IR_SOURCES = {
    'speaker_landscape': Path(os.environ.get(
        'Y900_IR_LANDSCAPE',
        str(CP91 / 'speaker120/irs/y900-speaker-media-fbdb3834e6.irs'))),
    'speaker_game': Path(os.environ.get(
        'Y900_IR_GAME',
        str(CP91 / 'speaker120/irs/y900-speaker-game-87a78d40be.irs'))),
}
SPEAKER130 = Path(os.environ.get('Y900_SPEAKER130', str(CP91 / 'speaker130')))
IR_SHA = {
    'speaker_landscape': '3a3b61f68c295fcacf5ebc5504ccfb4285aeda7a9de3e8fd46b7ad6f7e8888a4',
    'speaker_game': None,
}


def linear(db):
    return 10 ** (db / 20)


def alpha(ms):
    return 1 - exp(-1000 * HOP / (ms * RATE))


def attr(node, key):
    v = node.get(key)
    if v is None:
        raise ValueError(f'missing {key} on {node.tag}')
    return v


def fields(data):
    out = {}
    for e in data:
        if len(e):
            out[e.tag] = {
                'attrs': dict(e.attrib),
                'children': [dict(x.attrib) for x in e],
            }
        else:
            out[e.tag] = dict(e.attrib)
    return out


def complex_response(data, side):
    words = np.fromstring(attr(data.find('complex-equalizer-tuning-' + side), 'value'), sep=',', dtype=int)
    assert words.shape == (155,) and words[0] == 0
    z = (words[1::2] + 1j * words[2::2]) / 32767
    assert np.all(z[[4, 5, 6, 7, 8, 9, 14, 15]] == 1)
    centres = np.r_[(np.arange(4) + .5) * 93.75,
                    375 + (np.arange(4) + .5) * 187.5,
                    (np.arange(3, 64) + .5) * 375]
    gains = z[np.r_[0:4, 10:14, 16:77]]
    assert np.all(np.abs(gains) <= 1) and gains[0] == gains[-1] == 1
    return centres, gains


def tuning_tables(root, tuning_name):
    endpoint = root.find(f'tuning[@name="{tuning_name}"][@endpoint_type="speaker"]')
    if endpoint is None:
        raise ValueError(f'No speaker tuning {tuning_name}')
    data = endpoint.find('data')
    assert endpoint.get('tuned_rate') == str(RATE) and endpoint.get('output_channels') == '2'

    def value(key):
        return attr(data.find(key), 'value')

    def band(key):
        e = data.find('virtual-bass-' + key + '-freqs')
        return [int(attr(e, 'frequency_low')), int(attr(e, 'frequency_high'))]

    regs = []
    for b in data.findall('regulator-tuning/band_regulator'):
        regs.append((int(attr(b, 'frequency')), int(attr(b, 'threshold_low')) / 16,
                     int(attr(b, 'threshold_high')) / 16, int(attr(b, 'isolated_band') == 'true')))
    assert len(regs) == 20 and all(low < high for _, low, high, _ in regs)

    words = list(map(int, value('bass-mbdrc-tuning').split(',')))
    assert len(words) == 80
    lows = []
    for i in range(0, len(words), 10):
        enable, _, _, _, _, level, gain, attack, release, _ = words[i:i + 10]
        assert enable == 1 and level < 0 and gain <= 0 and attack > 0 and release > 0
        lows.append((level / 16, -gain / 16, alpha(attack), alpha(release)))

    # Keep the existing VBE analytic-engine mapping as a documented approximation.
    src, mix = band('src'), band('mix')
    wet = data.find('virtual-bass-subgains')
    subgains = [int(attr(wet, f'harmonic_{h}')) / 16 for h in (2, 3, 4)]

    def coeffs(freq, high):
        w = 2 * pi * freq / RATE
        for k in range(4):
            a = sin(w) * cos(pi * (2 * k + 1) / 16)
            b = (1 + cos(w) if high else 1 - cos(w)) / (2 * (1 + a))
            yield (b, -2 * b if high else 2 * b, -2 * cos(w) / (1 + a), (1 - a) / (1 + a))

    carrier = pi * sum(src) / RATE
    knee = int(value('regulator-timbre-preservation')) / 16
    slope = int(value('regulator-distortion-slope')) / 16
    assert 0 < slope <= 1 and 0 < knee <= 1
    vb = list(map(int, value('virtual-bass-compressor-tuning').split(',')))
    assert len(vb) == 7 and vb[0] in (0, 1) and vb[2] < 0

    ceq_enabled = data.find('complex-equalizer-enable')
    if ceq_enabled is not None and attr(ceq_enabled, 'value') == 'true':
        ceqs = [complex_response(data, s) for s in ('left', 'right')]
        assert np.array_equal(ceqs[0][1], ceqs[1][1]) and not ceqs[0][1].imag.any()
        centres, ceq_g = ceqs[0]
        bins = np.fft.rfftfreq(SIZE, 1 / RATE)
        ceq = np.interp(bins, centres, ceq_g.real)
    else:
        ceq = np.ones(SIZE // 2 + 1)
    sib = [np.fromstring(attr(data.find('regulator-sibilance-suppress-amounts-' + s), 'value'), sep=',') / 16
           for s in ('left', 'right')]
    assert len(sib[0]) == 6 and np.array_equal(sib[0], sib[1])

    audio_opt = [(int(attr(b, 'frequency')), int(attr(b, 'gain_left')) / 16,
                  int(attr(b, 'gain_right')) / 16)
                 for b in data.findall('audio-optimizer-bands/band_optimizer')]
    assert len(audio_opt) == 20 and all(l == r for _, l, r in audio_opt)

    return dict(
        name=tuning_name, data=data, regs=regs, lows=lows, src=src, mix=mix,
        subgains=subgains, carrier=carrier, knee=knee, slope=slope, vb=vb,
        ceq=ceq, sib=sib[0], audio_opt=audio_opt,
        source=list(coeffs((src[1] - src[0]) / 2, False)),
        mix_filters=list(coeffs(mix[0], True)) + list(coeffs(mix[1], False)),
    )


def ir_file(tuning):
    name = tuning['name']
    if name in IR_SOURCES and IR_SOURCES[name].exists():
        p = IR_SOURCES[name]
        if IR_SHA.get(name):
            assert sha256(p.read_bytes()).hexdigest() == IR_SHA[name]
        return p
    # Portrait / all-zero AO: a flat minimum-phase IR.
    if all(g == 0 for _, g, _ in tuning['audio_opt']):
        out = HERE / 'build/portrait-flat.irs'
        imp = np.zeros((4096, 2), dtype='<f4')
        imp[0] = 1.0
        data = imp.tobytes()
        fmt = struct.pack('<HHIIHHH', 3, 2, RATE, RATE * 8, 8, 32, 0)
        chunks = (b'fmt ' + struct.pack('<I', len(fmt)) + fmt +
                  b'fact' + struct.pack('<II', 4, len(imp)) +
                  b'data' + struct.pack('<I', len(data)) + data)
        out.write_bytes(b'RIFF' + struct.pack('<I', 4 + len(chunks)) + b'WAVE' + chunks)
        return out
    raise ValueError('No AO IR source for ' + tuning['name'])


def graph_for(tuning, profile):
    def pval(key):
        e = profile.find(key)
        if e is None:
            raise ValueError('missing profile field ' + key)
        return attr(e, 'value')

    limiter = None
    for node in json.loads(BASE_GRAPH.read_text())['nodes']:
        if node.get('name') == 'peak':
            limiter = node['control']
            break
    if limiter is None:
        raise ValueError('No limiter in CP200 base graph')
    assert limiter['th'] == linear(-1.5)

    def toggled(key, default=True):
        e = tuning['data'].find(key)
        if e is None:
            return default
        return attr(e, 'value') == 'true'

    dec = pval('surround-decoder-enable') == 'true'
    surround_boost = int(pval('surround-boost'))
    virtualizer = pval('virtualizer-enable') == 'true'
    controls = dict(
        Regulator=int(toggled('regulator-enable', True)),
        Bass=int(toggled('bass-mbdrc-enable', True)),
        ComplexEQ=int(toggled('complex-equalizer-enable', True)),
        DeEss=int(toggled('regulator-sibilance-suppress-enable', True)),
        Level=int(pval('volume-leveler-enable') == 'true'),
        Dialog=int(pval('dialog-enhancer-enable') == 'true'),
        Space=int(dec and (surround_boost > 0 or virtualizer)),
        VolMax=int(pval('volmax-boost')) / 16,
        PreReg=0, Reserve=0, Anchor=0,
    )
    vb_on = int(pval('virtual-bass-process-enable') == 'true')
    nodes = [
        dict(type='ladspa', name='first', plugin=PLUGIN, label='y900_partials',
             control=dict(H2=vb_on, H3=vb_on, H4=vb_on)),
        dict(type='builtin', name='fir0', label='convolver',
             config=dict(filename='media.irs', channel=0, blocksize=128, gain=1.0)),
        dict(type='builtin', name='fir1', label='convolver',
             config=dict(filename='media.irs', channel=1, blocksize=128, gain=1.0)),
        dict(type='ladspa', name='dyn', plugin=PLUGIN, label=PLUGIN, control=controls),
        dict(type='lv2', name='peak', plugin=LV2 + 'limiter_stereo', control=dict(limiter)),
    ]
    links = [
        dict(output='first:Output L', input='fir0:In'),
        dict(output='first:Output R', input='fir1:In'),
        dict(output='fir0:Out', input='dyn:Input L'),
        dict(output='fir1:Out', input='dyn:Input R'),
        dict(output='first:Output L', input='dyn:Reference L'),
        dict(output='first:Output R', input='dyn:Reference R'),
        dict(output='dyn:Output L', input='peak:in_l'),
        dict(output='dyn:Output R', input='peak:in_r'),
    ]
    return dict(nodes=nodes, links=links,
                inputs=['first:Input L', 'first:Input R'],
                outputs=['peak:out_l', 'peak:out_r'])


def build(tuning_name='speaker_landscape', profile_name='Music'):
    if sha256(XML.read_bytes()).hexdigest() != XML_SHA:
        raise ValueError('Wrong vendor DAX XML')
    root = ET.parse(XML).getroot()
    tuning = tuning_tables(root, tuning_name)
    profile_root = root.find(f'profile[@name="{profile_name}"]/data/endpoint_type[@id="speaker"]')
    if profile_root is None:
        raise ValueError('No speaker endpoint: ' + profile_name)
    profile = profile_root

    def pv(key):
        e = profile.find(key)
        if e is None:
            raise ValueError('missing profile field ' + key)
        return e.get('value')

    # Match Studio2's local detector/limiter shape unless the XML gives a value.
    diag_db = int(pv('dialog-enhancer-amount')) * .6
    nominal_db = int(pv('volmax-boost')) / 16
    program_db = int(pv('volume-leveler-out-target')) / 16
    surround_boost = int(pv('surround-boost'))
    # Preserve the existing 0.055 side-reflection coefficient at the vendor
    # Movie boost (49 = 3.0625 dB). Music/Dynamic have boost 0 and stay dry;
    # game uses boost 96 (6 dB) and scales to 0.108. This is a local stereo
    # surround approximation, not Dolby's private virtualizer renderer.
    surround_gain = .055 * surround_boost / 49.0
    if surround_boost == 0 and pv('virtualizer-enable') == 'true':
        surround_gain = .055
    vb = tuning['vb']
    wet_release = 1 - exp(-1000 / (RATE * vb[5]))
    b0, a1, a2 = (np.array([265962279, -531901772, 263511889], dtype=float) / (1 << 28))

    def row(values):
        return '{' + ', '.join(f'{x:.9g}' for x in values) + '}'

    def rows(items):
        return '{\n' + ''.join(
            '    {' + ', '.join(f'{x:.15g}' for x in r) + '},\n' for r in items) + '}'

    (HERE / 'build').mkdir(exist_ok=True)
    (HERE / 'build/native').mkdir(exist_ok=True)
    (HERE / 'build/arm64').mkdir(exist_ok=True)
    (HERE / 'build/tuning.h').write_text(f'''/* Generated from Android vendor 76: {tuning_name} */
#define N {SIZE}
#define HOP {HOP}
#define RATE {RATE}
#define REG_ATTACK {alpha(20):.12g}
#define REG_RELEASE {alpha(100):.12g}
#define SLOPE {tuning['slope']:.12g}
#define KNEE {tuning['knee']:.12g}
#define VB_LEVEL {linear(vb[2] / 16):.15g}
static const double complex step = {cos(tuning['carrier']):.15g} + I * {sin(tuning['carrier']):.15g};
static const float harmonic[3] = {{{', '.join(str(linear(db - 18)) for db in tuning['subgains'])}}};
static const struct coeff source[4] = {rows(tuning['source'])};
static const struct coeff mix[8] = {rows(tuning['mix_filters'])};
static const struct reg regulator[20] = {rows(tuning['regs'])};
static const struct bass low[8] = {rows(tuning['lows'])};
''')
    # In the current loom10 Linux chain there is no kernel 100 Hz guard; use a
    # flat detector weight. Keep hp_b0/hp_a1/hp_a2 for reserve.h compatibility
    # (Reserve is disabled in the stock graph).
    hp_power = np.ones(SIZE // 2 + 1)
    (HERE / 'build/stockdax.h').write_text(f'''/* Generated stock-DAX tables: {tuning_name} / {profile_name} */
static const double hp_b0={b0:.17g}, hp_a1={a1:.17g}, hp_a2={a2:.17g};
static const float hp_power[BINS] = {row(hp_power)};
static const float ceq[BINS] = {row(tuning['ceq'])};
static const float sib_knee[6] = {row(tuning['sib'])};
#define DIALOG_DB {diag_db:.6f}f
#define NOMINAL_DB {nominal_db:.6f}f
#define SURROUND_GAIN {surround_gain:.12g}
#define PROGRAM_DB {program_db:.6f}f
#define WET_RELEASE {wet_release:.12g}
''')
    graph = graph_for(tuning, profile)
    ir = ir_file(tuning)
    for arch in ('native', 'arm64'):
        d = HERE / 'build' / arch
        shutil.copyfile(ir, d / 'media.irs')
        (d / 'graph.json').write_text(json.dumps(graph, indent=2) + '\n')

    # PipeWire module config uses vendor.graph() as the stable module skeleton.
    sys.path.insert(0, str(SPEAKER130))
    import prepare as vendor
    base = vendor.graph()
    start = base.index('[')
    modules = json.loads(base[start:])
    args = modules[-1]['args']
    cap, play = args['capture.props'], args['playback.props']
    cap.pop('filter.smart.before', None)
    cap.update({'node.name': NODE, 'filter.smart.name': NODE})
    play.update({'node.name': NODE + '.out', 'target.object': SINK})
    args.update({'node.description': 'Y900 Stock DAX3', 'media.name': 'Y900 Stock DAX3',
                 'filter.graph': graph})
    conf = base[:start] + json.dumps(modules, indent=2) + '\n'
    for arch in ('native', 'arm64'):
        (HERE / 'build' / arch / 'stockdax.conf').write_text(conf)

    summary = dict(
        tuning=tuning_name, profile=profile_name,
        profile_fields={c.tag: c.get('value') for c in profile},
        audio_optimizer_bands=tuning['audio_opt'],
        controls={n['name']: n.get('control') for n in graph['nodes'] if n['name'] == 'dyn'},
        ir=ir.name, ir_source=str(ir),
    )
    (HERE / 'build/profile.json').write_text(json.dumps(summary, indent=2) + '\n')
    print('generated', tuning_name, profile_name, 'controls', summary['controls'], 'IR', ir.name)


if __name__ == '__main__':
    tuning = sys.argv[1] if len(sys.argv) > 1 else 'speaker_landscape'
    profile = sys.argv[2] if len(sys.argv) > 2 else 'Music'
    build(tuning, profile)
