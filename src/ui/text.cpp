#include "ui/text.h"

namespace ui::text {
namespace {

enum class Accent : uint8_t { None, Acute, Grave, Circumflex, Diaeresis, Cedilla };

struct Glyph {
  uint16_t base;
  Accent accent;
};

// Font2 metrics, in unscaled pixels from the top of the 16 px cell.
constexpr int kLineHeight = 16;
constexpr int kLowerTop = 5;
constexpr int kUpperTop = 3;
constexpr int kBaseline = 12;

uint32_t nextCodepoint(const char*& s) {
  const auto c = uint8_t(*s++);
  if (c < 0x80) return c;
  int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> extra);
  while (extra-- && (uint8_t(*s) & 0xC0) == 0x80) cp = (cp << 6) | (uint8_t(*s++) & 0x3F);
  return cp;
}

Glyph decompose(uint32_t cp) {
  switch (cp) {
    case 0xE9: return {'e', Accent::Acute};
    case 0xE8: return {'e', Accent::Grave};
    case 0xEA: return {'e', Accent::Circumflex};
    case 0xEB: return {'e', Accent::Diaeresis};
    case 0xE0: return {'a', Accent::Grave};
    case 0xE2: return {'a', Accent::Circumflex};
    case 0xE7: return {'c', Accent::Cedilla};
    case 0xF4: return {'o', Accent::Circumflex};
    case 0xF9: return {'u', Accent::Grave};
    case 0xFB: return {'u', Accent::Circumflex};
    case 0xEE: case 0xEF: return {'i', Accent::None};  // the dot already sits where the accent would
    case 0xC9: return {'E', Accent::Acute};
    case 0xC8: return {'E', Accent::Grave};
    case 0xC0: return {'A', Accent::Grave};
    case 0xC7: return {'C', Accent::Cedilla};
    case 0x2019: return {'\'', Accent::None};
    default: return {uint16_t(cp < 0x80 ? cp : '?'), Accent::None};
  }
}

int glyphWidth(lgfx::LovyanGFX& g, uint16_t base) {
  const char s[2] = {char(base), 0};
  return g.textWidth(s);
}

void drawAccent(lgfx::LovyanGFX& g, Accent accent, bool upper, int x, int top, int w, int size, uint16_t color) {
  const int cx = (w / size - 1) / 2;
  const int ay = upper ? kUpperTop - 3 : kLowerTop - 4;
  auto px = [&](int dx, int dy) { g.fillRect(x + (cx + dx) * size, top + dy * size, size, size, color); };
  switch (accent) {
    case Accent::Acute:
      px(1, ay), px(0, ay + 1), px(-1, ay + 2);
      break;
    case Accent::Grave:
      px(-1, ay), px(0, ay + 1), px(1, ay + 2);
      break;
    case Accent::Circumflex:
      px(0, ay), px(-1, ay + 1), px(1, ay + 1), px(-2, ay + 2), px(2, ay + 2);
      break;
    case Accent::Diaeresis:
      px(-2, ay + 2), px(2, ay + 2);
      break;
    case Accent::Cedilla:
      px(0, kBaseline + 1), px(0, kBaseline + 2), px(-1, kBaseline + 3);
      break;
    case Accent::None:
      break;
  }
}

void prepare(lgfx::LovyanGFX& g, int size) {
  g.setFont(&fonts::Font2);
  g.setTextSize(size);
  g.setTextDatum(lgfx::top_left);
}

}  // namespace

int height(int size) { return kLineHeight * size; }

int width(lgfx::LovyanGFX& g, const char* utf8, int size) {
  prepare(g, size);
  int w = 0;
  for (const char* s = utf8; *s;) w += glyphWidth(g, decompose(nextCodepoint(s)).base);
  return w;
}

void draw(lgfx::LovyanGFX& g, const char* utf8, int x, int y, uint16_t color, Align align, int size) {
  const int total = width(g, utf8, size);
  if (align == Align::Center) x -= total / 2;
  if (align == Align::Right) x -= total;
  const int top = y - height(size) / 2;

  prepare(g, size);
  g.setTextColor(color);
  for (const char* s = utf8; *s;) {
    const Glyph glyph = decompose(nextCodepoint(s));
    const int w = glyphWidth(g, glyph.base);
    g.drawChar(glyph.base, x, top);
    const bool upper = glyph.base >= 'A' && glyph.base <= 'Z';
    drawAccent(g, glyph.accent, upper, x, top, w, size, color);
    x += w;
  }
}

}  // namespace ui::text
