#include "control/controller.h"

#include <cstdio>

namespace control {
namespace {

using game::Outcome;
using input::Button;

constexpr const char* kAsleep = "Chut, il dort";

bool anyPressed(const input::Buttons& b) {
  return b.wasPressed(Button::Left) || b.wasPressed(Button::Ok) || b.wasPressed(Button::Right) ||
         b.wasPressed(Button::Love);
}

bool anyDown(const input::Buttons& b) {
  return b.isDown(Button::Left) || b.isDown(Button::Ok) || b.isDown(Button::Right) || b.isDown(Button::Love);
}

MenuItem step(MenuItem item, int delta) {
  return MenuItem((uint8_t(item) + kMenuItemCount + delta) % kMenuItemCount);
}

}  // namespace

void Controller::update(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet) {
  pet.advance(now);
  const bool night = pet.isNight(now);
  walkDirection_ = 0;

  react(pet.takeEvents(), nowMs);

  // Falling asleep or waking up, whatever the cause (night, nap, exhaustion): he yawns.
  // Not at boot: he was already in that state.
  const bool asleep = pet.asleep(now);
  if (sleepKnown_ && asleep != wasAsleep_) startActivity(Activity::Yawning, nowMs);
  sleepKnown_ = true;
  wasAsleep_ = asleep;

  if (anyPressed(b)) {
    // A press on a dark screen only lights it up; acting blind would be confusing.
    if (backlight(nowMs, night) == backlight::kOff) screenWasOff_ = true;
    lastInputMs_ = nowMs;
    lastWakeMs_ = nowMs;
  }
  if (screenWasOff_) {
    if (!anyDown(b)) screenWasOff_ = false;
    return;
  }

  if (!b.isDown(Button::Ok) && !b.isDown(Button::Left)) comboFired_ = false;
  if (!comboFired_ && screen_ != Screen::ConfirmReset && screen_ != Screen::MiniGame && b.heldFor(Button::Ok, nowMs) >= timing::kResetHoldMs &&
      b.heldFor(Button::Left, nowMs) >= timing::kResetHoldMs) {
    comboFired_ = true;
    swallowOkRelease_ = true;
    screen_ = Screen::ConfirmReset;
    confirmYes_ = false;
    cues_ |= cue::kClick;
    return;
  }

  switch (screen_) {
    case Screen::Main:
      handleMain(b, nowMs, now, pet);
      break;
    case Screen::Menu:
      handleMenu(b, nowMs, now, pet);
      break;
    case Screen::Status:
      if (okReleased(b) || b.wasPressed(Button::Left) || b.wasPressed(Button::Right) || b.wasPressed(Button::Love)) {
        screen_ = Screen::Main;
        cues_ |= cue::kClick;
      }
      break;
    case Screen::ConfirmReset:
      handleConfirm(b, nowMs, now, pet);
      break;
    case Screen::MiniGame:
      handleMiniGame(b, nowMs, now, pet);
      break;
  }
}

void Controller::handleMiniGame(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet) {
  // Love quits without reward or cost: a way out if he was picked by mistake.
  if (b.wasPressed(Button::Love)) {
    screen_ = Screen::Main;
    cues_ |= cue::kClick;
    return;
  }

  int direction = 0;
  if (b.isDown(Button::Left) && !b.isDown(Button::Right)) direction = -1;
  if (b.isDown(Button::Right) && !b.isDown(Button::Left)) direction = 1;
  const uint32_t caught = miniGame_.update(nowMs, direction);
  if (caught & MiniGame::kCaughtBall) cues_ |= cue::kCatch;
  if (caught & MiniGame::kCaughtBone) cues_ |= cue::kGoldenCatch;
  if (!miniGame_.finished(nowMs)) return;

  screen_ = Screen::Main;
  dirty_ = true;
  if (pet.play(now, miniGame_.score()) == Outcome::Done) {
    startActivity(Activity::Playing, nowMs);
    cues_ |= cue::kPlay;
    snprintf(scoreToast_, sizeof(scoreToast_), "Score : %d !", miniGame_.score());
    say(scoreToast_, nowMs);
  } else {
    say(kAsleep, nowMs);
  }
}

void Controller::handleMain(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet) {
  if (!pet.asleep(now)) {
    if (b.isDown(Button::Left) && !b.isDown(Button::Right)) walkDirection_ = -1;
    if (b.isDown(Button::Right) && !b.isDown(Button::Left)) walkDirection_ = 1;
  }

  if (b.wasPressed(Button::Love)) {
    switch (pet.caress(now)) {
      case Outcome::Done:
        dirty_ = true;
        [[fallthrough]];
      case Outcome::Cooldown:
        startActivity(Activity::Petted, nowMs);
        cues_ |= cue::kHappy;
        break;
      case Outcome::Ignored:
        dirty_ = true;
        startActivity(Activity::Ignoring, nowMs);
        cues_ |= cue::kRefused;
        say("Il boude...", nowMs);
        break;
      default:
        say(kAsleep, nowMs);
        break;
    }
  }

  if (okReleased(b)) {
    screen_ = Screen::Menu;
    menuOpenedAt_ = nowMs;
    cues_ |= cue::kClick;
  }
}

void Controller::handleMenu(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet) {
  if (b.wasPressed(Button::Left) || b.wasPressed(Button::Right)) {
    selection_ = step(selection_, b.wasPressed(Button::Left) ? -1 : 1);
    menuOpenedAt_ = nowMs;
    cues_ |= cue::kClick;
  }
  if (b.wasPressed(Button::Love) || nowMs - menuOpenedAt_ >= timing::kMenuTimeoutMs) {
    screen_ = Screen::Main;
    return;
  }
  if (okReleased(b)) runMenuItem(nowMs, now, pet);
}

void Controller::runMenuItem(uint32_t nowMs, int64_t now, game::Pet& pet) {
  screen_ = Screen::Main;
  dirty_ = true;

  switch (selection_) {
    case MenuItem::Feed:
      switch (pet.feed(now)) {
        case Outcome::Done:
          startActivity(Activity::Eating, nowMs);
          cues_ |= cue::kEat;
          say("Miam !", nowMs);
          break;
        case Outcome::Overfed:
          startActivity(Activity::Eating, nowMs);
          cues_ |= cue::kEat;
          say("Il a trop mangé...", nowMs);
          break;
        default:
          cues_ |= cue::kRefused;
          say(kAsleep, nowMs);
          break;
      }
      break;

    case MenuItem::Play:
      switch (pet.canPlay(now)) {
        case Outcome::Done:
          // Joy and energy are settled when the round ends, from its score.
          screen_ = Screen::MiniGame;
          dirty_ = false;
          miniGame_.start(nowMs, uint32_t(now) ^ (nowMs * 2654435761u));
          cues_ |= cue::kClick;
          break;
        case Outcome::Tired:
          cues_ |= cue::kRefused;
          say("Trop fatigué", nowMs);
          break;
        default:
          cues_ |= cue::kRefused;
          say(kAsleep, nowMs);
          break;
      }
      break;

    case MenuItem::Brush:
      switch (pet.brush(now)) {
        case Outcome::Done:
          startActivity(Activity::Brushing, nowMs);
          cues_ |= cue::kBrush;
          say("Tout doux", nowMs);
          break;
        case Outcome::Nothing:
          say("Déjà tout beau", nowMs);
          break;
        default:
          cues_ |= cue::kRefused;
          say(kAsleep, nowMs);
          break;
      }
      break;

    case MenuItem::Nap: {
      const bool wasNapping = pet.napping();
      switch (pet.toggleNap(now)) {
        case Outcome::Done:
          cues_ |= cue::kNap;
          say(wasNapping ? "Debout !" : "Bonne sieste", nowMs);
          break;
        case Outcome::Nothing:
          say("Pas fatigué", nowMs);
          break;
        default:
          say("C'est la nuit", nowMs);
          break;
      }
      break;
    }

    case MenuItem::Status:
      screen_ = Screen::Status;
      cues_ |= cue::kClick;
      break;
  }
}

void Controller::handleConfirm(const input::Buttons& b, uint32_t nowMs, int64_t now, game::Pet& pet) {
  if (b.wasPressed(Button::Left) || b.wasPressed(Button::Right)) {
    confirmYes_ = !confirmYes_;
    cues_ |= cue::kClick;
  }
  if (b.wasPressed(Button::Love)) {
    screen_ = Screen::Main;
    return;
  }
  if (!okReleased(b)) return;

  screen_ = Screen::Main;
  if (confirmYes_) {
    pet = game::Pet::newborn(now);
    dirty_ = true;
    cues_ |= cue::kReset;
    say("Nouveau Pookie !", nowMs);
  }
}

void Controller::react(uint32_t events, uint32_t nowMs) {
  if (!events) return;
  dirty_ = true;

  bool alert = false;
  for (uint8_t i = 0; i < game::kGaugeCount; ++i) alert |= (events & game::event::alert(game::Gauge(i))) != 0;
  if (alert) {
    cues_ |= cue::kAlert;
    startActivity(Activity::Barking, nowMs);
    lastWakeMs_ = nowMs;
  }
  if (events & game::event::kReunion) {
    cues_ |= cue::kReunion;
    startActivity(Activity::Reunion, nowMs);
    say("Tu m'as manqué !", nowMs);
    lastWakeMs_ = nowMs;
  }
  if (events & game::event::kAccessoryUnlocked) {
    cues_ |= cue::kUnlock;
    say("Nouvel accessoire !", nowMs);
    lastWakeMs_ = nowMs;
  }
}

bool Controller::okReleased(const input::Buttons& b) {
  if (!b.wasReleased(Button::Ok)) return false;
  if (swallowOkRelease_) {
    swallowOkRelease_ = false;
    return false;
  }
  return true;
}

void Controller::say(const char* text, uint32_t nowMs) {
  toast_ = text;
  toastUntil_ = nowMs + timing::kToastMs;
}

void Controller::startActivity(Activity a, uint32_t nowMs) {
  activity_ = a;
  activityStart_ = nowMs;
  activityUntil_ = nowMs + timing::kActivityMs;
}

uint8_t Controller::backlight(uint32_t nowMs, bool night) const {
  if (nowMs - lastWakeMs_ < timing::kDimAfterMs) return backlight::kFull;
  return night ? backlight::kOff : backlight::kDim;
}

uint32_t Controller::takeCues() {
  const uint32_t c = cues_;
  cues_ = 0;
  return c;
}

bool Controller::takeDirty() {
  const bool d = dirty_;
  dirty_ = false;
  return d;
}

}  // namespace control
