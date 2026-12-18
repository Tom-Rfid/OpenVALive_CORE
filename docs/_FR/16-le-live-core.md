# 16 — Le Live Core : boucles, CAPTURE, scènes, Creative Engine

Le Live Core (`core/live/`) fait d'OpenVALive un instrument plutôt qu'un synthé. C'est du C99 portable, sans
allocation et sans bibliothèque C. Le même code tourne sur le FM-1, dans l'application bureau, dans l'émulateur
web et dans les tests. Cette page explique comment il marche et comment l'utiliser dans votre propre hôte.

## Les pièces

| Fichier | Rôle |
|---|---|
| `live_types.h` | unités de temps (96 ticks par noire), notes, motifs, un petit générateur aléatoire |
| `clock.c` | l'horloge maître : tempo interne ou horloge MIDI, un compteur libre pour CAPTURE |
| `pattern.c` | une boucle : jusqu'à 96 notes triées, de 1 pas à 12 mesures |
| `live.c` | pistes, transport, séquenceur et mixage (le rendu) |
| `live_record.c` | REC (overdub) et CAPTURE |
| `live_history.c` | annuler / rétablir, effacer, Creative Engine et Euclide sur une piste |
| `live_scenes.c` | scènes, Morph, maintiens (overrides), stutter |
| `live_motion.c` | les pistes de mouvement : une mesure de valeurs au 1/16 par piste, jouées en mesure comme source MOTION du moteur |
| `live_cmd.c` | commandes venues de la file d'événements ; l'entrée MIDI (`ols_live_input`) |
| `creative.c` | le Creative Engine : des fonctions pures sur un motif |
| `project.c` | un live set entier en octets (flash, fichier), avec un CRC |
| `midi_in.c`, `event_queue.h` | lecture MIDI, file sans verrou entre l'interface et l'audio |

Les moteurs (`core/engines/`) se branchent par `engine.h`. `bank.h` liste tous les sons (12 presets de synthé, 3
kits de batterie) et fait passer une piste du moteur VA au moteur batterie.

## Le temps, à l'échantillon près

Un tick vaut 1/96 de noire (5,2 ms à 120 BPM). Le rendu demande à l'horloge combien d'échantillons restent avant
le prochain tick et coupe son bloc à cet endroit. Les notes de ce tick démarrent sur leur échantillon exact, quelle
que soit la taille de bloc de la plateforme (256 sur le FM-1, 512 sur PC). Le test `test_sample_accurate_notes`
le vérifie à l'échantillon près.

Le rythme de contrôle du moteur VA (toutes les 32 échantillons) continue d'un appel à l'autre. Un bloc coupé
n'importe où sonne exactement, bit pour bit, comme un seul appel (`test_va_split_render`).

Le swing retarde les doubles-croches à contretemps, jusqu'aux deux tiers d'un pas. Chaque note peut aussi avoir
une **probabilité** (0–100 %, tirée une fois par tour) et un **ratchet** (2 à 4 frappes rapides dans sa durée).

L'horloge MIDI en entrée (24 impulsions par noire = 4 ticks chacune) est suivie en douceur entre deux impulsions,
au tempo mesuré, et rattrapée si elle prend de l'avance. L'horloge MIDI en sortie envoie une impulsion tous les
4 ticks, plus start et stop ; transport arrêté, les impulsions continuent au tempo (sur le compteur libre), pour
qu'une machine affiche le tempo avant START.

**Pistes de mouvement** (`live_motion.c`) : chaque piste a quatre pistes de 16 valeurs (une par 1/16 de mesure, en
boucle), chacune visant une destination de son moteur (`motion_dst`, va : `VA_DST_*`). À chaque pas que le transport
atteint, la valeur part vers `motion_lane(dst, v)` du moteur : elle s'ajoute au son à cet endroit, 0,5 = rien, comme un
emplacement de matrice à mi-profondeur (CUTOFF ±30 demi-tons), sans changer le son. Une piste visant 0 est le `motion`
du moteur, la source MOTION du VA (la piste unique des projets version 2). `LIVE_MOTION_WRITE` (cible, b = la piste,
id = sa destination, v) donne la valeur au pas en cours de la piste (une piste arrêtée, ou visant ailleurs, repart
plate à cette valeur), entendue tout de suite ; `LIVE_MOTION_CLEAR` (b = 0 toutes, piste + 1 une seule) les arrête et
rend leurs destinations. À l'arrêt, une piste garde sa dernière valeur. Les projets version 3 gardent les quatre
pistes et leurs destinations.

## Annulation par piste, boucles calées

- **Annuler / rétablir par piste** : l'historique de 8 pas est commun, mais chaque pas connaît sa piste. L'UNDO d'une
  piste prend son propre pas le plus récent et laisse les autres pistes tranquilles ; `OLS_TRACK_ALL` prend le pas le
  plus récent de n'importe quelle piste (`ols_live_undo_track`, `LIVE_UNDO` avec une cible).
- **Mutes sur la mesure** : `LIVE_MUTE_TOGGLE` coupe tout de suite ; réactivée pendant la lecture, la piste revient
  sur la mesure suivante (`unmute_bar` ; basculée à nouveau avant : elle reste coupée ; à l'arrêt : tout de suite).
- **Boucles (stutter) par piste** : une boucle tourne sur une piste ou sur toutes (`ols_live_stutter_track`). Une
  nouvelle longueur pendant qu'une boucle tourne sur les mêmes pistes la redivise, comme une boucle DJ : même début,
  la tête de lecture continue dedans (au-delà de la nouvelle longueur : retour au début). Relâchée, elle s'arrête à la
  double-croche suivante (aucune note coupée au milieu) et la musique reprend là où elle en est, calée sur la mesure et
  la MIDI clock (le « slip » des DJ) ; `id = 1` : tout de suite (panique).

## REC et CAPTURE

- **REC** (overdub) : une note entre dans la boucle quand on relâche la touche, avec sa vraie durée et sa place
  telle qu'elle a été jouée ; pendant la prise, on l'entend comme on l'a jouée. Une prise entière (REC allumé puis
  éteint) = un pas d'annulation.
- **QUANTIZE** (`L->quantize` : `OLS_QUANT_OFF`, `OLS_QUANT_16`, `OLS_QUANT_AUTO`, par défaut ; `L->quant_force`,
  0..100 %, 60 par défaut ; `LIVE_QUANTIZE` b = le mode, id = la force) : quand une prise se termine (REC éteint,
  punch relâché, STOP, CAPTURE), ses notes sont recalées sur la grille, en deux temps :
  1. la première note de la prise va sur la double-croche la plus proche, et toute la prise bouge d'autant : les
     écarts entre les notes restent tels qu'ils ont été joués ;
  2. chaque note fait FORCE % du chemin vers son trait de grille (0 % : telle que jouée, 100 % : sur la grille). Une
     note à un tiers de pas ou plus (un triolet, une note poussée) reste où elle est ; un flam (deux coups à moins
     de 5 ticks, 26 ms à 120 BPM) bouge d'un bloc, comme un glissé (des coups à moins de 9 ticks l'un de l'autre : un
     glissando sur les touches garde le rythme joué). Un coup ne tombe jamais sur le précédent ni avant lui, et une
     note ne dure jamais jusque dans la suivante de même hauteur (les notes très courtes et rapprochées restent nettes).

  AUTO trouve aussi les roulements : deux coups ou plus (un double rapide aussi), chacun à moins de 3/4 de double-croche du précédent ; leur
  grille est la triple-croche (1/32) ou le triolet de double-croche, selon leur allure. 1/16 garde la double-croche
  partout. Les notes de la prise portent une marque (le bit haut de `chance`) jusqu'à la fin : les notes déjà dans
  la boucle ne bougent jamais. QUANTIZE et sa force appartiennent à l'hôte (OPTION CONTROL sur le FM-1 et le
  SMK-37) : un live set ne les change pas.
- **CAPTURE** : les 128 dernières notes sont toujours gardées, qu'on enregistre ou pas, transport lancé ou pas.
  CAPTURE remonte depuis la note la plus récente de la piste sélectionnée et s'arrête à un silence d'une mesure et
  demie, ou à 8 mesures. La longueur est arrondie à 1, 2, 4 ou 8 mesures, puis :
  - si le transport **tournait**, les notes gardent leur place dans les mesures ;
  - s'il était **arrêté**, la première note devient le premier temps et le transport démarre à l'endroit de la
    phrase où l'on se trouve. La boucle continue en rythme avec ce qu'on jouait.
- **Prise** (`LIVE_LOOP_MARK` à l'appui, `LIVE_CAPTURE_ARM`, puis `LIVE_CAPTURE` avec b = 1 ; EDIT tapé sur le FM-1 et
  le SMK-37, `live_record.c`) : de barre de mesure à barre de mesure.
  - Elle démarre sur la barre la plus proche de l'appui, à une demi-mesure près : tard dans une mesure, le « 1 »
    suivant ; tôt dans une mesure, le « 1 » de cette mesure, et ce qui a été joué depuis est dedans (l'anneau le
    garde). Une note une croche ou moins avant le « 1 » tombe dessus (une anacrouse).
  - Elle se termine sur la barre la plus proche de l'appui qui la termine (EDIT, une autre ligne, un bouton de menu).
    Une barre encore à venir : la prise va jusqu'à elle (la mesure en cours est finie). Un appui juste après une
    barre : elle se termine dessus, et les notes jouées depuis sont le tour suivant de la boucle, depuis son début.
  - N'importe quelle longueur, de 1 à 12 mesures entières (12 la terminent d'elle-même). `el_len` est sa longueur
    jusqu'ici (la mesure en cours compte), `el_ref` la boucle de la piste (une piste vide : la plus longue qui joue)
    pour les repères affichés à l'écran.
  - Son « 1 » est la mesure où elle a démarré : le tick 0 de la boucle, à gauche de la ligne de piste, où que la prise
    ait démarré (`pat.phase`, en mesures entières : le tick du transport où un tour démarre, modulo la longueur ; un
    live set le garde).
  - Les pistes vides prennent sa longueur et son « 1 » (la première boucle les règle toutes) ; une piste qui a des
    notes garde la sienne.
  - Sans note : rien. Un seul pas d'annulation. `el_seq` compte les prises terminées, `el_done` dit comment (1 une
    boucle, 2 rien).
- **GRAB** (`LIVE_CAPTURE` avec b = 2, après `LIVE_LOOP_MARK` ; EDIT tenu 0,4 s) : une prise faite après coup. La
  phrase qu'on vient de jouer sur la piste choisie (jusqu'à un silence d'une mesure, 12 mesures au plus) devient la
  boucle, de la barre de sa première note (une anacrouse une croche avant compte) à la barre la plus proche de l'appui,
  comme plus haut. À l'arrêt : la dernière phrase (CAPTURE b = 0).

## Annuler

L'historique est un anneau de 8 pas. Annuler **échange** le motif sauvé avec celui de la piste : la même case
contient alors ce qu'il faut pour rétablir. Cela fait 8 × 0,8 Ko en tout. Ces gestes créent un pas : une prise
REC, CAPTURE, EFFACER, un changement de longueur, chaque geste du Creative Engine et Euclide.

## Scènes, Morph, effets maintenus

- Une **scène** garde chaque paramètre de chaque piste (sur 16 bits), les pistes muettes et le type de moteur de
  chaque piste.
- **Morph** (0..1) entre deux scènes : les paramètres continus sont interpolés et les commutateurs (forme d'onde,
  mode) basculent à mi-course ; les mutes restent comme le joueur les a laissés (le fondu d'un changement de scène,
  XFADE, prend ceux de la nouvelle scène à mi-course). Les moteurs lissent chaque changement (5 ms), donc Morph ne claque jamais. Une
  piste qui a changé de type de moteur depuis la scène n'est pas touchée.
- Les **maintiens** (overrides) sont désignés par un **rôle** (`OLS_ROLE_CUTOFF`, `_DRIVE`, `_DELAY_MIX`...).
  « Filtre fermé sur toutes les pistes » marche donc sur les synthés comme sur la batterie, et saute un moteur qui
  n'a pas ce rôle. Au relâchement, la valeur d'avant revient.
- **Stutter** répète la tranche qu'on vient d'entendre (1 mesure à 1/32) sur toutes les pistes. Au relâchement, la musique reprend
  là où elle en serait, comme un beat repeat.

## Le Creative Engine

Ne jamais partir d'une grille vide : jouer quelque chose, puis le transformer. Chaque opération garde la matière de
la boucle (ses hauteurs, ses vélocités, son groove). `amount` 0..1 règle la force ; sur le FM-1, elle vient de la
vélocité de la touche.

| Geste | Ce qu'il fait |
|---|---|
| MUTATE | change la hauteur de quelques notes (parmi celles de la boucle), accents ou notes fantômes, un pas plus tôt ou plus tard (jamais le premier temps) |
| HUMANIZE | ±6 ticks et ±18 de vélocité au plus |
| FILL | ajoute des notes dans les pas vides, avec les hauteurs de la boucle, plutôt vers la fin |
| SIMPLIFY | enlève les notes les plus faibles (à contretemps et douces d'abord), sans jamais vider la boucle |
| ROTATE, REVERSE, TRANSPOSE | décaler de quelques pas, jouer à l'envers, transposer en demi-tons ou en octaves |
| EXPAND / CONTRACT | deux fois plus long et lent / deux fois plus court et rapide (l'un défait l'autre) |
| CHANCE | les notes à contretemps reçoivent une probabilité ; les temps jouent toujours |
| RATCHET | quelques notes deviennent 2 à 4 frappes rapides |
| EUCLIDE | k frappes réparties sur n pas (3/8 = tresillo), sur la dernière note jouée |

Ce sont toutes des fonctions pures (`creative.h`). Les tests vérifient l'ordre des notes, les limites et les
identités (`rotate +3 −3`, deux `reverse`, `expand` + `contract`).

## Live sets (projets)

`ols_project_save` écrit « OLSP » version 4 : tempo, swing, quantize (un bit pour les anciennes versions, pas relu), puis pour chaque piste l'état muet, le
volume, le type de moteur (la phase de la boucle en mesures entières au-dessus), tous les paramètres et la boucle,
puis les scènes, puis les pistes de mouvement (par piste : un bit par piste de mouvement, puis pour chacune active
sa destination et ses 16 pas), et un CRC-32 à la fin. Les versions 1 à 3 se chargent toujours (3 sans la phase, 2
avec une seule piste de mouvement, 1 sans elles).
`ols_project_load` vérifie tout avant de changer quoi que ce soit. Un set fait avec moins de paramètres (les 40 de
la 0.1) charge ce qui correspond. Sur le FM-1, un set occupe deux objets en flash. Sur l'ordinateur, c'est le
fichier `openvalive.set`.

## L'utiliser dans votre hôte

```c
ols_live_t live;                 /* ~16 Ko, aucune allocation */
engine_va_t va[4]; engine_drum_t drum[4]; ols_slot_t slot[4];
ols_engine_t eng[4];
for (int t = 0; t < 4; t++) {
    engine_va_init(&va[t], delay_ram[t], DELAY_LEN);
    engine_drum_init(&drum[t]);
    slot[t].va = &va[t]; slot[t].drum = &drum[t];
    eng[t] = ols_slot_engine(&slot[t], OLS_KIND_VA);
}
ols_live_init(&live, eng, 4, sample_rate);
ols_bank_attach(&live, slot);
ols_bank_select(&live, slot, 3, OLS_SOUND_FIRST_DRUM);      /* piste 4 : DRUMS 808 */

/* fil audio */
while (evq_pop(&file, &e)) ols_live_apply_event(&live, &e);
ols_live_render(&live, gauche, droite, n);

/* fil interface : ne jamais toucher `live`, envoyer des commandes */
push(EV_LIVE, LIVE_CAPTURE, ...);
```

La règle est la même que pour les moteurs. Seul le côté audio modifie le Live Core. L'interface envoie des
commandes `EV_LIVE` par la file et ne fait que lire l'état pour l'afficher.

## CPU

| Cas | Coût (mesure sur PC, rapporté à une voix de synthé) |
|---|---|
| une piste silencieuse | presque rien : un moteur sans voix et sans traîne s'endort |
| quatre pistes au repos | environ un huitième d'un pad à 4 voix |
| le Live Core lui-même (horloge, séquenceur, mixage) | quelques % d'une voix |

Sur le FM-1, une voix de synthé coûte environ 5 % du CPU. Les limites de voix (4 + 1 + 2 + 4 = 11) gardent quatre
pistes chargées dans le budget. Au-dessus de 90 %, la piste la plus chargée perd une voix.
