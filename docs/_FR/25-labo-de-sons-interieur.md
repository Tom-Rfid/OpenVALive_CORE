# 25 — Le labo de sons, de l'intérieur : compilation, émulateur, liaisons

Cette doc explique comment le labo est fait et comment le refaire : les logiciels, la compilation du moteur pour le
navigateur, la page, l'émulateur du FM-1, et la manière dont les deux se parlent. Pour s'en servir :
[24 — Le labo de sons](24-labo-de-sons.md).

## 1. Les pièces

```
 OpenVALive_CORE (MIT)                                  OpenVALive_FM-1 (MIT) + fm1-base (MPL-2.0)
 ┌───────────────────────────────────────┐            ┌──────────────────────────────────────────┐
 │ core/engines/va, drum, core/api       │            │ targets/fm1 : l'app du FM-1 (va/app)     │
 │   │  emcc                              │            │   │  fm1-base tools/build.py --web         │
 │   ▼                                    │            │   ▼                                      │
 │ tools/sound_lab/ova_web.c ─► ova.wasm  │            │ build/emu/app.wasm  + page, worklet      │
 │   │  build.py (base64 dans la page)    │            │ + web.c, web/emu/app.js, app_worklet.js  │
 │   ▼                                    │            │   (les sons de dev)                      │
 │ site/index.html  (le labo)  ──────────── BroadcastChannel "openvalive-dev-sounds" ──►  emu/      │
 └───────────────────────────────────────┘     ou fichier .json            └──────────────────────┘
```

| Pièce | Où | Licence |
|---|---|---|
| Le moteur du labo (`ova_web.c`) | CORE `tools/sound_lab/` | MIT |
| La page du labo (`lab.html` → `site/index.html`) | CORE `tools/sound_lab/` | MIT |
| Les sons de dev dans les moteurs | CORE `core/engines/va/engine_va_presets.c`, `core/engines/drum/engine_drum.c` | MIT |
| Les sons de dev dans l'app | CORE `app/src/dev_sounds.c` | MIT |
| Les exports de l'émulateur et sa partie de page | FM-1 `targets/fm1/web.c`, `targets/fm1/web/emu/` | MIT |
| L'émulateur lui-même (simulateur, page, worklet) | fm1-base `web/emu/`, `host/` | MPL-2.0 |

Rien de GPL dans CORE : le labo et les sons de dev sont du code MIT écrit pour OpenVALive.

## 2. Les logiciels

| Logiciel | Pour quoi | Version utilisée |
|---|---|---|
| Emscripten (`emcc`) | compiler le C en WebAssembly : le moteur du labo, l'émulateur | 3.1.6 (paquet Ubuntu) ici ; la CI du FM-1 prend 3.1.74 |
| Python 3 | `build.py`, `tools/sounds_conf.py`, fm1-base `tools/build.py` | 3.11 et plus |
| fm1-base | le simulateur du FM-1 et son outil de build | `git clone --recursive https://github.com/charlesvestal/fm1-base` |
| un navigateur récent | la page (Web Audio, WebAssembly, BroadcastChannel) | Chrome, Edge, Firefox, Safari |
| Playwright (facultatif) | tester les pages sans écran | Python `playwright` |

Pas de Node, pas de npm, pas de framework : la page est un seul fichier HTML avec son JavaScript.

**Emscripten trop ancien pour fm1-base.** fm1-base passe `-sSTACK_SIZE=…`, un réglage que les versions d'avant 3.1.25
appelaient `TOTAL_STACK`. Avec le paquet Ubuntu (3.1.6), un petit script `emcc` placé devant dans le `PATH` renomme
le réglage et appelle le vrai `emcc` :

```python
#!/usr/bin/env python3
# emcc 3.1.6 pour fm1-base : renomme les réglages qui ont changé de nom
import os, sys
a = [x.replace('STACK_SIZE=', 'TOTAL_STACK=') if 'STACK_SIZE=' in x and 'ASYNCIFY' not in x else x for x in sys.argv[1:]]
os.execv('/usr/bin/emcc', ['emcc'] + a)
```

Avec Emscripten 3.1.74 (emsdk, comme la CI), il n'en faut pas.

## 3. Le moteur du labo en WebAssembly

`tools/sound_lab/ova_web.c` est un petit fichier C qui met ensemble, dans un seul module :

- le **moteur VA** par l'API C (`core/api/ols_synth.c`, qui prend aussi `core/live/midi_in.c`) ;
- le **moteur de batterie** (`core/engines/drum`) ;
- la **réverbe du clavier** : le même réseau que `reverb_render` dans `app/src/app_audio.c` (quatre filtres en
  peigne amortis, deux passe-tout par côté, calculés à demi-fréquence), en flottants ;
- les **candidats** : des fonctions qui posent leurs réglages sur `INIT` (`aqua2()`, `acid()`, `aqua1()`).

Ce qu'il exporte, et que la page appelle :

| Export | Rôle |
|---|---|
| `ova_init(sr)` | démarre les moteurs à la fréquence de la carte son ; le delay a la longueur de celui du FM-1 (371 ms) |
| `ova_load(n)` | charge un son : 0..191 synthé, 192.. kits, 300.. candidats |
| `ova_note(note, vel)` | une note (vélocité 0 : relâchée) |
| `ova_render(n)` | calcule n échantillons (512 au plus) dans `ova_left()` / `ova_right()` |
| `ova_pcount()`, `ova_pname(id)`, `ova_pget(id)`, `ova_pset(id, v)` | tous les paramètres du son chargé (VA ou kit) |
| `ova_choices(id)`, `ova_choice(id, i)` | les choix nommés d'un paramètre, comme la page SOUND EDIT (`app/src/sound_edit.c`) |
| `ova_init_value(id)` | la valeur d'`INIT`, pour écrire la table C |
| `ova_reverb(level, hall)` | la réverbe du clavier |
| `ova_name(n)`, `ova_count()` | le nom d'un son, le nombre de sons synthé |

La compilation (ce que fait `build.py`, depuis la racine de CORE) :

```bash
emcc -O3 -I. -Icore/api -DOLS_VA_BUILT='"tools/sound_lab/build/va_all.h"' --no-entry \
     -s STANDALONE_WASM=1 -s ERROR_ON_UNDEFINED_SYMBOLS=1 -s INITIAL_MEMORY=4194304 -s TOTAL_STACK=65536 \
     tools/sound_lab/ova_web.c core/api/ols_synth.c core/live/midi_in.c core/dsp/dsp_runtime.c \
     core/engines/va/*.c core/engines/drum/*.c -o tools/sound_lab/build/ova.wasm
```

- `--no-entry` et `STANDALONE_WASM` : un module sans `main` et sans code JavaScript d'Emscripten. Il n'importe rien ;
  la page l'instancie elle-même avec `WebAssembly.instantiate`.
- `va_all.h` : `va_built.h` avec tous les sons à 1, pour que le labo ait tous les sons, même ceux qu'un firmware laisse
  de côté (`sounds.conf`).
- Environ 55 Ko. Dix secondes de son se calculent en quelques dizaines de millisecondes.

## 4. La page du labo

`lab.html` est le modèle. `build.py` y remplace des marques :

| Marque | Remplacée par |
|---|---|
| `__WASM__` | `ova.wasm` en base64 : la page n'a besoin d'aucun autre fichier |
| `__ROWS__` | les sons : leur famille dans `sounds.conf` et `profiles/kids/sounds.conf`, leur version (`catalog.json`), leur démo |
| `__FAM__` | l'ordre des familles, normale et kids |
| `__VA_ENUM__`, `__DR_ENUM__` | les noms C des paramètres (`VA_P_*`, `DR_P_*`), lus dans `engine_va.h` et `engine_drum.h` |
| `__CORE__` | `git describe` de CORE |

Comment la page joue :

- **Le son.** Un `ScriptProcessorNode` de 1024 échantillons appelle `ova_render`. Il marche partout, même ouvert en
  fichier local, sans serveur ni second fichier (un AudioWorklet demanderait un fichier à part et un serveur).
- **La démo.** Les phrases sont celles qui ont servi aux fichiers d'écoute. Les notes tombent à l'échantillon près :
  le rendu est coupé exactement à chaque note.
- **Les mesures.** La crête et le RMS sont calculés sur ce que rend le moteur ; le spectre vient d'un `AnalyserNode`.
- **Les courbes.** Le filtre est la réponse exacte d'un filtre d'état à 2 pôles avec l'amortissement du moteur
  (`k = 2 − 1,96 × reso`, `core/dsp/svf.h`) ; les enveloppes viennent des temps du moteur
  (`engine_va_params.c` : 1 ms à 8 s, exponentiel).
- **Les réglages gardés.** `localStorage`, une clé par son (`ovalab:<numéro>`) : seulement les paramètres changés.

`catalog.json` dit dans quelle version chaque son est arrivé, et quelle démo lui va. Un son qui n'y est pas apparaît
en rose (nouveau). Pour un nouveau son, ajoute sa ligne.

```bash
python3 tools/sound_lab/build.py                                  # -> tools/sound_lab/site/index.html
python3 tools/sound_lab/build.py --emu ../OpenVALive_FM-1/targets/fm1/build/emu   # + l'émulateur dans site/emu/
```

`site/index.html` est dans le dépôt : on l'ouvre sans rien compiler. Refais-le après un changement de son, de
paramètre ou de `sounds.conf`.

## 5. L'émulateur du FM-1

L'émulateur vient de fm1-base. Son outil de build compile **toute l'app du FM-1** (le même `app.c`, `va/app`,
`va/core`) contre un FM-1 simulé (`host/plat_host.c`), en WebAssembly. La page dessine l'écran, les boutons, les
touches ; le son tourne dans un AudioWorklet.

```bash
cd OpenVALive_FM-1
python3 ~/fm1-base/tools/build.py targets/fm1 --web      # -> targets/fm1/build/emu/ (app.wasm, page, worklet)
cd targets/fm1/build && python3 -m http.server 8000      # puis http://localhost:8000/emu/
```

Ce que le FM-1 y ajoute pour les sons de dev :

| Fichier (dépôt FM-1) | Rôle |
|---|---|
| `targets/fm1/fm1.toml` : `web_cflags = ["-DOLS_DEV_SOUNDS"]` | les sons de dev compilés **seulement** pour l'émulateur |
| `targets/fm1/app.h` : `#define APP_WEB` | fm1-base inclut alors `targets/fm1/web.c` dans l'émulateur |
| `targets/fm1/web.c` | les exports : `web_dev_sound(son, id, valeur)`, `web_dev_forget(son)`, `web_dev_apply()` |
| `targets/fm1/web/emu/app_worklet.js` | côté worklet : reçoit les sons de dev de la page et appelle les exports |
| `targets/fm1/web/emu/app.js` | côté page : écoute le labo, charge un `.json`, garde les sons de dev, les boutons **Dev sounds** et **Forget dev sounds** |

La cible Kids (`targets/fm1-kids`, faite par `scripts/profile.sh kids`) reprend ces fichiers : son émulateur a les
mêmes sons de dev. Dans le labo, il est servi dans `emu-kids/`, avec ses réglages sauvés à part de ceux de
l'émulateur normal (`build.py` renomme leurs clés).

fm1-base prend ces fichiers de lui-même : `app.js` et `app_worklet.js` d'un dossier `web/emu/` de la cible deviennent
la partie propre de l'app sur la page et dans le worklet.

### L'émulateur du SMK-37

Il vit dans le dépôt SMK-37 (GPL-3.0), `targets/smk37/web/` :

| Fichier | Rôle |
|---|---|
| `smk_web.c` | l'app du SMK-37 (`smk37_app.c`, le Live Core, les moteurs) sur un faux SDK et un faux panneau, comme le test hôte (`tests/host_test.c`) ; ses exports : le panneau (`web_key`, `web_pad`, `web_enc`, `web_fader`, `web_buttons`), le son (`web_render`, qui fait aussi tourner la boucle de contrôle une fois par milliseconde de son), l'écran, les LED, les pads, la flash, et les sons de dev (`web_dev_*`) |
| `worklet.js` | l'AudioWorklet : le son, et ~30 fois par seconde l'écran, les lumières et les secteurs de flash écrits |
| `index.html` | le panneau : le simulateur SMK-37 de Felucca SMK (Chance Roth, GPL-3.0) tel que FMini-1 (Guilherme Ruppert, GPL-3.0) l'a mis en forme, avec les noms et le câblage d'OpenVALive ; les sons de dev comme sur le FM-1 |

`python3 targets/smk37/build.py --web [--profile kids]` (emcc, avec smk37_open et fm1-base) → `targets/smk37/build/web/`
(`web-kids/`). La CI du SMK-37 le construit à chaque push, le teste (`tests/emu_test.mjs`) et, sur `main`, le met sur
le site : `tom-rfid.github.io/OpenVALive_SMK-37/emu/` et `/emu-kids/`.

## 6. Le chemin d'un son de dev dans le code du firmware

```
labo : un curseur bouge
  └─ localStorage ovalab:<son> = { id: valeur, ... }
  └─ BroadcastChannel "openvalive-dev-sounds" : { format, sounds: { "<son>": { name, params: { "<id>": v } } } }
émulateur, page (app.js)
  └─ garde le tout (localStorage "openvalive-dev-sounds"), n'envoie que les sons qui ont changé
  └─ node.port.postMessage({ type: "app", dev: { sounds } })
émulateur, worklet (app_worklet.js)
  └─ pour chaque son : web_dev_forget(son), puis web_dev_sound(son, id, v) pour chaque paramètre, puis web_dev_apply()
app (va/app/src/dev_sounds.c, compilé avec PLAT_WEB et OLS_DEV_SOUNDS)
  └─ app_dev_sound : engine_va_dev_set (synthé) ou engine_drum_dev_set (kit) ; marque le son
  └─ app_dev_apply : send_preset(piste, son) pour chaque piste qui joue un son marqué, et pour A
moteurs (core/engines, OLS_DEV_SOUNDS)
  └─ engine_va_load_preset : INIT, puis les changements du son, puis les changements de dev
  └─ engine_drum_load_kit : le 808, puis le kit, puis les changements de dev
```

Points à retenir :

- **Rien dans le firmware.** Sans `OLS_DEV_SOUNDS`, les tableaux et les fonctions n'existent pas. Le firmware du
  FM-1 et du SMK-37 est compilé sans : son code ne change pas.
- **Le firmware n'est pas recompilé** pour un son : la table du son reste celle du firmware, les changements sont
  posés par-dessus à chaque chargement.
- **Un son rechargé** l'est par le chemin normal (`send_preset`, l'événement `EV_PRESET`) : les notes en cours
  s'arrêtent et les boutons tournés sur cette piste, pas encore sauvés, reviennent au son.
- **Par numéro.** Les sons et les paramètres sont donnés par numéro. Les numéros de sons ne bougent jamais (doc des
  sons, `bank.h`) ; ceux des paramètres changent si on en ajoute au milieu d'un enum : le labo et l'émulateur doivent
  venir du même CORE.
- `tests/dev_sounds_test.c` (dans `make test`) vérifie la surcouche : posée au chargement, retirée, effacée, pour un
  son et un kit.

## 7. Comment le labo et l'émulateur se parlent

`BroadcastChannel` envoie un message à toutes les pages **du même site** ouvertes dans **le même navigateur**. Le
labo envoie sur le canal `openvalive-dev-sounds`, l'émulateur l'écoute. Il faut donc les servir ensemble :

| Où | Le labo | L'émulateur | Ça se parle ? |
|---|---|---|---|
| l'artifact « Labo de sons » | `index.html` | `emu/`, affiché dans la page du labo | oui (dans un nouvel onglet, le navigateur peut cloisonner : utilise l'émulateur affiché dans la page) |
| GitHub Pages | `tom-rfid.github.io/OpenVALive_CORE/lab/` (CI de CORE, `ci.yml`, à chaque push sur `main`) | `tom-rfid.github.io/OpenVALive_FM-1/emu/` et `/emu-kids/` (CI du FM-1, `build.yml`) | oui : deux dépôts, mais le même site (`tom-rfid.github.io`) pour le navigateur |
| un dossier servi en local | `site/index.html` | `site/emu/` (`build.py --emu …`) | oui : `cd tools/sound_lab/site && python3 -m http.server 8000` |
| le labo ouvert en fichier, l'émulateur en ligne | `file://…` | `tom-rfid.github.io/…/emu/` | non : passe par le `.json` |

Le fichier `.json` a le même contenu que le message : on l'enregistre dans le labo et on le charge avec le bouton
**Dev sounds** de l'émulateur.

## 8. Refaire tout de zéro

```bash
# les dépôts, côte à côte
git clone -b sound-lab --recursive https://github.com/Tom-Rfid/OpenVALive_FM-1
git clone --recursive https://github.com/charlesvestal/fm1-base ~/fm1-base
cd OpenVALive_FM-1

# 1. l'émulateur, avec les sons de dev
python3 ~/fm1-base/tools/build.py targets/fm1 --web

# 1b. l'émulateur Kids (son dossier est fait par scripts/profile.sh)
sh scripts/profile.sh kids && python3 ~/fm1-base/tools/build.py targets/fm1-kids --web

# 2. le labo (dans le CORE du sous-module va/), avec les deux émulateurs à côté
python3 va/tools/sound_lab/build.py --emu targets/fm1/build/emu --emu-kids targets/fm1-kids/build/emu

# 3. les deux, servis ensemble
cd va/tools/sound_lab/site && python3 -m http.server 8000
# labo : http://localhost:8000/      émulateur : http://localhost:8000/emu/

# 4. les tests
cd ../../.. && make test                                       # CORE (dans va/)
cd .. && FM1_BASE=~/fm1-base sh tests/run_tests.sh             # FM-1
```

## 9. Pièges

- **Le nom des tableaux.** Le FM-1 compile toute la DSP dans un seul fichier (`ols_dsp.c`). Deux `static` du même
  nom dans deux moteurs s'y cognent : ceux des sons de dev s'appellent `va_dev_*` et `dr_dev_*`.
- **Le paquet Emscripten d'Ubuntu** est trop vieux pour fm1-base : le script de la partie 2, ou emsdk.
- **Ouvrir l'émulateur en fichier** ne marche pas : WebAssembly dans un worklet demande un serveur HTTP. Le labo seul,
  lui, s'ouvre en fichier.
- **La première fois**, l'émulateur attend **Switch on** (le navigateur ne lance pas de son sans un clic). Les sons
  de dev gardés partent dès qu'il démarre.
- **Le `reader/words.js` manquant** (une erreur 404 dans la console) est normal : c'est la voix du lecteur d'écran,
  absente sans fm1-reader.
