#include "rig.h"

#include "controls.h"
#include "settings.h"
#include "walls.h"

namespace camera {

Rig rig;

namespace {

float GetSoftness() {
  return settings::smoothness.GetFloat() * 0.16f;
}

float GetAxis(const reeot::Control& more, const reeot::Control& less) {
  return float(more.IsHeld()) - float(less.IsHeld());
}

// One direction of the stick, without the little bit that a push in the other one brings along
float GetClear(float value, float other) {
  return reeot::Abs(value) > reeot::Max(0.4f * reeot::Abs(other), 0.03f) ? value : 0.0f;
}

}  // namespace

void Rig::Open(reeot::engine::Object hero, const reeot::picture::View& from, float eye_share) {
  hero_ = hero;
  if (!reeot::picture::GetBodyPlace(hero, body_place_)) {
    body_place_ = reeot::engine::GetPosition(hero) + kUp;
  }
  pose_way_ = Vector();
  view_ = from;
  is_free_ = is_held_ = is_eye_ = false;
  from_eye_ = eye_share;
  glide_ = 0.0f;
}

void Rig::Update(const ReeotScreenInput& input, float seconds) {
  FollowPose(seconds);
  if (!is_held_) {
    Turn(input, seconds);
    if (is_free_) {
      Fly(input, seconds);
    } else if (!is_eye_) {
      Circle(input, seconds);
    }
  }

  float yaw = yaw_.value;
  float pitch = pitch_.value;
  Vector place = place_;
  if (glide_ < 1.0f) {
    glide_ = reeot::Min(glide_ + seconds / 0.45f, 1.0f);
    const float share = Ease(glide_);
    yaw = reeot::Lerp(TurnNear(from_yaw_, yaw), yaw, share);
    pitch = reeot::Lerp(from_pitch_, pitch, share);
    place = Mix(from_place_, place, share);
  }
  view_ = reeot::picture::MakeView(yaw, pitch, place);
  reeot::picture::SetView(view_);
}

void Rig::Show(const Rows& lens, const Aim& aim, const Shape& shape) {
  BeginGlide();
  is_free_ = is_held_ = false;
  is_eye_ = shape.eye > 0.0f;
  is_new_ = true;
  aim_ = aim;
  yaw_.Jump(GetYaw(lens.forward));
  pitch_.Jump(GetPitch(lens.forward));
  distance_.Jump(shape.position.distance);
  height_.Jump(shape.position.height);
  side_.Jump(shape.position.side);
  place_ = lens.place;
  if (is_eye_) {
    eye_place_ = place_;
  }
}

void Rig::SetFree() {
  Hold(view_);
  is_held_ = false;
}

void Rig::Hold(const reeot::picture::View& view) {
  BeginGlide();
  is_free_ = is_held_ = true;
  is_eye_ = false;
  place_ = view.place;
  velocity_ = Vector();
  yaw_.Jump(GetYaw(view.forward));
  pitch_.Jump(GetPitch(view.forward));
}

void Rig::SetHeld(bool is_held) {
  is_held_ = is_held;
  velocity_ = Vector();
}

reeot::picture::View Rig::GetTarget() const {
  return reeot::picture::MakeView(yaw_.target, pitch_.target, place_);
}

float Rig::GetEyeShare() const {
  return reeot::Lerp(from_eye_, is_eye_ ? 1.0f : 0.0f, Ease(glide_));
}

// An animation can take him away from his place, and a scene puts him somewhere else at once
void Rig::FollowPose(float seconds) {
  constexpr float kJump = 2.0f;
  Vector place;
  const Vector way = reeot::picture::GetBodyPlace(hero_, place) ? place - body_place_ : Vector();
  const float share = GetLength(way - pose_way_) > kJump ? 1.0f : GetShare(seconds, 0.12f);
  pose_way_ = pose_way_ + (way - pose_way_) * share;
}

void Rig::BeginGlide() {
  from_eye_ = GetEyeShare();
  glide_ = 0.0f;
  from_place_ = view_.place;
  from_yaw_ = GetYaw(view_.forward);
  from_pitch_ = GetPitch(view_.forward);
}

void Rig::Turn(const ReeotScreenInput& input, float seconds) {
  constexpr float kStickTurn = 170.0f * kDegrees;
  constexpr float kRest = 0.15f;
  // The arrows are also the right stick for the game
  const bool is_arrow = controls::previous.IsHeld() || controls::next.IsHeld() ||
                        controls::previous_group.IsHeld() || controls::next_group.IsHeld();
  rest_ = is_arrow ? kRest : rest_ - seconds;
  const float x = rest_ > 0.0f ? 0.0f : input.look_x;
  const float y = rest_ > 0.0f ? 0.0f : input.look_y;

  const float speed = settings::turn_speed.GetFloat();
  const float sign = settings::invert_y.IsOn() ? -1.0f : 1.0f;
  yaw_.target += (input.mouse_x + x * kStickTurn * seconds) * speed;
  pitch_.target += (input.mouse_y + y * kStickTurn * seconds) * speed * sign;
  pitch_.target = Clamp(pitch_.target, -kSteepest, kSteepest);
  yaw_.Update(seconds, GetSoftness());
  pitch_.Update(seconds, GetSoftness());
}

void Rig::Circle(const ReeotScreenInput& input, float seconds) {
  constexpr float kWheelZoom = 0.88f;
  constexpr float kStickZoom = 1.6f;
  constexpr float kShift = 0.8f;
  const float closer = GetClear(input.move_y, input.move_x);
  const float zoom =
      reeot::Pow(kWheelZoom, input.wheel) * reeot::Exp(-closer * kStickZoom * seconds);
  Position wanted = GetPosition();
  if (is_new_ || !IsAtWall()) {
    wanted.distance *= zoom;
  } else if (zoom < 1.0f) {
    // There is nothing behind a wall, so closer begins at the wall
    wanted.distance = reeot::Min(wanted.distance, GetDistance()) * zoom;
  }
  wanted.height += GetAxis(controls::raise, controls::lower) * kShift * seconds;
  wanted.side += GetClear(input.move_x, input.move_y) * kShift * seconds;
  wanted = Limit(wanted);
  distance_.target = wanted.distance;
  height_.target = wanted.height;
  side_.target = wanted.side;
  distance_.Update(seconds, GetSoftness());
  height_.Update(seconds, GetSoftness());
  side_.Update(seconds, GetSoftness());

  Aim aim = aim_;
  aim.middle = aim.middle + pose_way_;
  place_ = arm_.Place(aim, {distance_.value, height_.value, side_.value},
                      reeot::picture::MakeView(yaw_.value, pitch_.value, Vector()), hero_, is_new_,
                      seconds);
  is_new_ = false;
}

void Rig::Fly(const ReeotScreenInput& input, float seconds) {
  fly_speed_ = Clamp(fly_speed_ * reeot::Pow(1.2f, input.wheel), 0.5f, 40.0f);
  const reeot::picture::View view = reeot::picture::MakeView(yaw_.value, pitch_.value, Vector());
  const Vector wanted = (view.forward * input.move_y + view.right * input.move_x +
                         Vector{0.0f, GetAxis(controls::raise, controls::lower), 0.0f}) *
                        fly_speed_;
  velocity_ = velocity_ + (wanted - velocity_) * GetShare(seconds, GetSoftness());
  const Vector way = velocity_ * seconds;
  place_ = settings::free_walls.IsOn() ? walls::Slide(place_, way, hero_) : place_ + way;
}

}  // namespace camera