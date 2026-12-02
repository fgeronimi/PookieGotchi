#pragma once

#include <LovyanGFX.hpp>

#include <cstdint>

namespace ui {

// Everything the drawing needs to know about Pookie this frame.
struct Pose {
  int x = 120;
  int floorY = 230;
  bool facingRight = true;
  bool backTurned = false;  // sulking
  bool sleeping = false;
  bool tongue = false;
  int bob = 0;              // vertical bounce, px
  float wagHz = 1.0f;
  int headDip = 0;          // eating: head lowered toward the bowl, px
  bool collar = false;
  bool bow = false;
  uint16_t shadow = 0;
};

// Procedural stand-in until the real sprites (M5).
void drawPookie(lgfx::LovyanGFX& g, const Pose& pose, uint32_t nowMs);

}  // namespace ui
