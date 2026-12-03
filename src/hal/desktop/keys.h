#pragma once

#include <cstdint>

// Panel_sdl turns mapped keys into emulated GPIO levels (low while held).
// These pins are emulator-only; the device pinout lives in hal/esp32/pins.h.
namespace keys {

constexpr uint8_t kLeft = 100;
constexpr uint8_t kOk = 101;
constexpr uint8_t kRight = 102;
constexpr uint8_t kLove = 103;

constexpr uint8_t kSpeed = 110;
constexpr uint8_t kJump13h = 111;
constexpr uint8_t kJump3d = 112;
constexpr uint8_t kDay = 113;
constexpr uint8_t kNight = 114;
constexpr uint8_t kCapture = 115;
constexpr uint8_t kOverlay = 116;
constexpr uint8_t kGallery = 117;

constexpr uint8_t kPinCount = 128;

void registerMappings();

}  // namespace keys
