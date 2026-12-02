#pragma once

#include <algorithm>
#include <cstdint>

// Run-length encoded RGB565 images with 1-bit transparency, produced by tools/sprites.py.
//
// The stream is a sequence of 16-bit words. Each op word is `kind << 14 | count`:
//   0 Skip     `count` transparent pixels
//   1 Repeat   next word is a color, repeated `count` times
//   2 Literal  the next `count` words are colors
// Runs may wrap across rows; the decoder splits them at row ends.
namespace gfx {

struct Image {
  uint16_t width;
  uint16_t height;
  uint32_t words;
  const uint16_t* data;
};

struct Clip {
  int x0, y0, x1, y1;  // half-open: [x0, x1) x [y0, y1)
};

namespace rle {
constexpr uint16_t kSkip = 0;
constexpr uint16_t kRepeat = 1;
constexpr uint16_t kLiteral = 2;
constexpr uint16_t kMaxCount = 0x3FFF;
}  // namespace rle

// Calls sink.solid(x, y, len, color) and sink.pixels(x, y, len, colors, step) for every
// opaque span, already mirrored and clipped. `colors[i * step]` is the i-th pixel on screen.
template <class Sink>
void draw(const Image& img, int ox, int oy, bool mirror, const Clip& clip, Sink& sink) {
  const uint16_t* p = img.data;
  const uint16_t* const end = img.data + img.words;
  int sx = 0;
  int sy = 0;

  while (p < end && sy < img.height) {
    const uint16_t op = *p++;
    const int kind = op >> 14;
    int count = op & rle::kMaxCount;
    uint16_t color = 0;
    const uint16_t* literal = nullptr;
    if (kind == rle::kRepeat) color = *p++;
    if (kind == rle::kLiteral) {
      literal = p;
      p += count;
    }

    while (count > 0 && sy < img.height) {
      const int len = std::min(count, img.width - sx);
      const int y = oy + sy;
      if (kind != rle::kSkip && y >= clip.y0 && y < clip.y1) {
        const int x = mirror ? ox + img.width - sx - len : ox + sx;
        const int left = std::max(x, clip.x0);
        const int right = std::min(x + len, clip.x1);
        if (left < right) {
          if (literal) {
            const int step = mirror ? -1 : 1;
            const uint16_t* first = mirror ? literal + len - 1 : literal;
            sink.pixels(left, y, right - left, first + (left - x) * step, step);
          } else {
            sink.solid(left, y, right - left, color);
          }
        }
      }
      if (literal) literal += len;
      sx += len;
      count -= len;
      if (sx == img.width) {
        sx = 0;
        ++sy;
      }
    }
  }
}

}  // namespace gfx
