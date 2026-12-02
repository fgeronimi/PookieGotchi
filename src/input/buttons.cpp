#include "input/buttons.h"

namespace input {

void Buttons::update(uint8_t raw, uint32_t nowMs) {
  pressed_ = 0;
  released_ = 0;

  if (raw != lastRaw_) {
    lastRaw_ = raw;
    rawChangedAt_ = nowMs;
    return;
  }
  if (raw == stable_ || nowMs - rawChangedAt_ < kDebounceMs) return;

  pressed_ = raw & ~stable_;
  released_ = stable_ & ~raw;
  for (uint8_t i = 0; i < kButtonCount; ++i) {
    if (pressed_ & (1u << i)) downSince_[i] = nowMs;
  }
  stable_ = raw;
}

uint32_t Buttons::heldFor(Button b, uint32_t nowMs) const {
  if (!isDown(b)) return 0;
  return nowMs - downSince_[static_cast<uint8_t>(b)];
}

}  // namespace input
