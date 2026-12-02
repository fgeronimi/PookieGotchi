# PookieGotchi

Tamagotchi DIY sur ESP32-C3 : on élève Pookie, un loulou de Poméranie.
Matériel et boîtier repris de [PotGotchi](https://github.com/hane94/PotGotchi)
(boîtier sur MakerWorld, modèle 3476394). Firmware réécrit de zéro.

Statut : phase de cadrage, pas encore de code. Les choix marqués *(à trancher)* sont ouverts.

## Matériel (figé, c'est ce que le boîtier accepte)

| Élément | Référence | Broches |
|---|---|---|
| MCU | ESP32-C3 dev board, USB-C | — |
| Écran | TFT 1,69" ST7789V3, 240×280, SPI | CS=1 DC=2 RST=3 MOSI=4 SCLK=5 BL=0 |
| Boutons | module 1×4, actifs à LOW, pull-up interne | Gauche=18 OK=19 Droite=9 Love=10 |
| Buzzer | passif *(à valider : absent du guide PotGotchi)* | 7 |

Le pinout vit dans un seul header de config. Ne pas le dupliquer ailleurs.

## Stack visée

- PlatformIO (pas d'Arduino IDE), framework Arduino.
- LovyanGFX, configurée dans le code du repo : jamais de config dans un dossier de lib.
- Logique de jeu en C++ pur, sans `Arduino.h` : elle compile et se teste en natif.
- Sprites : PNG dans `assets/`, convertis en RGB565 RLE par un script. Les tableaux générés
  ne sont jamais édités à la main.

## Commandes (cibles prévues)

```sh
pio run -e esp32c3          # build firmware
pio run -e esp32c3 -t upload
pio test -e native          # tests de la logique, sur le Mac
pio device monitor
```

## Architecture

- `src/game/` : état de Pookie, règles, horloge injectée. Zéro dépendance matérielle.
- `src/hal/` : écran, boutons, buzzer, persistance NVS, source de temps.
- `src/ui/` : écrans et animations, lit l'état du jeu et ne le modifie jamais.
- `test/` : tests Unity de `game/` en natif.
- `tools/` : conversion des sprites.

## Pièges connus

- Pas de RTC. `millis()` repart à 0 à chaque boot : ne jamais persister une valeur de
  `millis()`. Persister du temps absolu (epoch) ou des durées.
- Le temps doit continuer de passer appareil éteint : au boot, on rattrape le temps
  écoulé depuis la dernière sauvegarde. Source de temps *(à trancher)*.
- Écrire en NVS à chaque changement d'état, pas en boucle : la flash s'use.
- Un sprite 120×120 en RGB565 brut pèse 28 Ko. Toujours compresser.
- GPIO 9 est une broche de strapping (boot) sur le C3 : le bouton Droite ne doit pas
  être maintenu au reset.

## Licence

GPL-3.0, pour rester compatible avec PotGotchi et Esp32-Tamagotchi si on en reprend des morceaux.
