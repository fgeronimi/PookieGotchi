#!/usr/bin/env python3
"""Converts assets/*.png into RLE RGB565 C++ sources (see src/gfx/rle.h).

Standard library only: PlatformIO's Python has no Pillow, so PNGs are decoded here.

    python3 tools/sprites.py            # regenerate if inputs changed
    python3 tools/sprites.py --force    # regenerate anyway
"""

import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
OUT_DIR = ROOT / "src" / "assets" / "generated"
OUT_H = OUT_DIR / "assets.h"
OUT_CPP = OUT_DIR / "assets.cpp"

SKIP, REPEAT, LITERAL = 0, 1, 2
MAX_COUNT = 0x3FFF
TRANSPARENT = None


class AssetError(Exception):
    pass


# --- PNG ----------------------------------------------------------------------

def read_png(path):
    """Returns (width, height, rows) with rows of (r, g, b, a) tuples. 8-bit, non-interlaced."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise AssetError(f"{path}: pas un PNG")
    pos, idat, palette, trns = 8, b"", None, None
    width = height = depth = ctype = interlace = None
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", chunk)
        elif kind == b"PLTE":
            palette = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif kind == b"tRNS":
            trns = chunk
        elif kind == b"IDAT":
            idat += chunk
        elif kind == b"IEND":
            break
    if depth != 8 or interlace:
        raise AssetError(f"{path}: seuls les PNG 8 bits non entrelacés sont acceptés")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(ctype)
    if channels is None:
        raise AssetError(f"{path}: type de couleur PNG {ctype} non géré")

    raw = zlib.decompress(idat)
    stride = width * channels
    prev = bytearray(stride)
    rows, pos = [], 0
    for _ in range(height):
        ftype, line = raw[pos], bytearray(raw[pos + 1:pos + 1 + stride])
        pos += 1 + stride
        unfilter(ftype, line, prev, channels)
        rows.append([to_rgba(line, x * channels, ctype, palette, trns) for x in range(width)])
        prev = line
    return width, height, rows


def unfilter(ftype, line, prev, bpp):
    for i in range(len(line)):
        left = line[i - bpp] if i >= bpp else 0
        up = prev[i]
        if ftype == 1:
            line[i] = (line[i] + left) & 0xFF
        elif ftype == 2:
            line[i] = (line[i] + up) & 0xFF
        elif ftype == 3:
            line[i] = (line[i] + ((left + up) >> 1)) & 0xFF
        elif ftype == 4:
            upleft = prev[i - bpp] if i >= bpp else 0
            p = left + up - upleft
            pa, pb, pc = abs(p - left), abs(p - up), abs(p - upleft)
            pred = left if pa <= pb and pa <= pc else up if pb <= pc else upleft
            line[i] = (line[i] + pred) & 0xFF


def to_rgba(line, i, ctype, palette, trns):
    if ctype == 6:
        return tuple(line[i:i + 4])
    if ctype == 2:
        return (*line[i:i + 3], 255)
    if ctype == 3:
        idx = line[i]
        alpha = trns[idx] if trns and idx < len(trns) else 255
        return (*palette[idx], alpha)
    if ctype == 4:
        return (line[i], line[i], line[i], line[i + 1])
    return (line[i], line[i], line[i], 255)


# --- Pixels & RLE -------------------------------------------------------------

def to_565(rgba):
    r, g, b, a = rgba
    # Alpha below half, or the magenta key (tolerant: 565 round trips turn FF into F8).
    if a < 128 or (r >= 248 and g <= 4 and b >= 248):
        return TRANSPARENT
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def crop(rows, x, y, w, h):
    return [[to_565(p) for p in row[x:x + w]] for row in rows[y:y + h]]


def upscale(pixels, scale):
    out = []
    for row in pixels:
        wide = [p for p in row for _ in range(scale)]
        out += [wide[:] for _ in range(scale)]
    return out


def encode(pixels):
    flat = [p for row in pixels for p in row]
    words, i, n = [], 0, len(flat)
    literal = []

    def flush():
        while literal:
            chunk = literal[:MAX_COUNT]
            del literal[:MAX_COUNT]
            words.append(LITERAL << 14 | len(chunk))
            words.extend(chunk)

    while i < n:
        run = 1
        while i + run < n and flat[i + run] == flat[i] and run < MAX_COUNT:
            run += 1
        if flat[i] is TRANSPARENT:
            flush()
            words.append(SKIP << 14 | run)
            i += run
        elif run >= 3:
            flush()
            words += [REPEAT << 14 | run, flat[i]]
            i += run
        else:
            literal.append(flat[i])
            i += 1
    flush()
    return words


def decode(words, w, h):
    flat, i = [], 0
    while i < len(words):
        kind, count = words[i] >> 14, words[i] & MAX_COUNT
        i += 1
        if kind == SKIP:
            flat += [TRANSPARENT] * count
        elif kind == REPEAT:
            flat += [words[i]] * count
            i += 1
        else:
            flat += words[i:i + count]
            i += count
    flat += [TRANSPARENT] * (w * h - len(flat))
    return [flat[r * w:(r + 1) * w] for r in range(h)]


# --- Asset collection ---------------------------------------------------------

def camel(name):
    return "".join(part.capitalize() for part in name.split("_"))


class Image:
    def __init__(self, symbol, source, pixels):
        self.symbol, self.source = symbol, source
        self.h, self.w = len(pixels), len(pixels[0])
        self.words = encode(pixels)
        if decode(self.words, self.w, self.h) != pixels:
            raise AssetError(f"{source}: l'aller-retour RLE ne redonne pas l'image (bug du script)")

    @property
    def raw_bytes(self):
        return self.w * self.h * 2

    @property
    def rle_bytes(self):
        return len(self.words) * 2


def load_frames(path, frame_w, frame_h, count, symbol, scale=1):
    """frame_w × frame_h is the in-game size; the PNG holds frames `scale` times smaller."""
    src_w, src_h = frame_w // scale, frame_h // scale
    w, h, rows = read_png(path)
    if (w, h) != (src_w * count, src_h):
        raise AssetError(f"{path}: {w}×{h} au lieu de {src_w * count}×{src_h} "
                         f"({count} frames de {src_w}×{src_h}, affichées ×{scale})")
    return [Image(f"{symbol}{i}", path, upscale(crop(rows, i * src_w, 0, src_w, src_h), scale))
            for i in range(count)]


def collect(manifest):
    pookie = manifest["pookie"]
    fw, fh = pookie["frame"]
    scale = pookie.get("scale", 1)
    if fw % scale or fh % scale:
        raise AssetError(f"manifest.json : frame {fw}×{fh} non divisible par scale {scale}")
    layers = ["body"] + pookie["layers"]
    animations = []
    for name, spec in pookie["animations"].items():
        per_layer = {}
        for layer in layers:
            suffix = "" if layer == "body" else f".{layer}"
            path = ASSETS / "pookie" / f"{name}{suffix}.png"
            if not path.exists():
                if layer == "body":
                    raise AssetError(f"{path} manquant")
                continue
            per_layer[layer] = load_frames(path, fw, fh, spec["frames"], f"k{camel(name)}{camel(layer)}", scale)
        animations.append((name, spec, per_layer))

    props = []
    max_w, max_h = manifest["props"]["max"]
    prop_scale = manifest["props"].get("scale", 1)
    for name in manifest["props"]["names"]:
        path = ASSETS / "props" / f"{name}.png"
        w, h, rows = read_png(path)
        if w * prop_scale > max_w or h * prop_scale > max_h:
            raise AssetError(f"{path}: {w}×{h} affiché ×{prop_scale} dépasse {max_w}×{max_h}")
        props.append((name, Image(f"k{camel(name)}", path, upscale(crop(rows, 0, 0, w, h), prop_scale))))

    backgrounds = []
    bw, bh = manifest["backgrounds"]["size"]
    bg_scale = manifest["backgrounds"].get("scale", 1)
    for name in manifest["backgrounds"]["names"]:
        path = ASSETS / "backgrounds" / f"{name}.png"
        w, h, rows = read_png(path)
        if (w * bg_scale, h * bg_scale) != (bw, bh):
            raise AssetError(f"{path}: {w}×{h} au lieu de {bw // bg_scale}×{bh // bg_scale}"
                             f" (affiché ×{bg_scale} en {bw}×{bh})")
        pixels = upscale(crop(rows, 0, 0, w, h), bg_scale)
        if any(p is TRANSPARENT for row in pixels for p in row):
            raise AssetError(f"{path}: un décor doit être entièrement opaque")
        backgrounds.append((name, Image(f"k{camel(name)}", path, pixels)))

    return layers, animations, props, backgrounds


# --- C++ output ---------------------------------------------------------------

def emit(manifest, stamp, layers, animations, props, backgrounds):
    fw, fh = manifest["pookie"]["frame"]
    h = [
        "// Généré par tools/sprites.py depuis assets/. Ne pas modifier à la main.",
        f"// stamp: {stamp}",
        "#pragma once",
        "",
        '#include "gfx/rle.h"',
        "",
        "#include <cstdint>",
        "",
        "namespace assets {",
        "",
        f"constexpr int kFrameWidth = {fw};",
        f"constexpr int kFrameHeight = {fh};",
        "",
        "enum class Anim : uint8_t { " + ", ".join(camel(n) for n, _, _ in animations) + " };",
        f"constexpr uint8_t kAnimCount = {len(animations)};",
        "constexpr const char* kAnimNames[kAnimCount] = {" + ", ".join(f'"{n}"' for n, _, _ in animations) + "};",
        "enum class Layer : uint8_t { " + ", ".join(camel(l) for l in layers) + " };",
        f"constexpr uint8_t kLayerCount = {len(layers)};",
        "",
        "struct Animation {",
        "  uint8_t frames;",
        "  uint8_t fps;",
        "  // Per layer, the first of `frames` images, or nullptr when that layer is not drawn.",
        "  const gfx::Image* layers[kLayerCount];",
        "};",
        "",
        "const Animation& animation(Anim a);",
        "",
        "namespace prop {",
        *[f"extern const gfx::Image {img.symbol};" for _, img in props],
        "}  // namespace prop",
        "",
        "namespace background {",
        *[f"extern const gfx::Image {img.symbol};" for _, img in backgrounds],
        "}  // namespace background",
        "",
        "}  // namespace assets",
        "",
    ]

    cpp = [
        "// Généré par tools/sprites.py depuis assets/. Ne pas modifier à la main.",
        '#include "assets/generated/assets.h"',
        "",
        "namespace assets {",
        "namespace {",
        "",
    ]

    def data_block(img):
        lines = [f"const uint16_t {img.symbol}Data[] = {{  // {img.source.relative_to(ROOT)}"]
        for i in range(0, len(img.words), 16):
            lines.append("    " + ", ".join(f"0x{w:04X}" for w in img.words[i:i + 16]) + ",")
        lines.append("};")
        return lines

    def image_literal(img):
        return f"{{{img.w}, {img.h}, {len(img.words)}, {img.symbol}Data}}"

    for name, spec, per_layer in animations:
        for layer, frames in per_layer.items():
            for img in frames:
                cpp += data_block(img)
            cpp.append(f"const gfx::Image k{camel(name)}{camel(layer)}[] = {{")
            cpp += [f"    {image_literal(img)}," for img in frames]
            cpp.append("};")
        cpp.append("")

    for _, img in props + backgrounds:
        cpp += data_block(img)
    cpp += ["", "const Animation kAnimations[] = {"]
    for name, spec, per_layer in animations:
        refs = ", ".join(f"k{camel(name)}{camel(l)}" if l in per_layer else "nullptr" for l in layers)
        cpp.append(f"    {{{spec['frames']}, {spec['fps']}, {{{refs}}}}},  // {name}")
    cpp += ["};", "", "}  // namespace", ""]
    cpp.append("const Animation& animation(Anim a) { return kAnimations[static_cast<uint8_t>(a)]; }")
    cpp += ["", "namespace prop {"]
    cpp += [f"const gfx::Image {img.symbol} = {image_literal(img)};" for _, img in props]
    cpp += ["}  // namespace prop", "", "namespace background {"]
    cpp += [f"const gfx::Image {img.symbol} = {image_literal(img)};" for _, img in backgrounds]
    cpp += ["}  // namespace background", "", "}  // namespace assets", ""]

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    OUT_H.write_text("\n".join(h))
    OUT_CPP.write_text("\n".join(cpp))


def report(manifest, animations, props, backgrounds):
    rows = []
    for name, _, per_layer in animations:
        for layer, frames in per_layer.items():
            rows.append((f"pookie/{name}" + ("" if layer == "body" else f".{layer}"), frames))
    rows += [(f"props/{n}", [img]) for n, img in props]
    rows += [(f"backgrounds/{n}", [img]) for n, img in backgrounds]

    total_raw = total_rle = 0
    print("sprites:")
    for label, imgs in rows:
        raw = sum(i.raw_bytes for i in imgs)
        rle = sum(i.rle_bytes for i in imgs)
        total_raw += raw
        total_rle += rle
        print(f"  {label:<24} {len(imgs):>2} img  {raw / 1024:7.1f} Ko brut  {rle / 1024:6.1f} Ko RLE")
    budget = manifest["budget_bytes"]
    print(f"  {'total':<24}        {total_raw / 1024:7.1f} Ko brut  {total_rle / 1024:6.1f} Ko RLE "
          f"({100 * total_rle / budget:.0f} % du budget de {budget // 1024} Ko)")
    if total_rle > budget:
        raise AssetError(f"sprites : {total_rle} octets, au-delà du budget de {budget}")


def input_stamp():
    digest = hashlib.sha256()
    for path in sorted([Path(__file__), *ASSETS.rglob("*.png"), ASSETS / "manifest.json"]):
        digest.update(str(path.relative_to(ROOT)).encode())
        digest.update(path.read_bytes())
    return digest.hexdigest()[:16]


def main(argv):
    stamp = input_stamp()
    if "--force" not in argv and OUT_H.exists() and f"// stamp: {stamp}" in OUT_H.read_text():
        return 0
    manifest = json.loads((ASSETS / "manifest.json").read_text())
    try:
        layers, animations, props, backgrounds = collect(manifest)
        report(manifest, animations, props, backgrounds)
    except AssetError as e:
        print(f"sprites: erreur : {e}", file=sys.stderr)
        return 1
    emit(manifest, stamp, layers, animations, props, backgrounds)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
