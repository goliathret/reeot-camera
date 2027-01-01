#include "attacks.h"

#include "choice.h"
#include "game_camera.h"
#include "machine.h"
#include "view.h"

namespace camera {

using reeot::At;
using reeot::BigU32;

namespace {

constexpr uint32_t kSlam = 13;  // from a jump, in the list of the hero
constexpr uint32_t kAirFight = 17;

uint32_t replaced_step = ~0u;

// A camera of a fight is not one of these, and the ones of bosses have other priorities
bool IsAttackCamera(uint32_t machine, uint32_t entry) {
  constexpr uint32_t kWebGrab = 9;
  constexpr uint32_t kAttack = 13;
  constexpr uint32_t kMove = 14;
  const uint32_t priority = At<BigU32>(entry);
  return At<BigU32>(entry, 4) == 0 &&
         (priority == kWebGrab || priority == kAttack || priority == kMove ||
          At<BigU32>(entry, 8) == At<BigU32>(GetEntry(machine, kSlam), 8) ||
          At<BigU32>(entry, 8) == At<BigU32>(GetEntry(machine, kAirFight), 8));
}

bool IsOfPlayer(uint32_t manager) {
  return manager == At<BigU32>(0x883EBD74 + GetPlayer() * 204);
}

}  // namespace

uint32_t ReplaceAttackCamera(uint32_t manager, uint32_t entry) {
  const uint32_t machine = GetMachine();
  if (choice.view == kNormal || machine == 0 || !IsOfPlayer(manager) ||
      !IsAttackCamera(machine, entry)) {
    return entry;
  }
  replaced_step = now.step;
  return GetEntry(machine, kNormalCamera);
}

// The attack would take the normal camera away after it has added its own
REEOT_HOOK(RemoveCamera, 0x880BE150, void, (uint32_t manager, uint32_t entry)) {
  const uint32_t machine = GetMachine();
  const bool is_kept = replaced_step == now.step && machine != 0 && IsOfPlayer(manager) &&
                       entry == GetEntry(machine, kNormalCamera);
  if (!is_kept) {
    original.Continue();
  }
}

}  // namespace camera
