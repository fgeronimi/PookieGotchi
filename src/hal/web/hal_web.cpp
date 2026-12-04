// Browser build (Emscripten): the page (web/index.html) owns the canvas, the buttons and
// the audio context; this file only hands it pixels, notes and the save slot.
#include "hal/hal.h"
#include "input/buttons.h"

#include <emscripten.h>
#include <emscripten/html5.h>

#include <cstdint>

namespace {

uint8_t gButtons = 0;
uint8_t gBacklight = 255;
uint8_t gRgba[hal::kScreenWidth * hal::kScreenHeight * 4];

// clang-format off
EM_JS(void, js_present, (const uint8_t* rgba, int w, int h), {
  const pixels = new Uint8ClampedArray(HEAPU8.buffer, rgba, w * h * 4);
  Module.pookieScreen.putImageData(new ImageData(pixels, w, h), 0, 0);
});

// Notes chain like the desktop's queue; a backlog over half a second is dropped, so a
// spammed button doesn't leave a tail of beeps.
EM_JS(void, js_tone, (int hz, int ms), {
  const audio = Module.pookieAudio;
  if (!audio || audio.state !== "running") return;
  const now = audio.currentTime;
  let start = Math.max(now, Module.pookieToneEnd || 0);
  if (start - now > 0.5) start = now;
  const end = start + ms / 1000;
  const osc = audio.createOscillator();
  const gain = audio.createGain();
  osc.type = "square";
  osc.frequency.value = hz;
  gain.gain.setValueAtTime(0, start);
  gain.gain.linearRampToValueAtTime(0.04, start + 0.005);
  gain.gain.setValueAtTime(0.04, Math.max(start + 0.005, end - 0.005));
  gain.gain.linearRampToValueAtTime(0, end);
  osc.connect(gain).connect(audio.destination);
  osc.start(start);
  osc.stop(end);
  Module.pookieToneEnd = end;
});

EM_JS(int, js_storage_read, (uint8_t* data, int size), {
  const hex = localStorage.getItem("pookie-save");
  if (!hex || hex.length !== size * 2) return 0;
  for (let i = 0; i < size; ++i) HEAPU8[data + i] = parseInt(hex.substr(i * 2, 2), 16);
  return 1;
});

EM_JS(int, js_storage_write, (const uint8_t* data, int size), {
  let hex = "";
  for (let i = 0; i < size; ++i) hex += HEAPU8[data + i].toString(16).padStart(2, "0");
  try {
    localStorage.setItem("pookie-save", hex);
    return 1;
  } catch (e) {
    return 0;
  }
});
// clang-format on

}  // namespace

// Called by the page: index is input::Button (Left, Ok, Right, Love).
extern "C" EMSCRIPTEN_KEEPALIVE void pookie_set_button(int index, int down) {
  if (index < 0 || index >= input::kButtonCount) return;
  const uint8_t bit = input::maskOf(input::Button(index));
  gButtons = down ? (gButtons | bit) : (gButtons & ~bit);
}

namespace hal {

void begin() {}

void present(lgfx::LGFX_Sprite& frame) {
  // The sprite stores RGB565 big-endian; the backlight is a plain dimming, as on the device.
  const auto* src = static_cast<const uint8_t*>(frame.getBuffer());
  const int light = gBacklight;
  for (int i = 0; i < kScreenWidth * kScreenHeight; ++i) {
    const uint16_t v = uint16_t(src[2 * i] << 8 | src[2 * i + 1]);
    const int r = (v >> 11) * 255 / 31, g = ((v >> 5) & 63) * 255 / 63, b = (v & 31) * 255 / 31;
    gRgba[4 * i] = uint8_t(r * light / 255);
    gRgba[4 * i + 1] = uint8_t(g * light / 255);
    gRgba[4 * i + 2] = uint8_t(b * light / 255);
    gRgba[4 * i + 3] = 255;
  }
  js_present(gRgba, kScreenWidth, kScreenHeight);
}

void setBacklight(uint8_t level) { gBacklight = level; }
void setDebugText(const char*) {}

uint8_t buttons() { return gButtons; }

uint32_t monotonicMs() { return uint32_t(emscripten_get_now()); }
// The browser schedules the frames (main.cpp): never block its thread.
void sleepMs(uint32_t) {}

int64_t epochNow() { return int64_t(emscripten_date_now() / 1000); }
bool timeValid() { return true; }

void tone(uint16_t hz, uint16_t durationMs) {
  if (hz) js_tone(hz, durationMs);
}

bool storageRead(void* data, size_t size) { return js_storage_read(static_cast<uint8_t*>(data), int(size)); }
bool storageWrite(const void* data, size_t size) {
  return js_storage_write(static_cast<const uint8_t*>(data), int(size));
}

}  // namespace hal
