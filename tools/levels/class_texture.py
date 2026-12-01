"""Class "texture": backgrounds and transitions (risers, wind, rain, noise, creaks, breath).

Measured by `gesture`: C4 held 4 s, the mean power of the 100 ms windows within 20 dB of the loudest (the gesture
as a whole, as a loudness meter would read it). A riser's loudest 100 ms is its last; the old method set it by its top.

Target: T - 3 dB: a texture sits under the music, it is not a lead.

    python3 tools/levels/class_texture.py
"""
KEY = 'texture'
RULE_OFFSET_DB = -3.0
PEAK_MAX_DB = -3.0


def loudness(row):
    return row['gesture']


def checks(row, ctx):
    return []


if __name__ == '__main__':
    import level_all
    level_all.main(['--only', KEY])
