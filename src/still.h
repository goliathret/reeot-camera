// The game stands still, and goes on step by step with the buttons that the player chooses

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

bool UpdateStop();  // in each frame. True while the game is about to stop
void StopAfterMenu(bool asks);  // it closes first. Asks for a button at once, or not
bool IsStopWanted();

void OpenStill();
void UpdateStill();
void CloseStill();
bool IsStill();

}  // namespace camera
