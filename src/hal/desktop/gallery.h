#pragma once

#include <LovyanGFX.hpp>

#include <cstdint>

// Debug key A: plays every Pookie animation in turn, plain then with collar and bow,
// over the game screen. The game keeps running underneath but gets no button presses.
namespace gallery {

void toggle(uint32_t nowMs);
bool active();
void draw(lgfx::LGFX_Sprite& frame, uint32_t nowMs);

}  // namespace gallery
