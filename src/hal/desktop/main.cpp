#include "app/app.h"
#include "hal/desktop/export_sprites.h"
#include "hal/desktop/keys.h"

#include <cstdlib>

#include <lgfx/v1/platforms/sdl/Panel_sdl.hpp>

namespace keys {

void registerMappings() {
  using lgfx::Panel_sdl;
  // Registered before Panel_sdl::main so they win over its default arrow-key mappings.
  Panel_sdl::addKeyCodeMapping(SDLK_LEFT, kLeft);
  Panel_sdl::addKeyCodeMapping(SDLK_RETURN, kOk);
  Panel_sdl::addKeyCodeMapping(SDLK_RIGHT, kRight);
  Panel_sdl::addKeyCodeMapping(SDLK_SPACE, kLove);

  Panel_sdl::addKeyCodeMapping(SDLK_t, kSpeed);
  Panel_sdl::addKeyCodeMapping(SDLK_h, kJump13h);
  Panel_sdl::addKeyCodeMapping(SDLK_j, kJump3d);
  Panel_sdl::addKeyCodeMapping(SDLK_d, kDay);
  Panel_sdl::addKeyCodeMapping(SDLK_n, kNight);
  Panel_sdl::addKeyCodeMapping(SDLK_p, kCapture);
  Panel_sdl::addKeyCodeMapping(SDLK_o, kOverlay);
  Panel_sdl::addKeyCodeMapping(SDLK_a, kGallery);
}

}  // namespace keys

static int runApp(bool* running) {
  app::setup();
  while (*running) app::loop();
  return 0;
}

int main(int, char**) {
  if (const char* dir = getenv("POOKIE_EXPORT_SPRITES")) return exportPlaceholderSprites(dir) ? 0 : 1;

  keys::registerMappings();
  // Digits are mapped to nothing else, so keep LovyanGFX's zoom shortcuts behind Ctrl.
  lgfx::Panel_sdl::setShortcutKeymod(KMOD_LCTRL);
  return lgfx::Panel_sdl::main(runApp);
}
