#include <unity.h>

#include "game/save.h"

#include <cstdlib>
#include <ctime>

using namespace game;

namespace {

constexpr int64_t kNow = 1767225600 + 10 * 3600;

// Same FNV-1a as the encoder: lets a test forge a validly checksummed buffer.
void reseal(uint8_t (&buf)[save::kSize]) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < save::kSize - 4; ++i) h = (h ^ buf[i]) * 16777619u;
  for (int i = 0; i < 4; ++i) buf[save::kSize - 4 + i] = uint8_t(h >> (8 * i));
}

State sampleState() {
  State s = Pet::newborn(kNow).state();
  s.gauges[0] = 12345;
  s.gauges[3] = 0;
  s.relation = 77;
  s.accessories = 0b011;
  s.napping = true;
  s.napStart = kNow - 600;
  s.lastCaress = kNow - 42;
  s.caressesWhileSulking = 3;
  s.lastAlert[2] = kNow - 7;
  s.minutesAtZero[3] = 359;
  s.dayHealthy = false;
  s.sleepHour = 23;
  s.wakeHour = 8;
  return s;
}

}  // namespace

void setUp() {
  setenv("TZ", "UTC0", 1);
  tzset();
}
void tearDown() {}

static void round_trip_preserves_every_field() {
  const State in = sampleState();
  uint8_t buf[save::kSize];
  save::encode(in, buf);

  State out;
  TEST_ASSERT_EQUAL(int(save::LoadResult::Ok), int(save::decode(buf, out)));
  TEST_ASSERT_EQUAL_INT64(in.birth, out.birth);
  TEST_ASSERT_EQUAL_INT64(in.lastTick, out.lastTick);
  TEST_ASSERT_EQUAL_INT32_ARRAY(in.gauges, out.gauges, kGaugeCount);
  TEST_ASSERT_EQUAL(in.relation, out.relation);
  TEST_ASSERT_EQUAL(in.accessories, out.accessories);
  TEST_ASSERT_EQUAL(in.sleepHour, out.sleepHour);
  TEST_ASSERT_EQUAL(in.wakeHour, out.wakeHour);
  TEST_ASSERT_EQUAL(in.napping, out.napping);
  TEST_ASSERT_EQUAL_INT64(in.napStart, out.napStart);
  TEST_ASSERT_EQUAL_INT64(in.lastCaress, out.lastCaress);
  TEST_ASSERT_EQUAL(in.caressesWhileSulking, out.caressesWhileSulking);
  for (int i = 0; i < kGaugeCount; ++i) {
    TEST_ASSERT_EQUAL_INT64(in.lastAlert[i], out.lastAlert[i]);
    TEST_ASSERT_EQUAL(in.minutesAtZero[i], out.minutesAtZero[i]);
  }
  TEST_ASSERT_EQUAL_INT32(in.currentDay, out.currentDay);
  TEST_ASSERT_EQUAL(in.dayHealthy, out.dayHealthy);
}

static void flipped_byte_is_detected() {
  uint8_t buf[save::kSize];
  save::encode(sampleState(), buf);
  buf[20] ^= 0x01;
  State out;
  TEST_ASSERT_EQUAL(int(save::LoadResult::Corrupt), int(save::decode(buf, out)));
}

static void blank_flash_is_corrupt() {
  uint8_t buf[save::kSize];
  for (auto& b : buf) b = 0xFF;
  State out;
  TEST_ASSERT_EQUAL(int(save::LoadResult::Corrupt), int(save::decode(buf, out)));
}

static void future_version_is_reported_not_misread() {
  uint8_t buf[save::kSize];
  save::encode(sampleState(), buf);
  buf[4] = 99;
  buf[5] = 0;
  reseal(buf);
  State out;
  TEST_ASSERT_EQUAL(int(save::LoadResult::UnknownVersion), int(save::decode(buf, out)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(round_trip_preserves_every_field);
  RUN_TEST(flipped_byte_is_detected);
  RUN_TEST(blank_flash_is_corrupt);
  RUN_TEST(future_version_is_reported_not_misread);
  return UNITY_END();
}
