#include <unity.h>

#include "control/minigame.h"

using control::MiniGame;

void setUp() {}
void tearDown() {}

namespace {

constexpr uint32_t kStart = 5000;

// Runs frames of 33 ms until `untilMs`, collecting catch flags.
uint32_t run(MiniGame& g, uint32_t& now, uint32_t untilMs, int direction = 0) {
  uint32_t caught = 0;
  while (now < untilMs) {
    now += 33;
    caught |= g.update(now, direction);
  }
  return caught;
}

// Clears whatever the spawner dropped so a test controls the field.
MiniGame quietGame() {
  MiniGame g;
  g.start(kStart, 42);
  return g;
}

}  // namespace

static void starts_empty_with_full_clock() {
  MiniGame g = quietGame();
  TEST_ASSERT_EQUAL(0, g.score());
  TEST_ASSERT_EQUAL_UINT32(MiniGame::kDurationMs, g.remainingMs(kStart));
  TEST_ASSERT_FALSE(g.finished(kStart));
  for (int i = 0; i < MiniGame::kMaxItems; ++i) TEST_ASSERT_FALSE(g.item(i).active);
}

static void player_moves_and_stays_on_the_field() {
  MiniGame g = quietGame();
  uint32_t now = kStart;
  run(g, now, kStart + 300, 1);
  TEST_ASSERT_TRUE(g.playerX() > 150);
  TEST_ASSERT_EQUAL(1, g.facing());
  run(g, now, kStart + 5000, -1);
  TEST_ASSERT_EQUAL_FLOAT(MiniGame::kFieldLeft, g.playerX());
  TEST_ASSERT_EQUAL(-1, g.facing());
}

static void ball_dropped_on_pookie_is_caught() {
  MiniGame g = quietGame();
  g.drop(g.playerX() + 10, false);
  uint32_t now = kStart;
  // Fall from spawn to the catch line takes well under 2 s.
  const uint32_t caught = run(g, now, kStart + 2000);
  TEST_ASSERT_TRUE(caught & MiniGame::kCaughtBall);
  TEST_ASSERT_TRUE(g.score() >= MiniGame::kBallPoints);
}

static void ball_far_away_is_missed() {
  MiniGame g = quietGame();
  g.drop(MiniGame::kFieldRight, false);  // player sits at 120, 90 px away
  int slot = 0;
  while (!(g.item(slot).active && g.item(slot).x == float(MiniGame::kFieldRight))) ++slot;

  // A caught item stops just past the catch line; a missed one falls to the bottom.
  uint32_t now = kStart;
  while (g.item(slot).active) g.update(now += 33, 0);
  TEST_ASSERT_TRUE(g.item(slot).y >= MiniGame::kMissY);
}

static void golden_bone_is_worth_more() {
  MiniGame ball = quietGame();
  MiniGame bone = quietGame();
  ball.drop(120, false);
  bone.drop(120, true);
  uint32_t t1 = kStart, t2 = kStart;
  run(ball, t1, kStart + 1800);
  const uint32_t caught = run(bone, t2, kStart + 1800);
  TEST_ASSERT_TRUE(caught & MiniGame::kCaughtBone);
  TEST_ASSERT_EQUAL(MiniGame::kBonePoints - MiniGame::kBallPoints, bone.score() - ball.score());
}

static void slow_frame_cannot_skip_the_catch_line() {
  MiniGame g = quietGame();
  g.drop(g.playerX(), false);
  const uint32_t caught = g.update(kStart + 3000, 0);
  TEST_ASSERT_TRUE(caught & MiniGame::kCaughtBall);
}

static void round_ends_after_fifteen_seconds() {
  MiniGame g = quietGame();
  uint32_t now = kStart;
  run(g, now, kStart + MiniGame::kDurationMs);
  TEST_ASSERT_TRUE(g.finished(now));
  TEST_ASSERT_EQUAL_UINT32(0, g.remainingMs(now));
  const int score = g.score();
  const float x = g.playerX();
  g.update(now + 1000, 1);
  TEST_ASSERT_EQUAL(score, g.score());
  TEST_ASSERT_EQUAL_FLOAT(x, g.playerX());
}

static void same_seed_same_round() {
  MiniGame a, b;
  a.start(kStart, 7);
  b.start(kStart, 7);
  uint32_t ta = kStart, tb = kStart;
  run(a, ta, kStart + MiniGame::kDurationMs, 1);
  run(b, tb, kStart + MiniGame::kDurationMs, 1);
  TEST_ASSERT_EQUAL(a.score(), b.score());
}

static void tracking_the_items_scores_well() {
  // A player that always runs toward the lowest item should catch most of them.
  MiniGame g;
  g.start(kStart, 1234);
  uint32_t now = kStart;
  while (!g.finished(now)) {
    int target = -1;
    for (int i = 0; i < MiniGame::kMaxItems; ++i) {
      if (g.item(i).active && g.item(i).y < MiniGame::kCatchY &&
          (target < 0 || g.item(i).y > g.item(target).y)) {
        target = i;
      }
    }
    int dir = 0;
    if (target >= 0 && g.item(target).x > g.playerX() + 8) dir = 1;
    if (target >= 0 && g.item(target).x < g.playerX() - 8) dir = -1;
    now += 33;
    g.update(now, dir);
  }
  TEST_ASSERT_TRUE(g.score() >= 8);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(starts_empty_with_full_clock);
  RUN_TEST(player_moves_and_stays_on_the_field);
  RUN_TEST(ball_dropped_on_pookie_is_caught);
  RUN_TEST(ball_far_away_is_missed);
  RUN_TEST(golden_bone_is_worth_more);
  RUN_TEST(slow_frame_cannot_skip_the_catch_line);
  RUN_TEST(round_ends_after_fifteen_seconds);
  RUN_TEST(same_seed_same_round);
  RUN_TEST(tracking_the_items_scores_well);
  return UNITY_END();
}
