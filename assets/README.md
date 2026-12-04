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

Les PNG de Pookie sont **générés** par `tools/pookie/` : les retoucher à la main est
possible, mais `draw.py` les écrase. La source, c'est `tools/pookie/master.txt`.

- `master.txt` : le modèle 60×60 en lettres de palette, tiré d'une image de référence
  (Pom fauve, queue enroulée au bout blanc).
- `draw.py` : fabrique toutes les animations et les calques en déplaçant des régions du
  modèle (tête, queue, pattes) et en changeant le visage. Les coordonnées des yeux, de la
  bouche et des régions sont en tête du fichier : à revoir si le modèle change.
- `tired.txt`, `sleep.txt`, `yawn.txt` : les poses qui ne s'obtiennent pas en déplaçant des
  morceaux du modèle (oreilles couchées, roulé en boule, gueule grande ouverte), chacune
  tirée d'une autre image. Ces planches sortent plus sombres que la référence : éclaircir
  le pelage d'un ou deux crans pour qu'il colle au modèle.
- `pixelize.py` puis `master.py` : refaire le modèle depuis une nouvelle image (usage
  en tête de chaque script).

```sh
python3 tools/pookie/draw.py              # réécrit assets/pookie/*.png
python3 tools/pookie/draw.py preview.png  # + planche de toutes les animations
```

- Frames de **60×60**, affichées **×2** (120×120 à l'écran) : `"scale": 2` dans
  `manifest.json`, l'agrandissement se fait au build. Dessiner en 60×60 dans Aseprite et
  exporter à 100 %, jamais à 200 %.
- Palette d'une vingtaine de couleurs (`PALETTE` dans `draw.py`) : au-delà de 32, le RGB565
  fait des bandes et la RLE s'effondre.
- Toujours **tourné vers la droite** (le jeu fait le miroir).
- Ancre : pattes posées sur la ligne **y = 58**, corps centré sur **x = 30**.
- Ne pas dessiner l'ombre ni les sauts : le jeu ajoute l'ombre au sol et le rebond.
- Une bande horizontale par animation : `largeur = 60 × frames`, hauteur 60.

| Fichier | Frames | fps | Quoi |
|---|---|---|---|
| `idle.png` | 4 | 4 | respire, cligne des yeux |
| `walk.png` | 4 | 8 | marche |
| `eat.png` | 4 | 6 | tête dans la gamelle (gamelle dessinée par le jeu, à droite) |
| `play.png` | 4 | 8 | joue, langue sortie |
| `happy.png` | 4 | 8 | caresse : remue la queue |
| `sulk.png` | 2 | 2 | boude, **vu de dos** |
| `sleep.png` | 2 | 1 | roulé en boule, respire (pas de collier visible) |
| `brushed.png` | 3 | 6 | se fait brosser, aux anges |
| `reunion.png` | 3 | 8 | retrouvailles |
| `bark.png` | 4 | 6 | aboie (alerte d'une jauge) |
| `tired.png` | 4 | 2 | fatigué : Faim, Joie ou Énergie sous 20 % |
| `yawn.png` | 4 | 3 | bâille en s'endormant et au réveil |

### Accessoires (calques)

`<animation>.collar.png` (collier) et `<animation>.bow.png` (ruban) : **même disposition**
que l'animation, ne contiennent que l'accessoire, posé au bon endroit sur chaque frame.
Facultatifs : un calque absent n'est simplement pas dessiné (ex. pas de collier vu de dos).
Dans Aseprite : un calque par accessoire, exporté séparément.

## Objets — `props/`

Dessinés en **demi-taille**, affichés **×2** comme Pookie (`"scale": 2` du bloc `props`),
60×60 au plus, rognés au plus près.

| Fichier | Taille | Usage |
|---|---|---|
| `bowl.png` | 22×15 | gamelle (posée au sol devant Pookie) |
| `ball.png` | 12×12 | balle (jeu, mini-jeu) |
| `bone.png` | 20×10 | os doré du mini-jeu |
| `tuft.png` | 13×10 | touffe de poils au sol |
| `basket.png` | 49×29 | panier, accessoire débloqué |

Gamelle, touffe et panier sont découpés dans une planche générée par
`tools/pookie/prop.py` (usage en tête du script : il réduit et remet le contour brun de
Pookie). Balle et os sont dessinés à la main dans `tools/pookie/small_props.py` : à cette
taille, la réduction d'une image laisse des formes cabossées.

## Décors — `backgrounds/`

`day.png` et `night.png` : **120×124**, affichés **×2** (240×248, `"scale": 2`), entièrement
opaques. Ils couvrent l'écran sous la barre d'état (32 px). Les pattes de Pookie se posent
sur la ligne **y = 99** de l'image : la plinthe est un peu au-dessus (y = 88) pour qu'il
se tienne sur le parquet.

Tirés de deux images générées de la même pièce par `tools/pookie/room.py` : il efface le
chien qu'elles contenaient, retire une bande de mur vide pour passer du portrait au presque
carré, et réduit à 24-32 couleurs. Ses coordonnées sont celles de ces images.

## Workflow

1. Dessiner / remplacer un PNG en respectant le nom et la taille.
2. `pio run -e emulator -t exec` : le build reconvertit, affiche la taille de chaque
   sprite et refuse les fichiers mal dimensionnés avec un message clair.
3. Budget : 1,5 Mo compressés au total (`budget_bytes` dans `manifest.json`).

Ajouter une animation ou un objet : le déclarer dans `manifest.json`, puis l'utiliser
dans `src/ui/` via `assets::Anim::…` ou `assets::prop::k…`.

Régénérer les gabarits procéduraux (écrase **tous** les PNG, Pookie compris : relancer
`tools/pookie/draw.py` ensuite). Le Pookie procédural est dessiné en 120×120
puis réduit de moitié ; le binaire doit avoir été compilé avec des PNG valides :

```sh
POOKIE_EXPORT_SPRITES=assets .pio/build/emulator/program
```
