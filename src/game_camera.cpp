#include "game_camera.h"

#include "machine.h"

namespace camera {

using reeot::At;
using reeot::BigU32;

namespace {

constexpr uint32_t kScene = 21;
constexpr uint32_t kSceneLayer = 2;

bool IsHeroCamera(uint32_t machine, uint32_t camera) {
  // Standing still, jump, normal, swing, zip, zip leap, crawl, slow walk, web shot
  // The attacks: grab in the air, web grab, web kick, web strike, slam from a jump, the last enemy
  // in three ways, air fight, rush
  constexpr uint32_t kHeroCameras[] = {4, 5, 6,  7,  8,  9,  11, 19, 20,
                                       1, 2, 3, 10, 13, 14, 15, 16, 17, 18};
  for (const uint32_t entry : kHeroCameras) {
    if (camera == At<BigU32>(GetEntry(machine, entry), 8)) {
      return true;
    }
  }
  return false;
}

}  // namespace

uint32_t GetEntry(uint32_t machine, uint32_t camera) {
  return At<BigU32>(machine, kCameraList) + camera * 36;
}

bool IsInPlay(uint32_t manager, bool was_in_play) {
  constexpr uint32_t kFight = 5;
  constexpr uint32_t kMove = 14;  // a camera that only one attack has
  const uint32_t machine = GetMachine();
  if (machine == 0) {
    return false;
  }
  const uint32_t priority = At<BigU32>(manager, manager::kPriority);
  const uint32_t layer = At<BigU32>(manager, manager::kLayer);
  const bool is_in_play =
      layer == 0
          ? priority == kFight || priority == kMove ||
                IsHeroCamera(machine, At<BigU32>(manager, manager::kActive))
          // The camera of a scene stays after it until he moves
          : IsInScene(manager) && IsIdle(machine) && IsInputOn(machine);
  return is_in_play &&
         (was_in_play || At<BigU32>(manager, manager::kTransition) == manager::kNoTransition);
}

bool IsInScene(uint32_t manager) {
  return At<BigU32>(manager, manager::kLayer) == kSceneLayer &&
         At<BigU32>(manager, manager::kPriority) == kScene;
}

void SetHolder(uint32_t manager, const Rows& rows) {
  constexpr reeot::Function<void(uint32_t, uint32_t, const reeot::BigVector*,
                                 const reeot::BigVector*, const reeot::BigVector*)>
      kSetPlace{reeot::function::eot_GLAPIGameObj_SetPos};
  kSetPlace(At<BigU32>(manager, manager::kHolder), 0, &rows.up, &rows.forward, &rows.place);
}

}  // namespace camera
