# 19 — FM-1 ↔ SMK-37 : les commandes côte à côte

L'app commune (`app/`) est écrite pour le panneau du FM-1 ; le SMK-37 y branche ses commandes
(`targets/smk37/smk37_app.c` dans OpenVALive_SMK-37 : `BUTTON_MAP`, `ENCODER_MAP`, `smk_screen_key`, les pads).
**Règle :** un geste ajouté à l'app est ajouté ici, et vérifié sur les deux (script du simulateur FM-1, test hôte
SMK-37). Même fonctionnement sur les deux ; le SMK-37 ajoute seulement ce qu'il a en plus (pads, faders, molettes,
pédale, plus de touches).

## Boutons (mêmes noms sur les deux panneaux)

| Bouton de l'app | FM-1 | SMK-37 | Seul | Tenu (couche) |
|---|---|---|---|---|
| `B_FX` (`BTN_PAGES`) | FX | FX | page de boutons suivante (ordre de MAP CONTROL) | remise à zéro de la ligne (touche 1), carte batterie (6 / 7), molette BEND / PAN (14) |
| `B_SEL` (`BTN_TRACKS`, `BTN_VALIDATE`) | SEL | NOTE REPEAT | prend un son en attente | couche pistes : mutes (tout de suite), puis A VOL, CLOCK, EUCLID, CONTROLLER (validés au relâché) ; touches noires MUTE ALL, LOOP EDIT (tout de suite), CLEAR TRACK ; tenu + SELECT : « SWAP TRACK » / « SELECT LINE » dans le titre, OCT- / OCT+ l'annulent ; clignote vite quand un son l'attend (+SEL) |
| `B_SEQ` (`BTN_PERFORM`) | SEQ | SEQ | tapé : la boucle se relâche | couche jeu, titre « ∞ DIV / FILTER » : boucles 1–5 validées au relâché (1/32 par OCT+), SLICER (la piste choisie ; OCT- / OCT+ sa longueur) et les autres effets tout de suite, par groupes : temps, filtres, son, coupures |
| `B_ARP` | ARP | ARP | sur A : mode d'arpège | couche créative |
| `B_GLO` | GLO | BT | — | couche scènes : 1–8 LOAD (une scène vide : EMPTY en rouge, rien de fait), 9–16 SAVE (roses) ; une scène garde le son de chaque piste et les mutes, pas les boucles ; GLO + SEL : MAP CONTROL ; GLO + PLAY : chaîne |
| `B_HOME` | HOME | PATCH | panic | PANIC / RESTART / STOP, OPTION CONTROL (touche blanche 7), SOUNDS (touche blanche 8), LOOP EDIT (4e touche noire) : validés au relâché |
| `B_SAVE` | SAVE | PARA | — (seul : rien) | titre « T1 SAVE SOUND » (la piste choisie, « A » sur A) ; validé au relâché : touches blanches 1–8 LOAD USER 1–8 dans cette piste, 9–16 SAVE son son en USER 1–8, 6e touche noire, entre LOAD 8 et SAVE 1, **SAVE ALL** (le live set : les quatre pistes, A, les boucles, les 8 scènes, les réglages ; clignote quand il y a quelque chose à sauver). Le live set se garde aussi tout seul : à l'arrêt, 3 s après le dernier changement (pas après un SAFE START tant qu'il n'y a pas eu de SAVE ALL) |
| `B_ENV` / `B_LFO` | ENV / LFO | SCALE / CHORD | UNDO / REDO | — |
| `B_EDIT` | EDIT | GLOBE | **tapé en lecture : LOOP REC** : la prise démarre sur la barre de mesure la plus proche de l'appui (tard dans une mesure : le « 1 » suivant ; tôt : le « 1 » de cette mesure, ce qui a été joué depuis est dedans ; une note une croche avant le « 1 » tombe dessus) ; la ligne se peint en vert à partir de là, ses mesures à droite avec le repère suivant, un multiple de la boucle de la piste (« 3/4 BARS » orange, « 4 BARS » menthe : la longueur qui tombe juste). **EDIT encore** (ou un bouton de menu, une autre ligne) la termine sur la barre la plus proche de cet appui : tard dans une mesure, la mesure est finie d'abord. N'importe quelle longueur de 1 à 12 mesures (à 12 elle se termine seule ; les pistes vides prennent sa longueur, les autres gardent la leur) ; sans note : rien (« NO NOTE ») ; « LOOP CAPTURED T1 5 BARS » ; ENV l'annule. De la prise armée à sa fin, l'ancienne boucle de la ligne se tait. **Tenu 0,4 s : GRAB** : la phrase qu'on vient de jouer (jusqu'à un silence d'une mesure) devient la boucle, de la barre de sa première note à la barre la plus proche de l'appui (rien à armer avant ; à l'arrêt : la dernière phrase, le transport part avec). Dans un menu : valeur par défaut de la ligne ; clignote pendant l'enregistrement | LOOP EDIT : EDIT + touches = accord |
| `B_PLAY` / `B_REC` | PLAY / REC | PLAY / REC | transport / enregistrement (REC et LOOP REC seulement en lecture) | SEL + PLAY tap tempo, SEL + REC métronome ; **REC tenu + touches (n'importe laquelle, en lecture) : PUNCH** : l'ancienne boucle de la piste se tait et ce que la tête de lecture croise est remplacé par ce que tu joues, jusqu'à REC relâché (« PUNCH DONE » ; ENV l'annule ; REC n'allume alors pas l'enregistrement) |
| `B_OCTDN` / `B_OCTUP` | OCT− / OCT+ | OCT− / OCT+ | octave ; saut de famille ; boucle ×2 / ÷2 | — |
| — | — | KNOB BANK = SHIFT | — | SHIFT + K1–K4 : page LIVE ; SHIFT + SELECT : SOUND EDIT ; SHIFT + pad (SCÈNES) : mémoriser la scène ; SHIFT + pad (CLIPS) : effacer le clip |
| — | — | FADER BANK | faders : volumes → macros → USER | — |
| — | — | < (Bluetooth) | TAP tempo | tenu 0,5 s : MAP CONTROL |
| — | — | > (PAD/STEP) | pads : CLIPS → DRUMS → PERFORM → SCÈNES → MIDI | — |
| — | — | pad MODE (en haut à droite) | pareil : une tape = le mode suivant (sa couleur) | tenu seul 0,4 s : la carte des pads à l'écran à la place de l'oscilloscope (le relâcher garde le mode). CLIPS : un pad de clip tapé = SINGLE, encore = stop, tenu puis REC = LOOP (en mesure) ; REC + pad = enregistrer, tout de suite |
| — | — | pad REC (en bas à droite) | — | REC + pad, REC lâché en premier : enregistrer un clip / sauver une scène / choisir le kit des pads |

## Boutons rotatifs

| Encodeur de l'app | FM-1 | SMK-37 |
|---|---|---|
| `EN_SELECT` | SELECT | encodeur 1 |
| `EN_PRESET` | PRESET | encodeur 2 (PRESETS) |
| `EN_K1`..`EN_K4` | K1–K4 | encodeurs 3–6 |
| `EN_ALGO` | ALGO (tempo) | encodeur 7 (PAGE) |
| master | potentiomètre MASTER | encodeur 8 |

## Touches sous une couche

| | FM-1 (27 touches, Fa3–Sol5) | SMK-37 (37 touches, Do3–Do6) |
|---|---|---|
| emplacements 1–16 | les 16 touches blanches Fa3 … Sol5 | les 16 premières blanches Do3 … Ré5 |
| touches noires (`BLACK_KEY[]`) | Fa#3 Sol#3 La#3 Do#4 Ré#4 Fa#4 … (11) | Do#3 Ré#3 Fa#3 Sol#3 La#3 … (la n-ième noire = la n-ième du FM-1) |
| SEL + 1re noire : MUTE ALL | Fa#3 | Do#3 (et 13e pad de jeu en SCÈNES) |
| SEL + 6e blanche : A VOL (validé au relâché) | Ré4 | La3 (et 14e pad de jeu en SCÈNES) |
| SEL + 3e noire : LOOP EDIT (tout de suite) | La#3 | Fa#3 |
| SEL + 4e noire : CLEAR TRACK (validé au relâché) | Do#4 | Sol#3 |
| touches PERC de batterie (OPTION CONTROL) | PERC 1–4 : Sol#3 Ré#4 Sol#4 Ré#5 | PERC 1–6 : Ré#3 Sol#3 Ré#4 Sol#4 Ré#5 Sol#5 (`APP_PERC_FIRST` / `APP_PERC_COUNT`) |
| lumières des touches | les LED des touches | le clavier à l'écran (KEYS ON SCREEN), couche tenue |

## Réglages (OPTION CONTROL, les deux)

| Ligne | Valeurs | Rôle |
|---|---|---|
| PLAY MODE | **LIVE** (par défaut) / FULL MIDI | LIVE : les touches et les pads jouent les sons internes (et sortent en MIDI). FULL MIDI : ils n'envoient que du MIDI (local off), pour un DAW ou un autre synthé ; aussi SEL + 16e touche blanche |
| DRUM KEYS | ORIGINAL / GM | la carte des touches de batterie |
| PERC 1–4 (FM-1) / 1–6 (SMK-37) | 10 percussions | ce que joue chaque Ré# / Sol# de la batterie |
| KEYS ON SCREEN | ON / OFF | le clavier à l'écran quand une couche est tenue |
| HELP AT START | ON / OFF | après le logo, deux pages d'aide qui alternent toutes les 3 s : KEY COLOURS (bleu, rose, menthe) et IN PLAY (EDIT tapé : FULL LOOP AT END, tenu : PART LIVE LOOP ; REC : LIVE OVERDUB). Les notes les laissent ; SEL (NOTE sur le SMK-37) les coupe pour de bon (HELP AT START OFF, cet appui ne fait rien d'autre) ; tout autre bouton ou un bouton rotatif les ferme (et fait son travail). Un logo coupé avant la fin (une touche, un bouton) les saute ; après trois tours (18 s) elles s'en vont seules |
| QUANTIZE | OFF / 1/16 / **AUTO** (défaut) | à la fin d'une prise (REC éteint, CAPTURE, STOP), sa première note va sur la double-croche et toute la prise avec elle, puis chaque note fait FORCE % du chemin vers son trait de grille ; une note à un tiers de pas ou plus reste (triolets, notes poussées), un flam bouge d'un bloc. AUTO : les roulements (3 coups ou plus, à moins de 3/4 de double-croche) vont sur la triple-croche ou le triolet de double-croche. Un réglage, pas une commande de live (gardé avec les réglages, pas avec le live set) |
| QUANT FORCE | 0..100 % par 10, **60 %** (défaut) | jusqu'où va chaque note : 0 % telle que jouée, 100 % sur la grille. 60 % : une note jouée 30 ms en retard finit 12 ms en retard, en place et toujours jouée. EDIT sur l'une des deux lignes : AUTO à 60 % |
| M-FLASHER MODE (SMK-37) | TURN | le mode mise à jour de la puce, pour M-Flasher (une sauvegarde, une restauration, un firmware depuis n'importe quel ordinateur) : PRESET tourné une fois affiche « TURN AGAIN », tourné de nouveau dans les 3 s le clavier quitte l'instrument (« UPDATE MODE » à l'écran) et attend M-Flasher ; l'éteindre et le rallumer pour revenir. Remplace SEQ + REC à l'allumage, qui empêchait la mise à jour par MIDI |
| T1–T4, A NEW SOUND | SAME PAGE / une page | la page de boutons qu'amène un nouveau son |

## Voyants

Boutons : **FX**, **SEL** et **SEQ** allumés (SEQ clignote tant qu'un effet est verrouillé, scintille tant qu'une
boucle tourne) ; disponible mais pas actif = faible, actif = allumé, quelques-uns clignotent vite (MUTE ALL…), rien ne
respire ; **EDIT** allumé en lecture (clignote pendant l'enregistrement) ; **SAVE** clignote pendant la sauvegarde
(chaque partie seulement si elle a changé ; sur le SMK-37 tout d'un coup, le son coupé en fondu un instant) ; quelque
chose à sauver : SAVE + sa 6e noire (SAVE ALL) clignote.
Clavier à l'écran (et les touches du FM-1 quand elles le peuvent) : Couleurs : **jaune** appuyée ; **violet** quelque chose d'actif (une piste qui joue, un effet en cours…) ; **menthe** disponible, pas actif ; **rose** validé au relâché (lâcher le bouton en premier pour le prendre : le titre montre une flèche vers le haut et un bouton-poussoir) ; **menthe / rose en alternance** validé au relâché et actif (A VOL en cours…) ; **bleu** les écrans de réglage (SOUNDS, LOOP EDIT, OPTIONS) ; **rouge** une piste coupée (SEL).

Noms des touches à l'écran (3 caractères au plus, 5x7 pixels, écrits de haut en bas, un mot lu sur les premières lettres des touches ; blanches en bas, sous les noires, noires en haut ; un trait orange foncé de 2 pixels à gauche de chaque do) :

| Couche | Touches blanches 1 → 16 | Touches noires |
|---|---|---|
| SEL | M/1 U/2 T/3 E/4 (MUTE) · — · AV QNT CKI CKO · E3 E4 E5 (jaune) E6 E7 E8 · MID | 1re MA · 3e LE (bleu, touche violette) · 4e CLR (rouge) |
| SEQ | L1 L2 L4 L8 L16 · SLC (violet) DLY (jaune) · FL- FL+ (orange) · DRV CRU (jaune) · BRK SOL DRM OUT (rouge) · OFF | — |
| GLO | 1–8, LOAD sur 3–6 · 1–8, SAVE sur 3–6 (jaune) | — |
| ARP | MUT HUM FIL SMP RO< RO> REV · T-1 (rouge) T+1 (vert) · EXP CON CHA RAT · O- (rouge) O+ (vert) | — |
| HOME | PNC · RST (vert) · STP (rouge) · 7e OPT · 8e SND | 4e LE |
| FX | RST (rouge) · 6e ORG · 7e GM · 14e PAN (SMK-37) | — |
| SAVE | 1–8, LOAD sur 3–6 · 1–8, SAVE sur 3–6 (jaune) | 6e ALL |
| REC | RST | — |

## Seulement sur le SMK-37 (ses commandes en plus, rien dont le FM-1 a besoin)

| SMK-37 | Rôle | Sur le FM-1 |
|---|---|---|
| 16 pads : pads de réglage MODE + REC, 14 pads de jeu | CLIPS (SINGLE / LOOP), DRUMS (leur propre kit, MIDI canal 10, roulements à la pression), LIVE 1 = PERFORM (14 effets), LIVE 2 (mutes 1–4, MUTE ALL, RESTART, CLEAR TRACK, LOOP REC, UNDO, REDO, rôle de la molette MOD, A VOL, boucle 1/2, page de boutons suivante ; REC bascule LIVE 1 ↔ 2), SCÈNES (scènes, mutes, MUTE ALL, A VOL), MIDI (canal 16) | PERFORM, SCÈNES, mutes, MUTE ALL, A VOL, et les autres gestes de LIVE 2 : pareil sur les touches et boutons (SEL, HOME, EDIT, ENV / LFO, FX). **Les CLIPS, les pads MIDI, les roulements, la disposition un-pad-un-geste de LIVE 2, son MOD et son 1/2 n'ont pas d'équivalent FM-1** |
| 4 faders | volumes, macros, emplacements USER (FADER BANK) | les boutons rotatifs (pages LIVE / MOOD, MAP CONTROL) |
| molette de pitch, de modulation | BEND ou PAN, MORPH (réglables) | — |
| pédale de sustain | tient les notes | — |
| MIDI OUT (jack TRS) | notes, horloge | MIDI USB seulement |
| 10 touches de plus, courbe de vélocité | Do3–Do6 | 27 touches Fa3–Sol5 |
| SHIFT (KNOB BANK) | SHIFT + K1–K4 : page LIVE ; SHIFT + SELECT : SOUND EDIT | ARP + SEL : SOUND EDIT (aussi sur le SMK-37) ; page LIVE : pages FX |

## Seulement sur le FM-1

| FM-1 | Sur le SMK-37 |
|---|---|
| une LED dans chaque touche (les emplacements de la couche allumés) | le clavier à l'écran (KEYS ON SCREEN) |
| le haut-parleur intégré | casque / sortie ligne |
| potentiomètre MASTER | encodeur 8 |

**Règle pour la suite :** les fonctions communes sont ce que le FM-1 sait faire (ses 14 boutons, 27 touches, 6
boutons rotatifs). Un nouveau geste trouve d'abord sa place sur le FM-1 ; s'il ne peut pas (il lui faut un pad, un
fader, une pédale), il est seulement sur le SMK-37 et va dans le tableau ci-dessus.
