"""Class "bass": sounds whose weight is under 90 Hz (basses, subs, booms, the rumble).

Measured by `phrase` (K weighted, like the others: the ear hears the bass through its harmonics), with two limits:

- the low end itself, unweighted (`plain` + `low`: the energy under 90 Hz), at most 3 dB over BASS's: the K
  weighting turns the low end down, so a sub-heavy sound measured on K alone gets turned up until it booms on
  headphones and a PA;
- on the FM-1's speaker (a 130 Hz high-pass in app_audio.c), `speaker`: more than 8 dB under `phrase` means the sound
  all but disappears on the speaker (a warning only: the speaker cannot play it, the level is not the problem).

Target: T, lowered if the low end would pass BASS's + 3 dB.

    python3 tools/levels/class_bass.py
"""
KEY = 'bass'
RULE_OFFSET_DB = 0.0
PEAK_MAX_DB = -3.0
LOW_OVER_BASS_DB = 3.0


def loudness(row):
    return row['phrase']


def low_end(row):
    """the plain level of the energy under 90 Hz"""
    return row['plain'] + row['low']


def limit(row, ctx, d):
    """the correction d (dB), lowered so the low end stays within BASS's + 3 dB once moved"""
    ref = ctx.get('bass_low_end')
    if ref is None:
        return d
    room = ref + LOW_OVER_BASS_DB - low_end(row)
    return min(d, room)


def checks(row, ctx):
    w = []
    ref = ctx.get('bass_low_end')
    if ref is not None and low_end(row) > ref + LOW_OVER_BASS_DB:
        w.append('low end %.1f dB over BASS' % (low_end(row) - ref))
    if row['speaker'] < row['phrase'] - 8.0:
        w.append('%.0f dB softer on the FM-1 speaker' % (row['phrase'] - row['speaker']))
    return w


if __name__ == '__main__':
    import level_all
    level_all.main(['--only', KEY])
