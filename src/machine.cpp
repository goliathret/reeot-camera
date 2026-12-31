#include "machine.h"

namespace camera {
namespace {

using reeot::At;
using reeot::BigU16;
using reeot::BigU32;

uint32_t machines[2] = {};

// Both lists are a part of him. If not, he is of a level that has ended
bool IsAlive(uint32_t machine) {
  constexpr uint32_t kSize = 17564;
  return machine != 0 && At<BigU32>(machine, kStateCameras) - machine < kSize &&
         At<BigU32>(machine, kCameraList) - machine < kSize;
}

}  // namespace

uint32_t GetPlayer() {
  return At<BigU32>(0x883C2268);
}

uint32_t GetMachine() {
  const uint32_t machine = GetPlayer() < 2 ? machines[GetPlayer()] : 0;
  return IsAlive(machine) ? machine : 0;
}

void ForgetMachines() {
  machines[0] = machines[1] = 0;
}

bool IsIdle(uint32_t machine) {
  const uint32_t state = At<BigU32>(machine, 20);
  return state != 0 && At<BigU16>(state) == kIdle;
}

bool IsInputOn(uint32_t machine) {
  return reeot::engine::IsInputOn(At<BigU32>(machine, 1240));
}

REEOT_HOOK(NoteHero, reeot::function::eot_BaseHeroSM_PreEnterState, void, (uint32_t machine)) {
  uint32_t player = At<BigU32>(machine, 36);
  player = player == 2 ? GetPlayer() : player;
  if (At<uint8_t>(machine, 19) == 0 && player < 2) {
    machines[player] = machine;
  }
  original.Continue();
}

}  // namespace camera
