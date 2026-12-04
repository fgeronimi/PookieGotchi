#pragma once

#include "control/minigame.h"
#include "game/pet.h"
#include "input/buttons.h"

#include <cstdint>

// Turns button presses into game actions and screen changes. Pure C++: the UI reads
// this state to draw, the app turns cues into sounds. Nothing here touches hardware.
namespace control {

enum class Screen : uint8_t { Main, Menu, Status, ConfirmReset, MiniGame };

enum class MenuItem : uint8_t { Feed, Play, Brush, Nap, Status };
constexpr uint8_t kMenuItemCount = 5;

// What Pookie is busy doing, for the scene to animate.
enum class Activity : uint8_t { None, Eating, Playing, Brushing, Petted, Barking, Ignoring, Reunion, Yawning };

// One-shot sound/feedback cues, bit flags.
namespace cue {
constexpr uint32_t kClick = 1u << 0;
constexpr uint32_t kHappy = 1u << 1;
constexpr uint32_t kRefused = 1u << 2;
constexpr uint32_t kAlert = 1u << 3;
constexpr uint32_t kReunion = 1u << 4;
constexpr uint32_t kUnlock = 1u << 5;
constexpr uint32_t kEat = 1u << 6;
constexpr uint32_t kBrush = 1u << 7;
constexpr uint32_t kPlay = 1u << 8;
constexpr uint32_t kNap = 1u << 9;
constexpr uint32_t kReset = 1u << 10;
constexpr uint32_t kCatch = 1u << 11;
constexpr uint32_t kGoldenCatch = 1u << 12;
}  // namespace cue

namespace timing {
constexpr uint32_t kDimAfterMs = 60 * 1000;
constexpr uint32_t kMenuTimeoutMs = 10 * 1000;
constexpr uint32_t kResetHoldMs = 5 * 1000;
constexpr uint32_t kToastMs = 2500;
constexpr uint32_t kActivityMs = 2000;
}  // namespace timing

namespace backlight {
constexpr uint8_t kFull = 255;
constexpr uint8_t kDim = 51;  // 20 %
constexpr uint8_t kOff = 0;
}  // namespace backlight

class Controller {
 public:
  // Advances the pet, applies this frame's input and reacts to game events.
  void update(const input::Buttons& buttons, uint32_t nowMs, int64_t now, game::Pet& pet);

  Screen screen() const { return screen_; }
  MenuItem selection() const { return selection_; }
  bool confirmYes() const { return confirmYes_; }
  // -1 left, 0 still, +1 right: the player steering Pookie on the main screen.
  int walkDirection() const { return walkDirection_; }
  Activity activity(uint32_t nowMs) const { return nowMs < activityUntil_ ? activity_ : Activity::None; }
  uint32_t activityStartedAt() const { return activityStart_; }
  // Last press time, so an affectionate Pookie can come over when called.
  uint32_t lastInputMs() const { return lastInputMs_; }
  const char* toast(uint32_t nowMs) const { return nowMs < toastUntil_ ? toast_ : nullptr; }
  uint8_t backlight(uint32_t nowMs, bool night) const;
  const MiniGame& miniGame() const { return miniGame_; }

  uint32_t takeCues();
  // True once after any change worth persisting.
  bool takeDirty();

 private:
  void handleMain(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet);
  void handleMenu(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet);
  void handleConfirm(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet);
  void handleMiniGame(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet);
  void runMenuItem(uint32_t nowMs, int64_t now, game::Pet& pet);
  void react(uint32_t events, uint32_t nowMs);
  bool okReleased(const input::Buttons& b);
  void say(const char* text, uint32_t nowMs);
  void startActivity(Activity a, uint32_t nowMs);

  Screen screen_ = Screen::Main;
  MenuItem selection_ = MenuItem::Feed;
  bool confirmYes_ = false;
  int walkDirection_ = 0;
  Activity activity_ = Activity::None;
  uint32_t activityStart_ = 0;
  uint32_t activityUntil_ = 0;
  const char* toast_ = nullptr;
  uint32_t toastUntil_ = 0;
  uint32_t lastInputMs_ = 0;
  uint32_t menuOpenedAt_ = 0;
  bool screenWasOff_ = false;
  bool swallowOkRelease_ = false;
  bool comboFired_ = false;
  uint32_t lastWakeMs_ = 0;
  bool sleepKnown_ = false;
  bool wasAsleep_ = false;
  uint32_t cues_ = 0;
  bool dirty_ = false;
  MiniGame miniGame_;
  char scoreToast_[32] = {};
};

}  // namespace control
