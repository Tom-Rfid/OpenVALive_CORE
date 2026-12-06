#!/usr/bin/env python3
"""The level of every sound, by class: the main script (it calls the six class scripts).

    python3 tools/levels/level_all.py                    the report: each sound, its class, how far the class rule
                                                         puts it from where it is now; nothing is changed
    python3 tools/levels/level_all.py --md FILE          the same report as a Markdown table (for the docs)
    python3 tools/levels/level_all.py --only bass        one class (as class_bass.py does)
    python3 tools/levels/level_all.py --apply new        set the VOLUME of the sounds added on this branch
    python3 tools/levels/level_all.py --apply "PAD,ARP"  set these (a sound already tuned by ear: listen after!)
    python3 tools/levels/level_all.py --kits             the drum kits (class_drums.py)

How it works (the whole method: docs/_EN/23-sound-levels.md, FR: docs/_FR/23-niveaux-des-sons.md):
1. measure.c plays every synth sound in fixed scenes and prints its measures (common.measure);
2. each sound has a class (classes.py); its class script says which measure is its loudness and its offset;
3. T, the reference: the median `hold` of the sustained sounds set before (REFERENCE_COUNT), the held tones;
4. each class's offset from T, two ways: the RULE (its script's RULE_OFFSET_DB: what the theory says) and OBSERVED
   (the median of the class's sounds set before, minus T: where the ear put them). The report shows both: where they
   agree, the rule is confirmed; where they differ, the ear's balance wins (--offsets observed, the default) and the
   difference is a question to listen to;
5. a sound's correction = T + offset - its class loudness, lowered by the class's peak limit (and, for a bass, by its
   low end): what its class would change, in dB;
6. --apply moves VOLUME by that much, measures again, three rounds (the output's tanh bends loud sounds).
"""
import argparse
import sys

import common
import classes
import class_sustained
import class_percussive
import class_impulsive
import class_bass
import class_texture
import class_drums

CLASS_SCRIPT = {m.KEY: m for m in (class_sustained, class_percussive, class_impulsive, class_bass, class_texture)}
REFERENCE_COUNT = 61                        # synth sounds 0..60 (to TRIBAL) were set before dev-sons: the reference


def context(rows):
    """what the class rules compare with: BASS's low end, the classes' offsets"""
    bass = next((r for r in rows if r['name'] == 'BASS'), None)
    return {'bass_low_end': class_bass.low_end(bass) if bass else None, 'offsets': offsets(rows, target_of(rows))}


def class_loudness(row):
    return CLASS_SCRIPT[classes.class_of(row)].loudness(row)


def reference(rows, key):
    return [class_loudness(r) for r in rows if r['index'] < REFERENCE_COUNT and classes.class_of(r) == key
            and class_loudness(r) > common.SILENT]


def target_of(rows):
    """T: the held tones' median level"""
    return common.median(reference(rows, 'sustained'))


def offsets(rows, t):
    """each class's offset from T: {'bass': (rule, observed)...}"""
    return {k: (m.RULE_OFFSET_DB, common.median(reference(rows, k)) - t) for k, m in CLASS_SCRIPT.items()}


MODE = {'offsets': 'observed'}               # which offset the targets use (--offsets)


def offset(rows_offsets, key):
    rule, observed = rows_offsets[key]
    return observed if MODE['offsets'] == 'observed' else rule


def correction(row, t, ctx):
    """dB to move this sound by, per its class (positive: louder)"""
    m = CLASS_SCRIPT[classes.class_of(row)]
    d = t + offset(ctx['offsets'], m.KEY) - m.loudness(row)
    d = min(d, m.PEAK_MAX_DB - row['peak'])
    if m is class_bass:
        d = class_bass.limit(row, ctx, d)
    return d


def report(rows, only=None, md=None):
    t = target_of(rows)
    ctx = context(rows)
    old_median = common.median([r['phrase'] for r in rows if r['index'] < REFERENCE_COUNT])
    lines = []
    out = lines.append
    out('T = %.1f dB (the held tones set before); the old method\'s median: %.1f dB; offsets used: %s'
        % (t, old_median, MODE['offsets']))
    out('class offsets from T (dB):  rule / observed on the sounds set before')
    for k, (rule, observed) in ctx['offsets'].items():
        out('  %-10s %+5.1f / %+5.1f%s' % (k, rule, observed, '   <- they differ' if abs(rule - observed) > 1.0 else ''))
    head = ('sound', 'class', 'guess', 'measure', 'old', 'new', 'notes')
    table = []
    stats = {}
    for key in classes.CLASSES[:-1]:
        if only and key != only:
            continue
        for r in sorted((r for r in rows if classes.class_of(r) == key), key=lambda r: r['index']):
            m = CLASS_SCRIPT[key]
            d = correction(r, t, ctx)
            old = r['phrase'] - old_median
            guess = classes.auto_class(r)
            notes = m.checks(r, ctx)
            if r['index'] >= REFERENCE_COUNT:
                notes = ['NEW'] + notes
            table.append((r['name'], key, '' if guess == key else guess, '%.1f' % m.loudness(r), '%+.1f' % old,
                          '%+.1f' % d, '; '.join(notes)))
            if r['index'] < REFERENCE_COUNT:
                stats.setdefault(key, []).append(d)
    widths = [max(len(str(x[i])) for x in table + [head]) for i in range(len(head))]
    out('  '.join(h.ljust(w) for h, w in zip(head, widths)))
    for row in table:
        out('  '.join(str(c).ljust(w) for c, w in zip(row, widths)))
    out('')
    out('the sounds set before, by class: how far the class rule would move them')
    for key, ds in stats.items():
        a = [abs(d) for d in ds]
        out('  %-10s %2d sounds  mean %.1f dB  max %.1f dB  over 1 dB: %d  over 2 dB: %d'
            % (key, len(ds), sum(a) / len(a), max(a), sum(x > 1.0 for x in a), sum(x > 2.0 for x in a)))
    print('\n'.join(lines))
    if md:
        with open(md, 'w') as f:
            f.write('T = %.1f dB; the old method\'s median %.1f dB; offsets used: %s.\n\n' % (t, old_median, MODE['offsets']))
            f.write('| class | rule | observed |\n|---|---|---|\n')
            for k, (rule, observed) in ctx['offsets'].items():
                f.write('| %s | %+.1f | %+.1f |\n' % (k, rule, observed))
            f.write('\n')
            f.write('| ' + ' | '.join(head) + ' |\n|' + '---|' * len(head) + '\n')
            for row in table:
                f.write('| ' + ' | '.join(str(c) for c in row) + ' |\n')
    return t


def apply(names, rounds=3):
    """moves the VOLUME of these sounds (names, or 'new') to their class target"""
    for n in range(rounds):
        common.build()
        rows = common.measure()
        t, ctx = target_of(rows), context(rows)
        src = open(common.PRESETS).read()
        tabs = common.preset_tables(src)
        for r in rows:
            chosen = (names == ['new'] and r['index'] >= REFERENCE_COUNT) or r['name'] in names
            if not chosen or not tabs.get(r['index']):
                continue
            d = correction(r, t, ctx)
            v = common.volume_of(src, tabs[r['index']])
            nv = common.volume_step(v, d)
            if n == rounds - 1 and nv >= 1.0 and d > 0.5:
                print('%s: VOLUME at 1.0 and still %.1f dB short: louder oscillators in its preset' % (r['name'], d))
            src = common.set_volume(src, tabs[r['index']], nv)
        open(common.PRESETS, 'w').write(src)
    common.build()
    report(common.measure())


def main(argv=None):
    ap = argparse.ArgumentParser(description='the sounds\' levels by class')
    ap.add_argument('--only', choices=classes.CLASSES[:-1])
    ap.add_argument('--md')
    ap.add_argument('--apply', help='"new", or sound names separated by commas')
    ap.add_argument('--kits', action='store_true')
    ap.add_argument('--offsets', choices=('observed', 'rule'), default='observed',
                    help='the class offsets the targets use (observed: the ear\'s balance of the sounds set before)')
    a = ap.parse_args(argv)
    MODE['offsets'] = a.offsets
    if a.kits:
        common.build()
        class_drums.report(common.measure(kits=True))
        return
    if a.apply:
        apply(a.apply.split(','))
        return
    common.build()
    report(common.measure(), a.only, a.md)


if __name__ == '__main__':
    main(sys.argv[1:])
