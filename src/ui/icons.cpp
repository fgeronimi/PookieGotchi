#include "ui/icons.h"

#include "ui/palette.h"

namespace ui::icon {

void bowl(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color) {
  g.fillCircle(cx - 4, cy - 3, 2, color);
  g.fillCircle(cx + 1, cy - 4, 2, color);
  g.fillCircle(cx + 5, cy - 2, 2, color);
  g.fillRect(cx - 9, cy, 19, 2, color);
  g.fillTriangle(cx - 8, cy + 2, cx + 8, cy + 2, cx + 5, cy + 7, color);
  g.fillTriangle(cx - 8, cy + 2, cx + 5, cy + 7, cx - 5, cy + 7, color);
}

void heart(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color) {
  g.fillCircle(cx - r, cy - r / 2, r, color);
  g.fillCircle(cx + r, cy - r / 2, r, color);
  g.fillTriangle(cx - 2 * r, cy, cx + 2 * r, cy, cx, cy + 2 * r, color);
}

void bolt(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color) {
  g.fillTriangle(cx + 3, cy - 9, cx - 6, cy + 1, cx + 1, cy + 1, color);
  g.fillTriangle(cx - 3, cy + 9, cx + 6, cy - 1, cx - 1, cy - 1, color);
}

void comb(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color) {
  g.fillRoundRect(cx - 9, cy - 6, 19, 5, 2, color);
  for (int x = cx - 8; x <= cx + 8; x += 3) g.fillRect(x, cy - 2, 2, 8, color);
}

void ball(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color) {
  g.fillCircle(cx, cy, r, color);
  g.drawArc(cx, cy, r - 2, r - 3, 200, 340, ui::color::kText);
}

void bone(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color) {
  g.fillRect(cx - 8, cy - 2, 16, 5, color);
  for (int sx = -1; sx <= 1; sx += 2) {
    g.fillCircle(cx + sx * 9, cy - 3, 3, color);
    g.fillCircle(cx + sx * 9, cy + 3, 3, color);
  }
}

void moon(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color, uint16_t background) {
  g.fillCircle(cx, cy, r, color);
  g.fillCircle(cx + r / 2, cy - r / 3, r - 1, background);
}

void info(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color, uint16_t background) {
  g.fillCircle(cx, cy, 9, color);
  g.fillRect(cx - 1, cy - 1, 3, 6, background);
  g.fillRect(cx - 1, cy - 5, 3, 2, background);
}

void wifi(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color, bool connected) {
  g.fillCircle(cx, cy + 5, 2, color);
  g.drawArc(cx, cy + 5, 6, 5, 225, 315, color);
  g.drawArc(cx, cy + 5, 10, 9, 225, 315, color);
  if (!connected) g.drawLine(cx - 7, cy - 5, cx + 7, cy + 7, ui::color::kAlert);
}

void warning(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color) {
  g.fillTriangle(cx, cy - 8, cx - 9, cy + 7, cx + 9, cy + 7, color);
  g.fillRect(cx - 1, cy - 3, 3, 6, ui::color::kBar);
  g.fillRect(cx - 1, cy + 4, 3, 2, ui::color::kBar);
}

}  // namespace ui::icon
