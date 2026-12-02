// Minimal implementation: compiles and keeps the code honest for the target.
// Untested on hardware until M6 (no board yet).
#include "hal/hal.h"
#include "hal/esp32/pins.h"
#include "input/buttons.h"

#include <Arduino.h>
#include <Preferences.h>

#include <ctime>

namespace {

class Esp32Display : public lgfx::LGFX_Device {
 public:
  Esp32Display() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = pins::kTftSclk;
      cfg.pin_mosi = pins::kTftMosi;
      cfg.pin_miso = -1;
      cfg.pin_dc = pins::kTftDc;
      bus_.config(cfg);
      panel_.setBus(&bus_);
    }
    {
      auto cfg = panel_.config();
      cfg.pin_cs = pins::kTftCs;
      cfg.pin_rst = pins::kTftRst;
      cfg.pin_busy = -1;
      cfg.panel_width = hal::kScreenWidth;
      cfg.panel_height = hal::kScreenHeight;
      // The 1.69" ST7789 drives a 240x320 RAM window; offset to validate on the board.
      cfg.memory_width = 240;
      cfg.memory_height = 320;
      cfg.offset_y = 20;
      cfg.readable = false;
      cfg.invert = true;
      cfg.bus_shared = false;
      panel_.config(cfg);
    }
    {
      auto cfg = light_.config();
      cfg.pin_bl = pins::kTftBacklight;
      cfg.freq = 12000;
      cfg.pwm_channel = 1;
      light_.config(cfg);
      panel_.setLight(&light_);
    }
    setPanel(&panel_);
  }

 private:
  lgfx::Panel_ST7789 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;
};

Esp32Display gDisplay;
Preferences gPrefs;

constexpr char kSaveKey[] = "save";
// Anything before this means NTP never answered and the RTC still counts from 1970.
constexpr time_t kMinValidEpoch = 1700000000;

}  // namespace

namespace hal {

void begin() {
  pinMode(pins::kButtonLeft, INPUT_PULLUP);
  pinMode(pins::kButtonOk, INPUT_PULLUP);
  pinMode(pins::kButtonRight, INPUT_PULLUP);
  pinMode(pins::kButtonLove, INPUT_PULLUP);
  pinMode(pins::kBuzzer, OUTPUT);
  gPrefs.begin("pookie", false);
  gDisplay.init();
}

lgfx::LovyanGFX& display() { return gDisplay; }

void present(lgfx::LGFX_Sprite& frame) { frame.pushSprite(&gDisplay, 0, 0); }

void setBacklight(uint8_t level) { gDisplay.setBrightness(level); }
void setDebugText(const char*) {}

uint8_t buttons() {
  uint8_t mask = 0;
  if (digitalRead(pins::kButtonLeft) == LOW) mask |= input::maskOf(input::Button::Left);
  if (digitalRead(pins::kButtonOk) == LOW) mask |= input::maskOf(input::Button::Ok);
  if (digitalRead(pins::kButtonRight) == LOW) mask |= input::maskOf(input::Button::Right);
  if (digitalRead(pins::kButtonLove) == LOW) mask |= input::maskOf(input::Button::Love);
  return mask;
}

uint32_t monotonicMs() { return millis(); }
void sleepMs(uint32_t ms) { delay(ms); }

int64_t epochNow() { return time(nullptr); }
bool timeValid() { return time(nullptr) >= kMinValidEpoch; }

void tone(uint16_t hz, uint16_t durationMs) { ::tone(pins::kBuzzer, hz, durationMs); }

bool storageRead(void* data, size_t size) {
  return gPrefs.getBytesLength(kSaveKey) == size && gPrefs.getBytes(kSaveKey, data, size) == size;
}

bool storageWrite(const void* data, size_t size) { return gPrefs.putBytes(kSaveKey, data, size) == size; }

}  // namespace hal
