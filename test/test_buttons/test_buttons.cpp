#include <unity.h>

#include "input/buttons.h"

using input::maskOf;
using input::Button;
using input::Buttons;

void setUp() {}
void tearDown() {}

static void press_registers_once_after_debounce() {
  Buttons b;
  b.update(maskOf(Button::Ok), 0);
  TEST_ASSERT_FALSE(b.wasPressed(Button::Ok));

  b.update(maskOf(Button::Ok), Buttons::kDebounceMs);
  TEST_ASSERT_TRUE(b.wasPressed(Button::Ok));
  TEST_ASSERT_TRUE(b.isDown(Button::Ok));

  b.update(maskOf(Button::Ok), Buttons::kDebounceMs + 10);
  TEST_ASSERT_FALSE(b.wasPressed(Button::Ok));
  TEST_ASSERT_TRUE(b.isDown(Button::Ok));
}

static void bounce_shorter_than_debounce_is_ignored() {
  Buttons b;
  b.update(maskOf(Button::Love), 0);
  b.update(0, 5);
  b.update(maskOf(Button::Love), 10);
  b.update(0, 15);
  b.update(0, 15 + Buttons::kDebounceMs);
  TEST_ASSERT_FALSE(b.isDown(Button::Love));
  TEST_ASSERT_FALSE(b.wasPressed(Button::Love));
}

static void release_is_reported() {
  Buttons b;
  b.update(maskOf(Button::Left), 0);
  b.update(maskOf(Button::Left), 30);
  b.update(0, 100);
  b.update(0, 130);
  TEST_ASSERT_TRUE(b.wasReleased(Button::Left));
  TEST_ASSERT_FALSE(b.isDown(Button::Left));
}

static void held_duration_counts_from_debounced_press() {
  Buttons b;
  b.update(maskOf(Button::Ok) | maskOf(Button::Left), 0);
  b.update(maskOf(Button::Ok) | maskOf(Button::Left), 20);
  TEST_ASSERT_EQUAL_UINT32(4980, b.heldFor(Button::Ok, 5000));
  TEST_ASSERT_EQUAL_UINT32(4980, b.heldFor(Button::Left, 5000));
  TEST_ASSERT_EQUAL_UINT32(0, b.heldFor(Button::Right, 5000));
}

static void buttons_are_independent() {
  Buttons b;
  b.update(maskOf(Button::Right), 0);
  b.update(maskOf(Button::Right), 20);
  b.update(maskOf(Button::Right) | maskOf(Button::Ok), 40);
  b.update(maskOf(Button::Right) | maskOf(Button::Ok), 60);
  TEST_ASSERT_TRUE(b.wasPressed(Button::Ok));
  TEST_ASSERT_FALSE(b.wasPressed(Button::Right));
  TEST_ASSERT_TRUE(b.isDown(Button::Right));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(press_registers_once_after_debounce);
  RUN_TEST(bounce_shorter_than_debounce_is_ignored);
  RUN_TEST(release_is_reported);
  RUN_TEST(held_duration_counts_from_debounced_press);
  RUN_TEST(buttons_are_independent);
  return UNITY_END();
}
