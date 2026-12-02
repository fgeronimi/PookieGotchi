# Sprites

Les PNG de ce dossier sont convertis au build par `tools/sprites.py` en RGB565 compressé
(RLE), dans `src/assets/generated/` (non versionné). Les fichiers actuels sont des
**gabarits** générés à partir du Pookie procédural : il suffit de dessiner par-dessus en
gardant le même nom, la même taille et la même ancre.

## Règles communes

- PNG 8 bits (RGBA, RGB ou indexé), non entrelacé.
- Transparence : alpha < 50 %, **ou** magenta pur `#FF00FF`. Pas de demi-transparence,
  pas d'anticrénelage sur les bords : un pixel est plein ou vide.
- L'écran est en RGB565 : les dégradés fins font des bandes. Palette de 16 à 32 couleurs,
  aplats, pas de bruit ni de tramage (ça tue la compression).
- Pas de marge ni de rognage à l'export.

## Pookie — `pookie/`

- Frames de **40×40**, affichées **×3** (120×120 à l'écran) : `"scale": 3` dans
  `manifest.json`, l'agrandissement se fait au build. Dessiner en 40×40 dans Aseprite et
  exporter à 100 %, jamais à 300 %.
- Toujours **tourné vers la droite** (le jeu fait le miroir).
- Ancre : pattes posées sur la ligne **y = 38**, corps centré sur **x = 20**.
- Ne pas dessiner l'ombre ni les sauts : le jeu ajoute l'ombre au sol et le rebond.
- Une bande horizontale par animation : `largeur = 40 × frames`, hauteur 40.

| Fichier | Frames | fps | Quoi |
|---|---|---|---|
| `idle.png` | 4 | 4 | respire, cligne des yeux |
| `walk.png` | 4 | 8 | marche |
| `eat.png` | 4 | 6 | tête dans la gamelle (gamelle dessinée par le jeu, à droite) |
| `play.png` | 4 | 8 | joue, langue sortie |
| `happy.png` | 4 | 8 | caresse : remue la queue |
| `sulk.png` | 2 | 2 | boude, **vu de dos** |
| `sleep.png` | 2 | 1 | couché, yeux fermés |
| `brushed.png` | 3 | 6 | se fait brosser, aux anges |
| `reunion.png` | 3 | 8 | retrouvailles |

### Accessoires (calques)

`<animation>.collar.png` (collier) et `<animation>.bow.png` (ruban) : **même disposition**
que l'animation, ne contiennent que l'accessoire, posé au bon endroit sur chaque frame.
Facultatifs : un calque absent n'est simplement pas dessiné (ex. pas de collier vu de dos).
Dans Aseprite : un calque par accessoire, exporté séparément.

## Objets — `props/`

Dessinés centrés, 120×120 au plus.

| Fichier | Taille actuelle | Usage |
|---|---|---|
| `bowl.png` | 24×16 | gamelle (posée au sol devant Pookie) |
| `ball.png` | 20×20 | balle (jeu, mini-jeu) |
| `bone.png` | 28×14 | os doré du mini-jeu |
| `tuft.png` | 22×14 | touffe de poils au sol |
| `basket.png` | 104×32 | panier, accessoire débloqué |

## Décors — `backgrounds/`

`day.png` et `night.png` : **240×248**, entièrement opaques. Ils couvrent l'écran sous la
barre d'état (32 px). Le sol commence à **y = 198** dans l'image.

## Workflow

1. Dessiner / remplacer un PNG en respectant le nom et la taille.
2. `pio run -e emulator -t exec` : le build reconvertit, affiche la taille de chaque
   sprite et refuse les fichiers mal dimensionnés avec un message clair.
3. Budget : 1,5 Mo compressés au total (`budget_bytes` dans `manifest.json`).

Ajouter une animation ou un objet : le déclarer dans `manifest.json`, puis l'utiliser
dans `src/ui/` via `assets::Anim::…` ou `assets::prop::k…`.

Régénérer les gabarits (écrase les PNG !). Le Pookie procédural est dessiné en 120×120
puis réduit au tiers ; le binaire doit avoir été compilé avec des PNG valides :

```sh
POOKIE_EXPORT_SPRITES=assets .pio/build/emulator/program
```
