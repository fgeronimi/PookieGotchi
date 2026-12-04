# Plan PookieGotchi v1

Décisions issues du cadrage du 2026-12-02. Chaque jalon a son issue GitHub.
Pas de matériel pour l'instant : tout se développe et se valide dans l'émulateur desktop.

## Concept

- Pookie, loulou de Poméranie adulte. Pas de stades d'évolution : la progression passe
  par des accessoires (collier, nœud, panier) débloqués par la Relation.
- Mode hybride : pas de mort. La négligence fait baisser la Relation, et Pookie boude.
- Temps réel, fuseau Europe/Paris. Nuit de 22 h à 7 h (réglable) : jauges ralenties,
  buzzer muet, écran éteint.
- Hors tension : dégradation plafonnée à 24 h. Au-delà de 12 h d'absence, animation
  de retrouvailles.

## Règles de jeu

| Jauge | Comportement de jour |
|---|---|
| Faim | pleine → vide en ~8 h |
| Joie | pleine → vide en ~10 h |
| Énergie | remonte en dormant, baisse en jouant |
| Toilettage | pleine → vide en ~2 jours, des touffes de poils apparaissent |

Toutes les valeurs vivent dans un seul fichier de réglages, couvert par les tests.

**Relation** (0–100, cachée) :
- monte de quelques points par jour où toutes les jauges restent > 30 % ;
- baisse quand une jauge reste à 0 plus de 6 h ;
- haute : accessoires débloqués, Pookie remue la queue et vient vers toi ;
- basse : Pookie boude, tourne le dos, ignore parfois la caresse.
Lente dans les deux sens : des semaines pour la construire, quelques jours pour l'abîmer.

**Commandes** :
- Love : caresse directe, petit gain de Joie, avec cooldown.
- OK : ouvre le menu ; Gauche/Droite pour naviguer.
  1. Gamelle : remonte la Faim. Nourrir un Pookie repu fait légèrement baisser la Relation.
  2. Jouer : mini-jeu, gros gain de Joie, coûte de l'Énergie.
  3. Brosser : retire une touffe par action.
  4. Dodo : sieste de jour, recharge l'Énergie.
  5. Statut : jauges détaillées, âge en jours, accessoires.
- Gauche/Droite hors menu : Pookie regarde ou se déplace.
- OK + Gauche maintenus 5 s : reset, avec confirmation.

**Alertes** : sous 20 %, aboiement au buzzer (une fois par heure et par jauge au
maximum, jamais la nuit) et icône persistante.

**Rétroéclairage** : 20 % après 60 s sans appui, plein sur appui ou alerte, éteint la nuit.

## Rendu

- Portrait 240×280 : barre haute ~32 px (jauges, heure, Wi-Fi), scène, bandeau de
  menu ~28 px visible seulement quand le menu est ouvert.
- Framebuffer plein écran (134 Ko) envoyé en DMA, pas de redessin partiel.
- Sprites 120×120, un seul sens dessiné, miroir en code. Compression RGB565 RLE avec
  transparence. Partition `huge_app` (3 Mo).
- Budget animations (~30 frames) : idle 4, marche 4, mange 4, joue 4, content 4,
  boude 2, dort 2, brossage 3, retrouvailles 3. Plus gamelle, balle, os doré, touffe,
  accessoires, icônes, 2 décors (jour, nuit).
- Sprites dessinés par François (Pookie et objets en pixel art, décors d'après des images générées).
- Interface en icônes, rares textes en français codés en dur.

## Technique

- PlatformIO, framework Arduino côté ESP32, LovyanGFX des deux côtés.
- `src/game/` en C++ pur avec horloge injectée, tests Unity en natif.
- HAL derrière une interface, deux implémentations :

| | Desktop (SDL2) | ESP32-C3 |
|---|---|---|
| Écran | fenêtre 240×280 zoom ×2 | ST7789 SPI, DMA |
| Boutons | ← → Entrée Espace | GPIO 18 / 9 / 19 / 10 |
| Buzzer | onde carrée SDL audio | GPIO 7, piezo passif |
| Stockage | `save.bin` | NVS |
| Heure | horloge du Mac | NTP |
| Réseau | stub « heure valide » | portail Wi-Fi (OK + Love au boot) |
| Rétroéclairage | assombrissement de la fenêtre | PWM sur GPIO 0 |

- Outils de debug dans l'émulateur : vitesse ×1/×60/×3600, bond de 13 h / 3 jours,
  forcer jour/nuit, capture PNG, overlay des valeurs brutes.
- Sauvegarde : une struct versionnée, migrations explicites, sinon Pookie neuf signalé
  à l'écran. Écriture à chaque action et toutes les 15 min.
- Flash USB uniquement, pas d'OTA (elle diviserait la place disponible pour les sprites).
- CI GitHub Actions : `pio test -e native` + `pio run -e esp32c3` sur chaque push/PR.

## Jalons

| | Jalon | Issue | Dépend de |
|---|---|---|---|
| M1 | Émulateur SDL2, HAL desktop, placeholder, debug, CI | [#1](https://github.com/fgeronimi/PookieGotchi/issues/1) | — |
| M2 | Cœur de jeu, tests natifs | [#2](https://github.com/fgeronimi/PookieGotchi/issues/2) | — |
| M3 | Interface | [#3](https://github.com/fgeronimi/PookieGotchi/issues/3) | M1, M2 |
| M4 | Mini-jeu | [#4](https://github.com/fgeronimi/PookieGotchi/issues/4) | M3 |
| M5 | Pipeline d'assets, sprites | [#5](https://github.com/fgeronimi/PookieGotchi/issues/5) | M1 |
| M6 | Matériel ESP32-C3, Wi-Fi, NTP | [#6](https://github.com/fgeronimi/PookieGotchi/issues/6) | carte reçue |

M1 et M2 n'ont aucune dépendance entre eux.

## Hors v1

- Batterie LiPo + TP4056 (dos de boîtier à refaire).
- Build WASM de l'émulateur jouable sur GitHub Pages.
- Stades chiot/jeune/adulte, crottes, maladie, OTA, i18n.
