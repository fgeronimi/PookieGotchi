#pragma once

#include <LovyanGFX.hpp>

// Bundled fonts are either ASCII-only or multi-megabyte CJK sets. French accents are
// composed by hand on top of Font2: base letter + a few pixels.
namespace ui::text {

enum class Align : uint8_t { Left, Center, Right };

int width(lgfx::LovyanGFX& g, const char* utf8, int size = 1);
int height(int size = 1);
// `y` is the vertical center of the line.
void draw(lgfx::LovyanGFX& g, const char* utf8, int x, int y, uint16_t color, Align align = Align::Left, int size = 1);

}  // namespace ui::text
