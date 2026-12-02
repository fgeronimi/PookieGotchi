#include "ui/sprite.h"

namespace ui {
namespace {

struct Sink {
  lgfx::LovyanGFX& g;
  void solid(int x, int y, int len, uint16_t color) { g.writeFastHLine(x, y, len, color); }
  void pixels(int x, int y, int len, const uint16_t* colors, int step) {
    for (int i = 0; i < len; ++i) g.writePixel(x + i, y, colors[i * step]);
  }
};

}  // namespace

void drawImage(lgfx::LovyanGFX& g, const gfx::Image& img, int x, int y, bool mirror) {
  Sink sink{g};
  const gfx::Clip clip{0, 0, int(g.width()), int(g.height())};
  g.startWrite();
  gfx::draw(img, x, y, mirror, clip, sink);
  g.endWrite();
}

}  // namespace ui
