# 19 — FM-1 ↔ SMK-37 : les commandes côte à côte

L'app commune (`app/`) est écrite pour le panneau du FM-1 ; le SMK-37 y branche ses commandes
(`targets/smk37/smk37_app.c` dans OpenVALive_SMK-37 : `BUTTON_MAP`, `ENCODER_MAP`, `smk_screen_key`, les pads).
**Règle :** un geste ajouté à l'app est ajouté ici, et vérifié sur les deux (script du simulateur FM-1, test hôte
SMK-37). Même fonctionnement sur les deux ; le SMK-37 ajoute seulement ce qu'il a en plus (pads, faders, molettes,
pédale, plus de touches).

## Boutons (mêmes noms sur les deux panneaux)

| Bouton de l'app | FM-1 | SMK-37 | Seul | Tenu (couche) |
|---|---|---|---|---|
| `B_FX` (`BTN_PAGES`) | FX | FX | page de boutons suivante (ordre de MAP CONTROL ; **DIST** en vert, sur une piste synthé ou A, vient après USER) | touches blanches 1–8 : cette page tout de suite (SOUND, MOOD, LIVE, SETUP, USER, DIST, EQ — DRUM EQ sur une piste de batterie —, MOVE), celle affichée allumée ; validés au relâché : 1re touche noire la molette BEND / PAN (SMK-37), 3e touche noire **FX RESET** (la ligne telle que faite : ses effets coupés, rétablie, octave 0, volume à l'unité ; « FX RESET T1 ») |
| `B_SEL` (`BTN_TRACKS`, `BTN_VALIDATE`) | SEL | NOTE REPEAT | prend un son en attente | couche pistes : mutes 1–4 et **MO** (MUTE OTHERS : la piste choisie seule ; encore : les mutes comme avant) tout de suite (une piste rétablie en lecture clignote vite, sa touche et sa ligne, jusqu'à son retour à la mesure suivante ; **2e touche noire : UNMUTE ON** BAR / LP, la mesure suivante ou le début de la boucle de la piste, sa phrase depuis son « 1 », gardé avec les réglages), A VOL, puis ROTATE < / >, REVERSE, EUCLID 3..8 (validés au relâché) ; touches noires MUTE ALL, LOOP EDIT (tout de suite), CLEAR TRACK ; tenu + SELECT : « SWAP TRACK » / « SELECT LINE » dans le titre, OCT- / OCT+ l'annulent ; clignote vite quand un son l'attend (+SEL) |
| `B_SEQ` (`BTN_PERFORM`) | SEQ | SEQ | tapé : la boucle se relâche | couche jeu, titre « ∞ DIV / FILTER » : boucles 1–5 validées au relâché (1/32 par OCT+), SLICER (la piste choisie ; OCT- / OCT+ sa longueur) et les autres effets tout de suite, par groupes : temps, filtres, son, coupures |
| `B_ARP` | ARP | ARP | sur A : mode d'arpège | couche créative (touches blanches 1–12 : MUTATE HUMANIZE FILL SIMPLIFY TRANSP -1 / +1 EXPAND CONTRACT CHANCE RATCHET OCTAVE - / +) ; tenu + K1..K4, la boucle en lecture : **MOTION REC** (la piste de ce bouton, plus bas) ; tenu + 1re touche noire : **MOTION CLEAR** |
| `B_GLO` | GLO | BT | — | couche scènes : 1–8 LOAD (une scène vide : EMPTY en rouge, rien de fait), 9–16 SAVE (roses) ; une scène garde le son de chaque piste et les mutes, pas les boucles ; GLO + SEL : MAP CONTROL ; GLO + PLAY : chaîne |
| `B_HOME` | HOME | PATCH | panic | PANIC / RESTART / STOP, **FADE IN / FADE OUT** (touches blanches 5 / 6), **RISER 4 / 8 MESURES** (touches blanches 9 / 10), OPTION CONTROL (touche blanche 7), SOUNDS (touche blanche 8), LOOP EDIT (4e touche noire), et à droite les réglages rapides : CLOCK IN (12), CLOCK OUT (13), FULL MIDI (14), DRUMS ORIGINAL / GM (15 / 16, gardés tout de suite) : validés au relâché |
| `B_SAVE` | SAVE | PARA | — (seul : rien) | titre « T1 SAVE SOUND » (la piste choisie, « A » sur A) ; validé au relâché : touches blanches 1–8 LOAD USER 1–8 dans cette piste, 9–16 SAVE son son en USER 1–8, 6e touche noire, entre LOAD 8 et SAVE 1, **SAVE ALL** (le live set : les quatre pistes, A, les boucles, les 8 scènes, les réglages ; clignote quand il y a quelque chose à sauver). Le live set se garde aussi tout seul : à l'arrêt, 3 s après le dernier changement (pas après un SAFE START tant qu'il n'y a pas eu de SAVE ALL) |
| `B_ENV` / `B_LFO` | ENV / LFO | SCALE / CHORD | UNDO / REDO | — |
| `B_EDIT` | EDIT | GLOBE | **tapé en lecture : LOOP REC** : la prise démarre sur la barre de mesure la plus proche de l'appui (tard dans une mesure : le « 1 » suivant ; tôt : le « 1 » de cette mesure, ce qui a été joué depuis est dedans ; une note une croche avant le « 1 » tombe dessus) ; la ligne se peint en vert à partir de là, ses mesures à droite avec le repère suivant, un multiple de la boucle de la piste (« 3/4 BARS » orange, « 4 BARS » menthe : la longueur qui tombe juste). **EDIT encore** (ou un bouton de menu, une autre ligne) la termine sur la barre la plus proche de cet appui : tard dans une mesure, la mesure est finie d'abord. N'importe quelle longueur de 1 à 12 mesures (à 12 elle se termine seule ; les pistes vides prennent sa longueur, les autres gardent la leur) ; sans note : rien (« NO NOTE ») ; « LOOP CAPTURED T1 5 BARS » ; ENV l'annule. De la prise armée à sa fin, l'ancienne boucle de la ligne se tait. **Tenu 0,4 s : GRAB** : la phrase qu'on vient de jouer (jusqu'à un silence d'une mesure) devient la boucle, de la barre de sa première note à la barre la plus proche de l'appui (rien à armer avant ; à l'arrêt : la dernière phrase, le transport part avec). Dans un menu : valeur par défaut de la ligne ; clignote pendant l'enregistrement | LOOP EDIT : EDIT + touches = accord |
| `B_PLAY` / `B_REC` | PLAY / REC | PLAY / REC | transport / enregistrement (REC et LOOP REC seulement en lecture) | SEL + PLAY tap tempo, SEL + REC métronome ; **REC tenu + touches (n'importe laquelle, en lecture) : PUNCH** : l'ancienne boucle de la piste se tait et ce que la tête de lecture croise est remplacé par ce que tu joues, jusqu'à REC relâché (« PUNCH DONE » ; ENV l'annule ; REC n'allume alors pas l'enregistrement) **REC tenu + K1..K4** : MOTION REC (sans punch, sans allumer l'enregistrement) ; |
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

## Pages des boutons rotatifs (FX, les deux)

SOUND → MOOD → LIVE → SETUP → USER → **DIST** (pistes synthé et A) → EQ → **MOVE** (pistes synthé et A) → DRUM EQ (pistes de batterie), dans l'ordre
de MAP CONTROL (chaque page peut y être déplacée ou cachée).
Une carte gardée avant (OLM3 / OLM4) restée dans l'ordre par défaut prend celui-ci ; un ordre à soi reçoit MOVE après
EQ. Depuis LIVE, DIST est à 3 appuis sur FX.

**FX tenu sur A** : T1..T4 suivent le potard de A (LEVEL, DIST, MOOD…). FX tenu sur un LEVEL (LIVE K4 ou DIST K4) :
toutes les lignes, A comprise, vont au même niveau en 5 crans. FX tenu sur DIST : toutes les pistes synthé et A.

**Crans des potards** : les valeurs tombent sur des crans ronds : 5 % (DRIVE, CRUSH, ENV, FX, MOOD, MORPH, SWING, PUMP,
les effets), 2 % (niveaux, CUTOFF, RESO, PAN), TEMPO sur un potard 1 BPM, EQ 1 dB. L'encodeur BPM : 1 BPM. Le MASTER du
SMK-37 (encodeur) : 1 % par cran (celui du FM-1 est un potentiomètre). La piste de mouvement (ARP + K) garde 1/64.

| Page (couleur) | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **DIST** (vert) | MODE : TUBE (doux, le drive qu'avaient tous les sons), HARD (écrêtage dur), FOLD (wavefolder, repli de l'onde) | DRIVE | CRUSH | LEVEL (celui de la ligne, le même que LIVE K4 ; le VOLUME du son reste dans SOUND EDIT) |
| **MOVE** (jaune) | TYPE : TREMOLO (le volume monte et descend), GATE (haché en rythme), PSY SWEEP (un filtre résonant qui s'ouvre et se ferme, le « wah » psy), PHASER, FLANGER | RATE : 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, au tempo (calé sur la mesure) | DEPTH (GATE : combien de temps il reste ouvert, 10..90 %) | MIX : 0 coupé (aucun calcul) |

Chaque piste synthé (et A) garde sa propre DIST et son MOVE : ce sont des paramètres du son (gardés avec lui et dans les
live sets ; une scène garde DIST, pas MOVE, qui reste tel quel quand une scène revient). FX tenu sur MOVE : toutes les
pistes synthé et A.

## La couche créative en détail (ARP tenu, les deux)

Sur une piste, une touche blanche est prise quand ARP est relâché en premier (menthe), abandonnée quand la touche est
relâchée en premier ; sur A, elle agit tout de suite. Chaque geste est un pas d'UNDO (ENV). La **FORCE** (ARP tenu +
K1 ; affichée à droite du titre) dit la force d'un geste : fixe de 0 à 100 % (50 % à l'allumage), ou VEL (aussi fort
que la touche est frappée).

| Touche | Geste | Ce que fait la FORCE |
|---|---|---|
| 1 MUT | MUTATE : des notes changent de hauteur (parmi celles de la boucle), vélocités et pas un peu bougés | combien |
| 2 HUM | HUMANIZE : de petits écarts de temps et de vélocité, comme un musicien | combien |
| 3 FIL | FILL : des notes ajoutées dans les trous, plus fortes vers la fin | combien |
| 4 SMP | SIMPLIFY : les notes les plus faibles (douces, à contretemps) partent d'abord, les temps forts restent | combien |
| 5 / 6 RO< RO> | ROTATE : la boucle décalée d'un pas à gauche / à droite | — |
| 7 REV | REVERSE : la boucle à l'envers | — |
| 8 / 9 T-1 T+1 | TRANSPOSE d'un demi-ton vers le bas / le haut | — |
| 10 EXP / 11 CON | EXPAND (deux fois plus longue, deux fois plus lente) / CONTRACT (la moitié) | — |
| 12 CHA | CHANCE : les notes à contretemps reçoivent une probabilité (de 100 % à 40 % à pleine FORCE), les temps jouent toujours | jusqu'où ; **0 % : toutes les notes rejouent** |
| 13 RAT | RATCHET : des notes deviennent 2 à 4 coups rapides | combien (jusqu'à 40 % des notes) ; **0 % : tous les ratchets enlevés** |
| 14 / 15 O- O+ | OCTAVE vers le bas / le haut | — |
| 1re noire MCL | MOTION CLEAR : la piste de mouvement de la piste choisie s'arrête | — |

**Les pistes de mouvement** (ARP ou REC tenu + K1..K4, la boucle en lecture) : quatre par piste synthé, une par
bouton, chacune une mesure de valeurs au 1/16, en boucle. Tant que le bouton est tenu, chaque pas que la tête de
lecture passe prend la valeur du bouton : tourne-le pendant une mesure, le mouvement rejoue à chaque mesure. La piste
de chaque bouton agit là où **MOTION K1..K4** (OPTION CONTROL) le dit : CUTOFF, RESO, DELAY, PW au départ, ou PITCH,
OSC2, LEVEL, MIX, F.ENV, les vitesses des LFO. Elle s'ajoute au son à cet endroit (50 % = aucun changement,
« MOTION CUTOFF +20% »), le son lui-même ne change pas et aucun emplacement de la matrice n'est pris. Tenus, ARP et REC
montrent les quatre pistes sur les barres des boutons (la destination en cyan, le changement en cours). À l'écran, la
ligne de la piste montre sa première piste de mouvement en fond, pas à pas, plus clair là où elle monte : **cyan en
lecture, violet à l'arrêt**. ARP + 1re touche noire (MCL) efface les pistes de mouvement de la piste. À l'arrêt :
« PLAY TO RECORD » ; sur A : rien à enregistrer (A n'a pas de boucle). REC tenu pour les boutons n'allume pas
l'enregistrement en le lâchant. Les pistes de mouvement sont gardées dans le live set (SAVE ALL), avec leur
destination ; un set trop plein pour tenir laisse ses dernières pistes de côté.

## Fondus et risers (HOME, les deux)

| HOME + | Effet |
|---|---|
| touche blanche 5 : FADE IN | du silence au niveau en 4 mesures (à l'arrêt : la musique démarre avec) |
| touche blanche 6 : FADE OUT | tout le mix jusqu'au silence en 8 mesures, puis STOP (le niveau revient pour le PLAY suivant) |
| touches blanches 9 / 10 : RISER | du bruit blanc dans un filtre qui monte et grossit, jusqu'à la barre de mesure 4 / 8 mesures plus loin, coupé net sur le « 1 » |

Appuyé de nouveau pendant qu'il tourne : coupé (le niveau revient tout de suite). Allumés pendant qu'ils tournent. Les
durées viennent du tempo au moment de l'appui.

## LOOP EDIT (HOME + 4e touche noire, les deux)

La boucle de la piste choisie en rouleau (les notes, les mesures, la tête de lecture), une note choisie (jaune). **FX**
passe par trois modes, écrits dans le titre (la légende en bas dit « FX MODE ») :

| Mode | SELECT | K1 | K2 / K3 / K4 | EDIT | REC |
|---|---|---|---|---|---|
| NOTE | la note d'avant / d'après | son départ au 1/16 | longueur / vélocité / hauteur | tapé : une note 1/16 après ; tenu + touches : un accord | la note retirée |
| FINE | pareil | son départ au 1/32 | pareil | pareil | pareil |
| BAR | la mesure (une bande sombre) | — | — | COPY : la mesure sur la suivante (ses notes remplacées ; après la fin, la boucle gagne une mesure, jusqu'à 12) | QUANTIZE toute la boucle (la force de QUANT ; QUANT OFF : au 1/16) |

Les boutons allumés agissent dans LOOP EDIT (FX, SEL, ENV, LFO, PLAY, EDIT, REC) ; un bouton de menu éteint fait sortir.
**ENV / LFO** : UNDO / REDO sans sortir. **SEL tenu** : touches blanches 1–4 mutent / rétablissent T1..T4 (à l'arrêt, ou
pendant le solo de PLAY : elles rejoignent le solo), touche blanche 5 MO (les autres tenues silencieuses ; de nouveau :
retour) ; SEL tenu + SELECT : la boucle d'une autre piste ; SEL tapé seul fait sortir. **PLAY** à l'arrêt : cette boucle
seule (et les pistes ajoutées par SEL) ; en lecture : tout continue. En sortant : les mutes reviennent comme à
l'ouverture de LOOP EDIT (un retour se fait sur la mesure suivante).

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
| MAX VOLUME | 20..100 % par 5, **100 %** (défaut) | le plafond du MASTER : au-delà, tourner MASTER ne change plus rien (l'en-tête montre ce qui sort). Pour les parents, ou pour qui veut un niveau sûr ; gardé avec les réglages (SAVE ALL, ou en quittant OPTION CONTROL), quel que soit le live set chargé. EDIT : celui du thème (100 % sur electro, 70 % sur kids) |
| SCALE LOCK | OFF / MAJOR / MINOR / PENTA / PENTA MIN / BLUES (depuis do), celle du thème au départ (electro OFF, kids PENTA) | une touche d'une piste synthé joue la note de la gamme à sa hauteur ou juste en dessous : avec PENTA, toutes les touches sonnent juste ensemble. Les pistes batterie et le MIDI entrant ne changent pas. Gardé avec les réglages. EDIT : celle du thème |
| CREATIVE FORCE | VEL / 0..100 % par 10, **50 %** | la force des gestes créatifs (avant : ARP + K1) ; jusqu'à l'extinction |
| DELAY TIME | **SYNC** / FREE | SYNC : le bouton DELAY TIME de chaque son synthé choisit une durée de note au tempo (1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D, 1/4, 1/4D, 1/2 ; plus long que le delay ne peut tenir : la plus longue qui tient), qui suit le tempo ; FREE : des secondes, comme avant |
| REVERB | **OFF**, 15 .. 100 % | la reverb du master (les quatre pistes et A, après le slicer, avant l'EQ) ; OFF ne coûte rien |
| LIMITER (FM-1) | OFF / **0 DB** (défaut) / +3 / +6 / +9 DB | le gain avant le limiteur de sortie ; MASTER passe en rouge dans l'en-tête quand il retire plus d'1 dB |
| SPEAKER BASS (FM-1) | OFF / LOW / **MID** (défaut) / HIGH | sans le jack, pour l'enceinte intégrée : un coupe-bas à 130 Hz et des « basses virtuelles » (les harmoniques des graves sous 150 Hz ajoutées au-dessus de la coupure), pour que les grosses caisses ne la saturent plus. Avec le jack : rien ne change |
| REVERB SIZE | **ROOM** / HALL | sa longueur et sa brillance |
| MOTION K1..K4 | PITCH .. DELAY ; **CUTOFF, RESO, DELAY, PW** | où agit la piste de mouvement de chaque bouton (ARP ou REC tenu + ce bouton) ; jusqu'à l'extinction |
| M-FLASHER MODE (SMK-37) | TURN | le mode mise à jour de la puce, pour M-Flasher (une sauvegarde, une restauration, un firmware depuis n'importe quel ordinateur) : PRESET tourné une fois affiche « TURN AGAIN », tourné de nouveau dans les 3 s le clavier quitte l'instrument (« UPDATE MODE » à l'écran) et attend M-Flasher ; l'éteindre et le rallumer pour revenir. Remplace SEQ + REC à l'allumage, qui empêchait la mise à jour par MIDI |
| T1–T4, A NEW SOUND | SAME PAGE / une page | la page de boutons qu'amène un nouveau son |

**Horloge MIDI** (HOME + touches blanches, validées au relâché) : 12e **CKI** CLOCK IN (suit une horloge MIDI : start,
continue, stop, le tempo mesuré), 13e **CKO** CLOCK OUT (24 impulsions par temps et START / STOP ; les impulsions
continuent transport arrêté, pour qu'une machine affiche le tempo avant START). Les deux sont gardés par SAVE ALL
(ils reviennent à l'allumage). SEL tenu + PRESET : le canal MIDI IN, ou CLOCK only (une boîte à rythmes mène sans
jouer ses notes).

## Voyants

**Batterie** (l'en-tête) : ni icône ni chiffre, une barre de 3 pixels sous la ligne de l'en-tête, du milieu vers les deux
côtés selon la charge, entre le bord gauche du « 100% » de MASTER et autant à gauche. Verte, orange sous 40 %, rouge sous
15 %, rouge clignotante sous 10 %. Branché (FM-1 : USB ; SMK-37 : un ordinateur a ouvert le port MIDI USB) : des
pointillés jaune pâle partent du milieu, 3 s jusqu'aux bouts. BPM, MASTER et CPU restent visibles pendant les messages.

**A** joue tous les sons d'une piste, les kits de batterie compris (une ligne comme les autres, sans enregistrement).

**Familles de sons** (SOUNDS, F1..F9) : electro ACID, BASS, DRUMS, PERC, LEAD, KEYS, SOFT, FX, DARK (comme avant) ; kids SOFT (les
pianos), BASS, DRUMS, BAND, ANIMALS, MAGIC, NOEL, TOYS, CARTOON.

Boutons : **FX**, **SEL** et **SEQ** allumés (SEQ clignote tant qu'un effet est verrouillé, scintille tant qu'une
boucle tourne) ; disponible mais pas actif = faible, actif = allumé, quelques-uns clignotent vite (MUTE ALL…), rien ne
respire ; **EDIT** allumé en lecture (clignote pendant l'enregistrement) ; **SAVE** clignote pendant la sauvegarde
(chaque partie seulement si elle a changé ; sur le SMK-37 tout d'un coup, le son coupé en fondu un instant) ; quelque
chose à sauver : SAVE + sa 6e noire (SAVE ALL) clignote.
Clavier à l'écran (et les touches du FM-1 quand elles le peuvent) : Couleurs : **jaune** appuyée ; **violet** quelque chose d'actif (une piste qui joue, un effet en cours…) ; **menthe** disponible, pas actif ; **rose** validé au relâché (lâcher le bouton en premier pour le prendre : le titre montre une flèche vers le haut et un bouton-poussoir) ; **menthe / rose en alternance** validé au relâché et actif (A VOL en cours…) ; **bleu** les écrans de réglage (SOUNDS, LOOP EDIT, OPTIONS) ; **rouge** une piste coupée (SEL).

Noms des touches à l'écran (3 caractères au plus, 5x7 pixels, écrits de haut en bas, un mot lu sur les premières lettres des touches ; blanches en bas, sous les noires, noires en haut ; un trait orange foncé de 2 pixels à gauche de chaque do) :

| Couche | Touches blanches 1 → 16 | Touches noires |
|---|---|---|
| SEL | M/1 U/2 T/3 E/4 (MUTE) · MO · AV · RO< RO> REV · — · E3 E4 E5 (jaune) E6 E7 E8 | 1re MA · 2e BAR / LP (UNMUTE ON, allumée sur LP) · 3e LE (bleu, touche violette) · 4e CLR (rouge) |
| SEQ | L1 L2 L4 L8 L16 · SLC (violet) DLY (jaune) · FL- FL+ (orange) · DRV CRU (jaune) · BRK SOL DRM OUT (rouge) · OFF | — |
| GLO | 1–8, LOAD sur 3–6 · 1–8, SAVE sur 3–6 (jaune) | — |
| ARP | MUT HUM FIL SMP · T-1 (rouge) T+1 (vert) · EXP CON CHA RAT · O- (rouge) O+ (vert) | 1re MCL (rouge) |
| HOME | PNC · RST (vert) · STP (rouge) · 7e OPT · 8e SND · 12e CKI · CKO · MID · ORG · GM | 4e LE |
| FX | SND MOO LIV SET USR EQ (DEQ sur la batterie) DST, dans la couleur de leur page | 1re PAN (SMK-37) · 3e RST (rouge) |
| SAVE | 1–8, LOAD sur 3–6 · 1–8, SAVE sur 3–6 (jaune) | 6e ALL |
| REC | RST | — |

## Seulement sur le SMK-37 (ses commandes en plus, rien dont le FM-1 a besoin)

| SMK-37 | Rôle | Sur le FM-1 |
|---|---|---|
| 16 pads : pads de réglage MODE + REC, 14 pads de jeu | CLIPS (SINGLE / LOOP), DRUMS (leur propre kit, MIDI canal 10, roulements à la pression), LIVE 1 = PERFORM (14 effets), LIVE 2 (mutes 1–4, MUTE ALL, RESTART, CLEAR TRACK, LOOP REC, UNDO, REDO, rôle de la molette MOD, A VOL, boucle 1/2, page de boutons suivante ; REC bascule LIVE 1 ↔ 2), SCÈNES (scènes, mutes, MUTE ALL, A VOL), MIDI (canal 16) | PERFORM, SCÈNES, mutes, MUTE ALL, A VOL, et les autres gestes de LIVE 2 : pareil sur les touches et boutons (SEL, HOME, EDIT, ENV / LFO, FX). **Les CLIPS, les pads MIDI, les roulements, la disposition un-pad-un-geste de LIVE 2, son MOD et son 1/2 n'ont pas d'équivalent FM-1** |
| 4 faders | volumes, macros, emplacements USER (FADER BANK) | les boutons rotatifs (pages LIVE / MOOD, MAP CONTROL) |
| molette de pitch, de modulation | BEND ou PAN (sur A aussi), DRIVE (réglables ; le titre dit « MOD DRIVE ») | — |
| pédale de sustain | tient les notes | — |
| MIDI OUT (jack TRS) | notes, horloge | MIDI USB seulement |
| 10 touches de plus, courbe de vélocité | Do3–Do6 | 27 touches Fa3–Sol5 |
| SHIFT (KNOB BANK) | SHIFT + K1–K4 : page LIVE ; SHIFT + SELECT : SOUND EDIT | ARP + SEL : SOUND EDIT (aussi sur le SMK-37) ; page LIVE : pages FX |

## Seulement sur le FM-1

| FM-1 | Sur le SMK-37 |
|---|---|
| une LED dans chaque touche (les emplacements de la couche allumés) | le clavier à l'écran (KEYS ON SCREEN) |
| le haut-parleur intégré (LIMITER, SPEAKER BASS) | casque / sortie ligne |
| potentiomètre MASTER | encodeur 8 |

**Règle pour la suite :** les fonctions communes sont ce que le FM-1 sait faire (ses 14 boutons, 27 touches, 6
boutons rotatifs). Un nouveau geste trouve d'abord sa place sur le FM-1 ; s'il ne peut pas (il lui faut un pad, un
fader, une pédale), il est seulement sur le SMK-37 et va dans le tableau ci-dessus.
