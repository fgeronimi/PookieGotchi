#include <unity.h>

#include "gfx/rle.h"

#include <cstring>

namespace {

constexpr uint16_t op(uint16_t kind, uint16_t count) { return uint16_t(kind << 14 | count); }

constexpr uint16_t kNone = 0xFFFF;  // marks pixels the decoder never wrote

// Renders spans into a small canvas so tests can compare pixels.
struct Canvas {
  static constexpr int W = 8;
  static constexpr int H = 4;
  uint16_t px[H][W];
  Canvas() {
    for (auto& row : px)
      for (auto& c : row) c = kNone;
  }
  void solid(int x, int y, int len, uint16_t color) {
    for (int i = 0; i < len; ++i) px[y][x + i] = color;
  }
  void pixels(int x, int y, int len, const uint16_t* colors, int step) {
    for (int i = 0; i < len; ++i) px[y][x + i] = colors[i * step];
  }
};

const gfx::Clip kFull{0, 0, Canvas::W, Canvas::H};

// 4x2 image:
//   row 0: _ A A B      (skip 1, repeat 2 A, literal B)
//   row 1: C D _ _      (literal C D, skip 2)
const uint16_t kStream[] = {op(0, 1), op(1, 2), 0xA, op(2, 3), 0xB, 0xC, 0xD, op(0, 2)};
const gfx::Image kImage{4, 2, sizeof(kStream) / sizeof(kStream[0]), kStream};

}  // namespace

void setUp() {}
void tearDown() {}

static void decodes_skip_repeat_and_literal_across_rows() {
  Canvas c;
  gfx::draw(kImage, 0, 0, false, kFull, c);
  const uint16_t row0[] = {kNone, 0xA, 0xA, 0xB};
  const uint16_t row1[] = {0xC, 0xD, kNone, kNone};
  TEST_ASSERT_EQUAL_HEX16_ARRAY(row0, c.px[0], 4);
  TEST_ASSERT_EQUAL_HEX16_ARRAY(row1, c.px[1], 4);
}

static void offsets_the_image() {
  Canvas c;
  gfx::draw(kImage, 3, 1, false, kFull, c);
  TEST_ASSERT_EQUAL_HEX16(0xA, c.px[1][4]);
  TEST_ASSERT_EQUAL_HEX16(0xB, c.px[1][6]);
  TEST_ASSERT_EQUAL_HEX16(0xC, c.px[2][3]);
  TEST_ASSERT_EQUAL_HEX16(kNone, c.px[0][3]);
}

static void mirrors_each_row() {
  Canvas c;
  gfx::draw(kImage, 0, 0, true, kFull, c);
  const uint16_t row0[] = {0xB, 0xA, 0xA, kNone};
  const uint16_t row1[] = {kNone, kNone, 0xD, 0xC};
  TEST_ASSERT_EQUAL_HEX16_ARRAY(row0, c.px[0], 4);
  TEST_ASSERT_EQUAL_HEX16_ARRAY(row1, c.px[1], 4);
}

static void clips_left_right_and_bottom() {
  Canvas c;
  gfx::draw(kImage, -2, 3, false, kFull, c);  // only row 0 visible, shifted left by 2
  TEST_ASSERT_EQUAL_HEX16(0xA, c.px[3][0]);
  TEST_ASSERT_EQUAL_HEX16(0xB, c.px[3][1]);
  TEST_ASSERT_EQUAL_HEX16(kNone, c.px[3][2]);

  Canvas d;
  gfx::draw(kImage, 6, 0, true, kFull, d);  // mirrored, right half off-canvas
  TEST_ASSERT_EQUAL_HEX16(0xB, d.px[0][6]);
  TEST_ASSERT_EQUAL_HEX16(0xA, d.px[0][7]);
}

static void clipped_mirrored_literal_keeps_pixel_order() {
  const uint16_t stream[] = {op(2, 4), 1, 2, 3, 4};
  const gfx::Image img{4, 1, 5, stream};
  Canvas c;
  const gfx::Clip clip{1, 0, 3, 1};
  gfx::draw(img, 0, 0, true, clip, c);  // mirrored row is 4 3 2 1, keep columns 1..2
  TEST_ASSERT_EQUAL_HEX16(kNone, c.px[0][0]);
  TEST_ASSERT_EQUAL_HEX16(3, c.px[0][1]);
  TEST_ASSERT_EQUAL_HEX16(2, c.px[0][2]);
  TEST_ASSERT_EQUAL_HEX16(kNone, c.px[0][3]);
}

static void long_repeat_wraps_rows() {
  const uint16_t stream[] = {op(1, 10), 0x7};
  const gfx::Image img{4, 3, 2, stream};
  Canvas c;
  gfx::draw(img, 0, 0, false, kFull, c);
  TEST_ASSERT_EQUAL_HEX16(0x7, c.px[2][1]);
  TEST_ASSERT_EQUAL_HEX16(kNone, c.px[2][2]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(decodes_skip_repeat_and_literal_across_rows);
  RUN_TEST(offsets_the_image);
  RUN_TEST(mirrors_each_row);
  RUN_TEST(clips_left_right_and_bottom);
  RUN_TEST(clipped_mirrored_literal_keeps_pixel_order);
  RUN_TEST(long_repeat_wraps_rows);
  return UNITY_END();
}
