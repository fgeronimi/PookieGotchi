#pragma once

#include <cstdint>

// Fixed by the PotGotchi case wiring.
namespace pins {

constexpr int8_t kTftCs = 1;
constexpr int8_t kTftDc = 2;
constexpr int8_t kTftRst = 3;
constexpr int8_t kTftMosi = 4;
constexpr int8_t kTftSclk = 5;
constexpr int8_t kTftBacklight = 0;

constexpr uint8_t kButtonLeft = 18;
constexpr uint8_t kButtonOk = 19;
constexpr uint8_t kButtonRight = 9;  // strapping pin: must not be held at reset
constexpr uint8_t kButtonLove = 10;

constexpr uint8_t kBuzzer = 7;

}  // namespace pins
