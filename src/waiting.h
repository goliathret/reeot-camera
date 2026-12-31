// After the pause menu entry the picture stays until the game goes on

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

void Wait(const reeot::picture::View& view);
void ShowWaitingView();
void StopWaiting();
bool IsWaiting();
const reeot::picture::View& GetWaitingView();
void UpdateWaiting(bool is_in_play, float seconds);

}  // namespace camera