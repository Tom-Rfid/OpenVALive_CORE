"""The level class of every sound: how it is measured and where it should sit (docs/_*/23-...: the method).

Six classes. The class says which measure stands for "how loud it sounds" and which rule sets its target:

    class        measure (measure.c)                 target           also checked
    sustained    hold: the level once the attack     T                velocity, the keyboard's ends
                 is over (C3 / C4 held 4 s)
    percussive   phrase: each note by its loudest    T + 1 dB         (a short sound seems softer: the ear
                 100 ms (as tools/level_sounds.py)                     sums about 200 ms)
    impulsive    short: each note by its loudest     T - 2 dB         peak <= -6 dBFS (they cut through anyway)
                 25 ms (under 80 ms long)
    bass         phrase, and the plain (unweighted)  T                its low end <= BASS's + 3 dB; still heard
                 level of its low end                                  on the FM-1's speaker (130 Hz high-pass)
    texture      gesture: the whole gesture (4 s)    T - 3 dB         (a background: risers, weather, noise)
    drums        a 4-bar pattern (kits)              the kits' median kick peak <= 0 dBFS
                                                     (each kit, apart)

T, the target: the median, over the sounds already set (by the old method and by ear), of their class measure minus
their class offset. So the existing balance stays the reference: the classes only say how a new sound joins it,
and where an old one disagrees (to listen to).

auto_class() guesses a class from the measures, only to cross-check the table: a sound whose guess differs is shown
with its guess (the table wins; a wrong entry gets fixed by hand).
"""

SOUND_CLASS = {
    # the kids theme (profiles/kids)
    'SPARKLE': 'percussive', 'WAND': 'sustained', 'BUBBLES': 'impulsive', 'RAINBOW': 'sustained', 'MEOW': 'percussive',
    'BIRD': 'percussive', 'FROG': 'percussive', 'BEE': 'sustained', 'DUCK': 'percussive', 'TOY PIANO': 'percussive',
    'XYLO': 'percussive', 'BOING': 'percussive', 'ACCORDION': 'sustained', 'TUBA': 'bass', 'BOUNCE BASS': 'bass',
    'FALL': 'sustained', 'SLIDE': 'sustained', 'HONK': 'sustained', 'ZIP': 'impulsive', 'SPLASH': 'texture',
    'JINGLE': 'percussive', 'XMAS BELLS': 'percussive', 'ELF': 'sustained', 'CRYSTAL': 'percussive', 'HANDCLAP': 'impulsive',
    'OINK': 'impulsive',
    # added 11 Dec 2026 (acid, psy, pads)
    'PSY PLUCK': 'percussive', 'ACID 303 DIST': 'percussive', 'ROLLING BASS': 'bass', 'TALKING DRUM': 'percussive',
    'TRIBAL': 'percussive',
    'SUPERSAW': 'sustained', 'SHIMMER PAD': 'sustained', 'TAPE PAD': 'sustained', 'AAH PAD': 'sustained',
    'PSY FX': 'texture', 'SPACE DRONE': 'sustained',
    # sustained: held tones, pads, leads, drones
    'LEAD': 'sustained', 'BRASS': 'sustained', 'ORGAN': 'sustained', 'PAD': 'sustained', 'STRINGS': 'sustained',
    'SWEEP': 'sustained', 'DRONE': 'sustained', 'HOLD': 'sustained', 'WHALE': 'sustained', 'INIT': 'sustained',
    'DUB SIREN': 'sustained', 'POLY': 'sustained', 'STRINGS 70': 'sustained', 'CHOIR': 'sustained',
    'DEEP PAD': 'sustained', 'HOOVER': 'sustained', 'GOA LEAD': 'sustained', 'RAVE SAX': 'sustained',
    'FLUTE': 'sustained', 'BAGPIPE': 'sustained', 'GRUNGE': 'sustained', 'SCREECH': 'sustained',
    'PWM PAD': 'sustained', 'AIRPORT PAD': 'sustained', 'LIVING PAD': 'sustained', 'OB BRASS': 'sustained',
    'DUNGEON': 'sustained',
    # percussive: plucked, struck, stabbed, the acid lines
    'ACID 303': 'percussive', 'ACID SQUARE': 'percussive', 'ACID SCREAM': 'percussive', 'ACID DEEP': 'percussive',
    'SQUELCH': 'percussive', 'ACID FOLD': 'percussive', 'TALK': 'percussive', 'PLUCK': 'percussive',
    'STAB': 'percussive', 'DEEP STAB': 'percussive', 'DUB CHORD': 'percussive', 'VINTAGE KEYS': 'percussive', 'PIANO': 'percussive', 'FM PIANO': 'percussive', 'BOING DRUM': 'percussive', 'TAIKO': 'percussive', 'POP DRUM': 'percussive',
    'ARP': 'percussive', 'METAL': 'percussive', 'PLATE': 'percussive', 'LUTE': 'percussive', 'BLEEP': 'percussive',
    'HARP': 'percussive', 'GLASS': 'percussive', 'MUSIC BOX': 'percussive',
    # impulsive: under about 80 ms
    'ZAP': 'impulsive', 'LASER': 'impulsive', 'BLIP': 'impulsive', 'CLICK': 'impulsive', 'DROPS': 'impulsive',
    # bass: most of the weight under 90 Hz
    'BASS': 'bass', 'SUB': 'bass', 'DEEP SUB': 'bass', 'BOOM': 'bass', 'RUBBER': 'bass', 'WOBBLE': 'bass',
    'PSY BASS': 'bass', 'REESE': 'bass', 'RUMBLE': 'bass', 'SYNTH BASS': 'bass', 'FAT MONO': 'bass',
    'FOREST BASS': 'bass',
    # texture: backgrounds and transitions
    'WIND': 'texture', 'RAIN': 'texture', 'THUNDER': 'texture', 'NOISE': 'texture', 'RISER': 'texture',
    'DOWNLIFTER': 'texture', 'SHAKER': 'texture', 'CREAK': 'texture', 'BREATH': 'texture',
}

CLASSES = ('sustained', 'percussive', 'impulsive', 'bass', 'texture', 'drums')


def class_of(row):
    return SOUND_CLASS.get(row['name'], auto_class(row))


def auto_class(row):
    """a guess from the measures alone (to cross-check SOUND_CLASS)"""
    if row['dur_ms'] < 150:
        return 'impulsive'
    if row['low'] > -6.0:
        return 'bass'
    if row['hold'] < row['phrase'] - 6.0:
        return 'percussive'
    return 'sustained'
