#pragma once

#include "control/controller.h"
#include "game/pet.h"

#include <LovyanGFX.hpp>

#include <cstdint>

// Everything drawn on top of the scene: status bar, menu, status page, reset dialog.
namespace ui::screens {

void statusBar(lgfx::LovyanGFX& g, const game::Pet& pet, int64_t now, uint32_t nowMs, bool clockSynced);
void menu(lgfx::LovyanGFX& g, control::MenuItem selection);
void status(lgfx::LovyanGFX& g, const game::Pet& pet, int64_t now);
void confirmReset(lgfx::LovyanGFX& g, bool yesSelected);
// Falling items and HUD; Pookie himself is drawn by the scene.
void miniGame(lgfx::LovyanGFX& g, const control::MiniGame& game, uint32_t nowMs);

}  // namespace ui::screens
