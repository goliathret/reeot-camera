// The cameras that single attacks have. They zoom out and turn to the side or down

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

// In a view of the player his normal camera stays on. @return That one in place of an attack's
uint32_t ReplaceAttackCamera(uint32_t manager, uint32_t entry);

}  // namespace camera
