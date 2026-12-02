#pragma once

#include "control/controller.h"
#include "game/pet.h"

#include <LovyanGFX.hpp>

#include <cstdint>

namespace ui {

// The room, Pookie and everything around him. Keeps only visual state (position,
// wandering); game state is read from the pet and the controller every frame.
class Scene {
 public:
  void update(uint32_t nowMs, int64_t now, const control::Controller& ctl, const game::Pet& pet);
  void draw(lgfx::LovyanGFX& g, uint32_t nowMs, int64_t now, const control::Controller& ctl,
            const game::Pet& pet) const;

 private:
  uint32_t random();

  float x_ = 120;
  float targetX_ = 120;
  bool facingRight_ = true;
  bool walking_ = false;
  uint32_t nextWanderMs_ = 0;
  uint32_t seenInputMs_ = 0;
  uint32_t rng_ = 0x2545F491;
};

}  // namespace ui
