#include <unity.h>

#include "control/controller.h"
#include "game/tuning.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>

using namespace control;
using game::Gauge;
using input::Button;
using input::maskOf;

namespace {

constexpr int64_t kNoon = 1767225600 + 12 * 3600;  // 2026-01-01 12:00 UTC
constexpr int64_t kMidnight = 1767225600 + 23 * 3600 + 30 * 60;

// Drives buttons, controller and pet together with a fake clock.
struct Rig {
  input::Buttons buttons;
  Controller ctl;
  game::Pet pet;
  uint32_t ms = 1000;
  int64_t epoch;
  uint8_t held = 0;
  uint32_t cues = 0;

  explicit Rig(int64_t start, int32_t level = game::tuning::percent(50)) : pet(game::Pet::newborn(start)), epoch(start) {
    game::State s = pet.state();
    for (auto& g : s.gauges) g = level;
    pet = game::Pet::fromState(s);
  }

  void frame(uint32_t dtMs = 20) {
    ms += dtMs;
    buttons.update(held, ms);
    ctl.update(buttons, ms, epoch + ms / 1000, pet);
    cues |= ctl.takeCues();
  }
  void settle() {
    frame();
    frame();
  }
  void down(Button b) {
    held |= maskOf(b);
    settle();
  }
  void up(Button b) {
    held &= ~maskOf(b);
    settle();
  }
  void tap(Button b) {
    down(b);
    up(b);
  }
  void wait(uint32_t totalMs) {
    for (uint32_t t = 0; t < totalMs; t += 500) frame(500);
  }
  int64_t now() const { return epoch + ms / 1000; }
};

}  // namespace

void setUp() {
  setenv("TZ", "UTC0", 1);
  tzset();
}
void tearDown() {}

static void ok_opens_the_menu_on_release() {
  Rig r(kNoon);
  r.down(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  r.up(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Menu), int(r.ctl.screen()));
}

static void feeding_from_the_menu() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(MenuItem::Feed), int(r.ctl.selection()));
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL(85, r.pet.percent(Gauge::Food));
  TEST_ASSERT_EQUAL_STRING("Miam !", r.ctl.toast(r.ms));
  TEST_ASSERT_EQUAL(int(Activity::Eating), int(r.ctl.activity(r.ms)));
  TEST_ASSERT_TRUE(r.cues & cue::kEat);
  TEST_ASSERT_TRUE(r.ctl.takeDirty());
}

static void menu_wraps_around() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  r.tap(Button::Left);
  TEST_ASSERT_EQUAL(int(MenuItem::Status), int(r.ctl.selection()));
  r.tap(Button::Right);
  r.tap(Button::Right);
  TEST_ASSERT_EQUAL(int(MenuItem::Play), int(r.ctl.selection()));
}

static void love_closes_menu_and_menu_times_out() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  r.tap(Button::Love);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));

  r.tap(Button::Ok);
  r.wait(timing::kMenuTimeoutMs + 500);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
}

static void status_screen_opens_and_any_key_returns() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  r.tap(Button::Left);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Status), int(r.ctl.screen()));
  r.tap(Button::Right);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
}

static void love_caresses_on_main_screen() {
  Rig r(kNoon);
  r.tap(Button::Love);
  TEST_ASSERT_EQUAL(55, r.pet.percent(Gauge::Joy));
  TEST_ASSERT_TRUE(r.cues & cue::kHappy);
  TEST_ASSERT_EQUAL(int(Activity::Petted), int(r.ctl.activity(r.ms)));
}

static void arrows_steer_pookie_while_awake() {
  Rig r(kNoon);
  r.down(Button::Right);
  TEST_ASSERT_EQUAL(1, r.ctl.walkDirection());
  r.up(Button::Right);
  TEST_ASSERT_EQUAL(0, r.ctl.walkDirection());
}

static void holding_ok_and_left_five_seconds_asks_to_reset() {
  Rig r(kNoon);
  r.held = maskOf(Button::Ok) | maskOf(Button::Left);
  r.settle();
  r.wait(timing::kResetHoldMs);
  r.frame();
  TEST_ASSERT_EQUAL(int(Screen::ConfirmReset), int(r.ctl.screen()));
  TEST_ASSERT_FALSE(r.ctl.confirmYes());

  r.held = 0;
  r.settle();
  TEST_ASSERT_EQUAL(int(Screen::ConfirmReset), int(r.ctl.screen()));

  r.tap(Button::Right);
  TEST_ASSERT_TRUE(r.ctl.confirmYes());
  r.wait(2000);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL(80, r.pet.percent(Gauge::Food));
  TEST_ASSERT_EQUAL_INT64(r.now(), r.pet.state().birth);
  TEST_ASSERT_TRUE(r.cues & cue::kReset);
}

static void reset_defaults_to_no() {
  Rig r(kNoon);
  const int64_t birth = r.pet.state().birth;
  r.held = maskOf(Button::Ok) | maskOf(Button::Left);
  r.settle();
  r.wait(timing::kResetHoldMs + 500);
  r.held = 0;
  r.settle();
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL_INT64(birth, r.pet.state().birth);
}

static void short_combo_does_not_reset() {
  Rig r(kNoon);
  r.held = maskOf(Button::Ok) | maskOf(Button::Left);
  r.settle();
  r.wait(3000);
  r.held = 0;
  r.settle();
  TEST_ASSERT_NOT_EQUAL(int(Screen::ConfirmReset), int(r.ctl.screen()));
}

static void backlight_dims_by_day_and_goes_off_at_night() {
  Rig day(kNoon);
  day.tap(Button::Love);
  TEST_ASSERT_EQUAL(backlight::kFull, day.ctl.backlight(day.ms, false));
  day.wait(timing::kDimAfterMs + 500);
  TEST_ASSERT_EQUAL(backlight::kDim, day.ctl.backlight(day.ms, false));
  TEST_ASSERT_EQUAL(backlight::kOff, day.ctl.backlight(day.ms, true));
}

static void press_on_dark_screen_only_wakes_it() {
  Rig r(kMidnight);
  r.wait(timing::kDimAfterMs + 500);
  TEST_ASSERT_EQUAL(backlight::kOff, r.ctl.backlight(r.ms, true));
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL(backlight::kFull, r.ctl.backlight(r.ms, true));
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Menu), int(r.ctl.screen()));
}

static void actions_at_night_are_politely_refused() {
  Rig r(kMidnight);
  r.tap(Button::Ok);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(50, r.pet.percent(Gauge::Food));
  TEST_ASSERT_EQUAL_STRING("Chut, il dort", r.ctl.toast(r.ms));
}

static void alert_barks_and_wakes_the_screen() {
  Rig r(kNoon, game::tuning::percent(19));
  r.wait(timing::kDimAfterMs + 30 * 1000);
  // Fresh newborn alerts are allowed immediately, so the first minute raised one.
  TEST_ASSERT_TRUE(r.cues & cue::kAlert);
}

static void nap_toggles_with_messages() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  for (int i = 0; i < 3; ++i) r.tap(Button::Right);
  TEST_ASSERT_EQUAL(int(MenuItem::Nap), int(r.ctl.selection()));
  r.tap(Button::Ok);
  TEST_ASSERT_TRUE(r.pet.napping());
  TEST_ASSERT_EQUAL_STRING("Bonne sieste", r.ctl.toast(r.ms));

  r.tap(Button::Ok);
  r.tap(Button::Ok);
  TEST_ASSERT_FALSE(r.pet.napping());
  TEST_ASSERT_EQUAL_STRING("Debout !", r.ctl.toast(r.ms));
}

static void yawns_when_falling_asleep_and_waking_but_not_at_boot() {
  Rig night(kMidnight);
  night.settle();
  TEST_ASSERT_NOT_EQUAL(int(Activity::Yawning), int(night.ctl.activity(night.ms)));

  Rig r(kNoon);
  r.tap(Button::Ok);
  for (int i = 0; i < 3; ++i) r.tap(Button::Right);
  r.tap(Button::Ok);
  r.frame();
  TEST_ASSERT_EQUAL(int(Activity::Yawning), int(r.ctl.activity(r.ms)));

  r.wait(timing::kActivityMs);
  TEST_ASSERT_EQUAL(int(Activity::None), int(r.ctl.activity(r.ms)));
  r.tap(Button::Ok);
  r.tap(Button::Ok);
  r.frame();
  TEST_ASSERT_FALSE(r.pet.napping());
  TEST_ASSERT_EQUAL(int(Activity::Yawning), int(r.ctl.activity(r.ms)));
}

static void play_runs_the_minigame_then_rewards_the_score() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  r.tap(Button::Right);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::MiniGame), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL(50, r.pet.percent(Gauge::Joy));

  r.wait(MiniGame::kDurationMs + 500);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  const int score = r.ctl.miniGame().score();
  const int expectedJoy = std::min(100, 50 + 10 + 3 * score);
  TEST_ASSERT_INT_WITHIN(1, expectedJoy, r.pet.percent(Gauge::Joy));
  TEST_ASSERT_INT_WITHIN(1, 35, r.pet.percent(Gauge::Energy));
  TEST_ASSERT_TRUE(r.cues & cue::kPlay);
  TEST_ASSERT_NOT_NULL(r.ctl.toast(r.ms));
}

static void love_quits_the_minigame_for_free() {
  Rig r(kNoon);
  r.tap(Button::Ok);
  r.tap(Button::Right);
  r.tap(Button::Ok);
  r.wait(3000);
  r.tap(Button::Love);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL(50, r.pet.percent(Gauge::Joy));
  TEST_ASSERT_INT_WITHIN(1, 49, r.pet.percent(Gauge::Energy));
}

static void too_tired_to_play() {
  Rig r(kNoon, game::tuning::percent(10));
  r.tap(Button::Ok);
  r.tap(Button::Right);
  r.tap(Button::Ok);
  TEST_ASSERT_EQUAL(int(Screen::Main), int(r.ctl.screen()));
  TEST_ASSERT_EQUAL_STRING("Trop fatigué", r.ctl.toast(r.ms));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(play_runs_the_minigame_then_rewards_the_score);
  RUN_TEST(love_quits_the_minigame_for_free);
  RUN_TEST(too_tired_to_play);
  RUN_TEST(ok_opens_the_menu_on_release);
  RUN_TEST(feeding_from_the_menu);
  RUN_TEST(menu_wraps_around);
  RUN_TEST(love_closes_menu_and_menu_times_out);
  RUN_TEST(status_screen_opens_and_any_key_returns);
  RUN_TEST(love_caresses_on_main_screen);
  RUN_TEST(arrows_steer_pookie_while_awake);
  RUN_TEST(holding_ok_and_left_five_seconds_asks_to_reset);
  RUN_TEST(reset_defaults_to_no);
  RUN_TEST(short_combo_does_not_reset);
  RUN_TEST(backlight_dims_by_day_and_goes_off_at_night);
  RUN_TEST(press_on_dark_screen_only_wakes_it);
  RUN_TEST(actions_at_night_are_politely_refused);
  RUN_TEST(alert_barks_and_wakes_the_screen);
  RUN_TEST(nap_toggles_with_messages);
  RUN_TEST(yawns_when_falling_asleep_and_waking_but_not_at_boot);
  return UNITY_END();
}
