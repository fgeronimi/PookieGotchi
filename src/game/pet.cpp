#include "game/pet.h"

#include "game/tuning.h"

#include <algorithm>
#include <ctime>

namespace game {
namespace {

using namespace tuning;

constexpr int64_t kMinute = 60;

tm localTime(int64_t t) {
  time_t tt = time_t(t);
  tm local;
  localtime_r(&tt, &local);
  return local;
}

int32_t dayNumber(const tm& local) { return (local.tm_year + 1900) * 1000 + local.tm_yday; }

bool hourIsNight(int hour, uint8_t sleepHour, uint8_t wakeHour) {
  if (sleepHour > wakeHour) return hour >= sleepHour || hour < wakeHour;
  return hour >= sleepHour && hour < wakeHour;
}

int32_t clampGauge(int64_t v) { return int32_t(std::clamp<int64_t>(v, 0, kFull)); }

}  // namespace

Pet Pet::newborn(int64_t now) {
  State s;
  s.birth = now;
  s.lastTick = now;
  s.gauges[uint8_t(Gauge::Food)] = kNewbornFood;
  s.gauges[uint8_t(Gauge::Joy)] = kNewbornJoy;
  s.gauges[uint8_t(Gauge::Energy)] = kFull;
  s.gauges[uint8_t(Gauge::Grooming)] = kFull;
  s.relation = kRelationStart;
  s.sleepHour = kDefaultSleepHour;
  s.wakeHour = kDefaultWakeHour;
  s.currentDay = dayNumber(localTime(now));
  // Alerts may fire right away for a neglected newborn; never before birth.
  for (auto& a : s.lastAlert) a = now - kAlertRepeatSeconds;
  return Pet(s);
}

void Pet::advance(int64_t now) {
  if (now < s_.lastTick) {
    s_.lastTick = now;
    return;
  }
  const int64_t gap = now - s_.lastTick;
  if (gap >= kReunionGapSeconds) events_ |= event::kReunion;
  if (gap > kCatchUpCapSeconds) s_.lastTick = now - kCatchUpCapSeconds;

  while (now - s_.lastTick >= kMinute) {
    s_.lastTick += kMinute;
    stepMinute(s_.lastTick);
  }
}

void Pet::stepMinute(int64_t t) {
  const tm local = localTime(t);
  const bool night = hourIsNight(local.tm_hour, s_.sleepHour, s_.wakeHour);

  const int32_t day = dayNumber(local);
  if (day != s_.currentDay) {
    if (s_.dayHealthy) addRelation(kRelationDailyGain);
    s_.currentDay = day;
    s_.dayHealthy = true;
  }

  const int32_t slow = night ? kNightSlowdown : 1;
  gauge(Gauge::Food) = clampGauge(int64_t(level(Gauge::Food)) - kFoodDecay / slow);
  gauge(Gauge::Joy) = clampGauge(int64_t(level(Gauge::Joy)) - kJoyDecay / slow);
  gauge(Gauge::Grooming) = clampGauge(int64_t(level(Gauge::Grooming)) - kGroomingDecay / slow);

  const bool sleeping = night || s_.napping;
  const int32_t energyDelta = sleeping ? kEnergyGainAsleep : -kEnergyDecayAwake;
  gauge(Gauge::Energy) = clampGauge(int64_t(level(Gauge::Energy)) + energyDelta);

  if (s_.napping && (level(Gauge::Energy) >= kFull || t - s_.napStart >= kNapMaxSeconds)) {
    s_.napping = false;
    if (!night) events_ |= event::kWokeUp;
  }
  // Exhausted during the day: he dozes off on his own rather than sitting at zero.
  if (!night && !s_.napping && level(Gauge::Energy) == 0) {
    s_.napping = true;
    s_.napStart = t;
    events_ |= event::kFellAsleep;
  }

  const bool awake = !night && !s_.napping;
  for (uint8_t i = 0; i < kGaugeCount; ++i) {
    const int32_t v = s_.gauges[i];
    if (v <= kHealthyDayThreshold) s_.dayHealthy = false;

    if (v == 0) {
      if (++s_.minutesAtZero[i] >= kNeglectMinutes) {
        addRelation(-kRelationNeglectLoss);
        s_.minutesAtZero[i] = 0;
      }
    } else {
      s_.minutesAtZero[i] = 0;
    }

    if (awake && v < kAlertThreshold && t - s_.lastAlert[i] >= kAlertRepeatSeconds) {
      events_ |= event::alert(Gauge(i));
      s_.lastAlert[i] = t;
    }
  }
}

void Pet::addRelation(int delta) {
  s_.relation = uint8_t(std::clamp<int>(s_.relation + delta, 0, kRelationMax));
  for (uint8_t i = 0; i < kAccessoryCount; ++i) {
    const uint8_t bit = uint8_t(1u << i);
    if (!(s_.accessories & bit) && s_.relation >= kAccessoryThresholds[i]) {
      s_.accessories |= bit;
      events_ |= event::kAccessoryUnlocked;
    }
  }
}

Outcome Pet::feed(int64_t now) {
  if (asleep(now)) return Outcome::Asleep;
  const bool overfed = level(Gauge::Food) >= kOverfedFrom;
  gauge(Gauge::Food) = clampGauge(int64_t(level(Gauge::Food)) + kFeedGain);
  if (overfed) {
    addRelation(-kRelationOverfedLoss);
    return Outcome::Overfed;
  }
  return Outcome::Done;
}

Outcome Pet::caress(int64_t now) {
  if (asleep(now)) return Outcome::Asleep;
  if (now - s_.lastCaress < kCaressCooldownSeconds) return Outcome::Cooldown;
  s_.lastCaress = now;
  // Sulking: every other caress is refused. Deterministic on purpose, easy to test.
  if (sulking() && (s_.caressesWhileSulking++ % 2 == 0)) return Outcome::Ignored;
  gauge(Gauge::Joy) = clampGauge(int64_t(level(Gauge::Joy)) + kCaressJoy);
  return Outcome::Done;
}

Outcome Pet::brush(int64_t now) {
  if (asleep(now)) return Outcome::Asleep;
  if (tufts() == 0) return Outcome::Nothing;
  gauge(Gauge::Grooming) = clampGauge(int64_t(level(Gauge::Grooming)) + kTuftSize);
  gauge(Gauge::Joy) = clampGauge(int64_t(level(Gauge::Joy)) + kBrushJoy);
  return Outcome::Done;
}

Outcome Pet::toggleNap(int64_t now) {
  if (isNight(now)) return Outcome::Asleep;
  if (s_.napping) {
    s_.napping = false;
    return Outcome::Done;
  }
  if (level(Gauge::Energy) >= kNapNotNeededFrom) return Outcome::Nothing;
  s_.napping = true;
  s_.napStart = now;
  return Outcome::Done;
}

Outcome Pet::canPlay(int64_t now) const {
  if (asleep(now)) return Outcome::Asleep;
  if (level(Gauge::Energy) < kPlayMinEnergy) return Outcome::Tired;
  return Outcome::Done;
}

Outcome Pet::play(int64_t now, int score) {
  const Outcome allowed = canPlay(now);
  if (allowed != Outcome::Done) return allowed;
  const int64_t joy = int64_t(kPlayBaseJoy) + int64_t(std::max(0, score)) * kPlayJoyPerPoint;
  gauge(Gauge::Joy) = clampGauge(level(Gauge::Joy) + joy);
  gauge(Gauge::Energy) = clampGauge(int64_t(level(Gauge::Energy)) - kPlayEnergyCost);
  return Outcome::Done;
}

uint8_t Pet::percent(Gauge g) const { return uint8_t(int64_t(level(g)) * 100 / kFull); }

bool Pet::isAlerting(Gauge g) const { return level(g) < kAlertThreshold; }

bool Pet::weary() const {
  return isAlerting(Gauge::Food) || isAlerting(Gauge::Joy) || isAlerting(Gauge::Energy);
}

bool Pet::sulking() const { return s_.relation < kSulkingBelow; }

bool Pet::affectionate() const { return s_.relation >= kAffectionateFrom; }

bool Pet::isNight(int64_t now) const {
  return hourIsNight(localTime(now).tm_hour, s_.sleepHour, s_.wakeHour);
}

uint8_t Pet::tufts() const { return uint8_t((kFull - level(Gauge::Grooming)) / kTuftSize); }

uint32_t Pet::ageDays(int64_t now) const { return uint32_t(std::max<int64_t>(0, now - s_.birth) / 86400); }

uint32_t Pet::takeEvents() {
  const uint32_t e = events_;
  events_ = 0;
  return e;
}

}  // namespace game
