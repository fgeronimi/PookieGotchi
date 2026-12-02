#include "app/app.h"

#include "hal/hal.h"
#include "input/buttons.h"
#include "ui/placeholder.h"

#include <cstdlib>
#include <ctime>

namespace {

constexpr uint32_t kFrameMs = 33;
constexpr char kTimezone[] = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Paris

lgfx::LGFX_Sprite gFrame;
input::Buttons gButtons;
ui::Placeholder gScene;

}  // namespace

namespace app {

void setup() {
  setenv("TZ", kTimezone, 1);
  tzset();

  hal::begin();
  gFrame.setColorDepth(16);
  gFrame.createSprite(hal::kScreenWidth, hal::kScreenHeight);
}

void loop() {
  const uint32_t start = hal::monotonicMs();

  gButtons.update(hal::buttons(), start);
  gScene.update(gButtons, start, hal::epochNow());
  gScene.draw(gFrame);
  hal::present(gFrame);

  const uint32_t spent = hal::monotonicMs() - start;
  if (spent < kFrameMs) hal::sleepMs(kFrameMs - spent);
}

}  // namespace app
