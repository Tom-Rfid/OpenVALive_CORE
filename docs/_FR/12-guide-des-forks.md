# 12 — Guide des forks

OpenVALive est fait pour être forké : ton propre instrument sur le FM-1, une autre interface, un nouveau
moteur, une autre carte. Cette page liste ce qu'il faut changer pour que ton fork compile, se publie et
s'installe proprement, et reste facile à resynchroniser avec l'original.

## 1. Forker et compiler

1. Clique sur **Fork** sur GitHub.
2. Active les Actions dans ton fork (onglet Actions). Les workflows `tests` et `build` tournent comme ici.
3. Active Pages : **Settings → Pages → Build and deployment → Branch : `gh-pages`**. Après le prochain push sur
   `main`, ton site (émulateur + installateur web + manuel) est à `https://<toi>.github.io/<dépôt>/`.

## 2. Donner une identité propre à ton firmware

Dans `targets/fm1/fm1.toml` d'[OpenVALive_FM-1](https://github.com/Tom-Rfid/OpenVALive_FM-1) (un fork de firmware part d'un dépôt d'appareil ; un changement de moteur ou du Live Core part d'ici) :

| Clé | À changer en |
|---|---|
| `id_prefix` | **une nouvelle valeur `FM-1_` + chiffres**, utilisée par aucun autre firmware. Les installateurs reconnaissent le paquet par elle ; deux firmwares avec la même identité embrouillent utilisateurs et outils. |
| `name` | le nom de ton firmware (fichiers, écran, splash) — et `APP_NAME` dans `targets/fm1/app.h` |
| `usb_manufacturer`, `usb_product` | le nom du FM-1 vu par l'ordinateur |
| `repo`, `install`, `site` | les adresses de ton dépôt et de ton Pages |
| `author`, `tagline`, `description`, `tags`, `screenshot` | la fiche de ton firmware |

Change aussi `SET_MAGIC` dans `app/src/app_state.c` si ton format de réglages diffère : un FM-1 qui a fait
tourner OpenVALive chargera les valeurs par défaut au lieu de mal lire tes données.

## 3. Où faire les modifications

| Tu veux... | Modifier | Garder intact si possible |
|---|---|---|
| les sons : lesquels, leur ordre, les familles, les sons au démarrage | `sounds.conf` (section 3b) | les numéros des sons (`bank.h`) |
| un nouveau moteur | ajouter `core/engines/<nom>/` ([07](07-creer-un-moteur.md)) | les API de `core/dsp/` |
| une autre interface sur le FM-1 | `app/src/ui_*.c` | `app_audio.c` (les règles temps réel) |
| d'autres boutons / CC MIDI | `KNOB_PARAM` dans `app_state.c`, `midi_in_map_cc` dans `app.c` | — |
| une autre carte | un nouveau `targets/<carte>/` ou `connectors/<carte>/` | `core/` |
| un meilleur DSP | `core/dsp/*` + un test dans `tests/` | noms et signatures des fonctions |

Plus tes changements vivent dans de **nouveaux fichiers**, plus il est facile de récupérer les corrections de
l'original (`git pull upstream main`).

## 3b. Les sons : `sounds.conf`

`sounds.conf` (à la racine de ce dépôt) liste chaque son par son nom, tel que l'écran le montre, famille par famille :

```
[PERC]
PLUCK
~METAL        # compilé, caché au départ (l'écran SOUNDS le propose de nouveau)
-CLICK        # pas compilé : laissé hors du firmware (~190 octets de flash chacun)

[START]
T1 = ACID 303
A = LEAD      # un son de synthé
PADS = DRUMS 808
```

- **L'ordre** : dans une famille, les lignes sont l'ordre de PRESET ; l'ordre des familles est celui d'OCT- / OCT+
  (F1 en premier). Les neuf familles (ACID BASS DRUMS PERC LEAD KEYS SOFT FX DARK) gardent leur nom ; leur ordre et
  leurs sons sont libres, chacune garde au moins un son.
- **Chaque son** est dans une famille (avec `-` si tu n'en veux pas). Un kit de batterie avec `-` n'est pas proposé
  (son code reste : le moteur de batterie est unique).
- **[START]** : les sons à l'allumage (T1–T4, A, les pads du SMK-37), avant tout réglage enregistré ; un réglage ou une
  ligne qui tient un son laissé de côté prend le son de sa ligne ici.
- Après un changement : `python3 tools/sounds_conf.py`. Il s'arrête sur une erreur (un nom inconnu, un son en double
  ou dans aucune famille, une famille absente ou sans son compilé, un son de départ laissé de côté) et écrit
  `app/src/sound_conf.h` et `core/engines/va/va_built.h` ; `tests/run_tests.sh` échoue tant qu'ils ne correspondent pas.
- **Le fichier d'un clavier** : copier `sounds.conf` dans le dépôt du clavier (`targets/<carte>/sounds.conf`), y écrire
  ses en-têtes avec `python3 va/tools/sounds_conf.py targets/<carte>/sounds.conf --app targets/<carte>/sound_conf.h
  --va targets/<carte>/va_built.h`, et compiler avec `APP_SOUND_CONF` et `OLS_VA_BUILT` qui les nomment
  (`-DAPP_SOUND_CONF='"…/sound_conf.h"' -DOLS_VA_BUILT='"…/va_built.h"'`).
- **Les numéros des sons sont fixés pour de bon** (`core/engines/bank.h`) : sons de synthé 0–191, kits de batterie à
  partir de 192, USER 1–8 à partir de 208. Un nouveau son de synthé prend le numéro libre suivant, à la fin de
  `va_preset_t` ; les réglages, les live sets et les origines des sons USER ne bougent plus jamais. Pour en ajouter
  un : sa table dans `engine_va_presets.c`, son nom, une ligne dans `sounds.conf`, puis `python3 tools/level_sounds.py`
  pour caler son niveau.

## 3c. Les thèmes : `profiles/` (electro, kids...)

Un **thème** est un firmware fait pour un usage : le même moteur, le même Live Core, les mêmes écrans et commandes,
avec ses propres sons, son écran de démarrage et ses réglages de départ. Electro (les sons acid / techno du
`sounds.conf` à la racine) est le thème par défaut ; chaque autre thème est un dossier sous `profiles/` :

| Fichier | Ce que c'est |
|---|---|
| `profile.h` | son nom, les chemins de ses en-têtes, MAX VOLUME et SCALE LOCK au départ (`OLS_PROFILE_MAX_VOL`, `OLS_PROFILE_SCALE`) |
| `sounds.conf` | ses sons, comme celui de la racine, mais avec **ses propres familles** (1 à 9, 10 lettres au plus) ; seuls les sons qu'il nomme sont compilés |
| `sound_conf.h`, `va_built.h` | écrits par `python3 tools/sounds_conf.py --profile <nom>` (les tests vérifient qu'ils correspondent) |
| `splash.png`, `splash_data.h` | son écran de démarrage (240 × 240) et l'en-tête qu'en fait `tools/make_splash_picture.py` (une palette et des plages, environ 14 Ko) ; le firmware écrit « KIDS  V_x.y.z » dessous |
| `draw_splash.py` | (kids) dessine `splash.png` à partir des polices, tel que validé |

Le thème se choisit à la compilation, avec `OLS_PROFILE_<NOM>` (`profiles/select.h` renvoie à son dossier) : sur le
FM-1, `sh scripts/profile.sh kids` puis `build.py targets/fm1-kids` ; sur le SMK-37, `build.py --profile kids`. Chaque
release a un firmware par thème. Les sons de synthé propres à un thème s'ajoutent au moteur comme les autres (les
numéros 0–191 laissent la place à tous les thèmes) et sont laissés de côté par les autres (`-` dans le `sounds.conf` de
la racine).

Les réglages gardent le thème qui les a enregistrés : un autre thème installé par-dessus repart avec ses sons de
départ, ses sons cachés, son kit des pads, son MAX VOLUME et son SCALE LOCK ; les octaves, le MIDI, les touches de
batterie, l'EQ, les sons USER et les live sets restent.

**Kids** (`profiles/kids`) : 8 familles (MAGIC, ANIMALS, TOYS, BAND, SOFT, BASS, CARTOON, DRUMS), 54 sons dont 20 à lui
(SPARKLE, WAND, BUBBLES, RAINBOW, MEOW, BIRD, FROG, BEE, DUCK, TOY PIANO, XYLO, BOING, ACCORDION, TUBA, BOUNCE BASS,
FALL, SLIDE, HONK, ZIP, SPLASH : tous faits par le moteur de synthèse, sans échantillons) ; MAX VOLUME 70 % et SCALE
LOCK PENTA au départ. Un nouveau thème : un dossier avec `profile.h` et `sounds.conf`, un `#elif` dans
`profiles/select.h`, son nom dans les listes de thèmes des dépôts des claviers (tests et CI).

## 4. Les règles qui font que ça marche

- Lancer `FM1_BASE=~/fm1-base sh tests/run_tests.sh` avant de pousser ; la CI le fait de toute façon.
- Respecter les règles de `core/` ([CLAUDE.md](../../CLAUDE.md)) : float, sans libc, sans malloc, pas de maths
  coûteuses par échantillon.
- Ne jamais bloquer dans `app_render` (c'est l'interruption audio).
- Licences : tes ajouts peuvent être sous toute licence compatible MIT ; garder les mentions existantes ; ne pas
  coller de code GPL (Felucca, Dexed) sauf si ton fork passe en GPL ([09](09-licences.md)).

## 5. Publier une version

```bash
echo 0.2.0 > VERSION
git commit -am "Release 0.2.0" && git tag v0.2.0 && git push --tags
```
La CI compile et publie la release GitHub (firmware, fichiers d'installation, applications bureau, zip du site)
et le site. `bash scripts/update-prebuilt.sh v0.2.0` met ensuite à jour `prebuilt/` dans le dépôt.

## 6. Contribuer en retour

Les corrections et moteurs utiles à tous sont bienvenus : un sujet par pull request, mesures incluses (CPU sur
le FM-1 si c'est du DSP), docs et `STATUS.md` à jour. Voir [CONTRIBUTING](../../CONTRIBUTING.md).

## 7. Faire connaître ton firmware

fm1-base tient une liste des firmwares construits dessus (ouvrir une issue avec le formulaire « List your
firmware »), et les catalogues de firmwares FM-1 lisent `firmware.json` (écrit par chaque build).
