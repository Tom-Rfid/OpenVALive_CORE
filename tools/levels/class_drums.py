"""Class "drums": the drum kits (the drum engine, apart from the synth sounds).

Measured by measure.c's `kits`: a bar played 4 times at 120 BPM (kick on the beats, snare on 2 and 4, closed hats on
the eighths, the open hat on the last off-beat): `pattern` is the mean power of the 100 ms windows within 20 dB of
the loudest; each instrument alone by its loudest 25 ms (kick, snare, hat).

Target: the kits' median pattern (they were set together by ear: the median is their balance), the kick's peak
at most 0 dBFS (the mix's limiter takes the rest). Checks: the hats more than 22 dB under the kick (lost in a mix),
the snare more than 12 dB under it.

    python3 tools/levels/class_drums.py           (the report)
    python3 tools/levels/class_drums.py --apply 606,PSY
"""
import sys

import common

KEY = 'drums'
PEAK_MAX_DB = 0.0


def target(kits):
    return common.median([k['pattern'] for k in kits if k['name'] not in NEW_KITS])


NEW_KITS = ('606', 'PSY')                   # added on dev-sons; the others are the reference


def checks(k):
    w = []
    if k['kick'] - k['hat'] > 22.0:
        w.append('hats %.0f dB under the kick' % (k['kick'] - k['hat']))
    if k['kick'] - k['snare'] > 12.0:
        w.append('snare %.0f dB under the kick' % (k['kick'] - k['snare']))
    if k['peak'] > PEAK_MAX_DB:
        w.append('peak %+.1f dBFS' % k['peak'])
    return w


def report(kits, out=print):
    t = target(kits)
    out('drums: target (the kits\' median pattern) %.1f dB' % t)
    out('%-8s %8s %8s %7s %7s %7s  %s' % ('kit', 'pattern', 'to tgt', 'kick', 'snare', 'hat', 'notes'))
    for k in kits:
        out('%-8s %8.1f %+8.1f %7.1f %7.1f %7.1f  %s' % (k['name'], k['pattern'], t - k['pattern'], k['kick'],
                                                         k['snare'], k['hat'], '; '.join(checks(k))))
    return t


def apply(names, rounds=3):
    for _ in range(rounds):
        common.build()
        kits = common.measure(kits=True)
        t = target(kits)
        src = open(common.KITS).read()
        for k in kits:
            if k['name'] in names:
                d = min(t - k['pattern'], PEAK_MAX_DB - k['peak'])   # (a new kit: no peak over 0 dBFS)
                src = common.set_kit_volume(src, k['name'], common.volume_step(common.kit_volume(src, k['name']), d))
        open(common.KITS, 'w').write(src)
    common.build()
    report(common.measure(kits=True))


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == '--apply':
        apply(sys.argv[2].split(','))
    else:
        common.build()
        report(common.measure(kits=True))
