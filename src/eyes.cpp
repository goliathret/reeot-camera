#include "eyes.h"

#include "machine.h"
#include "settings.h"
#include "view.h"
#include "walls.h"

namespace camera {

namespace engine = reeot::engine;

using reeot::At;
using reeot::BigU32;

namespace {

// So large that no corner of the picture cuts into a wall, also on a very wide screen
float GetEyeRadius() {
  constexpr float kNearest = 0.1f;
  constexpr float kWidest = 2.4f;
  const float half = 0.5f * settings::first_person_angle.GetFloat() * kDegrees;
  const float slope = reeot::Sin(half) / reeot::Cos(half);
  return kNearest * reeot::Sqrt(1.0f + slope * slope * (1.0f + kWidest * kWidest)) + 0.01f;
}

}  // namespace

Vector GetHead() {
  using reeot::BigVector;
  constexpr reeot::Function<void(uint32_t, uint32_t, uint32_t, uint32_t, BigVector*, BigVector*,
                                 BigVector*)>
      kGetBonePlace{reeot::function::eot_GLAPI3dObj_BoneGetWorldPos};
  BigVector up = Vector();
  BigVector front = Vector();
  BigVector place = Vector();
  kGetBonePlace(now.hero, 0, At<BigU32>(0x883EBD7C + GetPlayer() * 204), 0, &up, &front, &place);
  return place;
}

Vector FindEye(const Vector& middle, const Vector& head, const Vector& forward) {
  const Vector flat = GetDirection({forward.x, 0.0f, forward.z}, forward);
  const Vector way = head + flat * 0.12f + kUp * 0.06f - middle;
  const Vector direction = GetDirection(way, kUp);
  return middle + direction * walls::GetFreeWay(middle, direction, GetLength(way), now.hero,
                                                GetEyeRadius());
}

void ShowEyes(float share, float distance) {
  SetEyeAngle(share);
  const float opacity = share > 0.0f ? Clamp((distance - 0.5f) / 0.5f, 0.0f, 1.0f) : 1.0f;
  if (opacity < 1.0f || now.is_hidden) {
    now.is_hidden = opacity < 1.0f;
    SetOpacity(opacity);
  }
}

void SetEyeAngle(float share) {
  constexpr reeot::Function<double(uint32_t, uint32_t)> kGetAngle{
      reeot::function::eot_GLAPICamera_GetFOVAngle};
  if ((share <= 0.0f && !now.has_angle) || !engine::IsThere(now.lens)) {
    return;
  }
  if (!now.has_angle) {
    now.game_angle = float(kGetAngle(now.lens, 0));
  }
  now.has_angle = share > 0.0f;
  SetAngle(reeot::Lerp(now.game_angle, settings::first_person_angle.GetFloat() * kDegrees, share));
}

void SetOpacity(float opacity) {
  constexpr reeot::Function<void(uint32_t, uint32_t, float)> kSetOpacity{
      reeot::function::eot_GLAPI3dObj_SetObjectOpacity};
  if (engine::IsThere(now.hero)) {
    kSetOpacity(now.hero, 0, opacity);
  }
}

void SetAngle(float angle) {
  constexpr reeot::Function<void(uint32_t, uint32_t, float)> kSetAngle{
      reeot::function::eot_GLAPICamera_SetFOVAngle};
  kSetAngle(now.lens, 0, angle);
}

}  // namespace camera