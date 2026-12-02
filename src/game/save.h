#pragma once

#include "game/pet.h"

#include <cstddef>
#include <cstdint>

// Explicit little-endian byte layout: struct padding differs between the 64-bit
// desktop and the 32-bit ESP32, so State is never written as raw memory.
namespace game::save {

constexpr uint16_t kVersion = 1;
constexpr size_t kSize = 128;  // fixed slot, room for future fields

enum class LoadResult : uint8_t { Ok, Corrupt, UnknownVersion };

void encode(const State& s, uint8_t (&out)[kSize]);
LoadResult decode(const uint8_t (&in)[kSize], State& out);

}  // namespace game::save
