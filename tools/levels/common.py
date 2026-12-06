"""Shared by the level scripts: building and running the measures (measure.c), reading and writing a sound's VOLUME.

Nothing here decides a level: the class scripts (class_*.py) say how a sound is measured and where it should sit;
level_all.py puts them together.

The VOLUME of a synth sound: gain = 2 v^2 inside the engine (engine_va_params.c), so changing the level by d dB
multiplies v by 10^(d/40). v stays in 0.05..1.0: a sound that needs more than v = 1 must get louder oscillators in
its preset (the script says so). A drum kit's VOLUME: gain = 2.08 v^2, the same rule.
"""
import csv
import io
import os
import re
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PRESETS = os.path.join(ROOT, 'core/engines/va/engine_va_presets.c')
KITS = os.path.join(ROOT, 'core/engines/drum/engine_drum.c')
EXE = os.path.join(ROOT, 'build/levels_measure')
DEFAULT_VOLUME = 0.7                       # INIT's VOLUME (engine_va_presets.c), a preset without its own
DEFAULT_KIT_VOLUME = 0.7                   # KIT_808's
SILENT = -150.0                            # a measure under this: nothing there (a sound already ended)


def build():
    """compiles measure.c with the engine (quiet; stops on an error)"""
    os.makedirs(os.path.dirname(EXE), exist_ok=True)
    src = []
    for d in ('core/engines/va', 'core/engines/drum', 'core/live'):
        src += [os.path.join(ROOT, d, f) for f in sorted(os.listdir(os.path.join(ROOT, d))) if f.endswith('.c')]
    src += [os.path.join(ROOT, 'core/engines/bank.c'), os.path.join(ROOT, 'core/dsp/dsp_runtime.c'),
            os.path.join(ROOT, 'core/api/ols_synth.c'), os.path.join(HERE, 'measure.c')]
    theme = os.environ.get('OLS_THEME', '')          # a theme's sounds (profiles/): OLS_THEME=kids
    flags = [f'-DOLS_PROFILE_{theme.upper()}'] if theme else []
    subprocess.run(['cc', '-std=c99', '-O2', '-D_DEFAULT_SOURCE', *flags, '-o', EXE] + src + ['-lm'], check=True)


def measure(kits=False):
    """the measures, one dict a sound (or a kit), its numbers as floats: {'index': 3, 'name': 'LEAD', 'phrase': -17.3...}"""
    out = subprocess.run([EXE] + (['kits'] if kits else []), check=True, capture_output=True, text=True).stdout
    rows = []
    for r in csv.DictReader(io.StringIO(out), delimiter='\t'):
        row = {k: (v if k == 'name' else float(v)) for k, v in r.items()}
        row['index'] = int(row['index'])
        rows.append(row)
    return rows


def median(values):
    v = sorted(values)
    if not v:
        return 0.0
    n = len(v)
    return v[n // 2] if n % 2 else 0.5 * (v[n // 2 - 1] + v[n // 2])


def volume_step(v, d_db):
    """the VOLUME that moves the level by d_db (gain = 2 v^2), kept in 0.05..1"""
    return max(0.05, min(1.0, v * 10 ** (d_db / 40.0)))


# ------------------------------------------------------------ synth sounds: VOLUME in engine_va_presets.c

def preset_tables(src):
    """preset index -> its CHANGES table's name, in the enum's order"""
    head = open(os.path.join(ROOT, 'core/engines/va/engine_va.h')).read()
    enum = re.search(r'typedef enum \{(.*?)VA_PRESET_COUNT', head, re.S).group(1)
    order = re.findall(r'VA_PRESET_(\w+)', enum)
    named = dict(re.findall(r'\[VA_PRESET_(\w+)\]\s*=\s*CHANGES\((\w+)\)', src))
    return {i: named.get(k) for i, k in enumerate(order)}


def _table(src, table):
    return re.search(r'(static const va_change_t %s\[\] = \{)(.*?)(\n\};)' % table, src, re.S)


def volume_of(src, table):
    m = re.search(r'\{VA_P_VOLUME,\s*Q\(([0-9.]+)f\)\}', _table(src, table).group(2))
    return float(m.group(1)) if m else DEFAULT_VOLUME


def _number(v):
    text = ('%.3f' % v).rstrip('0')
    return (text + '0' if text.endswith('.') else text) + 'f'


def set_volume(src, table, v):
    m = _table(src, table)
    body = m.group(2)
    if re.search(r'\{VA_P_VOLUME,\s*Q\([0-9.]+f\)\}', body):
        body = re.sub(r'\{VA_P_VOLUME,\s*Q\([0-9.]+f\)\}', '{VA_P_VOLUME, Q(%s)}' % _number(v), body)
    else:
        body = body.rstrip() + ('' if body.rstrip().endswith(',') else ',') + '\n    {VA_P_VOLUME, Q(%s)},' % _number(v)
    return src[:m.start(2)] + body + src[m.end(2):]


# ------------------------------------------------------------ drum kits: VOLUME in engine_drum.c

KIT_FUNCTION = {'909': 'kit_909', 'TIGHT': 'kit_tight', 'LOFI': 'kit_lofi', 'IRON': 'kit_iron', '606': 'kit_606',
                'PSY': 'kit_psy', 'TOY': 'kit_toy', 'PIGGY': 'kit_piggy'}          # (808 is KIT_808, the base every kit starts from)


def kit_volume(src, name):
    f = KIT_FUNCTION.get(name)
    if not f:
        return DEFAULT_KIT_VOLUME
    body = re.search(r'static void %s\(engine_drum_t \*e\)\n\{(.*?)\n\}' % f, src, re.S).group(1)
    m = re.search(r'DR_P_VOLUME,\s*([0-9.]+)f', body)
    return float(m.group(1)) if m else DEFAULT_KIT_VOLUME


def set_kit_volume(src, name, v):
    f = KIT_FUNCTION[name]
    m = re.search(r'(static void %s\(engine_drum_t \*e\)\n\{)(.*?)(\n\})' % f, src, re.S)
    body = m.group(2)
    line = '\n    engine_drum_set_param(e, DR_P_VOLUME, %s);' % _number(v)
    if 'DR_P_VOLUME' in body:
        body = re.sub(r'\n    engine_drum_set_param\(e, DR_P_VOLUME, [0-9.]+f\);', line, body)
    else:
        body += line
    return src[:m.start(2)] + body + src[m.end(2):]
