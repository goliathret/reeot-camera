// What happens when he stands still: the close-up of the game, or the second of two positions

#pragma once

#include "game_camera.h"

namespace camera {

bool HasCloseUp();
bool HasIdleCloseUp();

// One that shows already, or waits, when it is not wanted any more
void EndIdleCloseUp();

// Whether the nearer of the two positions counts now
bool IsZoomedIn(uint32_t manager, const Rows& rows, float seconds);
void SetZoomedIn(bool is_on);

}  // namespace camera
