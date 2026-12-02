#pragma once

#include <LovyanGFX.hpp>

#include <cstdint>

namespace ui {

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return lgfx::color565(r, g, b); }

namespace color {
constexpr uint16_t kBar = rgb(30, 30, 40);
constexpr uint16_t kBarMuted = rgb(90, 90, 110);
constexpr uint16_t kText = rgb(245, 245, 245);
constexpr uint16_t kInk = rgb(40, 25, 20);
constexpr uint16_t kAlert = rgb(240, 60, 60);
constexpr uint16_t kWarn = rgb(245, 200, 60);
constexpr uint16_t kHighlight = rgb(255, 210, 120);
constexpr uint16_t kPanel = rgb(250, 244, 232);
constexpr uint16_t kPanelEdge = rgb(200, 170, 130);

constexpr uint16_t kFood = rgb(240, 160, 60);
constexpr uint16_t kJoy = rgb(240, 90, 130);
constexpr uint16_t kEnergy = rgb(250, 210, 60);
constexpr uint16_t kGrooming = rgb(120, 170, 240);

constexpr uint16_t kFur = rgb(240, 150, 60);
constexpr uint16_t kFurLight = rgb(255, 200, 120);
constexpr uint16_t kFurDark = rgb(200, 110, 40);
}  // namespace color

namespace layout {
constexpr int kBarHeight = 32;
constexpr int kFloorY = 230;
constexpr int kMenuHeight = 28;
}  // namespace layout

}  // namespace ui
