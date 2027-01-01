#pragma once

#include <reeot/reeot.hpp>

namespace camera::controls {

// While you play
extern const reeot::Control view;
extern const reeot::Control normal;
extern const reeot::Control hold;
extern const reeot::Control stop;

// While the game stands still, and in the pause menu entry
extern const reeot::Control press;
extern const reeot::Control step;

// In the pause menu entry
extern const reeot::Control animations;
extern const reeot::Control free;
extern const reeot::Control lock;
extern const reeot::Control raise;
extern const reeot::Control lower;
extern const reeot::Control reset;
extern const reeot::Control hide;
extern const reeot::Control data;

// The arrows choose a view, or an animation while their list is open
extern const reeot::Control previous;
extern const reeot::Control next;
extern const reeot::Control previous_group;
extern const reeot::Control next_group;

// In the list of animations
extern const reeot::Control play;
extern const reeot::Control back;
extern const reeot::Control forward;
extern const reeot::Control slow;
extern const reeot::Control own_pose;

// A held button counts again and again
class Repeater {
 public:
  explicit constexpr Repeater(const reeot::Control& control) : control_(control) {}

  bool Update(float seconds);

 private:
  const reeot::Control& control_;
  bool is_on_ = false;  // not for one that was held before
  float wait_ = 0.0f;
};

}  // namespace camera::controls
