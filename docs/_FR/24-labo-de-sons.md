# 24 — Le labo de sons : écouter, régler, emporter un son

Le labo de sons est une page web qui fait tourner **le vrai moteur du firmware** dans le navigateur. On choisit un son,
il joue en boucle, et on tourne ses paramètres pendant qu'il joue. Quand le son est bon, la page donne la table C à
coller dans le firmware. Les sons changés peuvent aussi être joués par l'émulateur du FM-1, sans refaire de firmware.

- La page : `tools/sound_lab/site/index.html`. Un seul fichier : un double-clic l'ouvre, sans serveur ni installation.
- Comment elle est faite (compilation, émulateur, liaisons) : [25 — Le labo de sons, de l'intérieur](25-labo-de-sons-interieur.md).

---

## Partie 1 — En deux minutes

1. **Ouvre la page.** Double-clic sur `tools/sound_lab/site/index.html`, ou l'artifact « Labo de sons OpenVALive ».
2. **Choisis un son** dans la colonne de gauche. Elle est rangée comme le clavier : les familles de `sounds.conf`.
   Normale / Kids change de firmware. La couleur dit d'où vient le son :

   | Couleur | Le son |
   |---|---|
   | gris | là depuis 0.0.3 |
   | bleu | arrivé en 0.1 |
   | vert | arrivé en 0.3.0 |
   | orange | modifié sur la branche studio |
   | rose | nouveau sur la branche studio |
   | violet | candidat : pas encore dans le firmware |

3. **Appuie sur Jouer.** Une phrase faite pour la famille du son tourne en boucle (ligne acid, riff de basse,
   rythme…). Tu peux changer de démo et de tempo.
4. **Tourne les curseurs.** Le changement s'entend tout de suite. Un paramètre changé passe en orange ; la petite
   flèche ↺ le remet comme dans le firmware.
5. **Compare.** Le bouton **Original** fait entendre le son du firmware, sans tes changements. Rappuie pour revenir
   aux tiens.
6. **Garde-le.** Tes réglages restent dans ce navigateur, son par son, même après avoir fermé la page.
   **Revenir au son d'origine** les efface.
7. **Emporte-le.** En bas, **Copier la table C** : c'est le son comme le firmware l'écrit, prêt à coller dans
   `core/engines/va/engine_va_presets.c`.

Tu n'as pas besoin de comprendre tous les paramètres. Le spectre et le vumètre montrent ce qui change, et l'oreille
décide.

---

## Partie 2 — Plus loin

### Ce qu'on entend

C'est le code du firmware : le même moteur VA (`core/engines/va`), le même moteur de batterie (`core/engines/drum`),
la même réverbe que le clavier (`app/src/app_audio.c`). Ce qui change, c'est la sortie :

- la fréquence d'échantillonnage est celle de la carte son de l'ordinateur (44,1 ou 48 kHz), pas les 44 117 Hz du
  FM-1. Les temps et les hauteurs restent justes, parce que le moteur calcule tout à partir de la fréquence ;
- le delay a la longueur de celui du FM-1 (371 ms au plus). Celui du SMK-37 est plus court, ses temps longs
  s'arrêtent plus tôt ;
- les écouteurs ou les enceintes de l'ordinateur ne sont pas le petit haut-parleur du FM-1, qui rend peu le grave :
  une basse qui sonne bien ici peut sembler disparaître sur le clavier. Au casque, le clavier sonne comme ici.

Si un son sonne bien ici et mal sur le clavier, ce n'est pas le son : c'est le haut-parleur, le volume ou un réglage
du clavier.

### L'en-tête

| Élément | Ce qu'il fait |
|---|---|
| Jouer / Arrêter | lance ou arrête la démo en boucle |
| Démo | la phrase jouée ; **Rien** pour jouer seulement au clavier |
| BPM | le tempo de la démo |
| Original | écoute le son du firmware ; rappuie pour retrouver le tien |
| Crête / RMS | le niveau de sortie en dBFS : la crête (la barre devient rouge à 0 dB, ça sature) et le RMS (le volume ressenti) |

### Les courbes

| Courbe | Ce qu'elle montre |
|---|---|
| Spectre en direct | ce qui sort, du grave (à gauche, 20 Hz) à l'aigu (à droite, 20 kHz) |
| Filtre | la réponse du filtre : le mode (LP, BP, HP, NOTCH), la coupure en Hz, le Q (la résonance). En gris, où le filtre monte au sommet de son enveloppe |
| Enveloppe d'amplitude | attaque, chute, maintien, relâche, avec les vrais temps |
| Enveloppe du filtre | la même pour le filtre ; orange si elle descend (montant négatif), avec son ampleur en demi-tons |

Les enveloppes sont dessinées à partir des temps réels du moteur ; la forme exacte des chutes est approchée.

### Les paramètres

Ce sont tous les paramètres du son, ceux de la page SOUND EDIT du clavier, rangés par bloc. Chaque ligne donne :

- le nom tel que le clavier l'affiche (survole-le : le nom C, `VA_P_CUTOFF` par exemple) ;
- le curseur, ou la liste pour un choix (forme d'onde, mode du filtre, source et destination de modulation…) ;
- la valeur comme le clavier l'affiche (0 à 100, ou -100 à +100 pour les paramètres bipolaires) ;
- la vraie unité quand il y en a une :

| Paramètre | Unité | Échelle |
|---|---|---|
| attaques, chutes, relâches | ms, s | 1 ms à 8 s, exponentielle |
| Cutoff | Hz | note 20 + 115 × valeur, environ 26 Hz à 20 kHz |
| FEnvAmt | demi-tons | ±72 (6 octaves) |
| L1Rate, L2Rate | Hz | 0,05 à 30 Hz |
| PhsRate | Hz | 0,03 à 6 Hz |
| Glide | ms | off sous 1 %, puis 5 ms à 2 s |
| DlyTime | ms | 20 à 371 ms |
| Osc2Crs, Osc2Fin | demi-tons, cents | ±24 demi-tons, ±50 cents |

Le bloc **Delay** porte aussi la **réverbe** du clavier : son niveau (0 à 7) et sa taille (ROOM, HALL). Sur le
clavier c'est un réglage global, pas une partie du son : elle ne va donc ni dans la table C, ni dans l'émulateur.

Pour un kit de batterie, les blocs sont ceux du kit : grosse caisse, caisse claire, charley, clap et toms, niveaux, et
la sortie du kit (filtre, drive, grave, aigu, volume).

### Le clavier de la page

Clique sur les touches, ou tape au clavier de l'ordinateur : Q S D F G H J K pour les blanches, Z E T Y U pour les
noires, W et X pour descendre et monter d'octave. Choisis la démo **Rien** pour entendre le son seul.

### La table C

La page écrit le son comme `engine_va_presets.c` l'attend : seulement les paramètres différents de `INIT`, dans
`static const va_change_t NOM[] = { {VA_P_X, Q(v)}, ... };`. Le nom vient du champ au-dessus ; change-le pour un
nouveau son. Pour un kit, la page donne toutes les valeurs du kit, une par paramètre : un kit s'écrit comme une
fonction `kit_xxx()` dans `engine_drum.c`.

Pour mettre un son dans le firmware :

1. colle la table dans `engine_va_presets.c` (à la place de l'ancienne pour un son existant) ;
2. pour un nouveau son : son nom dans l'enum de `engine_va.h` (juste avant `VA_PRESET_COUNT`), dans
   `VA_PRESET_NAMES`, dans `PRESET_CHANGES`, dans `sounds.conf`, puis `python3 tools/sounds_conf.py` ;
3. donne-lui une classe dans `tools/levels/classes.py` et règle son niveau avec
   `python3 tools/levels/level_all.py --apply "NOM"` ([doc 23](23-niveaux-des-sons.md)) ;
4. `make test`.

### Les sons de dev et l'émulateur du FM-1

Un son changé dans le labo est un **son de dev** : un son du firmware avec tes changements par-dessus. L'émulateur
du FM-1 sait les jouer **sans nouveau firmware**. Il garde le firmware tel quel et pose les changements sur le son
chaque fois qu'il se charge.

1. Dans la carte **Émulateurs FM-1 et SMK-37** (en bas de la page), choisis le clavier (FM-1, FM-1 Kids, SMK-37,
   SMK-37 Kids : Normale / Kids suit l'onglet de gauche), puis **Afficher l'émulateur ici** : il s'ouvre dans la page,
   sous la carte (ou **Dans un nouvel onglet**). Puis **Switch on** dans l'émulateur.
2. Reviens au labo : **Envoyer mes sons de dev**. L'émulateur recharge les sons changés sur les pistes et sur A qui
   les jouent, et affiche « Dev sounds: 1 changed… ».
3. Coche **En direct à chaque réglage** : chaque coup de curseur part vers l'émulateur. Joue sur l'émulateur
   pendant que tu règles dans le labo.

Cela marche quand les deux pages sont ouvertes dans le **même navigateur** et viennent du **même site** : l'artifact
du labo (l'émulateur est dedans), ou les deux servis du même dossier (doc 25). Sinon :
**Enregistrer en .json**, puis dans l'émulateur le bouton **Dev sounds** pour charger le fichier.

À savoir :

- seuls les sons du firmware passent : les candidats (violet) n'existent pas encore dans l'émulateur ;
- recharger un son sur une piste remet à zéro les boutons tournés sur cette piste et pas encore sauvés ;
- l'émulateur garde les sons de dev dans le navigateur et les renvoie à chaque démarrage. **Forget dev sounds**
  revient aux sons d'usine ;
- rien de tout cela n'existe dans le firmware du FM-1 : c'est compilé seulement pour l'émulateur ;
- les sons de dev se donnent par numéro de paramètre. Le labo et l'émulateur doivent venir du même CORE (la page
  l'écrit en haut à gauche).

### Les candidats

Les sons en violet ne sont pas dans le firmware : ce sont des essais (AQUA BASS v1 et v2, ACID BASS). On les règle comme
les autres et la table C se copie pareil. Pour en ajouter un : une fonction dans `tools/sound_lab/ova_web.c` (voir
`aqua2()`), un numéro à partir de 300 dans `ova_load()`, une ligne dans `CANDS` de `lab.html`, puis
`python3 tools/sound_lab/build.py`.

### Les limites

- Le moteur tourne dans la page elle-même. Sur un ordinateur lent, la démo peut craquer : ferme les autres onglets.
- Le delay et la réverbe sont ceux du FM-1 ; le SMK-37 a les mêmes, avec un delay plus court.
- Les courbes d'enveloppe montrent les temps justes ; la forme exacte des chutes est dessinée à peu près.
- Les réglages gardés dans le navigateur restent dans ce navigateur : un autre ordinateur ne les a pas. Le `.json`
  sert à les emporter.
