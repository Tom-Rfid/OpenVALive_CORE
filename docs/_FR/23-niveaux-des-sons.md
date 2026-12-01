# 23 — Le niveau des sons : six classes, une mesure chacune

Chaque son d'usine doit sonner à peu près aussi fort que les autres, quand on le joue comme il est fait pour être
joué. Une seule mesure ne convient pas à tous : un pad, une note de basse, un clic, une montée ne se jugent pas de la
même façon. Les outils de `tools/levels/` donnent une **classe** à chaque son. Chaque classe a sa mesure et sa règle.
Le réglage reste le `VOLUME` de chaque preset (`engine_va_presets.c`) et celui des kits (`engine_drum.c`).

## Les outils

| Fichier | Rôle |
|---|---|
| `measure.c` | joue chaque son dans des scènes fixes, hors ligne, avec le moteur lui-même, et imprime toutes ses mesures (une ligne par son) ; `measure kits` pour les kits |
| `common.py` | compile et lance `measure.c`, lit et écrit le `VOLUME` d'un son ou d'un kit |
| `classes.py` | la classe de chaque son (`SOUND_CLASS`), plus une devinette à partir des mesures pour vérifier le tableau |
| `class_sustained.py`, `class_percussive.py`, `class_impulsive.py`, `class_bass.py`, `class_texture.py`, `class_drums.py` | une classe chacun : quelle mesure, quel décalage, quelles vérifications. Chacun se lance seul et donne le rapport de sa classe |
| `level_all.py` | le script principal : il appelle les six, donne le rapport de tous les sons, et règle le `VOLUME` (`--apply`) |
| `render_demo.c` | un fichier d'écoute : chaque son dans une phrase qui lui va, suivi d'une référence déjà réglée à l'oreille |

Plusieurs scripts plutôt qu'un seul : chaque classe a sa logique et ses explications à part, et se teste seule ; le
script principal ne fait que les assembler. Les mesures sont toutes faites par un seul programme C, en un passage.

```bash
python3 tools/levels/level_all.py                    # le rapport : rien n'est changé
python3 tools/levels/level_all.py --md rapport.md    # le même en tableau Markdown
python3 tools/levels/class_bass.py                   # une seule classe
python3 tools/levels/level_all.py --apply new        # régler les sons ajoutés (sons 61 et suivants)
python3 tools/levels/level_all.py --apply "PAD,ARP"  # régler ceux-là (déjà réglés à l'oreille : réécouter !)
python3 tools/levels/class_drums.py --apply 606,PSY  # les kits
cc ... -o build/levels_demo tools/levels/render_demo.c ...; build/levels_demo nouveaux.wav new
```

`tools/level_sounds.py`, l'ancienne méthode (une seule mesure pour tous), reste là pour comparer.

## Les mesures (measure.c)

Toutes en pondération K (la courbe de l'oreille de la norme ITU-R BS.1770), sur le mélange mono, en dB du plein niveau.

| Mesure | Comment |
|---|---|
| `phrase` | l'ancienne méthode : Do3 Sol3 Do4 Sol4, vélocité 100, 1 s chacune ; chaque note par sa fenêtre de 100 ms la plus forte ; moyenne en puissance |
| `hold` | Do3 puis Do4 tenus 4 s : la médiane des fenêtres de 400 ms entre 1,5 et 4 s (le niveau une fois l'attaque passée) |
| `chord` | La3 Do4 Mi4 tenus ensemble, la même médiane (un pad se joue en accords) |
| `short` | la phrase en fenêtres de 25 ms (la « crête » d'un son court) |
| `plain`, `low` | la phrase sans pondération ; l'énergie sous 90 Hz par rapport au tout |
| `speaker` | la phrase après un passe-haut à 130 Hz (le haut-parleur du FM-1) |
| `gesture` | Do4 tenu 4 s : la puissance moyenne des fenêtres à moins de 20 dB de la plus forte (le geste entier) |
| `vel60`, `vel127`, `c2`, `c6` | la phrase jouée doucement et fort ; une note aux deux bouts du clavier |
| `dur_ms`, `attack_ms` | combien de temps une note sonne, et met à monter |

## Les six classes

**T**, la référence : la médiane des sons **tenus** réglés avant (leur mesure `hold`/`chord`). Chaque classe est
placée par rapport à T avec un décalage. Le décalage existe en deux versions : celui de la **règle** (la théorie, dans
le script de la classe) et celui **observé** sur les sons déjà réglés à l'oreille. Les réglages utilisent l'observé
(`--offsets observed`, par défaut) : l'équilibre actuel, validé à l'écoute, reste la référence.

| Classe | Sons | Mesure | Règle | Observé | Vérifié aussi |
|---|---|---|---|---|---|
| `sustained` (tenu) | pads, leads, drones, orgues | `hold` et `chord` (−4,8 dB pour 3 notes), moyennés | T | T | vélocité 60 / 127, Do2 / Do6 |
| `percussive` (percussif) | plucks, stabs, lignes acid | `phrase` | T + 1 dB | T + 1,6 dB | idem |
| `impulsive` (impulsif) | < 80 ms : clics, zaps, gouttes | `phrase` | T | T + 1,4 dB | crête ≤ −6 dBFS ; « crête » `short` − `phrase` |
| `bass` (grave) | basses, subs, booms | `phrase` | T | T + 2,5 dB | grave ≤ celui de BASS + 3 dB ; haut-parleur |
| `texture` | montées, météo, bruits | `gesture` | T − 3 dB | T − 3,1 dB | — |
| `drums` (batterie) | les kits | un motif de 4 mesures | la médiane des kits | — | crête ≤ 0 dBFS ; charleys / caisse claire face à la grosse caisse |

## Ce que la comparaison a montré (1er déc. 2026)

Les règles ont été essayées sur les 61 sons réglés avant (ancienne méthode + oreille) pour voir où elles sont
d'accord avec l'oreille, et où elles se trompent.

- **Tenu et texture : confirmés.** La règle −3 dB des textures tombe à 0,1 dB de ce que l'oreille avait choisi.
- **Percussif : presque confirmé** (+1 dB prévu, +1,6 dB observé).
- **Impulsif : la première règle était fausse.** Mesurés sur 25 ms avec T − 2 dB, ZAP, BLIP et TRIBAL auraient
  baissé de 7 à 10 dB : bien trop faibles. L'oreille additionne le son sur 100 à 200 ms, donc une fenêtre de 25 ms
  surestime un son court. La fenêtre de 100 ms de l'ancienne méthode était déjà proche de l'oreille. La classe garde
  cette mesure, plus une limite de crête à −6 dBFS : seul TRIBAL la dépasse (−3,4 dBFS), il faudrait le baisser de
  2,6 dB.
- **Graves : l'oreille les a mis 2,5 dB plus haut** que la pondération K ne le dirait. La pondération K baisse le
  grave, mais une basse s'entend aussi par ses harmoniques. L'observé gagne. RUMBLE a 4 dB de grave de plus que BASS
  (à écouter sur une sono).
- **Pads en accords** : en note seule, les nouveaux pads étaient au niveau des anciens ; en accords, ils sortaient 2 à
  4 dB plus fort (plus de grave, des voix qui s'additionnent plus). D'où la mesure `chord`. Autre trouvaille : un
  carré à largeur d'impulsion modulée hors de 50 % porte une composante continue qui balance lentement (inaudible,
  mais elle mange de la marge) ; PWM PAD n'a donc qu'un seul carré.

**Avec les classes, les sons réglés avant bougeraient de** 0,9 dB en moyenne (tenus), 0,7 dB (percussifs), 1,0 dB
(impulsifs), 0,4 dB (graves), 1,7 dB (textures). Ils n'ont **pas** été changés : ceux qui s'écartent de plus de 2 dB
sont à **écouter** :

| Son | Classe | Ce que la classe changerait | Pourquoi, sans doute |
|---|---|---|---|
| SWEEP, PAD | tenu | +3,2 / +2,5 dB | leur filtre / phaser les rend plus forts au début qu'une fois tenus |
| BLEEP | percussif | +3,4 dB | son VOLUME est déjà au maximum (on avait monté son oscillateur) |
| DUB CHORD | percussif | +3,0 dB | un corps court jeté dans un long écho : l'écho fait le son |
| DOWNLIFTER | texture | +3,5 dB | il s'éteint en 8 s : la moyenne du geste le juge faible |
| SHAKER, CREAK | texture | −3,7 / −2,8 dB | plus présents qu'un fond : à écouter dans une boucle |
| TRIBAL | impulsif | −2,6 dB | sa crête (−3,4 dBFS) |

Pour les kits : 606 est 2 dB sous la médiane, parce que sa grosse caisse atteint déjà 0 dBFS. LOFI a ses charleys
28 dB sous la grosse caisse (perdus dans un mix ?).

## Les sons classés (familles et classes)

`*` : ajouté le 1er déc. 2026 (dev-sons), réglé par `level_all.py --apply new`.

| Famille | Sons (classe de niveau) |
|---|---|
| F1 ACID | ACID 303 (percussive), SQUELCH (percussive), ACID SQUARE (percussive), ACID DEEP (percussive), ACID SCREAM (percussive), ACID FOLD * (percussive), TALK (percussive) |
| F2 BASS | BASS (bass), SYNTH BASS * (bass), FAT MONO * (bass), SUB (bass), REESE (bass), PSY BASS (bass), FOREST BASS * (bass), DEEP SUB (bass), BOOM (bass), RUBBER (bass), WOBBLE (bass) |
| F3 DRUMS | DRUMS 808 (drums), DRUMS 909 (drums), DRUMS 606 * (drums), DRUMS TIGHT (drums), DRUMS PSY * (drums), DRUMS LOFI (drums), DRUMS IRON (drums) |
| F4 PERC | PLUCK (percussive), HARP * (percussive), BLEEP (percussive), GLASS * (percussive), MUSIC BOX * (percussive), CLICK (impulsive), METAL (percussive), PLATE (percussive), BLIP (impulsive), DROPS (impulsive), TRIBAL (impulsive) |
| F5 LEAD | LEAD (sustained), GOA LEAD (sustained), HOOVER (sustained), ARP (percussive), RAVE SAX (sustained), BRASS (sustained), BAGPIPE (sustained), INIT (sustained) |
| F6 KEYS | STAB (percussive), DEEP STAB (percussive), OB BRASS * (sustained), DUB CHORD (percussive), POLY (sustained), ORGAN (sustained), VINTAGE KEYS (percussive), LUTE (percussive) |
| F7 SOFT | PAD (sustained), PWM PAD * (sustained), STRINGS (sustained), DEEP PAD (sustained), LIVING PAD * (sustained), AIRPORT PAD * (sustained), STRINGS 70 (sustained), CHOIR (sustained), BREATH * (texture), SWEEP (sustained), FLUTE (sustained) |
| F8 FX | RISER (texture), DOWNLIFTER (texture), NOISE (texture), ZAP (impulsive), LASER (impulsive), DUB SIREN (sustained), SHAKER (texture), RAIN (texture), THUNDER (texture) |
| F9 DARK | DRONE (sustained), DUNGEON * (sustained), RUMBLE (bass), WIND (texture), HOLD (sustained), WHALE (sustained), CREAK (texture), GRUNGE (sustained), SCREECH (sustained) |

## Écouter : le protocole

1. `build/levels_demo sons.wav new` (ou des noms) : chaque son dans une phrase qui lui va, puis une référence réglée à
   l'oreille qui joue la même phrase (BASS après une ligne de basse, PAD après des accords, PLUCK après un arpège).
2. Trois écoutes, au même volume : au casque, sur le haut-parleur du FM-1, puis dans une boucle avec batterie et basse.
3. Un son corrigé à l'oreille : changer son `VOLUME` à la main, et noter pourquoi dans le commentaire du preset (un
   nouveau passage de `--apply` ne touche que les sons qu'on lui nomme).
