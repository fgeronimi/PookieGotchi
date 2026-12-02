#include "ui/scene.h"

#include "hal/hal.h"
#include "ui/icons.h"
#include "ui/palette.h"
#include "ui/pookie.h"
#include "ui/text.h"

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

using control::Activity;
using game::Accessory;

constexpr int kFloorY = layout::kFloorY;
constexpr int kMinX = 55;
constexpr int kMaxX = hal::kScreenWidth - 55;
constexpr int kCenterX = hal::kScreenWidth / 2;
constexpr int kBasketX = 52;
constexpr float kPlayerSpeed = 3.0f;
constexpr float kStrollSpeed = 1.2f;
constexpr int kTuftX[] = {208, 168, 108, 18};

struct Room {
  uint16_t wall, floor, plank, shadow, windowFrame, sky;
};
constexpr Room kDayRoom{rgb(250, 236, 210), rgb(200, 160, 110), rgb(175, 135, 90), rgb(170, 130, 85),
                        rgb(240, 240, 240), rgb(170, 220, 250)};
constexpr Room kNightRoom{rgb(40, 44, 80), rgb(45, 40, 70), rgb(38, 33, 60), rgb(32, 28, 52),
                          rgb(70, 74, 110), rgb(15, 18, 45)};

void drawRoom(lgfx::LovyanGFX& g, bool night, uint32_t nowMs) {
  const Room& r = night ? kNightRoom : kDayRoom;
  g.fillRect(0, layout::kBarHeight, hal::kScreenWidth, kFloorY - layout::kBarHeight, r.wall);
  g.fillRect(0, kFloorY, hal::kScreenWidth, hal::kScreenHeight - kFloorY, r.floor);
  for (int y = kFloorY + 12; y < hal::kScreenHeight; y += 14) g.drawFastHLine(0, y, hal::kScreenWidth, r.plank);

  constexpr int wx = 150, wy = 56, ww = 66, wh = 56;
  g.fillRect(wx - 4, wy - 4, ww + 8, wh + 8, r.windowFrame);
  g.fillRect(wx, wy, ww, wh, r.sky);
  if (night) {
    uint32_t seed = 0x9E3779B9;
    for (int i = 0; i < 12; ++i) {
      seed = seed * 1664525u + 1013904223u;
      const bool twinkle = ((nowMs / 500) + i) % 6 == 0;
      g.drawPixel(wx + 2 + seed % (ww - 4), wy + 2 + (seed >> 12) % (wh - 4), twinkle ? rgb(120, 120, 160) : TFT_WHITE);
    }
    icon::moon(g, wx + 44, wy + 18, 10, rgb(250, 245, 210), r.sky);
  } else {
    const int cloud = wx + int((nowMs / 120) % (ww + 30)) - 20;
    g.setClipRect(wx, wy, ww, wh);
    g.fillCircle(cloud, wy + 20, 8, TFT_WHITE);
    g.fillCircle(cloud + 9, wy + 17, 10, TFT_WHITE);
    g.fillCircle(cloud + 19, wy + 21, 7, TFT_WHITE);
    g.clearClipRect();
  }
  g.drawFastVLine(wx + ww / 2, wy, wh, r.windowFrame);
  g.drawFastHLine(wx, wy + wh / 2, ww, r.windowFrame);
}

void drawBasket(lgfx::LovyanGFX& g) {
  g.fillEllipse(kBasketX, kFloorY + 4, 50, 14, rgb(150, 100, 50));
  g.fillEllipse(kBasketX, kFloorY, 42, 9, rgb(220, 90, 90));
  g.drawEllipse(kBasketX, kFloorY + 4, 50, 14, rgb(110, 70, 30));
}

void drawTuft(lgfx::LovyanGFX& g, int x) {
  g.fillCircle(x, kFloorY + 8, 5, color::kFurLight);
  g.fillCircle(x + 5, kFloorY + 6, 4, color::kFur);
  g.fillCircle(x - 4, kFloorY + 6, 3, color::kFurLight);
}

void drawBubble(lgfx::LovyanGFX& g, int x, int y, int dir, const char* text) {
  const int w = text::width(g, text) + 20;
  x = std::clamp(x, w / 2 + 4, hal::kScreenWidth - w / 2 - 4);
  g.fillRoundRect(x - w / 2, y - 14, w, 28, 10, TFT_WHITE);
  g.fillTriangle(x - dir * 8, y + 12, x - dir * 20, y + 12, x - dir * 26, y + 24, TFT_WHITE);
  text::draw(g, text, x, y, color::kInk, text::Align::Center);
}

void drawToast(lgfx::LovyanGFX& g, const char* message) {
  const int w = text::width(g, message) + 24;
  const int x = (hal::kScreenWidth - w) / 2;
  const int y = layout::kBarHeight + 8;
  g.fillRoundRect(x, y, w, 26, 13, color::kBar);
  text::draw(g, message, hal::kScreenWidth / 2, y + 13, color::kText, text::Align::Center);
}

}  // namespace

uint32_t Scene::random() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

void Scene::update(uint32_t nowMs, int64_t now, const control::Controller& ctl, const game::Pet& pet) {
  walking_ = false;
  if (ctl.screen() == control::Screen::MiniGame) {
    const float x = ctl.miniGame().playerX();
    walking_ = x != x_;
    x_ = targetX_ = x;
    facingRight_ = ctl.miniGame().facing() > 0;
    nextWanderMs_ = nowMs + 3000;
    return;
  }
  if (pet.asleep(now)) {
    if (pet.hasAccessory(Accessory::Basket)) x_ = targetX_ = kBasketX + 20;
    return;
  }

  const Activity act = ctl.activity(nowMs);
  const bool busy = act == Activity::Eating || act == Activity::Brushing || act == Activity::Playing;
  if (busy) return;

  if (ctl.walkDirection() != 0 && !pet.sulking()) {
    x_ = std::clamp(x_ + ctl.walkDirection() * kPlayerSpeed, float(kMinX), float(kMaxX));
    facingRight_ = ctl.walkDirection() > 0;
    walking_ = true;
    targetX_ = x_;
    nextWanderMs_ = nowMs + 6000;
    return;
  }

  if (ctl.lastInputMs() != seenInputMs_) {
    seenInputMs_ = ctl.lastInputMs();
    // An affectionate Pookie trots over when you press something.
    if (pet.affectionate()) targetX_ = kCenterX;
    nextWanderMs_ = nowMs + 8000;
  }
  if (!pet.sulking() && act == Activity::None && nowMs >= nextWanderMs_) {
    targetX_ = float(kMinX + random() % (kMaxX - kMinX));
    nextWanderMs_ = nowMs + 4000 + random() % 6000;
  }

  const float dx = targetX_ - x_;
  if (std::fabs(dx) > kStrollSpeed) {
    x_ += dx > 0 ? kStrollSpeed : -kStrollSpeed;
    facingRight_ = dx > 0;
    walking_ = true;
  }
}

void Scene::draw(lgfx::LovyanGFX& g, uint32_t nowMs, int64_t now, const control::Controller& ctl,
                 const game::Pet& pet) const {
  const bool night = pet.isNight(now);
  const bool asleep = pet.asleep(now);
  const Activity act = ctl.activity(nowMs);
  const float t = nowMs / 1000.0f;
  const int dir = facingRight_ ? 1 : -1;
  const int x = int(x_);

  drawRoom(g, night, nowMs);
  if (pet.hasAccessory(Accessory::Basket)) drawBasket(g);
  for (int i = 0; i < std::min<int>(pet.tufts(), 4); ++i) drawTuft(g, kTuftX[i]);

  Pose pose;
  pose.x = x;
  pose.floorY = kFloorY;
  pose.facingRight = facingRight_;
  pose.sleeping = asleep;
  const bool playing = ctl.screen() == control::Screen::MiniGame;
  pose.backTurned = pet.sulking() && !asleep && !playing && act != Activity::Eating && act != Activity::Brushing;
  pose.tongue = playing;
  pose.collar = pet.hasAccessory(Accessory::Collar);
  pose.bow = pet.hasAccessory(Accessory::Bow);
  pose.shadow = night ? kNightRoom.shadow : kDayRoom.shadow;
  pose.wagHz = pet.sulking() ? 0.3f : pet.affectionate() ? 2.0f : 1.0f;
  if (walking_) pose.bob = int(std::fabs(std::sin(t * 12)) * 4);

  switch (act) {
    case Activity::Eating:
      pose.headDip = 10 + int(std::fabs(std::sin(t * 10)) * 3);
      break;
    case Activity::Playing:
    case Activity::Reunion:
      pose.bob = int(std::fabs(std::sin(t * 7)) * 16);
      pose.tongue = true;
      pose.wagHz = 3.0f;
      break;
    case Activity::Petted:
      pose.tongue = true;
      pose.wagHz = 3.0f;
      break;
    case Activity::Barking:
      pose.tongue = true;
      break;
    default:
      break;
  }

  if (act == Activity::Eating) icon::bowl(g, x + dir * 62, kFloorY - 4, rgb(90, 150, 220));
  drawPookie(g, pose, nowMs);

  const float progress = float(nowMs - ctl.activityStartedAt()) / control::timing::kActivityMs;
  switch (act) {
    case Activity::Petted:
    case Activity::Reunion:
      for (int i = 0; i < 3; ++i) {
        const int hx = x - 30 + i * 30 + int(std::sin(progress * 8 + i) * 6);
        const int hy = kFloorY - 110 - int(progress * 60) - i * 8;
        icon::heart(g, hx, hy, 5, rgb(235, 70, 100));
      }
      break;
    case Activity::Playing: {
      const int bx = x + dir * (50 + int(progress * 30));
      const int by = kFloorY - 8 - int(std::fabs(std::sin(t * 7 + 1.5f)) * 50);
      icon::ball(g, bx, by, 8, rgb(70, 160, 230));
      break;
    }
    case Activity::Brushing: {
      const int sweep = int(std::sin(t * 9) * 26);
      icon::comb(g, x + sweep, kFloorY - 72, rgb(120, 90, 200));
      break;
    }
    case Activity::Barking:
      drawBubble(g, x + dir * 60, kFloorY - 140, dir, "Wouf !");
      break;
    default:
      break;
  }

  if (asleep) {
    const int phase = (nowMs / 50) % 60;
    text::draw(g, "z", x + 30 + phase / 4, kFloorY - 90 - phase, rgb(200, 200, 255));
    text::draw(g, "Z", x + 40 + phase / 5, kFloorY - 110 - phase / 2, rgb(200, 200, 255));
  }

  if (const char* message = ctl.toast(nowMs)) drawToast(g, message);
}

}  // namespace ui
