#include "ui/pookie.h"

#include "ui/palette.h"

#include <cmath>

namespace ui {
namespace {

using namespace color;

constexpr uint16_t kCollar = rgb(220, 40, 60);
constexpr uint16_t kTag = rgb(250, 210, 70);
constexpr uint16_t kBow = rgb(250, 120, 190);

void drawBody(lgfx::LovyanGFX& g, int cx, int bodyY, int breath, int dir, bool sleeping, int bob) {
  // A ring of overlapping circles gives the Pomeranian puff.
  for (int i = 0; i < 10; ++i) {
    const float a = i * 0.628f;
    g.fillCircle(cx + int(std::cos(a) * 30), bodyY + int(std::sin(a) * 18) - breath / 2, 18 + breath / 2, kFur);
  }
  g.fillEllipse(cx, bodyY, 38, 24 + breath / 2, kFur);
  g.fillEllipse(cx + dir * 10, bodyY + 6, 20, 14, kFurLight);
  if (!sleeping) {
    for (int leg = -1; leg <= 1; leg += 2) g.fillRoundRect(cx + leg * 16 - 6, bodyY + 18, 12, 22 - bob, 5, kFurDark);
  }
}

void drawTail(lgfx::LovyanGFX& g, int cx, int bodyY, int dir, int wag) {
  g.fillCircle(cx - dir * 38, bodyY - 22 + wag, 16, kFurLight);
  g.fillCircle(cx - dir * 34, bodyY - 30 + wag, 12, kFur);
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

}  // namespace

void drawPookie(lgfx::LovyanGFX& g, const Pose& p, uint32_t nowMs) {
  const float t = nowMs / 1000.0f;
  const int dir = p.facingRight ? 1 : -1;
  const int breath = p.sleeping ? int(std::sin(t * 1.5f) * 3) : int(std::sin(t * 3) * 2);
  const int cx = p.x;
  const int bodyY = p.floorY - 40 - p.bob;

  g.fillEllipse(cx, p.floorY + 2, 46, 6, p.shadow);

  const int wag = p.sleeping ? 0 : int(std::sin(t * p.wagHz * 6.283f) * 6);
  if (p.backTurned) {
    // Seen from behind: the tail sits in front, the face is hidden.
    drawBody(g, cx, bodyY, breath, dir, p.sleeping, p.bob);
    const int hx = cx + dir * 10;
    const int hy = bodyY - 30;
    drawHeadFluff(g, hx, hy);
    if (p.bow) drawBow(g, hx, hy);
    g.fillCircle(cx - dir * 6, bodyY - 4 + wag / 3, 18, kFurLight);
    g.fillCircle(cx - dir * 4, bodyY - 12 + wag / 3, 13, kFur);
    return;
  }

  if (!p.sleeping) drawTail(g, cx, bodyY, dir, wag);
  drawBody(g, cx, bodyY, breath, dir, p.sleeping, p.bob);

  const int hx = cx + dir * 22;
  const int hy = bodyY - 34 + (p.sleeping ? 18 : 0) + p.headDip;
  drawHeadFluff(g, hx, hy);

  if (p.collar) {
    g.fillRoundRect(hx - 18, hy + 18, 36, 6, 3, kCollar);
    g.fillCircle(hx + dir * 4, hy + 26, 3, kTag);
  }
  if (p.bow) drawBow(g, hx, hy);

  const int snoutX = hx + dir * 14;
  g.fillEllipse(snoutX, hy + 8, 11, 8, kFurLight);
  g.fillCircle(snoutX + dir * 8, hy + 5, 3, kInk);

  const int eyeY = hy - 4;
  const bool blink = (nowMs % 4000) < 140;
  for (int e = 0; e < 2; ++e) {
    const int ex = hx + dir * (e == 0 ? 2 : 16);
    if (p.sleeping || blink) {
      g.drawFastHLine(ex - 3, eyeY, 7, kInk);
    } else {
      g.fillCircle(ex, eyeY, 4, kInk);
      g.drawPixel(ex + 1, eyeY - 2, TFT_WHITE);
    }
  }

  if (p.tongue) g.fillEllipse(snoutX + dir * 2, hy + 15, 4, 5, rgb(230, 90, 110));
}

}  // namespace ui
