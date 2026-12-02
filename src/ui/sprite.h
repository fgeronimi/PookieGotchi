#pragma once

#include "gfx/rle.h"

#include <LovyanGFX.hpp>

namespace ui {

// Draws an RLE image with its top-left at (x, y), mirrored horizontally if asked.
void drawImage(lgfx::LovyanGFX& g, const gfx::Image& img, int x, int y, bool mirror = false);

}  // namespace ui
