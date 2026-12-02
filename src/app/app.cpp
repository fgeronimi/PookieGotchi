#include "app/app.h"

#include "control/controller.h"
#include "game/pet.h"
#include "game/save.h"
#include "hal/hal.h"
#include "input/buttons.h"
#include "ui/scene.h"
#include "ui/screens.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace {

constexpr uint32_t kFrameMs = 33;
constexpr uint32_t kAutosaveMs = 15 * 60 * 1000;
constexpr char kTimezone[] = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Paris

lgfx::LGFX_Sprite gFrame;
input::Buttons gButtons;
control::Controller gController;
ui::Scene gScene;
game::Pet gPet = game::Pet::newborn(0);
uint8_t gBacklight = 0;

// Without a valid wall clock, time resumes from the last save: no downtime is assumed.
int64_t gFallbackEpoch = 0;
uint32_t gBootMs = 0;
uint32_t gLastSaveMs = 0;

int64_t gameNow() {
  if (hal::timeValid()) return hal::epochNow();
  return gFallbackEpoch + (hal::monotonicMs() - gBootMs) / 1000;
}

void save() {
  uint8_t buf[game::save::kSize];
  game::save::encode(gPet.state(), buf);
  hal::storageWrite(buf, sizeof(buf));
  gLastSaveMs = hal::monotonicMs();
}

void load() {
  uint8_t buf[game::save::kSize];
  game::State state;
  const auto result =
      hal::storageRead(buf, sizeof(buf)) ? game::save::decode(buf, state) : game::save::LoadResult::Corrupt;
  if (result == game::save::LoadResult::Ok) {
    gPet = game::Pet::fromState(state);
    gFallbackEpoch = state.lastTick;
    return;
  }
  gFallbackEpoch = 0;
  gPet = game::Pet::newborn(gameNow());
  printf("nouveau Pookie (%s)\n", result == game::save::LoadResult::UnknownVersion ? "version inconnue" : "pas de sauvegarde");
  save();
}

// hal::tone queues on desktop; on the device each call replaces the previous note (M6).
void playCues(uint32_t cues) {
  using namespace control::cue;
  if (cues & kClick) hal::tone(2200, 15);
  if (cues & kHappy) hal::tone(1760, 90);
  if (cues & kRefused) hal::tone(300, 150);
  if (cues & kAlert) hal::tone(620, 90), hal::tone(480, 120);
  if (cues & kReunion) hal::tone(1320, 90), hal::tone(1760, 140);
  if (cues & kUnlock) hal::tone(1046, 100), hal::tone(1318, 100), hal::tone(1568, 180);
  if (cues & kEat) hal::tone(900, 60), hal::tone(700, 60);
  if (cues & kBrush) hal::tone(1500, 40), hal::tone(1700, 40);
  if (cues & kPlay) hal::tone(1200, 70), hal::tone(1600, 90);
  if (cues & kNap) hal::tone(800, 120), hal::tone(600, 160);
  if (cues & kReset) hal::tone(523, 100), hal::tone(659, 100), hal::tone(784, 160);
  if (cues & kCatch) hal::tone(1400, 40);
  if (cues & kGoldenCatch) hal::tone(1800, 60), hal::tone(2400, 90);
}

void publishDebugText(int64_t now) {
  using game::Gauge;
  char text[64];
  snprintf(text, sizeof(text), "F%d J%d E%d G%d R%d%s%s", gPet.percent(Gauge::Food), gPet.percent(Gauge::Joy),
           gPet.percent(Gauge::Energy), gPet.percent(Gauge::Grooming), gPet.relation(),
           gPet.asleep(now) ? " zz" : "", gPet.sulking() ? " boude" : "");
  hal::setDebugText(text);
}

void render(uint32_t nowMs, int64_t now) {
  gScene.draw(gFrame, nowMs, now, gController, gPet);
  switch (gController.screen()) {
    case control::Screen::Menu:
      ui::screens::menu(gFrame, gController.selection());
      break;
    case control::Screen::Status:
      ui::screens::status(gFrame, gPet, now);
      break;
    case control::Screen::ConfirmReset:
      ui::screens::confirmReset(gFrame, gController.confirmYes());
      break;
    case control::Screen::MiniGame:
      ui::screens::miniGame(gFrame, gController.miniGame(), nowMs);
      break;
    case control::Screen::Main:
      break;
  }
  ui::screens::statusBar(gFrame, gPet, now, nowMs, hal::timeValid());
}

}  // namespace

namespace app {

void setup() {
  setenv("TZ", kTimezone, 1);
  tzset();

  hal::begin();
  gBootMs = hal::monotonicMs();
  gFrame.setColorDepth(16);
  gFrame.createSprite(hal::kScreenWidth, hal::kScreenHeight);
  load();
}

void loop() {
  const uint32_t start = hal::monotonicMs();
  const int64_t now = gameNow();

  gButtons.update(hal::buttons(), start);
  gController.update(gButtons, start, now, gPet);
  gScene.update(start, now, gController, gPet);
  playCues(gController.takeCues());
  if (gController.takeDirty() || start - gLastSaveMs >= kAutosaveMs) save();

  const uint8_t level = gController.backlight(start, gPet.isNight(now));
  if (level != gBacklight) hal::setBacklight(gBacklight = level);

  publishDebugText(now);
  render(start, now);
  hal::present(gFrame);

  const uint32_t spent = hal::monotonicMs() - start;
  if (spent < kFrameMs) hal::sleepMs(kFrameMs - spent);
}

}  // namespace app
