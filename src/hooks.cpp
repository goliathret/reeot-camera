// Where the game calls the mod

#include "close_up.h"
#include "controls.h"
#include "eyes.h"
#include "game_camera.h"
#include "lock.h"
#include "machine.h"
#include "scene.h"
#include "screen.h"
#include "still.h"
#include "view.h"
#include "waiting.h"

namespace camera {

namespace engine = reeot::engine;
namespace function = reeot::function;

using reeot::At;
using reeot::BigF32;
using reeot::BigU32;
using reeot::BigVector;

namespace {

bool is_mod_on = true;
bool is_updating = false;
float step_time = 0.0f;
bool keeps_things = false;

// Things between him and the lens fade away, but not when the lens is in his head
bool KeepThings(uint32_t manager) {
  constexpr uint8_t kFades = 0x20;
  uint8_t& flags = At<uint8_t>(manager, manager::kFlags);
  now.eye_time = GetEyeShare() > 0.0f ? now.eye_time + step_time : 0.0f;
  if ((flags & kFades) == 0 || now.eye_time <= 0.0f ||
      (At<BigU32>(manager, manager::kHidden) != 0 && now.eye_time < 1.0f)) {
    return false;
  }
  flags &= uint8_t(~kFades);
  return true;
}

// He climbs a wall that the camera looks at. In some views he has to look at it himself
template <typename Climb>
uint32_t ClimbAsHeLooks(const Climb& climb) {
  if (!now.has_lens || (!lock.is_on && now.shape.turn <= 0.0f && now.shape.tilt == 0.0f)) {
    return climb();
  }
  const auto directions = engine::GetDirections(now.hero);
  Rows rows = now.lens_rows;
  rows.up = directions.up;
  rows.forward = directions.front;
  SetHolder(now.manager, rows);
  const uint32_t result = climb();
  SetHolder(now.manager, now.lens_rows);
  return result;
}

}  // namespace

REEOT_HOOK(UpdateCameras, function::eot_CameraManager_UpdateActiveAfterPhysic, void,
           (uint32_t manager, float seconds)) {
  PutRowsBack(manager);
  step_time = seconds;
  is_updating = true;
  original.Continue();
  is_updating = false;
  if (now.manager != manager) {
    return;
  }
  if (keeps_things) {
    keeps_things = false;
    At<uint8_t>(manager, manager::kFlags) |= 0x20;
  }
  if (now.has_lens) {
    PutStickRows();
  }
  // Now, because the game makes him transparent when the lens is near
  ShowEyes(GetEyeShare(), now.eye_distance);
}

REEOT_HOOK(PlaceLens, 0x88258330, void, (uint32_t manager)) {
  if (GetPlayer() < 2 && At<BigU32>(manager, manager::kPlayer) == GetPlayer()) {
    PlaceView(manager, step_time);
    UpdateWaiting(now.is_in_play, step_time);
    keeps_things = KeepThings(manager);
  }
  original.Continue();
}

// The next camera of the game begins where the last one was, not where the lens is
REEOT_HOOK(ChangeCamera, 0x88285BE0, void, (uint32_t manager)) {
  const bool had_rows = now.has_rows && now.manager == manager;
  PutRowsBack(manager);
  original.Continue();
  if (had_rows && !is_updating) {
    PutStickRows();
  }
}

REEOT_HOOK(BeginAtLens, 0x882863B8, void, (uint32_t manager)) {
  const bool has_lens = now.has_lens && now.manager == manager;
  if (has_lens) {
    SetHolder(manager, now.game_rows);
  }
  original.Continue();
  if (has_lens) {
    SetHolder(manager, now.lens_rows);
  }
}

REEOT_HOOK(ClimbFromGround, 0x88302540, uint32_t, (uint32_t machine)) {
  return ClimbAsHeLooks([&] { return original.Continue(); });
}

REEOT_HOOK(ClimbFromAir, 0x88302C98, uint32_t, (uint32_t machine)) {
  return ClimbAsHeLooks([&] { return original.Continue(); });
}

// The effects of the game that change the angle
REEOT_HOOK(UpdateAngle, 0x8829B170, void, (uint32_t effects)) {
  const bool is_ours = now.lens != engine::kNoObject && At<BigU32>(effects, 1740) == now.lens;
  if (is_ours && now.has_angle) {
    SetAngle(now.game_angle);
    now.has_angle = false;
  }
  original.Continue();
  if (is_ours) {
    SetEyeAngle(GetEyeShare());
  }
}

// What is far from the lens goes to sleep, sooner with a wide angle. The angle of the game counts,
// and in a lock the middle between the camera and him
REEOT_HOOK(PutFarToSleep, 0x820E6CE0, void, (uint32_t watcher)) {
  constexpr reeot::Function<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)> kResolve{
      function::eot_Handle_Resolve};
  constexpr uint32_t kAnyKind = 264;
  const uint32_t lens =
      now.has_lens && At<BigU32>(watcher) == now.lens ? kResolve(now.lens, 0, 0, kAnyKind, 0) : 0;
  if (lens == 0) {
    original.Continue();
    return;
  }
  BigVector& place = At<BigVector>(lens, 80);
  BigF32& angle = At<BigF32>(lens, 284);
  const Vector own_place = place;
  const float own_angle = angle;
  if (now.has_angle) {
    angle = now.game_angle;
  }
  if (lock.is_on) {
    place = Mix(own_place, engine::GetPosition(now.hero), 0.5f);
  }
  original.Continue();
  place = own_place;
  angle = own_angle;
}

REEOT_ON(kReeotEventFrame) {
  if (IsScreenOpen()) {
    UpdateScreen();
    return;
  }
  if (IsStill()) {
    UpdateStill();
    return;
  }
  if (UpdateStop()) {
    return;
  }
  if (IsWaiting()) {
    ShowWaitingView();
    return;
  }
  if (now.is_in_scene || IsSceneTaken()) {
    UpdateScene();
    return;
  }
  // A player can have the same button for two of them
  const bool is_other_pressed = controls::view.IsPressed() || controls::hold.IsPressed();
  if (controls::normal.IsPressed() && !is_other_pressed &&
      (lock.is_on || choice.view != kNormal)) {
    EndLock();
    SetView(kNormal);
  }
  if (!now.is_in_play) {
    return;
  }
  const bool is_input_on = GetMachine() != 0 && IsInputOn(GetMachine());
  if (controls::view.IsPressed() && is_input_on) {
    EndLock();
    SetView(GetNextView(choice.view));
  }
  if (controls::hold.IsPressed() && (is_input_on || lock.is_on)) {
    if (lock.is_on) {
      EndLock();
    } else {
      BeginLock(now.shown);
      EndIdleCloseUp();
    }
  }
}

REEOT_ON(kReeotEventScreen) {
  constexpr uint32_t kOverGame = 2;
  if (number == kOverGame) {
    OpenStill();
  } else if (number != 0) {
    OpenScreen();
  } else if (IsScreenOpen()) {
    CloseScreen();
  } else if (IsStill()) {
    CloseStill();
  }
}

REEOT_ON(kReeotEventSetting) {
  if (is_mod_on) {
    EndIdleCloseUp();
  }
}

REEOT_ON(kReeotEventLevelEnd) {
  if (IsStill()) {
    reeot::screen::Close();
  }
  StopWaiting();
  LetSceneGo();
  LetGo();
  lock.is_on = false;
  now = {};
  ForgetMachines();
}

REEOT_ON(kReeotEventEnabled) {
  is_mod_on = number != 0;
  if (!is_mod_on) {
    StopWaiting();
    LetSceneGo();
    PutRowsBack(now.manager);
    LetGo();
    lock.is_on = false;
  }
}

REEOT_START() {
  LoadChoice();
}

}  // namespace camera
