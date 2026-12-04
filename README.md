# PookieGotchi 🐶

Un tamagotchi DIY sur ESP32-C3 dans lequel on élève **Pookie**, un loulou de Poméranie.

Nourris-le, joue avec lui, brosse son pelage (un loulou, ça perd ses poils) et laisse-le
dormir. Pookie vit en temps réel. Il ne meurt jamais, mais il se souvient de la façon dont
on s'occupe de lui : bien traité, il débloque des accessoires, et négligé, il boude.

> 🚧 Projet en cours. Le firmware est développé dans un émulateur desktop en attendant le
> matériel. Voir le [plan](docs/plan.md) et les [jalons](https://github.com/fgeronimi/PookieGotchi/issues).

**[Jouer dans le navigateur](https://fgeronimi.github.io/PookieGotchi/)** : le même jeu, compilé en
WebAssembly. La sauvegarde reste dans le navigateur.

## Matériel

| Pièce | Détail |
|---|---|
| Carte | ESP32-C3 dev board, USB-C |
| Écran | TFT 1,69" ST7789V3, 240×280, SPI |
| Boutons | module 1×4 |
| Buzzer | piezo passif |
| Boîtier | impression 3D, [PotGotchi sur MakerWorld](https://makerworld.com/en/models/3476394-potgotchi-diy-mini-game-plant-tamagotchi) |

### Câblage

| Écran | GPIO |
|---|---|
| SCL | 5 |
| SDA | 4 |
| RES | 3 |
| DC | 2 |
| CS | 1 |
| BLK | 0 |
| VCC / GND | 3V3 / GND |

| Bouton | GPIO |
|---|---|
| Gauche | 18 |
| OK | 19 |
| Droite | 9 |
| Love | 10 |
| Commun | GND |

Buzzer : GPIO 7 et GND.

## Développement

Prérequis : [PlatformIO](https://platformio.org/) et SDL2.

```sh
brew install platformio sdl2
```

| Commande | Effet |
|---|---|
| `pio run -e emulator -t exec` | compile et lance l'émulateur |
| `pio test -e test` | lance les tests de la logique de jeu |
| `pio run -e esp32c3 -t upload` | flashe la carte |
| `tools/web/build.sh` | version navigateur dans `build/web/` (Emscripten : `brew install emscripten`) |

La version navigateur se teste avec `python3 -m http.server -d build/web`. Elle est publiée
sur GitHub Pages à chaque push sur `main`.

### Sprites

Pookie, les objets et les décors sont des PNG dans [`assets/`](assets/), convertis
automatiquement au build. Formats, tailles et ancres : [`assets/README.md`](assets/README.md).

### Émulateur

<p>
  <img src="docs/images/day.png" alt="Pookie le jour" width="200">
  <img src="docs/images/menu.png" alt="Le menu" width="200">
  <img src="docs/images/status.png" alt="L'écran statut" width="200">
  <img src="docs/images/minigame.png" alt="Le mini-jeu" width="200">
  <img src="docs/images/night.png" alt="Pookie la nuit" width="200">
</p>

| Touche | Bouton | Action |
|---|---|---|
| ← / → | Gauche / Droite | déplacer Pookie, naviguer dans le menu |
| Entrée | OK | ouvrir le menu, valider (au relâchement) |
| Espace | Love | caresse ; ferme le menu |
| Entrée + ← 5 s | OK + Gauche | remise à zéro, avec confirmation |

Menu : Gamelle, Jouer, Brosser, Dodo, Statut. L'écran baisse à 20 % après une minute
sans appui et s'éteint la nuit ; un appui sur l'écran éteint ne fait que le rallumer.

Jouer lance « attrape la balle » : 15 s pour attraper avec ← / → ce qui tombe. Une balle
vaut 1 point, l'os doré (rare) 3. Le score donne la joie gagnée ; Love abandonne sans
rien gagner ni dépenser.

Debug :

| Touche | Action |
|---|---|
| T | vitesse du temps ×1 → ×60 → ×3600 |
| H | avancer de 13 h |
| J | avancer de 3 jours |
| D / N | avancer jusqu'à 12 h / 23 h |
| O | overlay (vitesse, date du jeu, fps) |
| A | enchaîne toutes les animations de Pookie, nues puis avec accessoires (A pour revenir au jeu, boutons bloqués pendant ce temps) |
| P | capture PNG dans `screenshots/` |
| Ctrl+1…6 | zoom de la fenêtre |

Le temps du jeu ne recule jamais, comme sur l'appareil : les bonds vont toujours vers l'avant.

Variables d'environnement :
- `POOKIE_START_HOUR=23` démarre à la prochaine occurrence de cette heure ;
- `POOKIE_INPUT="O R O"` joue une séquence de boutons au démarrage (`L R O V` = Gauche,
  Droite, OK, Love ; `.` = attente ; `#` = OK + Gauche maintenus pendant un pas) ;
- `POOKIE_GALLERY=1` démarre directement sur l'enchaînement des animations (touche A) ;
- `POOKIE_SNAPSHOT=out.png` joue la séquence, rend quelques frames, enregistre l'image et quitte.

```sh
POOKIE_START_HOUR=12 POOKIE_INPUT="OLO" POOKIE_SNAPSHOT=statut.png .pio/build/emulator/program
```

## Crédits

- Matériel et boîtier : [PotGotchi](https://github.com/hane94/PotGotchi) par hane94.
- Idée d'origine : [Esp32-Tamagotchi](https://github.com/derdacavga/Esp32-Tamagotchi) par derdacavga (DSN Industries).

## Licence

[GPL-3.0](LICENSE)
