# PookieGotchi 🐶

Un tamagotchi DIY sur ESP32-C3 dans lequel on élève **Pookie**, un loulou de Poméranie.

Nourris-le, joue avec lui, brosse son pelage (un loulou, ça perd ses poils) et laisse-le
dormir. Pookie vit en temps réel. Il ne meurt jamais, mais il se souvient de la façon dont
on s'occupe de lui : bien traité, il débloque des accessoires, et négligé, il boude.

> 🚧 Projet en cours. Le firmware est développé dans un émulateur desktop en attendant le
> matériel. Voir le [plan](docs/plan.md) et les [jalons](https://github.com/fgeronimi/PookieGotchi/issues).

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

### Émulateur

<p>
  <img src="docs/images/day.png" alt="Pookie le jour" width="240">
  <img src="docs/images/night.png" alt="Pookie la nuit" width="240">
</p>

| Touche | Action |
|---|---|
| ← / → | Gauche / Droite |
| Entrée | OK |
| Espace | Love |

Debug :

| Touche | Action |
|---|---|
| T | vitesse du temps ×1 → ×60 → ×3600 |
| H | avancer de 13 h |
| J | avancer de 3 jours |
| D / N | avancer jusqu'à 12 h / 23 h |
| O | overlay (vitesse, date du jeu, fps) |
| P | capture PNG dans `screenshots/` |
| Ctrl+1…6 | zoom de la fenêtre |

Le temps du jeu ne recule jamais, comme sur l'appareil : les bonds vont toujours vers l'avant.

Variables d'environnement :
- `POOKIE_START_HOUR=23` démarre à la prochaine occurrence de cette heure ;
- `POOKIE_SNAPSHOT=out.png` rend quelques frames, enregistre l'image et quitte.

## Crédits

- Matériel et boîtier : [PotGotchi](https://github.com/hane94/PotGotchi) par hane94.
- Idée d'origine : [Esp32-Tamagotchi](https://github.com/derdacavga/Esp32-Tamagotchi) par derdacavga (DSN Industries).

## Licence

[GPL-3.0](LICENSE)
