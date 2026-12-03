#!/usr/bin/env python3
"""sounds.conf -> the sounds the firmware builds, PRESET's order, the families and the sounds at start.

    python3 tools/sounds_conf.py                  # reads sounds.conf, writes the two headers below
    python3 tools/sounds_conf.py --check          # only checks they match sounds.conf (the tests run this)
    python3 tools/sounds_conf.py FILE --app OUT.h --va OUT.h    # a keyboard's own file (see sounds.conf)
    python3 tools/sounds_conf.py --profile kids   # a theme's: profiles/kids/sounds.conf -> its two headers beside it
    (--check with no file checks sounds.conf and every theme's)

A theme (profiles/<name>/) names its own families (1 to 9, up to 10 letters each) and lists only the sounds it builds:
a sound it does not name is left out. sounds.conf at the root (electro) keeps the nine families and names every sound.

Writes app/src/sound_conf.h (SOUND_ORDER, the families, the sounds at start, the sounds hidden at start) and
core/engines/va/va_built.h (VA_ON_<table>: 0 leaves a synth sound out of the firmware). Stops on any mistake in the
file: a name it does not know, a sound twice or in no family, a family missing or empty, a start sound left out.
"""
import argparse, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FAMILIES = ['ACID', 'BASS', 'DRUMS', 'PERC', 'LEAD', 'KEYS', 'SOFT', 'FX', 'DARK']   # the nine, by name
FIRST_DRUM, FIRST_USER, TOTAL = 192, 208, 216                                           # core/engines/bank.h
START = ['T1', 'T2', 'T3', 'T4', 'A', 'PADS']
FAMILY_MAX = 11                                                                        # the SOUNDS screen's squares


def fail(msg):
    raise SystemExit(f'sounds.conf: {msg}')


def factory():
    """name -> (number, kind 'va' / 'drum', the VA table's name); in the numbers' order"""
    head = open(os.path.join(ROOT, 'core/engines/va/engine_va.h')).read()
    enum = re.search(r'typedef enum \{(.*?)VA_PRESET_COUNT', head, re.S).group(1)
    order = re.findall(r'\bVA_PRESET_(\w+)', enum)
    src = open(os.path.join(ROOT, 'core/engines/va/engine_va_presets.c')).read()
    names = dict(re.findall(r'\[VA_PRESET_(\w+)\]\s*=\s*"([^"]+)"', src))
    tables = dict(re.findall(r'\[VA_PRESET_(\w+)\]\s*=\s*CHANGES\((\w+)\)', src))
    out = {}
    for i, k in enumerate(order):
        out[names[k]] = (i, 'va', tables.get(k))
    drum_h = open(os.path.join(ROOT, 'core/engines/drum/engine_drum.h')).read()
    kits = re.findall(r'\bDR_KIT_(\w+)', re.search(r'typedef enum \{([^}]*DR_KIT_COUNT)', drum_h, re.S).group(1))
    kits = [k for k in kits if k != 'COUNT']
    bank = open(os.path.join(ROOT, 'core/engines/bank.c')).read()
    dnames = re.findall(r'"(DRUMS [^"]+)"', re.search(r'DRUM_NAMES\[DR_KIT_COUNT\]\s*=\s*\{([^}]*)\}', bank).group(1))
    if len(dnames) != len(kits):
        fail('bank.c DRUM_NAMES and the drum kits of engine_drum.h differ')
    for i, n in enumerate(dnames):
        out[n] = (FIRST_DRUM + i, 'drum', None)
    return out


def parse(path, known, theme=False):
    fams, start, seen, cur = [], {}, {}, None
    for no, raw in enumerate(open(path, encoding='utf-8'), 1):
        line = raw.split('#', 1)[0].strip()
        if not line:
            continue
        m = re.fullmatch(r'\[(.+)\]', line)
        if m:
            cur = m.group(1).strip().upper()
            if cur != 'START' and not theme and cur not in FAMILIES:
                fail(f'line {no}: [{cur}] is not a family (the nine: {", ".join(FAMILIES)}) nor [START]')
            if cur != 'START' and theme and not re.fullmatch(r'[A-Z0-9][A-Z0-9 ]{0,9}', cur):
                fail(f'line {no}: [{cur}]: a family name is 1 to 10 capitals, digits or spaces (the SOUNDS screen)')
            if cur != 'START':
                if any(f == cur for f, _ in fams):
                    fail(f'line {no}: [{cur}] twice')
                fams.append((cur, []))
            continue
        if cur is None:
            fail(f'line {no}: a sound before any [family]')
        if cur == 'START':
            m = re.fullmatch(r'(\w+)\s*=\s*(.+)', line)
            if not m or m.group(1).upper() not in START:
                fail(f'line {no}: in [START], one of {", ".join(START)} = a sound')
            start[m.group(1).upper()] = (m.group(2).strip(), no)
            continue
        mark = line[0] if line[0] in '-~' else ''
        name = line[len(mark):].strip().upper()
        if name not in known:
            fail(f'line {no}: "{name}" is no sound (the names as the screen shows them)')
        if name in seen:
            fail(f'line {no}: "{name}" already at line {seen[name]}')
        seen[name] = no
        fams[-1][1].append((name, mark))
    missing = [n for n in known if n not in seen]
    if theme:
        if not fams or len(fams) > 9:
            fail('a theme has 1 to 9 families')
        for n in missing:
            fams[-1][1].append((n, '-'))         # a sound the theme does not name: left out (its family is no matter)
    else:
        if missing:
            fail('in no family (add them, with - to leave them out): ' + ', '.join(missing))
        have = [f for f, _ in fams]
        if sorted(have) != sorted(FAMILIES):
            fail('the nine families, each once: missing ' + ', '.join(f for f in FAMILIES if f not in have))
    for f, lst in fams:
        if not any(m != '-' for _, m in lst):
            fail(f'[{f}] has no sound built')
        if sum(1 for _, m in lst if m != '-') > FAMILY_MAX:
            fail(f'[{f}] builds more than {FAMILY_MAX} sounds (the SOUNDS screen shows {FAMILY_MAX} at most)')
    return fams, start


def build(path, theme=False):
    known = factory()
    fams, start = parse(path, known, theme)
    order, fam_of, hidden, on = [], {}, set(), {}
    for fi, (f, lst) in enumerate(fams, 1):
        for name, mark in lst:
            num, kind, table = known[name]
            fam_of[num] = fi if mark != '-' else 0
            if table:
                on[table] = mark != '-'
            if mark != '-':
                order.append((num, name))
            if mark == '~':
                hidden.add(num)
    listed = {n for n, _ in order}

    def start_sound(key, want):
        if key not in start:
            fail(f'[START] needs {key} = a sound')
        name, no = start[key]
        name = name.upper()
        if name not in known:
            fail(f'line {no}: "{name}" is no sound')
        num, kind, _ = known[name]
        if num not in listed:
            fail(f'line {no}: {key} = {name}, but {name} is left out (-)')
        if want and kind != want:
            fail(f'line {no}: {key} needs a {"synth sound" if want == "va" else "drum kit"}')
        return num, name
    starts = {k: start_sound(k, {'A': 'va', 'PADS': 'drum'}.get(k)) for k in START}
    at, pos = [], 0
    for f, lst in fams:
        at.append(pos)
        pos += sum(1 for _, m in lst if m != '-')
    hid = [0] * ((TOTAL + 7) // 8)
    for n in hidden:
        hid[n >> 3] |= 1 << (n & 7)
    gen = '/* Generated by tools/sounds_conf.py from sounds.conf: do not edit (edit sounds.conf, then run the tool). */'
    app = [gen, '',
           '/* PRESET\'s order: the sounds built, family by family */',
           f'#define SOUND_ORDER_N {len(order)}u',
           'static const uint8_t SOUND_ORDER[SOUND_ORDER_N] = {']
    app += [f'    {n},  /* {name} */' for n, name in order] + ['};', '',
            '/* each family\'s first place in SOUND_ORDER; then USER */',
            f'static const uint8_t FAMILY_AT[{len(fams)}] = {{ {", ".join(map(str, at))} }};',
            f'#define FAMILIES {len(fams) + 1}',
            'static const char *const FAMILY_NAME[FAMILIES] = { ' + ', '.join(f'"{f}"' for f, _ in fams) + ', "USER" };',
            '', '/* each factory sound\'s family, 1..9 (0: no sound has that number, or left out) */',
            'static const uint8_t SOUND_FAMILY[OLS_SOUND_FIRST_USER] = {']
    fam_row = [fam_of.get(i, 0) for i in range(FIRST_USER)]
    for i in range(0, FIRST_USER, 24):
        app.append('    ' + ', '.join(map(str, fam_row[i:i + 24])) + ',')
    app += ['};', '', '/* the sounds at start (and a sound left out of the build falls back to its line\'s) */',
            'static const uint8_t DEFAULT_SOUND[TRACKS] = { ' + ', '.join(
                f'{starts[k][0]} /* {starts[k][1]} */' for k in ('T1', 'T2', 'T3', 'T4')) + ' };',
            f'#define LIVE_DEFAULT_SOUND {starts["A"][0]}u   /* {starts["A"][1]} */',
            f'#define PAD_KIT_DEFAULT {starts["PADS"][0] - FIRST_DRUM}u   /* {starts["PADS"][1]} */',
            '', '/* hidden at start (~): the SOUNDS screen offers them again */',
            'static const uint8_t SOUND_HIDDEN_START[(OLS_SOUND_TOTAL + 7) / 8] = { ' + ', '.join(map(str, hid)) + ' };', '']
    va = [gen, '', '/* 1: the synth sound is built; 0: left out of the firmware (its table not compiled) */']
    va += [f'#define VA_ON_{t} {1 if v else 0}' for t, v in sorted(on.items())] + ['']
    return '\n'.join(app), '\n'.join(va)


def themes():
    """every theme folder with a sounds.conf: (name, conf, app header, va header)"""
    base = os.path.join(ROOT, 'profiles')
    out = []
    for name in sorted(os.listdir(base)) if os.path.isdir(base) else []:
        d = os.path.join(base, name)
        if os.path.isfile(os.path.join(d, 'sounds.conf')):
            out.append((name, os.path.join(d, 'sounds.conf'), os.path.join(d, 'sound_conf.h'), os.path.join(d, 'va_built.h')))
    return out


def check(conf, app_h, va_h, theme):
    app, va = build(conf, theme)
    bad = [p for p, t in ((app_h, app), (va_h, va)) if not os.path.exists(p) or open(p).read() != t]
    if bad:
        sys.exit(f'{conf} changed: run python3 tools/sounds_conf.py' + (f' --profile {theme}' if theme else '')
                 + ' (' + ', '.join(bad) + ' differ)')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('conf', nargs='?')
    ap.add_argument('--app')
    ap.add_argument('--va')
    ap.add_argument('--profile', help="a theme's folder under profiles/")
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    theme = a.profile or ''
    if theme:
        d = os.path.join(ROOT, 'profiles', theme)
        conf, app_h, va_h = os.path.join(d, 'sounds.conf'), os.path.join(d, 'sound_conf.h'), os.path.join(d, 'va_built.h')
    else:
        conf = a.conf or os.path.join(ROOT, 'sounds.conf')
        app_h = os.path.join(ROOT, 'app/src/sound_conf.h')
        va_h = os.path.join(ROOT, 'core/engines/va/va_built.h')
    app_h, va_h = a.app or app_h, a.va or va_h
    if a.check:
        check(conf, app_h, va_h, theme)
        if not a.conf and not theme:            # every theme too
            for name, c, ah, vh in themes():
                check(c, ah, vh, name)
        print('sounds.conf: the headers match' + ('' if a.conf or theme else f' (and {len(themes())} theme(s))'))
        return
    app, va = build(conf, theme)
    for p, t in ((app_h, app), (va_h, va)):
        open(p, 'w').write(t)
    print(f'{os.path.relpath(conf, ROOT)}: {app.split("SOUND_ORDER_N ")[1].split("u")[0]} sounds offered; wrote {app_h}, {va_h}')


if __name__ == '__main__':
    main()
