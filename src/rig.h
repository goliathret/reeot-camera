// The camera of the pause menu and of cutscenes: around him, in his eyes, or free

#pragma once

#include <reeot/reeot.hpp>

#include "arm.h"
#include "motion.h"

namespace camera {

class Rig {
 public:
  void Open(reeot::engine::Object hero, const reeot::picture::View& from, float eye_share);
  void Update(const ReeotScreenInput& input, float seconds);

  // Glides to a view of the game
  void Show(const Rows& lens, const Aim& aim, const Shape& shape);
  void SetFree();
  void Hold(const reeot::picture::View& view);  // free, and it does not move
  void SetHeld(bool is_held);

  bool IsFree() const { return is_free_; }
  bool IsHeld() const { return is_held_; }
  bool IsEye() const { return is_eye_; }
  bool IsAtWall() const { return arm_.IsAtWall(); }
  float GetDistance() const { return arm_.GetReach(); }
  Position GetPosition() const { return {distance_.target, height_.target, side_.target}; }
  float GetFlySpeed() const { return fly_speed_; }
  const reeot::picture::View& GetView() const { return view_; }
  reeot::picture::View GetTarget() const;  // where it glides to
  Vector GetMiddle() const { return body_place_ + kUp * 0.4f; }  // of him, when it was opened

  float GetEyeShare() const;  // 1 is in first person
  float GetEyeDistance() const { return GetLength(view_.place - eye_place_); }

 private:
  void FollowPose(float seconds);
  void BeginGlide();
  void Turn(const ReeotScreenInput& input, float seconds);
  void Circle(const ReeotScreenInput& input, float seconds);
  void Fly(const ReeotScreenInput& input, float seconds);

  reeot::engine::Object hero_ = reeot::engine::kNoObject;
  Vector body_place_;
  Vector pose_way_;
  bool is_free_ = false;
  bool is_held_ = false;
  bool is_eye_ = false;

  Aim aim_;
  Arm arm_;
  bool is_new_ = true;
  Follower yaw_;
  Follower pitch_;
  Follower distance_;
  Follower height_;
  Follower side_;
  float rest_ = 0.0f;
  Vector place_;
  Vector eye_place_;
  Vector velocity_;
  float fly_speed_ = 4.0f;

  // From one view to another
  float glide_ = 1.0f;
  float from_yaw_ = 0.0f;
  float from_pitch_ = 0.0f;
  float from_eye_ = 0.0f;
  Vector from_place_;
  reeot::picture::View view_;
};
extern Rig rig;

}  // namespace camera