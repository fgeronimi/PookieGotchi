#include "placeholder/placeholder.h"

#include "ui/icons.h"
#include "ui/palette.h"

#include <cmath>

namespace placeholder {
namespace {

using namespace ui::color;
using ui::rgb;

constexpr uint16_t kCollar = rgb(220, 40, 60);
constexpr uint16_t kTag = rgb(250, 210, 70);
constexpr uint16_t kBow = rgb(250, 120, 190);

void drawBody(lgfx::LovyanGFX& g, int cx, int bodyY, int breath, int dir, const Pose& p) {
  // A ring of overlapping circles gives the Pomeranian puff.
  for (int i = 0; i < 10; ++i) {
    const float a = i * 0.628f;
    g.fillCircle(cx + int(std::cos(a) * 30), bodyY + int(std::sin(a) * 18) - breath / 2, 18 + breath / 2, kFur);
  }
  g.fillEllipse(cx, bodyY, 38, 24 + breath / 2, kFur);
  g.fillEllipse(cx + dir * 10, bodyY + 6, 20, 14, kFurLight);
  if (!p.sleeping) {
    g.fillRoundRect(cx - 16 - 6 - p.stride, bodyY + 18, 12, 22, 5, kFurDark);
    g.fillRoundRect(cx + 16 - 6 + p.stride, bodyY + 18, 12, 22, 5, kFurDark);
  }
}

void drawHeadFluff(lgfx::LovyanGFX& g, int hx, int hy) {
  for (int i = 0; i < 8; ++i) {
    const float a = i * 0.785f;
    g.fillCircle(hx + int(std::cos(a) * 20), hy + int(std::sin(a) * 18), 13, kFurLight);
  }
  g.fillCircle(hx, hy, 24, kFur);
  g.fillTriangle(hx - 20, hy - 14, hx - 8, hy - 22, hx - 18, hy - 38, kFurDark);
  g.fillTriangle(hx + 20, hy - 14, hx + 8, hy - 22, hx + 18, hy - 38, kFurDark);
}

void drawBow(lgfx::LovyanGFX& g, int hx, int hy) {
  g.fillTriangle(hx - 2, hy - 24, hx - 14, hy - 32, hx - 14, hy - 16, kBow);
  g.fillTriangle(hx + 2, hy - 24, hx + 14, hy - 32, hx + 14, hy - 16, kBow);
  g.fillCircle(hx, hy - 24, 4, kBow);
}

void drawCollar(lgfx::LovyanGFX& g, int hx, int hy) {
  g.fillRoundRect(hx - 18, hy + 18, 36, 6, 3, kCollar);
  g.fillCircle(hx + 4, hy + 26, 3, kTag);
}

}  // namespace

void drawPookie(lgfx::LovyanGFX& g, const Pose& p) {
  constexpr int dir = 1;  // always facing right; the game mirrors
  const int cx = p.x;
  const int bodyY = p.floorY - 40;
  const bool body = p.layer == Layer::Body;

  if (p.backTurned) {
    const int hx = cx + dir * 10;
    const int hy = bodyY - 30;
    if (body) {
      drawBody(g, cx, bodyY, p.breath, dir, p);
      drawHeadFluff(g, hx, hy);
      g.fillCircle(cx - dir * 6, bodyY - 4 + p.wag / 3, 18, kFurLight);
      g.fillCircle(cx - dir * 4, bodyY - 12 + p.wag / 3, 13, kFur);
    }
    if (p.layer == Layer::Bow) drawBow(g, hx, hy);
    return;
  }

  const int hx = cx + dir * 22;
  const int hy = bodyY - 34 + (p.sleeping ? 18 : 0) + p.headDip;
  if (p.layer == Layer::Collar) return drawCollar(g, hx, hy);
  if (p.layer == Layer::Bow) return drawBow(g, hx, hy);

  if (!p.sleeping) {
    g.fillCircle(cx - dir * 38, bodyY - 22 + p.wag, 16, kFurLight);
    g.fillCircle(cx - dir * 34, bodyY - 30 + p.wag, 12, kFur);
  }
  drawBody(g, cx, bodyY, p.breath, dir, p);
  drawHeadFluff(g, hx, hy);

  const int snoutX = hx + dir * 14;
  g.fillEllipse(snoutX, hy + 8, 11, 8, kFurLight);
  g.fillCircle(snoutX + dir * 8, hy + 5, 3, kInk);

  const int eyeY = hy - 4;
  for (int e = 0; e < 2; ++e) {
    const int ex = hx + dir * (e == 0 ? 2 : 16);
    if (p.sleeping || p.eyesClosed) {
      g.drawFastHLine(ex - 3, eyeY, 7, kInk);
    } else {
      g.fillCircle(ex, eyeY, 4, kInk);
      g.drawPixel(ex + 1, eyeY - 2, TFT_WHITE);
    }
  }
  if (p.tongue) g.fillEllipse(snoutX + dir * 2, hy + 15, 4, 5, rgb(230, 90, 110));
}

void drawRoom(lgfx::LovyanGFX& g, bool night, int top) {
  const uint16_t wall = night ? rgb(40, 44, 80) : rgb(250, 236, 210);
  const uint16_t floor = night ? rgb(45, 40, 70) : rgb(200, 160, 110);
  const uint16_t plank = night ? rgb(38, 33, 60) : rgb(175, 135, 90);
  const uint16_t frame = night ? rgb(70, 74, 110) : rgb(240, 240, 240);
  const uint16_t sky = night ? rgb(15, 18, 45) : rgb(170, 220, 250);
  constexpr int kFloor = 198;
  const int w = g.width();

  g.fillRect(0, top, w, kFloor, wall);
  g.fillRect(0, top + kFloor, w, 50, floor);
  for (int y = kFloor + 12; y < 248; y += 14) g.drawFastHLine(0, top + y, w, plank);

  constexpr int wx = 150, wy = 24, ww = 66, wh = 56;
  g.fillRect(wx - 4, top + wy - 4, ww + 8, wh + 8, frame);
  g.fillRect(wx, top + wy, ww, wh, sky);
  if (night) {
    uint32_t seed = 0x9E3779B9;
    for (int i = 0; i < 12; ++i) {
      seed = seed * 1664525u + 1013904223u;
      g.drawPixel(wx + 2 + seed % (ww - 4), top + wy + 2 + (seed >> 12) % (wh - 4), TFT_WHITE);
    }
    ui::icon::moon(g, wx + 44, top + wy + 18, 10, rgb(250, 245, 210), sky);
  } else {
    g.fillCircle(wx + 14, top + wy + 20, 8, TFT_WHITE);
    g.fillCircle(wx + 23, top + wy + 17, 10, TFT_WHITE);
    g.fillCircle(wx + 33, top + wy + 21, 7, TFT_WHITE);
  }
  g.drawFastVLine(wx + ww / 2, top + wy, wh, frame);
  g.drawFastHLine(wx, top + wy + wh / 2, ww, frame);
}

void drawBasket(lgfx::LovyanGFX& g, int cx, int floorY) {
  g.fillEllipse(cx, floorY + 4, 50, 14, rgb(150, 100, 50));
  g.fillEllipse(cx, floorY, 42, 9, rgb(220, 90, 90));
  g.drawEllipse(cx, floorY + 4, 50, 14, rgb(110, 70, 30));
}

void drawTuft(lgfx::LovyanGFX& g, int cx, int cy) {
  g.fillCircle(cx, cy + 2, 5, kFurLight);
  g.fillCircle(cx + 5, cy, 4, kFur);
  g.fillCircle(cx - 4, cy, 3, kFurLight);
}

}  // namespace placeholder
