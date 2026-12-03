#include "hal/desktop/gallery.h"

#include "assets/generated/assets.h"
#include "hal/hal.h"
#include "ui/palette.h"
#include "ui/sprite.h"

namespace gallery {
namespace {

// Long enough to read the label; rounded up to whole loops so each cut lands on frame 0.
constexpr uint32_t kMinPhaseMs = 1500;
// Paws line inside a frame, as in ui/scene.cpp (see assets/README.md).
constexpr int kAnchorY = 116;

bool gActive = false;
uint32_t gStartMs = 0;

const assets::Animation& anim(uint8_t i) { return assets::animation(assets::Anim(i)); }

uint32_t loopMs(const assets::Animation& a) { return uint32_t(a.frames) * 1000 / a.fps; }

uint32_t phaseMs(const assets::Animation& a) {
  const uint32_t loop = loopMs(a);
  return (kMinPhaseMs + loop - 1) / loop * loop;
}

}  // namespace

void toggle(uint32_t nowMs) {
  gActive = !gActive;
  gStartMs = nowMs;
}

bool active() { return gActive; }

void draw(lgfx::LGFX_Sprite& frame, uint32_t nowMs) {
  if (!gActive) return;

  uint32_t total = 0;
  for (uint8_t i = 0; i < assets::kAnimCount; ++i) total += 2 * phaseMs(anim(i));
  uint32_t t = (nowMs - gStartMs) % total;
  uint8_t index = 0;
  while (t >= 2 * phaseMs(anim(index))) t -= 2 * phaseMs(anim(index++));

  const assets::Animation& a = anim(index);
  const bool accessories = t >= phaseMs(a);
  const int f = int(t % loopMs(a) * a.fps / 1000);

  frame.fillRect(0, 0, hal::kScreenWidth, ui::layout::kBarHeight, TFT_BLACK);
  ui::drawImage(frame, assets::background::kDay, 0, ui::layout::kBarHeight);
  const int left = (hal::kScreenWidth - assets::kFrameWidth) / 2;
  const int top = ui::layout::kFloorY - kAnchorY;
  for (uint8_t layer = 0; layer < assets::kLayerCount; ++layer) {
    if (layer > 0 && !accessories) continue;
    if (const gfx::Image* images = a.layers[layer]) ui::drawImage(frame, images[f], left, top);
  }

  frame.setFont(&fonts::Font2);
  frame.setTextSize(1);
  frame.setTextColor(TFT_WHITE);
  frame.setCursor(6, 8);
  frame.printf("%d/%d %s  %d/%d", index + 1, assets::kAnimCount, assets::kAnimNames[index], f + 1, a.frames);
  if (accessories) {
    frame.setTextColor(TFT_YELLOW);
    frame.setCursor(160, 8);
    frame.print("+ access.");
  }
}

}  // namespace gallery
