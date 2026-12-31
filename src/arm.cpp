#include "arm.h"

#include "walls.h"

namespace camera {
namespace {

float Follow(float length, float free, bool is_new, float seconds) {
  return is_new || free < length ? free : length + (free - length) * GetShare(seconds, 0.15f);
}

}  // namespace

Aim GetAim(const Rows& rows, reeot::engine::Object hero) {
  const Vector up = reeot::engine::GetDirections(hero).up;
  const Vector middle = reeot::engine::GetPosition(hero) + up * (up.y > 0.7f ? 1.5f : 0.6f);
  const Vector place = rows.place;
  const Vector forward = rows.forward;
  const float depth = Dot(middle - place, forward);
  if (depth <= 0.0f) {
    return {middle};
  }
  const reeot::picture::View view =
      reeot::picture::MakeView(GetYaw(forward), GetPitch(forward), Vector());
  const Vector way = place + forward * depth - middle;
  return {middle, Dot(way, view.right), Dot(way, view.up)};
}

Vector Arm::Place(const Aim& aim, const Position& position, const reeot::picture::View& view,
                  reeot::engine::Object hero, bool is_new, float seconds) {
  // The game can look past him, which is too much for a camera that is near
  const float most_side = 0.35f * position.distance;
  const float most_above = 0.15f * position.distance;
  Vector target = aim.middle + view.right * Clamp(aim.side, -most_side, most_side) +
                  view.up * Clamp(aim.above, -most_above, most_above);

  const Vector shift = view.right * position.side + kUp * position.height;
  const float shift_length = GetLength(shift);
  if (shift_length > 0.001f) {
    const Vector direction = shift * (1.0f / shift_length);
    shift_ = Follow(shift_, walls::GetFreeWay(target, direction, shift_length, hero), is_new,
                    seconds);
    target = target + direction * shift_;
  } else {
    shift_ = 0.0f;
  }

  const float free = walls::GetFreeWay(target, -view.forward, position.distance, hero);
  is_at_wall_ = free < position.distance - 0.02f;
  reach_ = Follow(reach_, free, is_new, seconds);
  return target - view.forward * reach_;
}

}  // namespace camera