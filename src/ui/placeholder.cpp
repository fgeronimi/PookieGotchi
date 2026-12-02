#include "ui/placeholder.h"

#include "hal/hal.h"

#include <algorithm>
#include <cmath>
#include <ctime>

namespace ui {
namespace {

using input::Button;

constexpr int kStatusBarHeight = 32;
constexpr int kFloorY = 230;
constexpr float kWalkSpeed = 3.0f;
constexpr int kMinX = 50;
constexpr int kMaxX = hal::kScreenWidth - 50;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return lgfx::color565(r, g, b); }

const uint16_t kFur = rgb(240, 150, 60);
const uint16_t kFurLight = rgb(255, 200, 120);
const uint16_t kFurDark = rgb(200, 110, 40);
const uint16_t kInk = rgb(40, 25, 20);

tm localTime(int64_t epoch) {
  time_t t = time_t(epoch);
  tm local;
  localtime_r(&t, &local);
  return local;
}

void drawHeart(lgfx::LGFX_Sprite& f, int x, int y, int r, uint16_t color) {
  f.fillCircle(x - r, y, r, color);
  f.fillCircle(x + r, y, r, color);
  f.fillTriangle(x - 2 * r, y + 1, x + 2 * r, y + 1, x, y + 3 * r, color);
}

}  // namespace

void Placeholder::update(const input::Buttons& buttons, uint32_t nowMs, int64_t epoch, const game::Pet& pet) {
  nowMs_ = nowMs;
  epoch_ = epoch;
  night_ = pet.asleep(epoch);
  for (uint8_t i = 0; i < game::kGaugeCount; ++i) {
    gauges_[i] = pet.percent(game::Gauge(i));
    alerting_[i] = pet.isAlerting(game::Gauge(i));
  }

  walking_ = false;
  if (!night_) {
    if (buttons.isDown(Button::Left)) {
      x_ = std::max<float>(kMinX, x_ - kWalkSpeed);
      facingRight_ = false;
      walking_ = true;
    }
    if (buttons.isDown(Button::Right)) {
      x_ = std::min<float>(kMaxX, x_ + kWalkSpeed);
      facingRight_ = true;
      walking_ = true;
    }
  }

}

void Placeholder::showHearts() { heartsUntil_ = nowMs_ + 1200; }

void Placeholder::showBark() {
  if (!night_) barkUntil_ = nowMs_ + 700;
}

void Placeholder::draw(lgfx::LGFX_Sprite& frame) const {
  drawBackground(frame);
  drawPookie(frame);
  drawEffects(frame);
  drawStatusBar(frame);
}

void Placeholder::drawBackground(lgfx::LGFX_Sprite& f) const {
  if (night_) {
    f.fillScreen(rgb(20, 24, 60));
    // Fixed pseudo-random sky so stars do not jump between frames.
    uint32_t seed = 0x9E3779B9;
    for (int i = 0; i < 30; ++i) {
      seed = seed * 1664525u + 1013904223u;
      int sx = seed % hal::kScreenWidth;
      int sy = kStatusBarHeight + (seed >> 12) % (kFloorY - kStatusBarHeight - 20);
      bool twinkle = ((nowMs_ / 400) + i) % 7 == 0;
      f.drawPixel(sx, sy, twinkle ? rgb(120, 120, 160) : TFT_WHITE);
    }
    f.fillCircle(190, 70, 16, rgb(250, 245, 210));
    f.fillCircle(198, 64, 14, rgb(20, 24, 60));
    f.fillRect(0, kFloorY, hal::kScreenWidth, hal::kScreenHeight - kFloorY, rgb(45, 40, 70));
  } else {
    f.fillScreen(rgb(170, 220, 250));
    f.fillRect(0, kFloorY, hal::kScreenWidth, hal::kScreenHeight - kFloorY, rgb(200, 160, 110));
    f.drawFastHLine(0, kFloorY, hal::kScreenWidth, rgb(160, 120, 80));
  }
}

void Placeholder::drawStatusBar(lgfx::LGFX_Sprite& f) const {
  f.fillRect(0, 0, hal::kScreenWidth, kStatusBarHeight, rgb(30, 30, 40));
  // Raw bars until M3 draws proper icons: food, joy, energy, grooming.
  static const uint16_t kGaugeColors[] = {rgb(240, 160, 60), rgb(240, 90, 130), rgb(90, 200, 120), rgb(120, 170, 240)};
  for (int i = 0; i < game::kGaugeCount; ++i) {
    const int x = 6 + i * 28;
    const int fill = 16 * gauges_[i] / 100;
    const bool blinkOff = alerting_[i] && (nowMs_ / 400) % 2;
    f.drawRoundRect(x, 6, 22, 20, 4, alerting_[i] ? rgb(240, 60, 60) : rgb(110, 110, 130));
    if (!blinkOff) f.fillRect(x + 3, 23 - fill, 16, fill, kGaugeColors[i]);
  }

  const tm local = localTime(epoch_);
  f.setFont(&fonts::Font2);
  f.setTextSize(1);
  f.setTextColor(TFT_WHITE);
  f.setTextDatum(lgfx::middle_right);
  char hhmm[6];
  snprintf(hhmm, sizeof(hhmm), "%02d:%02d", local.tm_hour, local.tm_min);
  f.drawString(hhmm, hal::kScreenWidth - 8, kStatusBarHeight / 2);
  f.setTextDatum(lgfx::top_left);
}

void Placeholder::drawPookie(lgfx::LGFX_Sprite& f) const {
  const float t = nowMs_ / 1000.0f;
  const int dir = facingRight_ ? 1 : -1;
  const int bob = walking_ ? int(std::fabs(std::sin(t * 12)) * 4) : 0;
  const int breath = night_ ? int(std::sin(t * 1.5f) * 3) : int(std::sin(t * 3) * 2);
  const int cx = int(x_);
  const int bodyY = kFloorY - 40 - bob;

  f.fillEllipse(cx, kFloorY + 2, 46, 6, night_ ? rgb(35, 30, 55) : rgb(180, 140, 95));

  if (!night_) {
    const int wag = int(std::sin(t * (heartsUntil_ > nowMs_ ? 18 : 6)) * 6);
    f.fillCircle(cx - dir * 38, bodyY - 22 + wag, 16, kFurLight);
    f.fillCircle(cx - dir * 34, bodyY - 30 + wag, 12, kFur);
  }

  // Fluffy body: a ring of overlapping circles gives the Pomeranian puff.
  for (int i = 0; i < 10; ++i) {
    float a = i * 0.628f;
    f.fillCircle(cx + int(std::cos(a) * 30), bodyY + int(std::sin(a) * 18) - breath / 2, 18 + breath / 2, kFur);
  }
  f.fillEllipse(cx, bodyY, 38, 24 + breath / 2, kFur);
  f.fillEllipse(cx + dir * 10, bodyY + 6, 20, 14, kFurLight);

  if (!night_) {
    for (int leg = -1; leg <= 1; leg += 2) {
      f.fillRoundRect(cx + leg * 16 - 6, bodyY + 18, 12, 22 - bob, 5, kFurDark);
    }
  }

  const int headX = cx + dir * 22;
  const int headY = bodyY - 34 + (night_ ? 18 : 0);
  for (int i = 0; i < 8; ++i) {
    float a = i * 0.785f;
    f.fillCircle(headX + int(std::cos(a) * 20), headY + int(std::sin(a) * 18), 13, kFurLight);
  }
  f.fillCircle(headX, headY, 24, kFur);
  f.fillTriangle(headX - 20, headY - 14, headX - 8, headY - 22, headX - 18, headY - 38, kFurDark);
  f.fillTriangle(headX + 20, headY - 14, headX + 8, headY - 22, headX + 18, headY - 38, kFurDark);

  const int snoutX = headX + dir * 14;
  f.fillEllipse(snoutX, headY + 8, 11, 8, kFurLight);
  f.fillCircle(snoutX + dir * 8, headY + 5, 3, kInk);

  const int eyeY = headY - 4;
  const bool blink = (nowMs_ % 4000) < 140;
  for (int e = 0; e < 2; ++e) {
    int ex = headX + dir * (e == 0 ? 2 : 16);
    if (night_ || blink) {
      f.drawFastHLine(ex - 3, eyeY, 7, kInk);
    } else {
      f.fillCircle(ex, eyeY, 4, kInk);
      f.drawPixel(ex + 1, eyeY - 2, TFT_WHITE);
    }
  }

  if (barkUntil_ > nowMs_ || heartsUntil_ > nowMs_) {
    f.fillEllipse(snoutX + dir * 2, headY + 15, 4, 5, rgb(230, 90, 110));
  }
}

void Placeholder::drawEffects(lgfx::LGFX_Sprite& f) const {
  const int cx = int(x_);
  if (heartsUntil_ > nowMs_) {
    const float progress = 1.0f - (heartsUntil_ - nowMs_) / 1200.0f;
    for (int i = 0; i < 3; ++i) {
      int hx = cx - 30 + i * 30 + int(std::sin(progress * 8 + i) * 6);
      int hy = kFloorY - 110 - int(progress * 60) - i * 8;
      drawHeart(f, hx, hy, 5, rgb(235, 70, 100));
    }
  }

  if (barkUntil_ > nowMs_) {
    const int dir = facingRight_ ? 1 : -1;
    const int bx = std::clamp(cx + dir * 60, 40, hal::kScreenWidth - 40);
    const int by = kFloorY - 140;
    f.fillRoundRect(bx - 34, by - 14, 68, 28, 10, TFT_WHITE);
    f.fillTriangle(bx - dir * 10, by + 12, bx - dir * 24, by + 12, bx - dir * 30, by + 24, TFT_WHITE);
    f.setFont(&fonts::Font2);
    f.setTextColor(kInk);
    f.setTextDatum(lgfx::middle_center);
    f.drawString("Wouf !", bx, by);
    f.setTextDatum(lgfx::top_left);
  }

  if (night_) {
    const int phase = (nowMs_ / 50) % 60;
    f.setFont(&fonts::Font2);
    f.setTextColor(rgb(200, 200, 255));
    f.setCursor(cx + 30 + phase / 4, kFloorY - 90 - phase);
    f.print("z");
    f.setCursor(cx + 40 + phase / 5, kFloorY - 110 - phase / 2);
    f.print("Z");
  }
}

}  // namespace ui
