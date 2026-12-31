// The state machine of the hero. An address of one only counts for the level that he is in

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

uint32_t GetPlayer();   // 0 is the Spider-Man of 2099, 1 the Amazing one
uint32_t GetMachine();  // 0 without a hero in play
void ForgetMachines();

bool IsIdle(uint32_t machine);
bool IsInputOn(uint32_t machine);

// Which camera each of his states has, and the list of his cameras
constexpr uint32_t kStateCameras = 2344;
constexpr uint32_t kCameraList = 2348;
constexpr uint32_t kIdle = 4;  // a state

}  // namespace camera
