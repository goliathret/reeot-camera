// The arm that holds the camera behind him

#pragma once

#include "choice.h"
#include "game_camera.h"

namespace camera {

// What the game's camera looks at: so far beside the middle of him
struct Aim {
  Vector middle;
  float side = 0.0f;
  float above = 0.0f;
};
Aim GetAim(const Rows& rows, reeot::engine::Object hero);

// Walls make it shorter at once, and then it grows softly
class Arm {
 public:
  Vector Place(const Aim& aim, const Position& position, const reeot::picture::View& view,
               reeot::engine::Object hero, bool is_new, float seconds);

  float GetReach() const { return reach_; }
  bool IsAtWall() const { return is_at_wall_; }

 private:
  float shift_ = 0.0f;
  float reach_ = 0.0f;
  bool is_at_wall_ = false;
};

}  // namespace camera