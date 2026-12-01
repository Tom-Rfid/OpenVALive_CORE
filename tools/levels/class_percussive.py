"""Class "percussive": plucked, struck and stabbed sounds, the acid lines (they fall after the strike).

Measured by `phrase`, the original method (tools/level_sounds.py): each note by its loudest 100 ms window, the four
notes averaged in power. It suits these sounds: their strike is what the ear weighs.

Target: T + 1 dB. A sound that lasts less than about 200 ms seems softer than a held one at the same measured level
(the ear sums loudness over ~200 ms), so a strike sits a little higher than a pad to sound as loud.
Checks: velocity and the keyboard's ends, as for sustained.

    python3 tools/levels/class_percussive.py
"""
KEY = 'percussive'
RULE_OFFSET_DB = 1.0
PEAK_MAX_DB = -3.0


def loudness(row):
    return row['phrase']


def checks(row, ctx):
    w = []
    if row['vel127'] - row['vel60'] > 8.0:
        w.append('velocity 60 is %.0f dB under 127' % (row['vel127'] - row['vel60']))
    if abs(row['c2'] - row['c6']) > 8.0:
        w.append('C2 / C6 %.0f dB apart' % (row['c2'] - row['c6']))
    return w


if __name__ == '__main__':
    import level_all
    level_all.main(['--only', KEY])
