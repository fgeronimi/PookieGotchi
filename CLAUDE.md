# PookieGotchi

Tamagotchi DIY sur ESP32-C3 : on élève Pookie, un loulou de Poméranie.
Matériel et boîtier repris de [PotGotchi](https://github.com/hane94/PotGotchi)
(boîtier sur MakerWorld, modèle 3476394). Firmware réécrit de zéro.

Le plan et toutes les décisions de design sont dans `docs/plan.md`. Les jalons sont les issues #1 à #6.
**Pas de matériel pour l'instant** : tout se développe et se valide dans l'émulateur SDL2.
Ne pas proposer de tester sur la carte avant M6.

## Commandes

```sh
pio run -e emulator -t exec     # compile et lance l'émulateur (SDL2 via Homebrew)
pio test -e test                # tests de la logique pure
pio run -e esp32c3              # vérifie que le firmware compile
tools/web/build.sh              # version navigateur (Emscripten, hors PlatformIO)
python3 tools/readme/captures.py # refait les images du README (docs/media/), après un build emulator
POOKIE_START_HOUR=12 POOKIE_INPUT="OLO" POOKIE_SNAPSHOT=out.png .pio/build/emulator/program
```

La dernière ligne joue une séquence de boutons puis capture l'écran : c'est comme ça qu'on
vérifie un rendu (syntaxe des jetons dans le README). Supprimer `save.bin` avant pour
partir d'un Pookie neuf.

Trois envs : `emulator` (SDL2 + LovyanGFX), `test` (logique pure seulement, sans lib),
`esp32c3` (Arduino). Un nouveau dossier de logique pure doit être ajouté au
`build_src_filter` de `test`.

L'émulateur ouvre une fenêtre : depuis un sandbox, il quitte sans rien afficher.
`POOKIE_SNAPSHOT` est le moyen de vérifier un rendu sans interaction.

## Architecture

- `src/app/` : boucle à 30 fps, commune aux deux plateformes.
- `src/game/` : état de Pookie (`pet`), réglages (`tuning.h`), sauvegarde versionnée (`save`).
  C++ pur, le temps arrive en paramètre (epoch). Pas de `Arduino.h`
  ni de SDL. Toutes les constantes de réglage dans un seul fichier.
- `src/input/` : anti-rebond et fronts des boutons, C++ pur.
- `src/hal/hal.h` : fonctions libres, une implémentation par env via `build_src_filter`
  (`desktop/` SDL2, `esp32/`). Chacune a son `main.cpp` qui appelle `app::setup/loop`.
  Les outils de debug (horloge accélérée, overlay, captures) vivent entièrement dans
  `hal/desktop/` : le reste du code ne sait pas qu'ils existent.
  `hal/web/` : la version navigateur, compilée par `tools/web/build.sh` (PlatformIO n'a pas
  d'Emscripten) et publiée sur Pages ; la page `web/index.html` fait écran, boutons et son.
  Exclu des envs `emulator` et `esp32c3`. La boucle est cadencée par le navigateur :
  `hal::sleepMs` ne bloque pas.
- `src/control/` : écrans, menu, rétroéclairage, reset caché, messages. C++ pur et testé :
  appelle les actions du jeu, expose un état que l'UI dessine et des « cues » que l'app
  traduit en sons. Toute règle d'interaction va ici, pas dans `ui/`. `minigame.*` : la
  logique du mini-jeu, pas de temps plafonné à 50 ms pour qu'une frame lente ne traverse
  pas la ligne de prise.
- `src/ui/` : rendu dans un framebuffer plein écran. Lit l'état du jeu et du contrôleur,
  ne modifie jamais rien. Pookie, objets et décors viennent des sprites (`sprite.*` →
  `gfx/rle.h`) ; barre d'état, menu et icônes restent procéduraux (`icons.*`).
  `text.*` compose les accents à la main sur Font2 (pas de `œ` : écrire « Ruban », pas « Nœud »).
- `src/gfx/rle.h` : décodeur RLE pur (miroir, clipping), testé.
- `assets/` : PNG sources + `manifest.json` (animations, frames, fps, calques, budget).
  Contraintes pour dessiner : `assets/README.md`. `tools/sprites.py` (stdlib seule,
  décodeur PNG maison) les convertit en `src/assets/generated/` à chaque build via le
  hook `tools/pio_sprites.py` ; ce dossier est ignoré par git, ne jamais l'éditer.
  Pookie (60×60), les objets et les décors sont dessinés en demi-taille et agrandis ×2 au build (`scale`
  du manifest) : le code ne voit que la taille affichée. Tests du script : `python3 -m unittest discover -s tools`.
  Les PNG de Pookie sont générés par `tools/pookie/draw.py` depuis `master.txt` : modifier
  le modèle ou le script, pas les PNG.
- `test/` : tests Unity en natif.

## Matériel cible (figé par le boîtier)

| Élément | Référence | Broches |
|---|---|---|
| MCU | ESP32-C3 dev board, USB-C | — |
| Écran | TFT 1,69" ST7789V3, 240×280, SPI | CS=1 DC=2 RST=3 MOSI=4 SCLK=5 BL=0 |
| Boutons | module 1×4, actifs à LOW, pull-up interne | Gauche=18 OK=19 Droite=9 Love=10 |
| Buzzer | piezo passif | 7 |

Pinout dans un seul header de `hal/esp32/`.

## Pièges connus

- Le temps du jeu vient toujours de l'horloge injectée, jamais de `millis()` ni de
  `time()` en direct : c'est ce qui permet l'accélération et les tests.
- Ne jamais persister une valeur de `millis()` : elle repart à 0 au boot. Persister de l'epoch.
- Sans heure valide (pas de NTP), supposer qu'aucun temps n'a passé.
- Le rattrapage hors tension est plafonné à 24 h.
- La struct de sauvegarde est versionnée : tout changement de champ = nouvelle version + migration.
- Un sprite 120×120 en RGB565 brut pèse 28 Ko : toujours passer par le pipeline RLE.
- Le framebuffer fait 134 Ko : éviter les autres gros buffers côté ESP32 (≈400 Ko de RAM).
- Arduino définit des macros (`bit`, `min`, `max`, `abs`...) : ne pas nommer de fonction
  comme elles, sinon seul le build `esp32c3` casse.
- Toujours inclure `<algorithm>` pour `std::clamp/min/max` : Clang (Mac) tolère l'oubli,
  GCC (CI Linux) non. Vérif : `grep -rlE 'std::(clamp|min|max)' src | xargs grep -L '<algorithm>'`.
- `createPng` de LovyanGFX renvoie `nullptr` si on ne lui passe pas largeur et hauteur.
- La config écran ESP32 (offset_y=20, invert, canal PWM) n'est pas validée sur carte.
- GPIO 9 est une broche de strapping : le bouton Droite ne doit pas être maintenu au reset.
- Pas d'OTA : la partition `huge_app` est nécessaire pour les sprites.

## Licence

GPL-3.0.

## Commits

Conventional Commits (`feat:`, `fix:`, `docs:`, `chore:`, `test:`, `refactor:`, `ci:`), sujet en français.
Jalon fermé par `Closes #n` dans le corps.
