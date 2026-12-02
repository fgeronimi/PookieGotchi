# PookieGotchi

Tamagotchi DIY sur ESP32-C3 : on élève Pookie, un loulou de Poméranie.
Matériel et boîtier repris de [PotGotchi](https://github.com/hane94/PotGotchi)
(boîtier sur MakerWorld, modèle 3476394). Firmware réécrit de zéro.

Le plan et toutes les décisions de design sont dans `docs/plan.md`. Les jalons sont les issues #1 à #6.
**Pas de matériel pour l'instant** : tout se développe et se valide dans l'émulateur SDL2.
Ne pas proposer de tester sur la carte avant M6.

## Commandes

```sh
pio run -e native && .pio/build/native/program   # émulateur (SDL2 via Homebrew)
pio test -e native                               # tests de src/game/
pio run -e esp32c3                               # vérifie que le firmware compile
```

PlatformIO n'est pas encore installé sur la machine (`brew install platformio`).

## Architecture

- `src/game/` : état de Pookie et règles. C++ pur, horloge injectée. Pas de `Arduino.h`
  ni de SDL. Toutes les constantes de réglage dans un seul fichier.
- `src/hal/` : interface (écran, boutons, buzzer, stockage, heure, réseau, rétroéclairage)
  + `desktop/` (SDL2) et `esp32/`. Une seule implémentation compilée par env.
- `src/ui/` : rendu dans un framebuffer plein écran. Lit l'état du jeu, ne le modifie jamais.
- `test/` : tests Unity en natif.
- `assets/` (PNG sources) → `tools/` (conversion RGB565 RLE) → sources générées, jamais éditées à la main.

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
- GPIO 9 est une broche de strapping : le bouton Droite ne doit pas être maintenu au reset.
- Pas d'OTA : la partition `huge_app` est nécessaire pour les sprites.

## Licence

GPL-3.0.
