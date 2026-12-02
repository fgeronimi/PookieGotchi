#pragma once

#include <cstdint>

// Every gameplay number lives here. Rates are per simulated minute.
namespace game::tuning {

constexpr int32_t kFull = 100000;
constexpr int32_t percent(int p) { return kFull / 100 * p; }

// Daytime: food empties in ~8 h, joy ~10 h, grooming ~2 days, energy ~16 h awake.
constexpr int32_t kFoodDecay = kFull / (8 * 60);
constexpr int32_t kJoyDecay = kFull / (10 * 60);
constexpr int32_t kGroomingDecay = kFull / (48 * 60);
constexpr int32_t kEnergyDecayAwake = kFull / (16 * 60);
// A full recharge takes a short night.
constexpr int32_t kEnergyGainAsleep = kFull / (7 * 60);
// At night everything but energy slows down by this factor.
constexpr int32_t kNightSlowdown = 4;

constexpr uint8_t kDefaultSleepHour = 22;
constexpr uint8_t kDefaultWakeHour = 7;
constexpr int64_t kNapMaxSeconds = 2 * 3600;

constexpr int64_t kCatchUpCapSeconds = 24 * 3600;
constexpr int64_t kReunionGapSeconds = 12 * 3600;

constexpr int32_t kAlertThreshold = percent(20);
constexpr int64_t kAlertRepeatSeconds = 3600;

constexpr uint8_t kRelationStart = 30;
constexpr uint8_t kRelationMax = 100;
constexpr int32_t kHealthyDayThreshold = percent(30);
constexpr uint8_t kRelationDailyGain = 3;
constexpr uint16_t kNeglectMinutes = 6 * 60;
constexpr uint8_t kRelationNeglectLoss = 5;
constexpr uint8_t kRelationOverfedLoss = 1;
constexpr uint8_t kSulkingBelow = 20;
constexpr uint8_t kAffectionateFrom = 70;
// Collar, bow, basket.
constexpr uint8_t kAccessoryThresholds[] = {40, 60, 80};

constexpr int32_t kNewbornFood = percent(80);
constexpr int32_t kNewbornJoy = percent(80);

constexpr int32_t kFeedGain = percent(35);
constexpr int32_t kOverfedFrom = percent(90);
constexpr int64_t kCaressCooldownSeconds = 10 * 60;
constexpr int32_t kCaressJoy = percent(5);
constexpr int32_t kTuftSize = percent(25);
constexpr int32_t kBrushJoy = percent(2);
constexpr int32_t kNapNotNeededFrom = percent(90);
constexpr int32_t kPlayMinEnergy = percent(15);
constexpr int32_t kPlayEnergyCost = percent(15);
constexpr int32_t kPlayBaseJoy = percent(10);
constexpr int32_t kPlayJoyPerPoint = percent(3);

}  // namespace game::tuning
