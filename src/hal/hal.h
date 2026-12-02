#pragma once

#include <LovyanGFX.hpp>

#include <cstddef>
#include <cstdint>

// One implementation per environment: hal/desktop (SDL2) or hal/esp32.
namespace hal {

constexpr int kScreenWidth = 240;
constexpr int kScreenHeight = 280;

void begin();

lgfx::LovyanGFX& display();
// Sends a full frame. Desktop also applies backlight, debug overlay and capture here.
void present(lgfx::LGFX_Sprite& frame);
void setBacklight(uint8_t level);
// Extra line for the desktop debug overlay; ignored on the device.
void setDebugText(const char* text);

// Bit i set = input::Button(i) is physically pressed.
uint8_t buttons();

// Real elapsed time, for animations. Never accelerated.
uint32_t monotonicMs();
void sleepMs(uint32_t ms);

// Wall clock for game rules. The desktop debug keys accelerate and shift it.
int64_t epochNow();
bool timeValid();

void tone(uint16_t hz, uint16_t durationMs);

bool storageRead(void* data, size_t size);
bool storageWrite(const void* data, size_t size);

}  // namespace hal
