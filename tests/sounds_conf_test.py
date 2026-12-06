#!/usr/bin/env python3
"""tools/sounds_conf.py: the headers match sounds.conf; a sound left out (-) is not built nor in PRESET's order; a
sound hidden at start (~) is built and its bit set; mistakes in the file stop it with a line that says which.
    python3 tests/sounds_conf_test.py"""
import os, re, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL = os.path.join(ROOT, 'tools/sounds_conf.py')
CONF = open(os.path.join(ROOT, 'sounds.conf'), encoding='utf-8').read()
fails = 0


def check(ok, msg):
    global fails
    print(f'{msg:<64} {"ok" if ok else "FAIL"}')
    fails += not ok


def run(text, *extra):
    d = tempfile.mkdtemp()
    conf, app, va = (os.path.join(d, n) for n in ('s.conf', 'app.h', 'va.h'))
    open(conf, 'w', encoding='utf-8').write(text)
    r = subprocess.run([sys.executable, TOOL, conf, '--app', app, '--va', va, *extra], capture_output=True, text=True)
    out = (open(app).read(), open(va).read()) if r.returncode == 0 else (None, None)
    return r, out


r = subprocess.run([sys.executable, TOOL, '--check'], capture_output=True, text=True)
check(r.returncode == 0, 'the headers match sounds.conf')

r, (app, va) = run(CONF.replace('\nTRIBAL\n', '\n-TRIBAL\n').replace('\nMETAL\n', '\n~METAL\n'))
order = re.search(r'SOUND_ORDER\[SOUND_ORDER_N\] = \{(.*?)\};', app, re.S).group(1) if app else ''
check(r.returncode == 0 and '#define VA_ON_TRIBAL 0' in va and 'TRIBAL' not in order, '-TRIBAL: not built, not in the order')
hid = re.search(r'SOUND_HIDDEN_START\[[^]]*\] = \{([^}]*)\}', app).group(1) if app else ''
check(r.returncode == 0 and '/* METAL */' in order and [int(x) for x in hid.split(',')][36 >> 3] == 1 << (36 & 7),
      '~METAL: built, hidden at start')

for name, text, says in (
        ('a name it does not know', CONF.replace('\nTRIBAL\n', '\nTRIBALL\n'), 'is no sound'),
        ('a sound twice', CONF.replace('\nTRIBAL\n', '\nTRIBAL\nTRIBAL\n'), 'already at line'),
        ('a sound in no family', CONF.replace('\nTRIBAL\n', '\n'), 'in no family'),
        ('a family missing', CONF.replace('[DARK]', '[FX]'), 'twice'),
        ('a family with nothing built', re.sub(r'(\[ACID\]\n)((?:[^\[\n].*\n)+)',
                                               lambda m: m.group(1) + ''.join('-' + l + '\n' for l in m.group(2).splitlines()), CONF),
         'no sound built'),
        ('a start sound left out', CONF.replace('\nLEAD\n', '\n-LEAD\n'), 'left out'),
        ('a family past 11 sounds', CONF.replace('[ACID]\n', '[ACID]\n' + ''.join(
            n + '\n' for n in ('LEAD', 'GOA LEAD', 'HOOVER', 'ARP', 'RAVE SAX'))).replace(
            '[LEAD]\nLEAD\nGOA LEAD\nHOOVER\nARP\nRAVE SAX\n', '[LEAD]\n'), 'more than 11'),
        ('A on a drum kit', CONF.replace('A = LEAD', 'A = DRUMS 909'), 'synth sound')):
    r, _ = run(text)
    check(r.returncode != 0 and says in (r.stderr + r.stdout), f'stops on {name}')

print('sounds.conf test ' + ('FAILED' if fails else 'passed'))
sys.exit(1 if fails else 0)
