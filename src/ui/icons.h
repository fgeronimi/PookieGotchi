#pragma once

#include <LovyanGFX.hpp>

#include <cstdint>

// Small procedural icons (~18 px), centered on (cx, cy).
namespace ui::icon {

void bowl(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color);
void heart(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color);
void bolt(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color);
void comb(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color);
void ball(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color);
void bone(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color);
void moon(lgfx::LovyanGFX& g, int cx, int cy, int r, uint16_t color, uint16_t background);
void info(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color, uint16_t background);
void wifi(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color, bool connected);
void warning(lgfx::LovyanGFX& g, int cx, int cy, uint16_t color);

}  // namespace ui::icon
