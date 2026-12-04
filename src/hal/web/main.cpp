#include "app/app.h"

#include <emscripten.h>

namespace {

constexpr double kFrameMs = 33;
double gLastMs = 0;

// requestAnimationFrame runs at the screen's rate (60-120 Hz): keep the device's 30 fps.
void frame() {
  const double now = emscripten_get_now();
  if (now - gLastMs < kFrameMs - 2) return;
  gLastMs = now;
  app::loop();
}

}  // namespace

int main() {
  app::setup();
  emscripten_set_main_loop(frame, 0, false);
  return 0;
}
