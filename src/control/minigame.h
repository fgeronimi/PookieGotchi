#pragma once

#include <cstdint>

// "Attrape la balle": things fall, Pookie runs left and right to catch them.
// Pure C++; the controller drives it, the UI draws it.
namespace control {

struct Falling {
  float x = 0;
  float y = 0;
  bool golden = false;  // rare bone, worth more
  bool active = false;
};

class MiniGame {
 public:
  static constexpr uint32_t kDurationMs = 15000;
  static constexpr int kFieldLeft = 55;
  static constexpr int kFieldRight = 185;
  static constexpr int kSpawnY = 48;
  static constexpr int kCatchY = 165;
  static constexpr int kMissY = 260;
  static constexpr int kCatchRadius = 34;
  static constexpr int kBallPoints = 1;
  static constexpr int kBonePoints = 3;
  static constexpr int kMaxItems = 3;

  // Returned by update() so the app can play a sound per catch.
  static constexpr uint32_t kCaughtBall = 1u << 0;
  static constexpr uint32_t kCaughtBone = 1u << 1;

  void start(uint32_t nowMs, uint32_t seed);
  uint32_t update(uint32_t nowMs, int direction);
  // Drops an item right now. Used by the spawner; public so tests can place items.
  void drop(float x, bool golden);

  bool finished(uint32_t nowMs) const { return nowMs - startMs_ >= kDurationMs; }
  uint32_t remainingMs(uint32_t nowMs) const;
  int score() const { return score_; }
  float playerX() const { return playerX_; }
  int facing() const { return facing_; }
  const Falling& item(int i) const { return items_[i]; }

 private:
  uint32_t random();
  float progress(uint32_t nowMs) const;

  Falling items_[kMaxItems];
  float playerX_ = 120;
  int facing_ = 1;
  int score_ = 0;
  uint32_t startMs_ = 0;
  uint32_t lastMs_ = 0;
  uint32_t nextSpawnMs_ = 0;
  uint32_t rng_ = 1;
};

}  // namespace control
