// POOKIE_EXPORT_SPRITES=assets: writes the placeholder art as template PNGs in the exact
// layout tools/sprites.py expects (assets/manifest.json), then quits. Needs no window.
#include "hal/desktop/export_sprites.h"

#include "placeholder/placeholder.h"
#include "ui/icons.h"
#include "ui/palette.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using placeholder::Layer;
using placeholder::Pose;

constexpr uint16_t kKey = 0xF81F;  // magenta, read as transparent by the converter
constexpr int kFrame = 120;

struct Frame {
  int breath = 0;
  int wag = 0;
  int headDip = 0;
  int stride = 0;
  bool tongue = false;
  bool eyesClosed = false;
};

struct Anim {
  const char* name;
  bool backTurned;
  bool sleeping;
  std::vector<Frame> frames;
};

// Same names and frame counts as assets/manifest.json.
const std::vector<Anim> kAnims = {
    {"idle", false, false, {{0, 2}, {1, 0}, {2, -2}, {1, 0, 0, 0, false, true}}},
    {"walk", false, false, {{0, -3, 0, -3}, {0, 3, 0, 0}, {0, -3, 0, 3}, {0, 3, 0, 0}}},
    {"eat", false, false, {{0, 1, 8}, {0, -1, 11}, {0, 1, 8}, {0, -1, 11}}},
    {"play", false, false, {{0, -6, 0, 0, true}, {0, 6, 0, 0, true}, {0, -6, 0, 0, true}, {0, 6, 0, 0, true}}},
    {"happy", false, false, {{0, -6, 0, 0, true}, {0, 0, 0, 0, true}, {0, 6, 0, 0, true}, {0, 0, 0, 0, true}}},
    {"sulk", true, false, {{0, 0}, {0, 2}}},
    {"sleep", false, true, {{0}, {3}}},
    {"brushed", false, false, {{0, -4, 0, 0, true, true}, {0, 0, 0, 0, true, true}, {0, 4, 0, 0, true, true}}},
    {"reunion", false, false, {{0, -6, 0, 0, true}, {0, 6, 0, 0, true}, {0, -6, 0, 0, true, true}}},
};

bool save(lgfx::LGFX_Sprite& s, const std::string& path) {
  size_t len = 0;
  void* png = s.createPng(&len, 0, 0, s.width(), s.height());
  FILE* f = png ? fopen(path.c_str(), "wb") : nullptr;
  if (f) {
    fwrite(png, 1, len, f);
    fclose(f);
    printf("  %s\n", path.c_str());
  }
  free(png);
  return f != nullptr;
}

lgfx::LGFX_Sprite canvas(int w, int h, uint16_t fill = kKey) {
  lgfx::LGFX_Sprite s;
  s.setColorDepth(16);
  s.createSprite(w, h);
  s.fillScreen(fill);
  return s;
}

bool exportAnim(const Anim& anim, Layer layer, const std::string& path) {
  auto sheet = canvas(kFrame * int(anim.frames.size()), kFrame);
  for (size_t i = 0; i < anim.frames.size(); ++i) {
    const Frame& f = anim.frames[i];
    Pose p;
    p.x = int(i) * kFrame + kFrame / 2;
    p.backTurned = anim.backTurned;
    p.sleeping = anim.sleeping;
    p.breath = f.breath;
    p.wag = f.wag;
    p.headDip = f.headDip;
    p.stride = f.stride;
    p.tongue = f.tongue;
    p.eyesClosed = f.eyesClosed;
    p.layer = layer;
    sheet.setClipRect(int(i) * kFrame, 0, kFrame, kFrame);
    placeholder::drawPookie(sheet, p);
  }
  sheet.clearClipRect();
  return save(sheet, path);
}

}  // namespace

bool exportPlaceholderSprites(const char* dir) {
  namespace fs = std::filesystem;
  const std::string root = dir;
  for (const char* sub : {"pookie", "props", "backgrounds"}) fs::create_directories(root + "/" + sub);
  bool ok = true;

  for (const Anim& anim : kAnims) {
    const std::string base = root + "/pookie/" + anim.name;
    ok &= exportAnim(anim, Layer::Body, base + ".png");
    // Seen from behind, the collar is hidden.
    if (!anim.backTurned) ok &= exportAnim(anim, Layer::Collar, base + ".collar.png");
    ok &= exportAnim(anim, Layer::Bow, base + ".bow.png");
  }

  auto bowl = canvas(24, 16);
  ui::icon::bowl(bowl, 12, 8, ui::rgb(90, 150, 220));
  ok &= save(bowl, root + "/props/bowl.png");

  auto ball = canvas(20, 20);
  ui::icon::ball(ball, 10, 10, 8, ui::rgb(70, 160, 230));
  ok &= save(ball, root + "/props/ball.png");

  auto bone = canvas(28, 14);
  ui::icon::bone(bone, 14, 7, ui::rgb(250, 200, 40));
  ok &= save(bone, root + "/props/bone.png");

  auto tuft = canvas(22, 14);
  placeholder::drawTuft(tuft, 11, 6);
  ok &= save(tuft, root + "/props/tuft.png");

  auto basket = canvas(104, 32);
  placeholder::drawBasket(basket, 52, 12);
  ok &= save(basket, root + "/props/basket.png");

  for (bool night : {false, true}) {
    auto bg = canvas(240, 248, 0);
    placeholder::drawRoom(bg, night, 0);
    ok &= save(bg, root + (night ? "/backgrounds/night.png" : "/backgrounds/day.png"));
  }
  return ok;
}
