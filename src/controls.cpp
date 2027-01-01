#include "controls.h"

namespace camera::controls {

const reeot::Control view("view");
const reeot::Control normal("normal");
const reeot::Control hold("hold");
const reeot::Control stop("stop_game");

const reeot::Control press("press");
const reeot::Control step("step");

const reeot::Control animations("animations");
const reeot::Control free("free");
const reeot::Control lock("lock");
const reeot::Control raise("raise");
const reeot::Control lower("lower");
const reeot::Control reset("reset");
const reeot::Control hide("hide");
const reeot::Control data("data");

const reeot::Control previous("previous");
const reeot::Control next("next");
const reeot::Control previous_group("previous_group");
const reeot::Control next_group("next_group");
const reeot::Control play("play");
const reeot::Control back("back");
const reeot::Control forward("forward");
const reeot::Control slow("slow");
const reeot::Control own_pose("stop");

bool Repeater::Update(float seconds) {
  if (control_.IsPressed()) {
    is_on_ = true;
    wait_ = 0.35f;
    return true;
  }
  is_on_ = is_on_ && control_.IsHeld();
  if (!is_on_) {
    return false;
  }
  wait_ -= seconds;
  if (wait_ > 0.0f) {
    return false;
  }
  wait_ += 0.07f;
  return true;
}

}  // namespace camera::controls
