#pragma once

#include "game/pet.h"
#include "input/buttons.h"

#include <LovyanGFX.hpp>

#include <cstdint>

namespace ui {

// Stand-in Pookie drawn from primitives until the real sprites land (M5).
// Exercises the whole pipeline: input, sound, game state, day/night, full-frame render.
class Placeholder {
 public:
  void update(const input::Buttons& buttons, uint32_t nowMs, int64_t epoch, const game::Pet& pet);
  void showHearts();
  void showBark();
  void draw(lgfx::LGFX_Sprite& frame) const;

 private:
  void drawBackground(lgfx::LGFX_Sprite& frame) const;
  void drawStatusBar(lgfx::LGFX_Sprite& frame) const;
  void drawPookie(lgfx::LGFX_Sprite& frame) const;
  void drawEffects(lgfx::LGFX_Sprite& frame) const;

  uint32_t nowMs_ = 0;
  int64_t epoch_ = 0;
  bool night_ = false;
  uint8_t gauges_[game::kGaugeCount] = {};
  bool alerting_[game::kGaugeCount] = {};
  float x_ = 120;
  bool facingRight_ = true;
  bool walking_ = false;
  uint32_t heartsUntil_ = 0;
  uint32_t barkUntil_ = 0;
};

}  // namespace ui
