<div align="center">

<img src="docs/media/banniere.webp" width="100%" alt="PookieGotchi : deux petits boîtiers, Pookie qui dort la nuit et Pookie debout le jour">

<br>

<img src="docs/media/anim-idle.webp" width="150" alt="Pookie, un loulou de Poméranie en pixel art, qui respire et cligne des yeux">

**Un tamagotchi à fabriquer soi-même.**<br>
On élève Pookie, un loulou de Poméranie, en temps réel, sur un écran de 1,69" tenu dans la main.<br>
Il ne meurt jamais, mais il se souvient de la façon dont on s'occupe de lui.

<br>

<a href="https://fgeronimi.github.io/PookieGotchi/"><img src="docs/media/jouer.webp" width="300" alt="Jouer dans le navigateur"></a>

<sub>Gratuit, sans inscription, dans le navigateur · 4 jauges · 3 accessoires à débloquer · 12 animations</sub>

<br>

[![CI](https://github.com/fgeronimi/PookieGotchi/actions/workflows/ci.yml/badge.svg)](https://github.com/fgeronimi/PookieGotchi/actions/workflows/ci.yml)
[![Pages](https://github.com/fgeronimi/PookieGotchi/actions/workflows/pages.yml/badge.svg)](https://github.com/fgeronimi/PookieGotchi/actions/workflows/pages.yml)
[![Licence : GPL-3.0](https://img.shields.io/badge/licence-GPL--3.0-e0707c?labelColor=4a2e1a)](LICENSE)
[![ESP32-C3](https://img.shields.io/badge/ESP32--C3-Arduino-b9874a?labelColor=4a2e1a&logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs/esp32-c3)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-6-b9874a?labelColor=4a2e1a&logo=platformio&logoColor=white)](https://platformio.org)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-b9874a?labelColor=4a2e1a&logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/17)
[![WebAssembly](https://img.shields.io/badge/WebAssembly-Emscripten-b9874a?labelColor=4a2e1a&logo=webassembly&logoColor=white)](https://emscripten.org)

<br><br>

[Le principe](#le-principe) · [Comment on joue](#comment-on-joue) · [En images](#en-images) · [Le matériel](#le-matériel) · [Développement](#développement) · [Crédits](#crédits)

</div>

<br>

<table>
<tr>
<td width="33%"><img src="docs/media/repas.webp" width="100%" alt="Pookie mange dans sa gamelle"></td>
<td width="33%"><img src="docs/media/jeu.webp" width="100%" alt="Le mini-jeu : Pookie attrape les balles qui tombent"></td>
<td width="33%"><img src="docs/media/nuit.webp" width="100%" alt="La nuit, Pookie dort en boule dans son panier"></td>
</tr>
</table>

## Le principe

Pookie a quatre besoins, qui baissent en temps réel : on le nourrit, on joue avec lui, on le
laisse dormir et on le brosse (un loulou, ça perd ses poils). Il vit à l'heure de la maison :
il dort de 22 h à 7 h, et ses besoins ralentissent pendant la nuit.

| Jauge | Ce qui la fait baisser | Ce qui la remonte |
|---|---|---|
| **Faim** | vide en ~8 h | la gamelle |
| **Joie** | vide en ~10 h | le mini-jeu, une caresse, le brossage |
| **Énergie** | ~16 h éveillé, le jeu | la nuit, une sieste |
| **Toilettage** | ~2 jours ; des touffes de poils tombent au sol | le brossage, une touffe à la fois |

**Pas de mort.** Négligé, Pookie ne disparaît pas : il boude. Ce qui compte, c'est la
**relation**, une jauge cachée qui se construit en semaines et s'abîme en quelques jours :

- chaque journée où toutes les jauges restent au-dessus de 30 % la fait monter ;
- une jauge restée vide plus de 6 h la fait baisser, et gaver un Pookie déjà repu aussi ;
- bien traité, Pookie débloque un **collier**, puis un **ruban**, puis un **panier** ;
- mal traité, il tourne le dos et ignore une caresse sur deux.

Éteint, il ne s'arrête pas : à l'allumage, le temps écoulé est rattrapé (plafonné à 24 h),
et après plus de 12 h d'absence, il fait la fête aux retrouvailles.

## Comment on joue

Quatre boutons, sous l'écran.

| Bouton | Clavier (navigateur, émulateur) | Effet |
|---|---|---|
| **◀ / ▶** | ← / → | promène Pookie ; dans le menu, change d'action |
| **OK** | Entrée | ouvre le menu, valide |
| **♥** | Espace | une caresse (une toutes les 10 min) ; ferme le menu |
| **OK + ◀**, 5 s | Entrée + ← | remise à zéro, avec confirmation |

Le menu : **Gamelle**, **Jouer**, **Brosser**, **Dodo** (une sieste de jour) et **Statut**
(les jauges en détail, l'âge, les accessoires).

**Jouer** lance « attrape la balle » : 15 secondes pour attraper ce qui tombe, avec ◀ et ▶.
Une balle vaut 1 point ; l'os doré, plus rare, en vaut 3. Le score donne la joie gagnée.

Sous 20 %, une jauge déclenche une alerte : Pookie aboie (une fois par heure au plus, jamais
la nuit) et une icône reste affichée. L'écran baisse après une minute sans appui et s'éteint
la nuit.

## En images

<table>
<tr>
<td width="33%"><img src="docs/media/jour.webp" width="100%" alt="Pookie se promène dans le salon"></td>
<td width="33%"><img src="docs/media/brossage.webp" width="100%" alt="Le brossage : les touffes disparaissent"></td>
<td width="33%"><img src="docs/media/caresse.webp" width="100%" alt="Une caresse : des cœurs s'envolent"></td>
</tr>
<tr>
<td><b>Une promenade.</b> ◀ et ▶ le font marcher. Le panier est débloqué.</td>
<td><b>Le brossage.</b> Une touffe de poils en moins à chaque coup de brosse.</td>
<td><b>Une caresse.</b> Un peu de joie, et des cœurs.</td>
</tr>
<tr>
<td><img src="docs/media/boude.webp" width="100%" alt="Pookie boude, de dos"></td>
<td><img src="docs/media/retrouvailles.webp" width="100%" alt="Les retrouvailles : Tu m'as manqué !"></td>
<td><img src="docs/media/statut.webp" width="100%" alt="L'écran statut : jauges, âge et accessoires"></td>
</tr>
<tr>
<td><b>Il boude.</b> La relation est au plus bas : il tourne le dos.</td>
<td><b>Les retrouvailles.</b> Après plus de 12 h sans nouvelles.</td>
<td><b>Le statut.</b> Les jauges, l'âge en jours, les accessoires.</td>
</tr>
</table>

<details>
<summary><b>Toutes les animations de Pookie</b>, avec ses accessoires</summary>

<br>

| <img src="docs/media/anim-idle.webp" width="160" alt="Repos"> | <img src="docs/media/anim-walk.webp" width="160" alt="Marche"> | <img src="docs/media/anim-eat.webp" width="160" alt="Repas"> | <img src="docs/media/anim-play.webp" width="160" alt="Jeu"> |
|:-:|:-:|:-:|:-:|
| **Repos** | **Marche** | **Repas** | **Jeu** |
| <img src="docs/media/anim-happy.webp" width="160" alt="Content"> | <img src="docs/media/anim-brushed.webp" width="160" alt="Brossé"> | <img src="docs/media/anim-reunion.webp" width="160" alt="Retrouvailles"> | <img src="docs/media/anim-bark.webp" width="160" alt="Aboiement"> |
| **Content** | **Brossé** | **Retrouvailles** | **Aboiement** · une alerte |
| <img src="docs/media/anim-tired.webp" width="160" alt="Fatigué"> | <img src="docs/media/anim-yawn.webp" width="160" alt="Bâillement"> | <img src="docs/media/anim-sleep.webp" width="160" alt="Dodo"> | <img src="docs/media/anim-sulk.webp" width="160" alt="Bouderie"> |
| **Fatigué** · une jauge basse | **Bâillement** · au coucher, au réveil | **Dodo** | **Bouderie** |

Pookie est dessiné en 60×60 et affiché ×2. Chaque animation a ses calques collier et ruban,
superposés selon ce qui est débloqué.

</details>

## Le matériel

Tout tient dans le boîtier imprimé en 3D de [PotGotchi](https://github.com/hane94/PotGotchi),
dont le firmware est ici réécrit de zéro.

| Pièce | Détail |
|---|---|
| Carte | ESP32-C3 dev board, USB-C |
| Écran | TFT 1,69" ST7789V3, 240×280, SPI |
| Boutons | module 1×4 |
| Buzzer | piezo passif |
| Boîtier | impression 3D, [PotGotchi sur MakerWorld](https://makerworld.com/en/models/3476394-potgotchi-diy-mini-game-plant-tamagotchi) |

> 🚧 La carte n'est pas encore arrivée : le jeu est développé et validé dans l'émulateur.
> Le passage sur le matériel est le [dernier jalon](https://github.com/fgeronimi/PookieGotchi/issues/6).

<details>
<summary><b>Le câblage</b></summary>

<br>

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

Buzzer : GPIO 7 et GND. GPIO 9 est une broche de démarrage : ne pas tenir Droite au reset.

</details>

## Développement

```sh
brew install platformio sdl2 emscripten
pio run -e emulator -t exec      # l'émulateur, dans une fenêtre SDL2
pio test -e test                 # tests de la logique de jeu (Unity)
pio run -e esp32c3 -t upload     # flashe la carte
tools/web/build.sh               # la version navigateur, dans build/web/
python3 tools/readme/captures.py # refait les images de ce README (docs/media/)
```

La logique de jeu (`src/game/`, `src/control/`, `src/input/`) est du C++ pur, sans Arduino
ni SDL : le temps lui arrive en paramètre, ce qui la rend testable et accélérable. Le rendu
(`src/ui/`) dessine dans un framebuffer plein écran. Seule la couche matérielle
(`src/hal/`) change d'une cible à l'autre : la carte, l'émulateur SDL2 ou le navigateur.
Le plan et les décisions de design : [`docs/plan.md`](docs/plan.md).

Pookie, les objets et les décors sont des PNG dans [`assets/`](assets/), convertis en
RGB565 compressé à chaque build. Les PNG de Pookie sont générés depuis un modèle en texte
(`tools/pookie/`). Formats, tailles et ancres : [`assets/README.md`](assets/README.md).

La version navigateur est le même code, compilé en WebAssembly ; elle est publiée sur
GitHub Pages à chaque push sur `main`. En local : `python3 -m http.server -d build/web`.

<details>
<summary><b>Les touches de debug de l'émulateur</b></summary>

<br>

| Touche | Action |
|---|---|
| T | vitesse du temps ×1 → ×60 → ×3600 |
| H | avancer de 13 h |
| J | avancer de 3 jours |
| D / N | avancer jusqu'à 12 h / 23 h |
| O | overlay (vitesse, date du jeu, fps) |
| A | enchaîne toutes les animations de Pookie, nues puis avec accessoires (A pour revenir) |
| P | capture PNG dans `screenshots/` |
| Ctrl+1…6 | zoom de la fenêtre |

Le temps du jeu ne recule jamais, comme sur l'appareil : les bonds vont toujours vers l'avant.

</details>

<details>
<summary><b>Piloter l'émulateur sans fenêtre</b> : séquences de boutons, captures</summary>

<br>

- `POOKIE_START_HOUR=23` démarre à la prochaine occurrence de cette heure ;
- `POOKIE_INPUT="O R O"` joue une séquence de boutons au démarrage (`L R O V` = Gauche,
  Droite, OK, Love ; `.` = attente ; `#` = OK + Gauche maintenus pendant un pas) ;
- `POOKIE_GALLERY=1` démarre sur l'enchaînement des animations (touche A) ;
- `POOKIE_SNAPSHOT=out.png` joue la séquence, rend quelques frames, enregistre l'image et quitte ;
- `POOKIE_RECORD=dossier` enregistre les `POOKIE_FRAMES` premières frames (90 par défaut)
  pendant la séquence, puis quitte.

```sh
POOKIE_START_HOUR=12 POOKIE_INPUT="OLO" POOKIE_SNAPSHOT=statut.png .pio/build/emulator/program
```

Supprimer `save.bin` avant pour partir d'un Pookie neuf.

</details>

## Crédits

- Matériel et boîtier : [PotGotchi](https://github.com/hane94/PotGotchi) par hane94.
- Idée d'origine : [Esp32-Tamagotchi](https://github.com/derdacavga/Esp32-Tamagotchi) par derdacavga (DSN Industries).
- Pilote d'écran et rendu : [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD).
- Pookie et les objets sont dessinés en pixel art pour le jeu ; les décors sont retravaillés
  d'après des images générées.

## Licence

[GPL-3.0](LICENSE).
