# Sound lab / Labo de sons

`site/index.html`: the firmware's engines in a web page. Open it (a double click is enough), pick a sound, turn its
parameters while it plays, copy it as a C table, send it to the FM-1 emulator.
Ouvre `site/index.html` (un double-clic suffit), choisis un son, tourne ses paramètres pendant qu'il joue, copie-le en
table C, envoie-le à l'émulateur du FM-1.

| | EN | FR |
|---|---|---|
| Using it / S'en servir | [docs/_EN/24-sound-lab.md](../../docs/_EN/24-sound-lab.md) | [docs/_FR/24-labo-de-sons.md](../../docs/_FR/24-labo-de-sons.md) |
| How it is made / Comment c'est fait | [docs/_EN/25-sound-lab-inside.md](../../docs/_EN/25-sound-lab-inside.md) | [docs/_FR/25-labo-de-sons-interieur.md](../../docs/_FR/25-labo-de-sons-interieur.md) |

| File | |
|---|---|
| `ova_web.c` | the engines, the keyboard's reverb and the candidates, for WebAssembly |
| `lab.html` | the page's template |
| `catalog.json` | the version that brought each sound, the demo that suits it |
| `build.py` | `python3 tools/sound_lab/build.py [--emu FM1/targets/fm1/build/emu]` -> `site/index.html` (needs emcc) |
| `site/index.html` | the lab, built (kept in the repository) |
