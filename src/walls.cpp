#include "walls.h"

namespace camera::walls {
namespace {

using reeot::Vector;
using reeot::engine::Hit;

bool Roll(const Vector& from, const Vector& direction, float length, reeot::engine::Object hero,
          float radius, Hit& hit, float& free) {
  free = length;
  if (length <= 0.0f || !reeot::engine::Raycast(from, direction * length, hit,
                                                reeot::engine::kHitWorld, radius, hero)) {
    return false;
  }
  const Vector touch = hit.place - from;
  const float along = Dot(touch, direction);
  const float side = GetLength(touch - direction * along);
  const float before = reeot::Sqrt(reeot::Max(radius * radius - side * side, 0.0f));
  free = reeot::Clamp(along - before, 0.0f, length);
  return true;
}

}  // namespace

float GetFreeWay(const Vector& from, const Vector& direction, float length,
                 reeot::engine::Object hero, float radius) {
  Hit hit;
  float free;
  Roll(from, direction, length, hero, radius, hit, free);
  return free;
}

Vector Slide(const Vector& from, const Vector& way, reeot::engine::Object hero) {
  constexpr int kMostWalls = 3;  // a corner of a room
  constexpr float kGap = 0.01f;
  Vector place = from;
  Vector rest = way;
  for (int i = 0; i < kMostWalls; ++i) {
    const float length = GetLength(rest);
    if (length < 0.0001f) {
      break;
    }
    const Vector direction = rest * (1.0f / length);
    Hit hit;
    float free;
    if (!Roll(place, direction, length, hero, kBallRadius, hit, free)) {
      return place + rest;
    }
    place = place + direction * reeot::Max(free - kGap, 0.0f);
    rest = direction * (length - free);
    rest = rest - hit.normal * reeot::Min(Dot(rest, hit.normal), 0.0f);
  }
  return place;
}

}  // namespace camera::walls
