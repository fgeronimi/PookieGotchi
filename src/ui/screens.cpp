#include "ui/screens.h"

#include "assets/generated/assets.h"
#include "hal/hal.h"
#include "ui/icons.h"
#include "ui/sprite.h"
#include "ui/palette.h"
#include "ui/text.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

namespace ui::screens {
namespace {

using game::Gauge;
using text::Align;

constexpr int kW = hal::kScreenWidth;
constexpr int kH = hal::kScreenHeight;

const uint16_t kGaugeColors[game::kGaugeCount] = {color::kFood, color::kJoy, color::kEnergy, color::kGrooming};
const char* const kGaugeNames[game::kGaugeCount] = {"Faim", "Joie", "Énergie", "Toilettage"};
const char* const kMenuNames[control::kMenuItemCount] = {"Gamelle", "Jouer", "Brosser", "Dodo", "Statut"};

void gaugeIcon(lgfx::LovyanGFX& g, Gauge gauge, int cx, int cy, uint16_t c) {
  switch (gauge) {
    case Gauge::Food: icon::bowl(g, cx, cy, c); break;
    case Gauge::Joy: icon::heart(g, cx, cy - 1, 4, c); break;
    case Gauge::Energy: icon::bolt(g, cx, cy, c); break;
    case Gauge::Grooming: icon::comb(g, cx, cy, c); break;
  }
}

void menuIcon(lgfx::LovyanGFX& g, control::MenuItem item, int cx, int cy, uint16_t c, uint16_t bg) {
  switch (item) {
    case control::MenuItem::Feed: icon::bowl(g, cx, cy, c); break;
    case control::MenuItem::Play: icon::ball(g, cx, cy, 8, c); break;
    case control::MenuItem::Brush: icon::comb(g, cx, cy, c); break;
    case control::MenuItem::Nap: icon::moon(g, cx, cy, 8, c, bg); break;
    case control::MenuItem::Status: icon::info(g, cx, cy, c, bg); break;
  }
}

const char* mood(const game::Pet& pet) {
  if (pet.sulking()) return "Il boude un peu...";
  if (pet.affectionate()) return "Il t'adore !";
  return "Il t'aime bien";
}

}  // namespace

void statusBar(lgfx::LovyanGFX& g, const game::Pet& pet, int64_t now, uint32_t nowMs, bool clockSynced) {
  g.fillRect(0, 0, kW, layout::kBarHeight, color::kBar);

  bool anyAlert = false;
  const bool blinkOn = (nowMs / 400) % 2 == 0;
  for (uint8_t i = 0; i < game::kGaugeCount; ++i) {
    const Gauge gauge = Gauge(i);
    const int pct = pet.percent(gauge);
    const bool critical = pet.isAlerting(gauge);
    anyAlert |= critical;
    const int cx = 18 + i * 30;
    if (!critical || blinkOn) gaugeIcon(g, gauge, cx, 12, critical ? color::kAlert : kGaugeColors[i]);

    // Three pips: full / medium / critical at a glance.
    const int pips = pct >= 67 ? 3 : pct >= 34 ? 2 : pct > 0 ? 1 : 0;
    const uint16_t pipColor = critical ? color::kAlert : pct < 50 ? color::kWarn : kGaugeColors[i];
    for (int p = 0; p < 3; ++p) g.fillRect(cx - 9 + p * 7, 25, 5, 3, p < pips ? pipColor : color::kBarMuted);
  }

  if (anyAlert && blinkOn) icon::warning(g, 140, 15, color::kAlert);
  icon::wifi(g, 166, 13, clockSynced ? color::kText : color::kBarMuted, clockSynced);

  char hhmm[6] = "--:--";
  if (clockSynced) {
    const time_t t = time_t(now);
    tm local;
    localtime_r(&t, &local);
    snprintf(hhmm, sizeof(hhmm), "%02d:%02d", local.tm_hour, local.tm_min);
  }
  text::draw(g, hhmm, kW - 8, layout::kBarHeight / 2, color::kText, Align::Right);
}

void menu(lgfx::LovyanGFX& g, control::MenuItem selection) {
  const int top = kH - layout::kMenuHeight;
  const int slot = kW / control::kMenuItemCount;
  g.fillRect(0, top, kW, layout::kMenuHeight, color::kBar);

  for (uint8_t i = 0; i < control::kMenuItemCount; ++i) {
    const auto item = control::MenuItem(i);
    const bool selected = item == selection;
    const int cx = slot * i + slot / 2;
    const uint16_t bg = selected ? color::kHighlight : color::kBar;
    if (selected) g.fillRoundRect(cx - 20, top + 2, 40, layout::kMenuHeight - 4, 8, bg);
    menuIcon(g, item, cx, top + layout::kMenuHeight / 2, selected ? color::kInk : color::kBarMuted, bg);
  }

  const char* label = kMenuNames[uint8_t(selection)];
  const int labelW = text::width(g, label) + 20;
  const int cx = slot * uint8_t(selection) + slot / 2;
  const int lx = std::clamp(cx - labelW / 2, 4, kW - labelW - 4);
  g.fillRoundRect(lx, top - 26, labelW, 22, 11, color::kHighlight);
  text::draw(g, label, lx + labelW / 2, top - 15, color::kInk, Align::Center);
}

void status(lgfx::LovyanGFX& g, const game::Pet& pet, int64_t now) {
  g.fillRect(0, layout::kBarHeight, kW, kH - layout::kBarHeight, color::kPanel);
  text::draw(g, "Pookie", kW / 2, 56, color::kInk, Align::Center, 2);

  char age[32];
  const uint32_t days = pet.ageDays(now);
  if (days == 0) {
    snprintf(age, sizeof(age), "Arrivé aujourd'hui");
  } else {
    snprintf(age, sizeof(age), "%u jour%s avec toi", unsigned(days), days > 1 ? "s" : "");
  }
  text::draw(g, age, kW / 2, 84, color::kPanelEdge, Align::Center);
  text::draw(g, mood(pet), kW / 2, 104, color::kInk, Align::Center);

  for (uint8_t i = 0; i < game::kGaugeCount; ++i) {
    const Gauge gauge = Gauge(i);
    const int y = 134 + i * 26;
    gaugeIcon(g, gauge, 22, y, kGaugeColors[i]);
    text::draw(g, kGaugeNames[i], 38, y, color::kInk);
    const int pct = pet.percent(gauge);
    g.drawRoundRect(126, y - 6, 100, 12, 4, color::kPanelEdge);
    g.fillRoundRect(128, y - 4, 96 * pct / 100, 8, 3, pet.isAlerting(gauge) ? color::kAlert : kGaugeColors[i]);
  }

  const char* const names[game::kAccessoryCount] = {"Collier", "Ruban", "Panier"};
  for (uint8_t i = 0; i < game::kAccessoryCount; ++i) {
    const bool owned = pet.hasAccessory(game::Accessory(i));
    const int cx = 44 + i * 76;
    g.fillRoundRect(cx - 34, 238, 68, 28, 8, owned ? color::kHighlight : color::kPanel);
    g.drawRoundRect(cx - 34, 238, 68, 28, 8, color::kPanelEdge);
    text::draw(g, owned ? names[i] : "?", cx, 252, owned ? color::kInk : color::kPanelEdge, Align::Center);
  }
}

void miniGame(lgfx::LovyanGFX& g, const control::MiniGame& game, uint32_t nowMs) {
  using control::MiniGame;
  for (int i = 0; i < MiniGame::kMaxItems; ++i) {
    const control::Falling& it = game.item(i);
    if (!it.active) continue;
    const gfx::Image& img = it.golden ? assets::prop::kBone : assets::prop::kBall;
    drawImage(g, img, int(it.x) - img.width / 2, int(it.y) - img.height / 2);
  }

  const int top = layout::kBarHeight;
  const uint32_t left = game.remainingMs(nowMs);
  g.fillRect(0, top, kW, 6, color::kBarMuted);
  g.fillRect(0, top, int(int64_t(kW) * left / MiniGame::kDurationMs), 6, left < 4000 ? color::kAlert : color::kHighlight);

  char score[16];
  snprintf(score, sizeof(score), "%d", game.score());
  g.fillRoundRect(kW - 58, top + 12, 50, 26, 13, color::kBar);
  icon::ball(g, kW - 44, top + 25, 6, rgb(226, 86, 92));  // the colour of the ball sprite
  text::draw(g, score, kW - 16, top + 25, color::kText, Align::Right);
}

void confirmReset(lgfx::LovyanGFX& g, bool yesSelected) {
  g.fillRectAlpha(0, layout::kBarHeight, kW, kH - layout::kBarHeight, 150, TFT_BLACK);
  const int x = 20, y = 90, w = kW - 40, h = 120;
  g.fillRoundRect(x, y, w, h, 12, color::kPanel);
  g.drawRoundRect(x, y, w, h, 12, color::kPanelEdge);
  text::draw(g, "Remettre Pookie", kW / 2, y + 26, color::kInk, Align::Center);
  text::draw(g, "à zéro ?", kW / 2, y + 46, color::kInk, Align::Center);

  const char* labels[2] = {"Non", "Oui"};
  for (int i = 0; i < 2; ++i) {
    const bool selected = (i == 1) == yesSelected;
    const int cx = kW / 2 + (i == 0 ? -46 : 46);
    const uint16_t fill = selected ? (i == 1 ? color::kAlert : color::kHighlight) : color::kPanel;
    g.fillRoundRect(cx - 34, y + 74, 68, 30, 10, fill);
    g.drawRoundRect(cx - 34, y + 74, 68, 30, 10, color::kPanelEdge);
    text::draw(g, labels[i], cx, y + 89, selected && i == 1 ? color::kText : color::kInk, Align::Center);
  }
}

}  // namespace ui::screens
