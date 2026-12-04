#include "hal/hal.h"
#include "hal/desktop/gallery.h"
#include "hal/desktop/keys.h"
#include "input/buttons.h"

#include <lgfx/v1/platforms/sdl/Panel_sdl.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

namespace {

constexpr char kSavePath[] = "save.bin";
constexpr char kCaptureDir[] = "screenshots";
constexpr int kAudioRate = 44100;
constexpr int kSpeeds[] = {1, 60, 3600};

class DesktopDisplay : public lgfx::LGFX_Device {
 public:
  DesktopDisplay() {
    auto cfg = panel_.config();
    cfg.memory_width = cfg.panel_width = hal::kScreenWidth;
    cfg.memory_height = cfg.panel_height = hal::kScreenHeight;
    panel_.config(cfg);
    panel_.setScaling(2, 2);
    panel_.setWindowTitle("PookieGotchi");
    setPanel(&panel_);
  }

 protected:
  bool init_impl(bool, bool use_clear) override { return LGFX_Device::init_impl(false, use_clear); }

 private:
  lgfx::Panel_sdl panel_;
};

DesktopDisplay gDisplay;
SDL_AudioDeviceID gAudio = 0;
uint8_t gBacklight = 255;
bool gOverlay = false;
std::string gDebugText;

// Game clock = real clock, sped up and shifted by the debug keys.
struct DebugClock {
  int64_t realAnchorMs = 0;
  int64_t gameAnchorMs = 0;
  int speedIndex = 0;

  static int64_t realNowMs() {
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return int64_t(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
  }
  int speed() const { return kSpeeds[speedIndex]; }
  int64_t nowMs() const { return gameAnchorMs + (realNowMs() - realAnchorMs) * speed(); }
  void rebase() {
    int64_t game = nowMs();
    realAnchorMs = realNowMs();
    gameAnchorMs = game;
  }
  void cycleSpeed() {
    rebase();
    speedIndex = (speedIndex + 1) % int(sizeof(kSpeeds) / sizeof(kSpeeds[0]));
  }
  void jump(int64_t seconds) { gameAnchorMs += seconds * 1000; }
  // Forward only: game time never goes backwards, like on the device.
  void jumpToNextHour(int hour) {
    time_t now = time_t(nowMs() / 1000);
    tm local;
    localtime_r(&now, &local);
    local.tm_hour = hour;
    local.tm_min = 0;
    local.tm_sec = 0;
    time_t target = mktime(&local);
    if (target <= now) target += 24 * 3600;
    jump(int64_t(target - now));
  }
} gClock;

struct KeyEdges {
  bool previous[keys::kPinCount] = {};
  bool pressed(uint8_t pin) {
    bool down = !lgfx::gpio_in(pin);
    bool edge = down && !previous[pin];
    previous[pin] = down;
    return edge;
  }
} gKeys;

void writePng(lgfx::LGFX_Sprite& frame, const char* path) {
  size_t len = 0;
  // Width/height of 0 make createPng bail out instead of meaning "whole sprite".
  void* png = frame.createPng(&len, 0, 0, frame.width(), frame.height());
  FILE* f = png ? fopen(path, "wb") : nullptr;
  if (f) {
    fwrite(png, 1, len, f);
    fclose(f);
    printf("capture: %s\n", path);
  } else {
    fprintf(stderr, "capture impossible: %s\n", path);
  }
  free(png);
}

void captureFrame(lgfx::LGFX_Sprite& frame) {
  std::filesystem::create_directories(kCaptureDir);
  time_t now = time(nullptr);
  char path[64];
  strftime(path, sizeof(path), "screenshots/pookie-%Y%m%d-%H%M%S.png", localtime(&now));
  writePng(frame, path);
}

// POOKIE_INPUT="O R R O": scripted presses, one token every kScriptStepFrames.
// L R O V = Left Right Ok Love, '.' = wait, '#' = Ok+Left held through the whole step
// (chain ~20 of them for the reset gesture). Lets screenshots reach any screen.
constexpr int kScriptStepFrames = 10;
int gFrameCount = 0;

const std::string& inputScript() {
  static const std::string script = [] {
    std::string s;
    if (const char* raw = getenv("POOKIE_INPUT")) {
      for (const char* c = raw; *c; ++c) {
        if (*c != ' ') s += *c;
      }
    }
    return s;
  }();
  return script;
}

int scriptEndFrame() { return int(inputScript().size()) * kScriptStepFrames; }

uint8_t scriptedButtons() {
  const std::string& script = inputScript();
  const int step = gFrameCount / kScriptStepFrames;
  if (step >= int(script.size())) return 0;
  if (script[step] == '#') return input::maskOf(input::Button::Ok) | input::maskOf(input::Button::Left);
  if (gFrameCount % kScriptStepFrames >= kScriptStepFrames / 2) return 0;
  switch (script[step]) {
    case 'L': return input::maskOf(input::Button::Left);
    case 'R': return input::maskOf(input::Button::Right);
    case 'O': return input::maskOf(input::Button::Ok);
    case 'V': return input::maskOf(input::Button::Love);
    default: return 0;
  }
}

// POOKIE_SNAPSHOT=out.png: run the input script, render a few frames, save one, quit.
void snapshotIfRequested(lgfx::LGFX_Sprite& frame) {
  static const char* path = getenv("POOKIE_SNAPSHOT");
  if (!path || gFrameCount < scriptEndFrame() + 30) return;
  writePng(frame, path);
  exit(0);
}

// POOKIE_RECORD=dir: save the first POOKIE_FRAMES frames (default 90, 3 s) as
// dir/0001.png... while the input script plays, then quit. Feeds the README's captures.
void recordIfRequested(lgfx::LGFX_Sprite& frame) {
  static const char* dir = getenv("POOKIE_RECORD");
  static const int count = getenv("POOKIE_FRAMES") ? atoi(getenv("POOKIE_FRAMES")) : 90;
  if (!dir) return;
  const int index = gFrameCount;
  std::filesystem::create_directories(dir);
  char path[512];
  snprintf(path, sizeof(path), "%s/%04d.png", dir, index);
  writePng(frame, path);
  if (index >= count) exit(0);
}

void drawOverlay(lgfx::LGFX_Sprite& frame) {
  static uint32_t lastMs = 0;
  static float fps = 0;
  uint32_t now = lgfx::millis();
  if (lastMs) fps = fps * 0.9f + (1000.0f / float(std::max<uint32_t>(1, now - lastMs))) * 0.1f;
  lastMs = now;

  time_t game = time_t(gClock.nowMs() / 1000);
  char when[32];
  strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", localtime(&game));

  frame.fillRectAlpha(0, hal::kScreenHeight - 42, hal::kScreenWidth, 42, 180, TFT_BLACK);
  frame.setFont(&fonts::Font0);
  frame.setTextSize(1);
  frame.setTextColor(TFT_GREEN);
  frame.setCursor(4, hal::kScreenHeight - 38);
  frame.printf("x%d  %s", gClock.speed(), when);
  frame.setCursor(4, hal::kScreenHeight - 26);
  frame.printf("%.0f fps  backlight %d", fps, gBacklight);
  frame.setCursor(4, hal::kScreenHeight - 14);
  frame.print(gDebugText.c_str());
}

void handleDebugKeys(lgfx::LGFX_Sprite& frame) {
  if (gKeys.pressed(keys::kSpeed)) gClock.cycleSpeed();
  if (gKeys.pressed(keys::kJump13h)) gClock.jump(13 * 3600);
  if (gKeys.pressed(keys::kJump3d)) gClock.jump(3 * 24 * 3600);
  if (gKeys.pressed(keys::kDay)) gClock.jumpToNextHour(12);
  if (gKeys.pressed(keys::kNight)) gClock.jumpToNextHour(23);
  if (gKeys.pressed(keys::kOverlay)) gOverlay = !gOverlay;
  if (gKeys.pressed(keys::kGallery)) gallery::toggle(lgfx::millis());
  if (gKeys.pressed(keys::kCapture)) captureFrame(frame);
}

}  // namespace

namespace hal {

void begin() {
  gClock.realAnchorMs = gClock.gameAnchorMs = DebugClock::realNowMs();
  if (const char* hour = getenv("POOKIE_START_HOUR")) gClock.jumpToNextHour(atoi(hour));
  if (getenv("POOKIE_GALLERY")) gallery::toggle(lgfx::millis());
  gDisplay.init();

  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SDL_AudioSpec want{};
  want.freq = kAudioRate;
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = 512;
  gAudio = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
  if (gAudio) SDL_PauseAudioDevice(gAudio, 0);
}

void present(lgfx::LGFX_Sprite& frame) {
  // Capture before the overlay and dimming so screenshots show what the device shows.
  gallery::draw(frame, lgfx::millis());
  handleDebugKeys(frame);
  ++gFrameCount;
  snapshotIfRequested(frame);
  recordIfRequested(frame);
  if (gBacklight < 255) frame.fillRectAlpha(0, 0, kScreenWidth, kScreenHeight, 255 - gBacklight, TFT_BLACK);
  if (gOverlay) drawOverlay(frame);
  frame.pushSprite(&gDisplay, 0, 0);
}

void setBacklight(uint8_t level) { gBacklight = level; }
void setDebugText(const char* text) { gDebugText = text; }

uint8_t buttons() {
  if (gallery::active()) return 0;
  uint8_t mask = 0;
  if (!lgfx::gpio_in(keys::kLeft)) mask |= input::maskOf(input::Button::Left);
  if (!lgfx::gpio_in(keys::kOk)) mask |= input::maskOf(input::Button::Ok);
  if (!lgfx::gpio_in(keys::kRight)) mask |= input::maskOf(input::Button::Right);
  if (!lgfx::gpio_in(keys::kLove)) mask |= input::maskOf(input::Button::Love);
  return mask | scriptedButtons();
}

uint32_t monotonicMs() { return lgfx::millis(); }
void sleepMs(uint32_t ms) { lgfx::delay(ms); }

int64_t epochNow() { return gClock.nowMs() / 1000; }
bool timeValid() { return true; }

void tone(uint16_t hz, uint16_t durationMs) {
  if (!gAudio || hz == 0) return;
  // Drop the backlog rather than letting sounds pile up behind a spammed button.
  if (SDL_GetQueuedAudioSize(gAudio) > kAudioRate * sizeof(int16_t) / 2) SDL_ClearQueuedAudio(gAudio);

  const int count = kAudioRate * durationMs / 1000;
  const int fade = std::min(count / 4, kAudioRate / 200);
  std::vector<int16_t> samples(count);
  for (int i = 0; i < count; ++i) {
    float phase = std::fmod(float(i) * hz / kAudioRate, 1.0f);
    float envelope = 1.0f;
    if (i < fade) envelope = float(i) / fade;
    if (i > count - fade) envelope = float(count - i) / fade;
    samples[i] = int16_t((phase < 0.5f ? 2500 : -2500) * envelope);
  }
  SDL_QueueAudio(gAudio, samples.data(), uint32_t(samples.size() * sizeof(int16_t)));
}

bool storageRead(void* data, size_t size) {
  FILE* f = fopen(kSavePath, "rb");
  if (!f) return false;
  bool ok = fread(data, 1, size, f) == size;
  fclose(f);
  return ok;
}

bool storageWrite(const void* data, size_t size) {
  FILE* f = fopen(kSavePath, "wb");
  if (!f) return false;
  bool ok = fwrite(data, 1, size, f) == size;
  fclose(f);
  return ok;
}

}  // namespace hal
