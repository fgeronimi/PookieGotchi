"""python3 -m unittest discover -s tools"""

import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sprites  # noqa: E402

RED, KEY = (255, 0, 0, 255), (255, 0, 255, 255)


def write_png(path, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    raw = b"".join(b"\x00" + bytes(c for px in row for c in px) for row in rows)
    ihdr = struct.pack(">IIBBBBB", len(rows[0]), len(rows), 8, 6, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw))
                     + chunk(b"IEND", b""))


class ScaleTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.path = Path(self.dir.name) / "anim.png"

    def tearDown(self):
        self.dir.cleanup()

    def test_upscale_repeats_each_pixel_in_a_block(self):
        self.assertEqual(sprites.upscale([[1, None]], 2), [[1, 1, None, None], [1, 1, None, None]])

    def test_frames_are_cut_at_source_size_then_upscaled(self):
        # Two 2×2 source frames: the first has a red top-left pixel, the second is empty.
        write_png(self.path, [[RED, KEY, KEY, KEY], [KEY, KEY, KEY, KEY]])
        frames = sprites.load_frames(self.path, 6, 6, 2, "kTest", scale=3)

        red = sprites.to_565(RED)
        self.assertEqual((frames[0].w, frames[0].h), (6, 6))
        decoded = sprites.decode(frames[0].words, 6, 6)
        for y in range(6):
            for x in range(6):
                self.assertEqual(decoded[y][x], red if x < 3 and y < 3 else None, (x, y))
        self.assertTrue(all(p is None for row in sprites.decode(frames[1].words, 6, 6) for p in row))

    def test_png_at_display_size_is_refused_with_expected_source_size(self):
        write_png(self.path, [[KEY] * 12] * 6)
        with self.assertRaisesRegex(sprites.AssetError, r"12×6 au lieu de 4×2 .*×3"):
            sprites.load_frames(self.path, 6, 6, 2, "kTest", scale=3)


if __name__ == "__main__":
    unittest.main()
