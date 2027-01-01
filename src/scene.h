// The camera while a cutscene runs. The player can take it, and the scene goes on

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

void UpdateScene();  // in each frame of one
void UpdateTaken(const ReeotScreenInput& input, float seconds);  // its controls, and moves it
bool IsSceneTaken();
void KeepInScene();  // as the pause menu entry has left it
void LetSceneGo();
uint32_t GetShownView();  // the one that the player has now

}  // namespace camera