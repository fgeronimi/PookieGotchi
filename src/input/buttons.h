#pragma once

#include <cstdint>

namespace input {

enum class Button : uint8_t { Left, Ok, Right, Love };
constexpr uint8_t kButtonCount = 4;

constexpr uint8_t maskOf(Button b) { return static_cast<uint8_t>(1u << static_cast<uint8_t>(b)); }

// Turns the raw button mask sampled each frame into debounced states and edges.
class Buttons {
 public:
  static constexpr uint32_t kDebounceMs = 20;

  void update(uint8_t raw, uint32_t nowMs);

  bool isDown(Button b) const { return stable_ & maskOf(b); }
  bool wasPressed(Button b) const { return pressed_ & maskOf(b); }
  bool wasReleased(Button b) const { return released_ & maskOf(b); }
  uint32_t heldFor(Button b, uint32_t nowMs) const;

 private:
  uint8_t stable_ = 0;
  uint8_t pressed_ = 0;
  uint8_t released_ = 0;
  uint8_t lastRaw_ = 0;
  uint32_t rawChangedAt_ = 0;
  uint32_t downSince_[kButtonCount] = {};
};

}  // namespace input
