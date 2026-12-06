"""Class "sustained": held tones (pads, leads, drones, organs).

Measured by `hold`: C3 then C4 held 4 s, the median of the 400 ms windows from 1.5 s to 4 s. What matters for a pad is
the level it sits at while held, not the bump of its filter envelope or the first second of a slow attack (the old
method measured the loudest 100 ms of a 1 s note: a slow pad was caught before it had swelled, a pad with a filter
bump was caught on the bump).

A pad is mostly played in chords, where its voices add up more or less (its low end, its chorus): its loudness is
the power average of `hold` (single notes) and `chord` (A3 C4 E4 together, the same windows) minus 4.8 dB (three
notes), so a sound that adds up louder in chords sits a little lower.

Target: T. Checks: playing at velocity 60 more than 8 dB under velocity 127 (hard to play softly in a mix), and the
keyboard's ends (C2, C6) more than 8 dB apart.

    python3 tools/levels/class_sustained.py      (the report of this class only)
"""
KEY = 'sustained'
RULE_OFFSET_DB = 0.0
PEAK_MAX_DB = -3.0                          # the output is a tanh: past -3 dBFS a sound only gets harsher


import math

CHORD_NOTES_DB = 10.0 * math.log10(3.0)    # three notes: +4.8 dB if they simply added up


def loudness(row):
    if row['hold'] <= -150.0:
        return row['phrase']
    single = 10 ** (row['hold'] / 10.0)
    chord = 10 ** ((row['chord'] - CHORD_NOTES_DB) / 10.0)
    return 10.0 * math.log10(0.5 * (single + chord))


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
