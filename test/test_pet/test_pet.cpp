#include <unity.h>

#include "game/pet.h"
#include "game/tuning.h"

#include <cstdlib>
#include <ctime>

using namespace game;
using namespace game::tuning;

namespace {

constexpr int64_t kJan1 = 1767225600;  // 2026-01-01 00:00 UTC (Thursday)
constexpr int64_t kHour = 3600;

int64_t at(int day, int hour, int minute = 0) { return kJan1 + day * 24 * kHour + hour * kHour + minute * 60; }

Pet petAt(int64_t now, int32_t food, int32_t joy, int32_t energy, int32_t grooming, uint8_t relation = kRelationStart) {
  State s = Pet::newborn(now).state();
  s.gauges[0] = food;
  s.gauges[1] = joy;
  s.gauges[2] = energy;
  s.gauges[3] = grooming;
  s.relation = relation;
  return Pet::fromState(s);
}

Pet fullPetAt(int64_t now, uint8_t relation = kRelationStart) {
  return petAt(now, kFull, kFull, kFull, kFull, relation);
}

}  // namespace

void setUp() {
  setenv("TZ", "UTC0", 1);
  tzset();
}
void tearDown() {}

// --- Time ---------------------------------------------------------------

static void newborn_starts_fed_rested_and_clean() {
  Pet p = Pet::newborn(at(0, 10));
  TEST_ASSERT_EQUAL(80, p.percent(Gauge::Food));
  TEST_ASSERT_EQUAL(80, p.percent(Gauge::Joy));
  TEST_ASSERT_EQUAL(100, p.percent(Gauge::Energy));
  TEST_ASSERT_EQUAL(100, p.percent(Gauge::Grooming));
  TEST_ASSERT_EQUAL(kRelationStart, p.relation());
  TEST_ASSERT_FALSE(p.sulking());
  TEST_ASSERT_EQUAL(0, p.tufts());
}

static void food_empties_in_about_eight_daytime_hours() {
  Pet p = fullPetAt(at(0, 8));
  p.advance(at(0, 12));
  TEST_ASSERT_INT_WITHIN(1, 50, p.percent(Gauge::Food));
  p.advance(at(0, 16));
  TEST_ASSERT_INT_WITHIN(1, 0, p.percent(Gauge::Food));
}

static void partial_minutes_carry_over_between_frames() {
  Pet p = fullPetAt(at(0, 8));
  for (int s = 1; s <= 600; ++s) p.advance(at(0, 8) + s);
  TEST_ASSERT_EQUAL_INT64(at(0, 8, 10), p.state().lastTick);
  TEST_ASSERT_EQUAL(kFull - 10 * kFoodDecay, p.level(Gauge::Food));
}

static void night_slows_needs_and_recharges_energy() {
  Pet p = petAt(at(0, 22), kFull, kFull, percent(10), kFull);
  p.advance(at(1, 6));
  TEST_ASSERT_EQUAL(kFull - 8 * 60 * (kFoodDecay / kNightSlowdown), p.level(Gauge::Food));
  TEST_ASSERT_EQUAL(100, p.percent(Gauge::Energy));
  TEST_ASSERT_TRUE(p.asleep(at(1, 6)));
  TEST_ASSERT_FALSE(p.asleep(at(1, 7)));
}

static void downtime_is_capped_at_24_hours() {
  Pet capped = fullPetAt(at(0, 12));
  capped.advance(at(5, 12));

  Pet oneDay = fullPetAt(at(4, 12));
  oneDay.advance(at(5, 12));

  TEST_ASSERT_EQUAL_INT64(at(5, 12), capped.state().lastTick);
  TEST_ASSERT_EQUAL(oneDay.level(Gauge::Food), capped.level(Gauge::Food));
  TEST_ASSERT_EQUAL(oneDay.level(Gauge::Grooming), capped.level(Gauge::Grooming));
}

static void reunion_after_twelve_hours_away() {
  Pet p = fullPetAt(at(0, 8));
  p.advance(at(0, 19));
  TEST_ASSERT_FALSE(p.takeEvents() & event::kReunion);
  p.advance(at(1, 8));
  TEST_ASSERT_TRUE(p.takeEvents() & event::kReunion);
}

static void clock_going_backwards_changes_nothing() {
  Pet p = fullPetAt(at(1, 10));
  p.advance(at(0, 10));
  TEST_ASSERT_EQUAL(kFull, p.level(Gauge::Food));
  TEST_ASSERT_EQUAL_INT64(at(0, 10), p.state().lastTick);
}

static void age_counts_whole_days() {
  Pet p = Pet::newborn(at(0, 10));
  TEST_ASSERT_EQUAL_UINT32(0, p.ageDays(at(1, 9)));
  TEST_ASSERT_EQUAL_UINT32(1, p.ageDays(at(1, 10)));
}

// --- Relation -------------------------------------------------------------

static void healthy_day_raises_relation_at_midnight() {
  Pet p = fullPetAt(at(0, 23));
  p.advance(at(1, 0, 5));
  TEST_ASSERT_EQUAL(kRelationStart + kRelationDailyGain, p.relation());
}

static void a_gauge_under_thirty_percent_spoils_the_day() {
  Pet p = petAt(at(0, 23), kFull, percent(25), kFull, kFull);
  p.advance(at(1, 0, 5));
  TEST_ASSERT_EQUAL(kRelationStart, p.relation());
}

static void six_hours_at_zero_costs_relation() {
  Pet p = petAt(at(0, 8), 0, kFull, kFull, kFull);
  p.advance(at(0, 13, 59));
  TEST_ASSERT_EQUAL(kRelationStart, p.relation());
  p.advance(at(0, 14));
  TEST_ASSERT_EQUAL(kRelationStart - kRelationNeglectLoss, p.relation());
}

static void accessories_unlock_once_and_stay() {
  Pet p = fullPetAt(at(0, 23), kAccessoryThresholds[0] - 1);
  p.advance(at(1, 0, 5));
  TEST_ASSERT_TRUE(p.hasAccessory(Accessory::Collar));
  TEST_ASSERT_FALSE(p.hasAccessory(Accessory::Bow));
  TEST_ASSERT_TRUE(p.takeEvents() & event::kAccessoryUnlocked);

  for (int i = 0; i < 3; ++i) p.feed(at(1, 8));  // overfed each time: 42 -> 39
  TEST_ASSERT_TRUE(p.relation() < kAccessoryThresholds[0]);
  TEST_ASSERT_TRUE(p.hasAccessory(Accessory::Collar));
}

// --- Alerts ---------------------------------------------------------------

static void alert_fires_at_most_once_an_hour() {
  Pet p = petAt(at(0, 10), percent(19), kFull, kFull, kFull);
  p.advance(at(0, 10, 1));
  TEST_ASSERT_TRUE(p.takeEvents() & event::alert(Gauge::Food));
  TEST_ASSERT_TRUE(p.isAlerting(Gauge::Food));

  p.advance(at(0, 10, 59));
  TEST_ASSERT_FALSE(p.takeEvents() & event::alert(Gauge::Food));
  p.advance(at(0, 11, 1));
  TEST_ASSERT_TRUE(p.takeEvents() & event::alert(Gauge::Food));
}

static void no_alert_at_night() {
  Pet p = petAt(at(0, 23), percent(19), kFull, kFull, kFull);
  p.advance(at(1, 2));
  TEST_ASSERT_FALSE(p.takeEvents() & event::alert(Gauge::Food));
  TEST_ASSERT_TRUE(p.isAlerting(Gauge::Food));
}

static void low_food_joy_or_energy_makes_him_weary_but_not_grooming() {
  TEST_ASSERT_FALSE(fullPetAt(at(0, 10)).weary());
  TEST_ASSERT_TRUE(petAt(at(0, 10), percent(19), kFull, kFull, kFull).weary());
  TEST_ASSERT_TRUE(petAt(at(0, 10), kFull, percent(19), kFull, kFull).weary());
  TEST_ASSERT_TRUE(petAt(at(0, 10), kFull, kFull, percent(19), kFull).weary());
  TEST_ASSERT_FALSE(petAt(at(0, 10), kFull, kFull, kFull, 0).weary());
}

// --- Actions --------------------------------------------------------------

static void feeding_fills_food_and_overfeeding_costs_relation() {
  Pet p = petAt(at(0, 12), percent(50), kFull, kFull, kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.feed(at(0, 12))));
  TEST_ASSERT_EQUAL(85, p.percent(Gauge::Food));

  p = fullPetAt(at(0, 12));
  TEST_ASSERT_EQUAL(int(Outcome::Overfed), int(p.feed(at(0, 12))));
  TEST_ASSERT_EQUAL(kRelationStart - kRelationOverfedLoss, p.relation());
}

static void actions_are_refused_while_asleep() {
  Pet p = petAt(at(0, 23), percent(10), percent(10), percent(50), percent(10));
  TEST_ASSERT_EQUAL(int(Outcome::Asleep), int(p.feed(at(0, 23))));
  TEST_ASSERT_EQUAL(int(Outcome::Asleep), int(p.caress(at(0, 23))));
  TEST_ASSERT_EQUAL(int(Outcome::Asleep), int(p.brush(at(0, 23))));
  TEST_ASSERT_EQUAL(int(Outcome::Asleep), int(p.play(at(0, 23), 5)));
  TEST_ASSERT_EQUAL(10, p.percent(Gauge::Food));
}

static void caress_has_a_cooldown() {
  Pet p = petAt(at(0, 12), kFull, percent(50), kFull, kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.caress(at(0, 12))));
  TEST_ASSERT_EQUAL(55, p.percent(Gauge::Joy));
  TEST_ASSERT_EQUAL(int(Outcome::Cooldown), int(p.caress(at(0, 12, 9))));
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.caress(at(0, 12, 10))));
}

static void sulking_pookie_ignores_every_other_caress() {
  Pet p = petAt(at(0, 12), kFull, percent(50), kFull, kFull, kSulkingBelow - 1);
  TEST_ASSERT_TRUE(p.sulking());
  TEST_ASSERT_EQUAL(int(Outcome::Ignored), int(p.caress(at(0, 12))));
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.caress(at(0, 12, 10))));
  TEST_ASSERT_EQUAL(int(Outcome::Ignored), int(p.caress(at(0, 12, 20))));
  TEST_ASSERT_EQUAL(55, p.percent(Gauge::Joy));
}

static void brushing_removes_one_tuft() {
  Pet p = petAt(at(0, 12), kFull, kFull, kFull, percent(30));
  TEST_ASSERT_EQUAL(2, p.tufts());
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.brush(at(0, 12))));
  TEST_ASSERT_EQUAL(1, p.tufts());
  p.brush(at(0, 12));
  TEST_ASSERT_EQUAL(0, p.tufts());
  TEST_ASSERT_EQUAL(int(Outcome::Nothing), int(p.brush(at(0, 12))));
}

static void nap_toggles_and_ends_when_rested() {
  Pet p = petAt(at(0, 13), kFull, kFull, percent(95), kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Nothing), int(p.toggleNap(at(0, 13))));

  p = petAt(at(0, 13), kFull, kFull, percent(50), kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.toggleNap(at(0, 13))));
  TEST_ASSERT_TRUE(p.asleep(at(0, 13)));
  p.advance(at(0, 17));
  TEST_ASSERT_FALSE(p.napping());
  TEST_ASSERT_TRUE(p.takeEvents() & event::kWokeUp);

  p = petAt(at(0, 13), kFull, kFull, percent(50), kFull);
  p.toggleNap(at(0, 13));
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.toggleNap(at(0, 13, 5))));
  TEST_ASSERT_FALSE(p.napping());
}

static void exhausted_pookie_dozes_off() {
  Pet p = petAt(at(0, 12), kFull, kFull, kEnergyDecayAwake, kFull);
  p.advance(at(0, 12, 1));
  TEST_ASSERT_TRUE(p.napping());
  TEST_ASSERT_TRUE(p.takeEvents() & event::kFellAsleep);
}

static void playing_trades_energy_for_joy() {
  Pet p = petAt(at(0, 12), kFull, percent(20), percent(50), kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Done), int(p.play(at(0, 12), 4)));
  TEST_ASSERT_EQUAL(20 + 10 + 4 * 3, p.percent(Gauge::Joy));
  TEST_ASSERT_EQUAL(35, p.percent(Gauge::Energy));

  p = petAt(at(0, 12), kFull, percent(20), percent(10), kFull);
  TEST_ASSERT_EQUAL(int(Outcome::Tired), int(p.canPlay(at(0, 12))));
  TEST_ASSERT_EQUAL(int(Outcome::Tired), int(p.play(at(0, 12), 4)));
}

static void custom_sleep_hours_are_respected() {
  State s = fullPetAt(at(0, 12)).state();
  s.sleepHour = 1;
  s.wakeHour = 9;
  Pet p = Pet::fromState(s);
  TEST_ASSERT_FALSE(p.asleep(at(0, 23)));
  TEST_ASSERT_TRUE(p.asleep(at(1, 3)));
  TEST_ASSERT_FALSE(p.asleep(at(1, 9)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(newborn_starts_fed_rested_and_clean);
  RUN_TEST(food_empties_in_about_eight_daytime_hours);
  RUN_TEST(partial_minutes_carry_over_between_frames);
  RUN_TEST(night_slows_needs_and_recharges_energy);
  RUN_TEST(downtime_is_capped_at_24_hours);
  RUN_TEST(reunion_after_twelve_hours_away);
  RUN_TEST(clock_going_backwards_changes_nothing);
  RUN_TEST(age_counts_whole_days);
  RUN_TEST(healthy_day_raises_relation_at_midnight);
  RUN_TEST(a_gauge_under_thirty_percent_spoils_the_day);
  RUN_TEST(six_hours_at_zero_costs_relation);
  RUN_TEST(accessories_unlock_once_and_stay);
  RUN_TEST(alert_fires_at_most_once_an_hour);
  RUN_TEST(no_alert_at_night);
  RUN_TEST(low_food_joy_or_energy_makes_him_weary_but_not_grooming);
  RUN_TEST(feeding_fills_food_and_overfeeding_costs_relation);
  RUN_TEST(actions_are_refused_while_asleep);
  RUN_TEST(caress_has_a_cooldown);
  RUN_TEST(sulking_pookie_ignores_every_other_caress);
  RUN_TEST(brushing_removes_one_tuft);
  RUN_TEST(nap_toggles_and_ends_when_rested);
  RUN_TEST(exhausted_pookie_dozes_off);
  RUN_TEST(playing_trades_energy_for_joy);
  RUN_TEST(custom_sleep_hours_are_respected);
  return UNITY_END();
}
