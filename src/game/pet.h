#pragma once

#include <cstdint>

// Pookie's state and rules. Pure C++: time is always passed in as epoch seconds,
// local time comes from the process TZ (set once at startup).
namespace game {

enum class Gauge : uint8_t { Food, Joy, Energy, Grooming };
constexpr uint8_t kGaugeCount = 4;

enum class Accessory : uint8_t { Collar, Bow, Basket };
constexpr uint8_t kAccessoryCount = 3;

enum class Outcome : uint8_t {
  Done,
  Asleep,    // he is sleeping, nothing happens
  Cooldown,  // caressed too recently
  Overfed,   // ate anyway, relation took a small hit
  Tired,     // not enough energy to play
  Nothing,   // nothing to do (no tufts, not sleepy)
  Ignored,   // sulking, turned his back
};

// One-shot notifications for the UI, cleared by Pet::takeEvents().
namespace event {
constexpr uint32_t alert(Gauge g) { return 1u << static_cast<uint8_t>(g); }
constexpr uint32_t kReunion = 1u << 4;
constexpr uint32_t kAccessoryUnlocked = 1u << 5;
constexpr uint32_t kFellAsleep = 1u << 6;
constexpr uint32_t kWokeUp = 1u << 7;
}  // namespace event

// Everything persisted. Any change here = new save version + migration (game/save.cpp).
struct State {
  int64_t birth = 0;
  int64_t lastTick = 0;
  int32_t gauges[kGaugeCount] = {};
  uint8_t relation = 0;
  uint8_t accessories = 0;  // bit per Accessory, never lost once unlocked
  uint8_t sleepHour = 0;
  uint8_t wakeHour = 0;
  bool napping = false;
  int64_t napStart = 0;
  int64_t lastCaress = 0;
  uint8_t caressesWhileSulking = 0;
  int64_t lastAlert[kGaugeCount] = {};
  uint16_t minutesAtZero[kGaugeCount] = {};
  int32_t currentDay = 0;
  bool dayHealthy = true;
};

class Pet {
 public:
  static Pet newborn(int64_t now);
  static Pet fromState(const State& s) { return Pet(s); }
  const State& state() const { return s_; }

  // Simulates every whole minute up to `now`. Gaps over 24 h are capped; a clock
  // going backwards is accepted as the new reference without simulating anything.
  void advance(int64_t now);

  Outcome feed(int64_t now);
  Outcome caress(int64_t now);
  Outcome brush(int64_t now);
  Outcome toggleNap(int64_t now);
  Outcome canPlay(int64_t now) const;
  Outcome play(int64_t now, int score);

  int32_t level(Gauge g) const { return s_.gauges[static_cast<uint8_t>(g)]; }
  uint8_t percent(Gauge g) const;
  bool isAlerting(Gauge g) const;
  // Hungry, bored or exhausted: shows on Pookie himself. Grooming already shows as tufts.
  bool weary() const;
  uint8_t relation() const { return s_.relation; }
  bool sulking() const;
  bool affectionate() const;
  bool isNight(int64_t now) const;
  bool asleep(int64_t now) const { return s_.napping || isNight(now); }
  bool napping() const { return s_.napping; }
  uint8_t tufts() const;
  uint32_t ageDays(int64_t now) const;
  bool hasAccessory(Accessory a) const { return s_.accessories & (1u << static_cast<uint8_t>(a)); }

  uint32_t takeEvents();

 private:
  explicit Pet(const State& s) : s_(s) {}
  void stepMinute(int64_t t);
  void addRelation(int delta);
  int32_t& gauge(Gauge g) { return s_.gauges[static_cast<uint8_t>(g)]; }

  State s_;
  uint32_t events_ = 0;
};

}  // namespace game
