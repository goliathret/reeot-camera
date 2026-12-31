// A camera that stays where it is, and what is around him goes on

#pragma once

#include "motion.h"

namespace camera {

struct Lock {
  bool is_on = false;
  Vector place;
  Vector hero;  // where he was in the last step
  float yaw = 0.0f;
  float pitch = 0.0f;
  float side = 0.0f;  // so far beside the middle of the picture he was
  float above = 0.0f;
};
extern Lock lock;

void BeginLock(const Place& from);
bool IsInReach(const Vector& place);

// Looks after him. False when he is too far away, or somewhere else at once as after a restart
bool TurnLock(float seconds);

}  // namespace camera
