"""Class "impulsive": very short sounds (under about 80 ms: clicks, zaps, blips, drops, a hand drum).

Measured by `phrase` (each note by its loudest 100 ms), with the peak at -6 dBFS at most: these sounds cut through
a mix anyway, their peaks are what hurts (the output's tanh turns a hot click into a crack).

First tried (1 Dec 2026) and dropped: measured by `short` (25 ms windows) with a target of T - 2 dB. On the sounds
tuned by ear it asked for 4 to 10 dB less (ZAP -8.4, BLIP -7.7, TRIBAL -9.6): far too quiet. The ear sums loudness
over about 100 to 200 ms, so a 25 ms window overrates a short sound; the 100 ms window was already close to the
ear. `short` stays in the report as the crest (short - phrase: how spiky a sound is).

    python3 tools/levels/class_impulsive.py
"""
KEY = 'impulsive'
RULE_OFFSET_DB = 0.0
PEAK_MAX_DB = -6.0


def loudness(row):
    return row['phrase']


def checks(row, ctx):
    w = []
    if row['peak'] > PEAK_MAX_DB:
        w.append('peak %.1f dBFS (> %.0f)' % (row['peak'], PEAK_MAX_DB))
    if row['short'] - row['phrase'] > 6.0:
        w.append('spiky: crest %.0f dB' % (row['short'] - row['phrase']))
    if row['dur_ms'] > 300:
        w.append('lasts %.0f ms: really impulsive?' % row['dur_ms'])
    return w


if __name__ == '__main__':
    import level_all
    level_all.main(['--only', KEY])
