#include "control/minigame.h"

#include <algorithm>
#include <cmath>

namespace control {
namespace {

constexpr float kPlayerSpeed = 190.0f;     // px/s
constexpr float kFallSpeedStart = 85.0f;   // px/s, +60 % by the end
constexpr uint32_t kSpawnEveryStartMs = 1100;
constexpr uint32_t kSpawnEveryEndMs = 650;
constexpr uint32_t kGoldenOneIn = 8;
// Longest step simulated at once, so a slow frame cannot tunnel through the catch line.
constexpr uint32_t kMaxStepMs = 50;

}  // namespace

void MiniGame::start(uint32_t nowMs, uint32_t seed) {
  *this = MiniGame();
  startMs_ = lastMs_ = nowMs;
  nextSpawnMs_ = nowMs + 400;
  rng_ = seed ? seed : 1;
}

uint32_t MiniGame::random() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

float MiniGame::progress(uint32_t nowMs) const {
  return std::min(1.0f, float(nowMs - startMs_) / kDurationMs);
}

uint32_t MiniGame::remainingMs(uint32_t nowMs) const {
  const uint32_t elapsed = nowMs - startMs_;
  return elapsed >= kDurationMs ? 0 : kDurationMs - elapsed;
}

void MiniGame::drop(float x, bool golden) {
  for (auto& it : items_) {
    if (it.active) continue;
    it = Falling{x, float(kSpawnY), golden, true};
    return;
  }
}

uint32_t MiniGame::update(uint32_t nowMs, int direction) {
  uint32_t caught = 0;
  const uint32_t end = std::min(nowMs, startMs_ + kDurationMs);

  while (lastMs_ < end) {
    const uint32_t stepMs = std::min(kMaxStepMs, end - lastMs_);
    lastMs_ += stepMs;
    const float dt = stepMs / 1000.0f;

    if (direction) {
      facing_ = direction;
      playerX_ = std::clamp(playerX_ + direction * kPlayerSpeed * dt, float(kFieldLeft), float(kFieldRight));
    }

    const float fall = kFallSpeedStart * (1.0f + 0.6f * progress(lastMs_)) * dt;
    for (auto& it : items_) {
      if (!it.active) continue;
      const float before = it.y;
      it.y += fall;
      if (before < kCatchY && it.y >= kCatchY && std::fabs(it.x - playerX_) <= kCatchRadius) {
        it.active = false;
        score_ += it.golden ? kBonePoints : kBallPoints;
        caught |= it.golden ? kCaughtBone : kCaughtBall;
      } else if (it.y >= kMissY) {
        it.active = false;
      }
    }

    if (lastMs_ >= nextSpawnMs_) {
      const float x = float(kFieldLeft + random() % (kFieldRight - kFieldLeft));
      drop(x, random() % kGoldenOneIn == 0);
      const float p = progress(lastMs_);
      nextSpawnMs_ = lastMs_ + uint32_t(kSpawnEveryStartMs + (float(kSpawnEveryEndMs) - kSpawnEveryStartMs) * p);
    }
  }
  return caught;
}

}  // namespace control
