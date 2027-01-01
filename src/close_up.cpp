#include "close_up.h"

#include "attacks.h"
#include "choice.h"
#include "lock.h"
#include "machine.h"
#include "settings.h"

namespace camera {

using reeot::At;
using reeot::BigU32;

bool HasCloseUp() {
  return (choice.view == kNormal || choice.view == kTwoPositions) && !lock.is_on;
}

bool HasIdleCloseUp() {
  return choice.view == kNormal && settings::idle_close_up.IsOn() && !lock.is_on;
}

namespace {

constexpr uint32_t kCloseUpPriority = 3;

float still = 0.0f;  // so long he stands still
bool is_held_back = false;  // the player chose the regular position in the close-up of another mod
Vector last_forward;

BigU32& GetIdleCamera(uint32_t machine) {
  return At<BigU32>(At<BigU32>(machine, kStateCameras) + kIdle * 4);
}

bool IsCloseUp(uint32_t entry) {
  return At<BigU32>(entry) == kCloseUpPriority && At<BigU32>(entry, 4) == 0;
}

}  // namespace

void EndIdleCloseUp() {
  constexpr reeot::Function<void(uint32_t, uint32_t)> kAddCamera{0x880BDFF0};
  constexpr reeot::Function<void(uint32_t, uint32_t)> kRemoveCamera{0x880BE150};
  const uint32_t machine = GetMachine();
  if (machine == 0 || HasIdleCloseUp() || !IsIdle(machine)) {
    return;
  }
  const uint32_t manager = At<BigU32>(0x883EBD74 + GetPlayer() * 204);
  if (GetIdleCamera(machine) == kStandingStill) {
    kAddCamera(manager, GetEntry(machine, kNormalCamera));
    GetIdleCamera(machine) = kNormalCamera;
  }
  kRemoveCamera(manager, GetEntry(machine, kStandingStill));
}

bool IsZoomedIn(uint32_t manager, const Rows& rows, float seconds) {
  constexpr uint32_t kFight = 14436;
  constexpr float kLookingAround = 0.2f;  // radians in a second
  const uint32_t machine = GetMachine();
  const float delay = settings::idle_delay.GetFloat();
  const Vector forward = rows.forward;
  const bool is_looking = GetLength(forward - last_forward) > kLookingAround * seconds;
  last_forward = forward;
  if (machine == 0 || !IsIdle(machine) || At<BigU32>(machine, kFight) != 0 ||
      (is_looking && still <= delay)) {
    still = 0.0f;
  } else {
    still += seconds;
  }
  // Other mods have a close-up too, such as Web Hang
  const bool is_other = At<BigU32>(manager, manager::kPriority) == kCloseUpPriority &&
                        At<BigU32>(manager, manager::kLayer) == 0;
  is_held_back = is_held_back && is_other;
  return still > delay || (is_other && !is_held_back);
}

void SetZoomedIn(bool is_on) {
  still = is_on ? settings::idle_delay.GetFloat() + 0.01f : 0.0f;
  is_held_back = !is_on;
}

REEOT_HOOK(EnterIdle, reeot::function::eot_BaseHeroSM_EnterIdle, void, (uint32_t machine)) {
  original.Continue();
  if (!HasIdleCloseUp()) {
    GetIdleCamera(machine) = kNormalCamera;
  }
}

// The game, when he stands still
REEOT_HOOK(AddCameraLater, 0x881EB118, void, (uint32_t manager, uint32_t entry)) {
  if (HasIdleCloseUp() || !IsCloseUp(entry)) {
    original.Continue();
  }
}

// Other mods, such as Web Hang, and the attacks
REEOT_HOOK(AddCamera, 0x880BDFF0, void, (uint32_t manager, uint32_t entry)) {
  if (HasCloseUp() || !IsCloseUp(entry)) {
    original(manager, ReplaceAttackCamera(manager, entry));
  }
}

}  // namespace camera
