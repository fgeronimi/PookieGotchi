#include "app/app.h"

#include "game/pet.h"
#include "game/save.h"
#include "hal/hal.h"
#include "input/buttons.h"
#include "ui/placeholder.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace {

constexpr uint32_t kFrameMs = 33;
constexpr uint32_t kAutosaveMs = 15 * 60 * 1000;
constexpr char kTimezone[] = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Paris

lgfx::LGFX_Sprite gFrame;
input::Buttons gButtons;
ui::Placeholder gScene;
game::Pet gPet = game::Pet::newborn(0);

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
  auto result = hal::storageRead(buf, sizeof(buf)) ? game::save::decode(buf, state) : game::save::LoadResult::Corrupt;
  if (result == game::save::LoadResult::Ok) {
    gPet = game::Pet::fromState(state);
    gFallbackEpoch = state.lastTick;
  } else {
    gFallbackEpoch = 0;
    gPet = game::Pet::newborn(gameNow());
    printf("nouveau Pookie (%s)\n", result == game::save::LoadResult::UnknownVersion ? "version inconnue" : "pas de sauvegarde");
    save();
  }
}

void react(uint32_t events) {
  for (uint8_t i = 0; i < game::kGaugeCount; ++i) {
    if (events & game::event::alert(game::Gauge(i))) {
      hal::tone(620, 90);
      hal::tone(480, 120);
    }
  }
  if (events & game::event::kReunion) {
    gScene.showHearts();
    hal::tone(1320, 90);
    hal::tone(1760, 140);
  }
  if (events & game::event::kAccessoryUnlocked) {
    hal::tone(1046, 100);
    hal::tone(1318, 100);
    hal::tone(1568, 180);
  }
}

void handleInput(int64_t now) {
  if (gButtons.wasPressed(input::Button::Love)) {
    switch (gPet.caress(now)) {
      case game::Outcome::Done:
      case game::Outcome::Cooldown:
        gScene.showHearts();
        hal::tone(1760, 90);
        break;
      case game::Outcome::Ignored:
        hal::tone(300, 150);
        break;
      default:
        break;
    }
    save();
  }
  // Placeholder until the M3 menu: OK just barks.
  if (gButtons.wasPressed(input::Button::Ok) && !gPet.asleep(now)) {
    gScene.showBark();
    hal::tone(520, 110);
  }
}

void publishDebugText(int64_t now) {
  using game::Gauge;
  char text[64];
  snprintf(text, sizeof(text), "F%d J%d E%d G%d R%d%s%s", gPet.percent(Gauge::Food), gPet.percent(Gauge::Joy),
           gPet.percent(Gauge::Energy), gPet.percent(Gauge::Grooming), gPet.relation(),
           gPet.asleep(now) ? " zz" : "", gPet.sulking() ? " boude" : "");
  hal::setDebugText(text);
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

  gPet.advance(now);
  gButtons.update(hal::buttons(), start);
  gScene.update(gButtons, start, now, gPet);
  handleInput(now);
  react(gPet.takeEvents());
  if (start - gLastSaveMs >= kAutosaveMs) save();

  publishDebugText(now);
  gScene.draw(gFrame);
  hal::present(gFrame);

  const uint32_t spent = hal::monotonicMs() - start;
  if (spent < kFrameMs) hal::sleepMs(kFrameMs - spent);
}

}  // namespace app
