#pragma once

#include <LovyanGFX.hpp>

// Procedural drawings used only to export template PNGs into assets/ (desktop only,
// excluded from the device build). Delete once the real art has replaced every file.
namespace placeholder {

enum class Layer : uint8_t { Body, Collar, Bow };

struct Pose {
  int x = 60;          // body center
  int floorY = 116;    // row the paws stand on
  bool backTurned = false;
  bool sleeping = false;
  bool tongue = false;
  bool eyesClosed = false;
  int breath = 0;
  int wag = 0;
  int headDip = 0;
  int stride = 0;      // walking: legs apart
  Layer layer = Layer::Body;
};

void drawPookie(lgfx::LovyanGFX& g, const Pose& pose);
// Draws the room with its top-left at (0, top); the floor starts 198 px below `top + 32`.
void drawRoom(lgfx::LovyanGFX& g, bool night, int top);
void drawBasket(lgfx::LovyanGFX& g, int cx, int floorY);
void drawTuft(lgfx::LovyanGFX& g, int cx, int cy);

}  // namespace placeholder
