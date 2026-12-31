#include "lock.h"

#include "settings.h"

namespace camera {

namespace engine = reeot::engine;

Lock lock;

namespace {

Vector GetWayToHero(const Vector& from) {
  return engine::GetPosition(engine::GetHero()) + kUp * 1.2f - from;
}

}  // namespace

void BeginLock(const Place& from) {
  constexpr float kWidest = 25.0f * kDegrees;
  constexpr float kHighest = 16.0f * kDegrees;
  const Vector way = GetWayToHero(from.place);
  lock = {.is_on = true,
          .place = from.place,
          .hero = engine::GetPosition(engine::GetHero()),
          .yaw = from.yaw,
          .pitch = from.pitch};
  lock.side = Clamp(from.yaw - TurnNear(GetYaw(way), from.yaw), -kWidest, kWidest);
  lock.above = Clamp(from.pitch - GetPitch(GetDirection(way, kUp)), -kHighest, kHighest);
}

bool IsInReach(const Vector& place) {
  constexpr float kFarthest = 60.0f;
  return GetLength(GetWayToHero(place)) <= kFarthest;
}

bool TurnLock(float seconds) {
  constexpr float kFarthestStep = 5.0f;
  constexpr float kNearest = 0.8f;
  const Vector hero = engine::GetPosition(engine::GetHero());
  if (!IsInReach(lock.place) || GetLength(hero - lock.hero) > kFarthestStep) {
    return false;
  }
  lock.hero = hero;
  if (!settings::lock_turns.IsOn()) {
    return true;
  }
  const Vector way = GetWayToHero(lock.place);
  const float share = GetShare(seconds, 0.15f);
  if (GetLength(Vector{way.x, 0.0f, way.z}) > kNearest) {
    lock.yaw += (TurnNear(GetYaw(way) + lock.side, lock.yaw) - lock.yaw) * share;
  }
  if (GetLength(way) > kNearest) {
    const float pitch = GetPitch(GetDirection(way, kUp)) + lock.above;
    lock.pitch += (Clamp(pitch, -kSteepest, kSteepest) - lock.pitch) * share;
  }
  return true;
}

}  // namespace camera
