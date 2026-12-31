#pragma once

#include <reeot/reeot.hpp>

namespace camera::settings {

// While you play
extern const reeot::Setting idle_close_up;
extern const reeot::Setting idle_delay;
extern const reeot::Setting close_distance;
extern const reeot::Setting far_distance;
extern const reeot::Setting first_person_angle;
extern const reeot::Setting lock_turns;

// In the pause menu entry
extern const reeot::Setting turn_speed;
extern const reeot::Setting smoothness;
extern const reeot::Setting invert_y;
extern const reeot::Setting free_walls;
extern const reeot::Setting repeat;
extern const reeot::Setting show_data;

}  // namespace camera::settings
