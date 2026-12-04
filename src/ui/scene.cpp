#include "ui/scene.h"

#include "assets/generated/assets.h"
#include "hal/hal.h"
#include "ui/icons.h"
#include "ui/palette.h"
#include "ui/sprite.h"
#include "ui/text.h"

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

using assets::Anim;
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
// Where the paws sit inside a Pookie frame (see assets/README.md).
constexpr int kAnchorX = assets::kFrameWidth / 2;
constexpr int kAnchorY = 116;

constexpr uint16_t kDayShadow = rgb(170, 130, 85);
constexpr uint16_t kNightShadow = rgb(32, 28, 52);

Anim pickAnimation(Activity act, bool asleep, bool sulking, bool weary, bool walking, bool inMiniGame) {
  if (act == Activity::Yawning) return Anim::Yawn;
  if (asleep) return Anim::Sleep;
  if (inMiniGame) return walking ? Anim::Walk : Anim::Play;
  switch (act) {
    case Activity::Eating: return Anim::Eat;
    case Activity::Playing: return Anim::Play;
    case Activity::Brushing: return Anim::Brushed;
    case Activity::Petted: return Anim::Happy;
    case Activity::Reunion: return Anim::Reunion;
    case Activity::Ignoring: return Anim::Sulk;
    case Activity::Barking: return Anim::Bark;
    default: break;
  }
  if (sulking) return Anim::Sulk;
  if (walking) return Anim::Walk;
  return weary ? Anim::Tired : Anim::Idle;
}

void drawPookie(lgfx::LovyanGFX& g, Anim anim, int x, int bob, bool facingRight, bool collar, bool bow,
                uint32_t nowMs) {
  const assets::Animation& a = assets::animation(anim);
  const int frame = int((uint64_t(nowMs) * a.fps / 1000) % a.frames);
  const int left = facingRight ? x - kAnchorX : x - (assets::kFrameWidth - kAnchorX);
  const int top = kFloorY - kAnchorY - bob;
  const bool wanted[assets::kLayerCount] = {true, collar, bow};
  for (uint8_t layer = 0; layer < assets::kLayerCount; ++layer) {
    if (wanted[layer] && a.layers[layer]) drawImage(g, a.layers[layer][frame], left, top, !facingRight);
  }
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

  drawImage(g, night ? assets::background::kNight : assets::background::kDay, 0, layout::kBarHeight);
  if (pet.hasAccessory(Accessory::Basket)) {
    const gfx::Image& basket = assets::prop::kBasket;
    drawImage(g, basket, kBasketX - basket.width / 2, kFloorY - basket.height / 2 + 4);
  }
  const gfx::Image& tuft = assets::prop::kTuft;
  for (int i = 0; i < std::min<int>(pet.tufts(), 4); ++i) {
    drawImage(g, tuft, kTuftX[i] - tuft.width / 2, kFloorY + 2);
  }

  const bool inMiniGame = ctl.screen() == control::Screen::MiniGame;
  int bob = walking_ ? int(std::fabs(std::sin(t * 12)) * 4) : 0;
  if (act == Activity::Playing || act == Activity::Reunion) bob = int(std::fabs(std::sin(t * 7)) * 16);

  g.fillEllipse(x, kFloorY + 2, 46, 6, night ? kNightShadow : kDayShadow);
  if (act == Activity::Eating) {
    const gfx::Image& bowl = assets::prop::kBowl;
    drawImage(g, bowl, x + dir * 62 - bowl.width / 2, kFloorY - bowl.height);
  }
  const Anim anim = pickAnimation(act, asleep, pet.sulking(), pet.weary(), walking_, inMiniGame);
  drawPookie(g, anim, x, bob, facingRight_, pet.hasAccessory(Accessory::Collar), pet.hasAccessory(Accessory::Bow),
             nowMs);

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
      const gfx::Image& ball = assets::prop::kBall;
      drawImage(g, ball, bx - ball.width / 2, by - ball.height / 2);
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
