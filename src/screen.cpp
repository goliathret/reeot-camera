#include "screen.h"

#include "close_up.h"
#include "controls.h"
#include "display.h"
#include "eyes.h"
#include "lock.h"
#include "machine.h"
#include "player.h"
#include "rig.h"
#include "scene.h"
#include "still.h"
#include "view.h"
#include "waiting.h"

namespace camera {
namespace {

bool is_open = false;
bool is_list_open = false;  // of the animations
bool is_close = false;      // which of the two positions
bool has_chosen = false;    // a view, since it is open
bool keeps_scene = false;   // the camera is as the player had it in the scene
double last_time = 0.0;
Player player;
Display display;
controls::Repeater above(controls::previous);
controls::Repeater below(controls::next);

// Where the scene has its camera. He is often not in front of it, so it is free there
bool IsSceneView() {
  return now.is_in_scene && choice.view == kNormal;
}

// The camera goes to where it is while he plays
void ShowView() {
  if (keeps_scene) {
    keeps_scene = false;
    LetSceneGo();
  }
  if (IsSceneView()) {
    rig.Hold(reeot::picture::GetView());
    rig.SetHeld(false);
    return;
  }
  const Rows lens = TryView(is_close, true);
  const Aim aim = now.has_lens ? now.aim : GetAim(lens, reeot::engine::GetHero());
  Shape shape = GetShape(choice.view, is_close ? 1.0f : 0.0f);
  if (choice.view == kNormal) {
    shape.position.distance = Dot(aim.middle - Vector(lens.place), lens.forward);
    shape.position = Limit(shape.position);
  } else if (choice.view == kFirstPerson && is_list_open) {
    shape = {.position = {3.0f}};  // to see his animations
  }
  rig.Show(lens, aim, shape);
}

void ChooseView(uint32_t view) {
  has_chosen = true;
  lock.is_on = false;
  choice.view = view;
  ShowView();
}

// From the camera of the scene
bool HasMoved() {
  const reeot::picture::View scene = reeot::picture::GetView();
  const reeot::picture::View view = rig.GetTarget();
  return rig.IsHeld() || GetLength(view.place - scene.place) > 0.02f ||
         GetLength(view.forward - scene.forward) > 0.02f;
}

void ReadControls(float seconds) {
  if (controls::animations.IsPressed()) {
    is_list_open = !is_list_open;
    if (choice.view == kFirstPerson && !rig.IsFree()) {
      ShowView();
    }
  }
  if (!is_list_open) {
    if (controls::press.IsPressed() || controls::step.IsPressed()) {
      StopAfterMenu(controls::press.IsPressed());
    }
    const int step = int(below.Update(seconds)) - int(above.Update(seconds));
    if (step != 0) {
      ChooseView(kViews[(GetViewPlace(choice.view) + kViewCount + uint32_t(step)) % kViewCount]);
    }
    const bool is_side_pressed =
        controls::previous_group.IsPressed() || controls::next_group.IsPressed();
    if (choice.view == kTwoPositions && is_side_pressed) {
      is_close = controls::next_group.IsPressed();
      ShowView();
    }
    if (controls::lock.IsPressed()) {
      if (rig.IsFree()) {
        rig.SetHeld(!rig.IsHeld());
      } else if (CanKeep(choice.view)) {
        choice.one = rig.GetPosition();
        choice.own = kOnePosition;
        ChooseView(kOnePosition);
      }
    }
  }
  if (controls::free.IsPressed()) {
    if (rig.IsFree()) {
      ShowView();
    } else {
      rig.SetFree();
    }
  }
  const bool is_other_pressed =
      controls::data.IsPressed() || (is_list_open && controls::slow.IsPressed());
  if (controls::reset.IsPressed() && !is_other_pressed) {
    choice = {};
    lock.is_on = false;
    is_close = false;
    player.Hide();
    ShowView();
  }
}

}  // namespace

bool IsScreenOpen() {
  return is_open;
}

void OpenScreen() {
  const reeot::engine::Object hero = reeot::engine::GetHero();
  if (!reeot::engine::IsThere(hero)) {
    reeot::screen::Close();
    return;
  }
  is_open = true;
  is_list_open = false;
  has_chosen = false;
  is_close = choice.view == kTwoPositions && now.is_close;
  last_time = reeot_clock();
  keeps_scene = IsSceneTaken();
  if (!keeps_scene) {
    const reeot::picture::View from =
        IsWaiting() ? GetWaitingView() : reeot::picture::GetView();
    rig.Open(hero, from, GetEyeShare());
    StopWaiting();
    if (lock.is_on && !now.is_in_scene) {
      lock.is_on = false;
      rig.Hold(reeot::picture::MakeView(lock.yaw, lock.pitch, lock.place));
    } else {
      ShowView();
    }
  }
  player.Open(hero, Hero(GetPlayer()));
  display.Open(ReadHero(hero));
}

void UpdateScreen() {
  // The time of the game stands still
  const double time = reeot_clock();
  const float seconds = reeot::Min(float(time - last_time), 0.1f);
  last_time = time;
  if (controls::hide.IsPressed()) {
    display.SwitchHidden();
  }
  if (controls::data.IsPressed()) {
    display.SwitchData();
  }
  ReadControls(seconds);
  rig.Update(reeot::screen::GetInput(), seconds);
  if (IsOwn(choice.view) && !keeps_scene && !rig.IsFree() &&
      rig.GetPosition() != GetOwnPosition(is_close)) {
    GetOwnPosition(is_close) = rig.GetPosition();
    choice.own = choice.view;
  }
  ShowEyes(rig.GetEyeShare(), rig.GetEyeDistance());
  player.Update(is_list_open, seconds);
  display.Draw(rig, player, is_close, is_list_open, seconds);
}

void CloseScreen() {
  is_open = false;
  player.Hide();
  const bool is_for_scene =
      now.is_in_scene &&
      (keeps_scene || (rig.IsFree() ? HasMoved() : has_chosen && !rig.IsEye()));
  const bool is_kept = is_for_scene || (IsStopWanted() && rig.IsFree() && HasMoved());
  if (is_kept) {
    KeepInScene();
  } else {
    reeot::picture::RestoreView();
  }

  const reeot::picture::View& view = rig.GetView();
  if (!is_for_scene && rig.IsFree() && rig.IsHeld() && IsInReach(view.place)) {
    BeginLock({GetYaw(view.forward), GetPitch(view.forward), view.place});
  }
  SetView(choice.view);
  SetZoomedIn(is_close);
  const Rows lens = TryView(is_close, false);
  ShowEyes(GetEyeShare(), now.eye_distance);
  if (now.is_in_play && !is_kept) {
    Wait(ToView(lens));
  }
}

}  // namespace camera