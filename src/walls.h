// Walls for a camera, which is a ball so that the picture never shows the inside of one

#pragma once

#include <reeot/reeot.hpp>

namespace camera::walls {

constexpr float kBallRadius = 0.22f;

float GetFreeWay(const reeot::Vector& from, const reeot::Vector& direction, float length,
                 reeot::engine::Object hero, float radius = kBallRadius);

// Where it gets to, along the walls that are in its way
reeot::Vector Slide(const reeot::Vector& from, const reeot::Vector& way,
                    reeot::engine::Object hero);

}  // namespace camera::walls
