"""Remakes the README's pictures in docs/media/: scenes played in the emulator, every
animation of Pookie, the banner and the play button.

    pio run -e emulator && python3 tools/readme/captures.py

Needs ffmpeg and img2webp (brew install ffmpeg webp) and Google Chrome (banner, button).
save.bin is put back as it was. Each scene starts from a fresh save, patched with the
state it needs (gauges, relation, accessories), at the hour it needs.
"""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "pookie")]
from png import write_png  # noqa: E402
from sprites import read_png  # noqa: E402

MEDIA = ROOT / "docs" / "media"
PROGRAM = ROOT / ".pio" / "build" / "emulator" / "program"
SAVE = ROOT / "save.bin"
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"

# Byte offsets in save.bin (game/save.cpp, version 1).
LAST_TICK, GAUGES, RELATION, ACCESSORIES = 14, 22, 38, 39
FOOD, JOY, ENERGY, GROOMING = range(4)
ALL_ACCESSORIES = 0b111
FULL = 100000

# name: (start hour, gauges in %, relation, accessories, hours away, buttons, seconds)
# The recording starts with the first frame: the buttons played are part of the film.
SCENES = {
    "jour": (12, {}, 80, ALL_ACCESSORIES, 0, "...RRRRR...LLLLL..", 6),
    "repas": (12, {FOOD: 30}, 80, ALL_ACCESSORIES, 0, "..O..O", 5),
    "jeu": (12, {JOY: 30}, 80, ALL_ACCESSORIES, 0, "..O.R.O..LL..RR", 7),
    "brossage": (12, {GROOMING: 10}, 80, ALL_ACCESSORIES, 0, "..O.R.R.O", 5),
    "caresse": (12, {JOY: 50}, 80, ALL_ACCESSORIES, 0, "..V", 3),
    "nuit": (23, {}, 80, ALL_ACCESSORIES, 0, "", 4),
    "boude": (12, {JOY: 15}, 10, 0, 0, "", 3),
    "retrouvailles": (12, {}, 80, ALL_ACCESSORIES, 14, "", 3),
    "statut": (12, {FOOD: 65, JOY: 45, GROOMING: 70}, 80, ALL_ACCESSORIES, 0, "..O.L.O", 4),
}


def run(*args, **kw):
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **kw)


def emulator(hour, **env):
    run(str(PROGRAM), cwd=ROOT, env={**os.environ, "POOKIE_START_HOUR": str(hour), **env})


def prepare_save(hour, gauges, relation, accessories, away_hours, tmp):
    SAVE.unlink(missing_ok=True)
    emulator(hour, POOKIE_INPUT=".", POOKIE_SNAPSHOT=str(tmp / "fresh.png"))
    b = bytearray(SAVE.read_bytes())
    for gauge, percent in gauges.items():
        b[GAUGES + 4 * gauge:GAUGES + 4 * gauge + 4] = struct.pack("<i", FULL * percent // 100)
    b[RELATION], b[ACCESSORIES] = relation, accessories
    if away_hours:
        tick = struct.unpack_from("<q", b, LAST_TICK)[0] - away_hours * 3600
        b[LAST_TICK:LAST_TICK + 8] = struct.pack("<q", tick)
    h = 2166136261
    for x in b[:124]:
        h = ((h ^ x) * 16777619) & 0xFFFFFFFF
    b[124:128] = struct.pack("<I", h)
    SAVE.write_bytes(b)


def webp(frames, out, ms):
    """Pixel art stays lossless: lossy WebP smears the outlines."""
    run("img2webp", "-loop", "0", "-lossless", "-d", str(ms), *map(str, frames), "-o", str(out))


def scene(name, spec, tmp):
    hour, gauges, relation, accessories, away, buttons, seconds = spec
    prepare_save(hour, gauges, relation, accessories, away, tmp)
    raw, big = tmp / name, tmp / f"{name}-x2"
    emulator(hour, POOKIE_INPUT=buttons, POOKIE_RECORD=str(raw), POOKIE_FRAMES=str(30 * seconds))
    big.mkdir()
    # 15 fps is plenty for sprites animated at 1-8 fps, and halves the file.
    run("ffmpeg", "-loglevel", "error", "-framerate", "30", "-i", str(raw / "%04d.png"),
        "-vf", "fps=15,scale=iw*2:ih*2:flags=neighbor", str(big / "%04d.png"))
    webp(sorted(big.glob("*.png")), MEDIA / f"{name}.webp", 66)
    shutil.copy(sorted(raw.glob("*.png"))[0], tmp / f"{name}.png")


def animations(tmp):
    """Every animation of Pookie with his accessories, straight from assets/, ×4."""
    manifest = json.loads((ROOT / "assets" / "manifest.json").read_text())["pookie"]
    size, zoom, bg = manifest["frame"][0] // manifest["scale"], 4, (255, 236, 210, 255)
    for name, anim in manifest["animations"].items():
        layers = [read_png(ROOT / "assets" / "pookie" / f"{name}{suffix}.png")[2]
                  for suffix in ("", ".collar", ".bow")
                  if (ROOT / "assets" / "pookie" / f"{name}{suffix}.png").exists()]
        frames = []
        for i in range(anim["frames"]):
            px = [[bg] * size for _ in range(size)]
            for layer in layers:
                for y in range(size):
                    for x in range(size):
                        p = layer[y][i * size + x]
                        if p[3] >= 128 and p[:3] != (255, 0, 255):
                            px[y][x] = (*p[:3], 255)
            path = tmp / f"anim-{name}-{i}.png"
            write_png(path, [[p for p in line for _ in range(zoom)] for line in px for _ in range(zoom)])
            frames.append(path)
        webp(frames, MEDIA / f"anim-{name}.webp", 1000 // anim["fps"])


def chrome_shot(page, out, width, height, tmp):
    png = tmp / f"{out.stem}.png"
    run(CHROME, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=2",
        "--default-background-color=00000000",
        f"--window-size={width},{height}", f"--user-data-dir={tmp / 'chrome'}",
        f"--screenshot={png}", page.as_uri())
    run("cwebp", "-quiet", "-q", "90", str(png), "-o", str(out))


def main():
    MEDIA.mkdir(parents=True, exist_ok=True)
    backup = SAVE.read_bytes() if SAVE.exists() else None
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        try:
            for name, spec in SCENES.items():
                scene(name, spec, tmp)
                print(f"  {name}.webp")
        finally:
            if backup is None:
                SAVE.unlink(missing_ok=True)
            else:
                SAVE.write_bytes(backup)
        animations(tmp)
        print("  anim-*.webp")
        # The banner shows the first frame of the day and night scenes.
        here = Path(__file__).parent
        for name in ("jour", "nuit"):
            shutil.copy(tmp / f"{name}.png", tmp / f"ecran-{name}.png")
        for page, size in (("banniere", (1280, 440)), ("jouer", (300, 64))):
            html = tmp / f"{page}.html"
            html.write_text((here / f"{page}.html").read_text())
            chrome_shot(html, MEDIA / f"{page}.webp", *size, tmp)
            print(f"  {page}.webp")


if __name__ == "__main__":
    main()
