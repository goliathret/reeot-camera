// Numbers that move softly, and directions

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

using reeot::Clamp;
using reeot::kDegrees;
using reeot::Vector;

inline constexpr Vector kUp = {0.0f, 1.0f, 0.0f};
inline constexpr float kSteepest = 86.0f * kDegrees;

// The part of the way to go in this frame, the same at each frame rate
inline float GetShare(float seconds, float time) {
  return time > 0.0f ? 1.0f - reeot::Exp(-seconds / time) : 1.0f;
}

constexpr float Ease(float t) {
  t = Clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

constexpr float Approach(float value, float target, float step) {
  return value + Clamp(target - value, -step, step);
}

// 0 is a, 1 is b
inline Vector Mix(const Vector& a, const Vector& b, float share) {
  return a + (b - a) * share;
}

// The same angle, not more than half a turn from the other one
inline float TurnNear(float angle, float other) {
  constexpr float kTurn = 2.0f * reeot::kPi;
  return angle - kTurn * reeot::Floor((angle - other) / kTurn + 0.5f);
}

inline float GetYaw(const Vector& forward) {
  return reeot::Atan2(forward.x, forward.z);
}

inline float GetPitch(const Vector& forward) {
  return reeot::Asin(Clamp(forward.y, -1.0f, 1.0f));
}

// Where a camera is and looks
struct Place {
  float yaw = 0.0f;
  float pitch = 0.0f;
  Vector place;
};

struct Follower {
  float value = 0.0f;
  float target = 0.0f;

  void Update(float seconds, float time) {
    value += (target - value) * GetShare(seconds, time);
    if (reeot::Abs(target - value) < 0.0005f) {
      value = target;
    }
  }
  void Jump(float to) { value = target = to; }
};

}  // namespace camera
