#include "screen.h"

#include "close_up.h"
#include "controls.h"
#include "display.h"
#include "eyes.h"
#include "lock.h"
#include "machine.h"
#include "player.h"
#include "rig.h"
#include "view.h"
#include "waiting.h"

namespace camera {
namespace {

bool is_open = false;
bool is_list_open = false;  // of the animations
bool is_close = false;      // which of the two positions
double last_time = 0.0;
Rig rig;
Player player;
Display display;
controls::Repeater above(controls::previous);
controls::Repeater below(controls::next);

// The camera goes to where it is while he plays
void ShowView() {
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
  choice.view = view;
  ShowView();
}

void ReadControls(float seconds) {
  if (controls::animations.IsPressed()) {
    is_list_open = !is_list_open;
    if (choice.view == kFirstPerson && !rig.IsFree()) {
      ShowView();
    }
  }
  if (!is_list_open) {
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
  is_close = choice.view == kTwoPositions && now.is_close;
  last_time = reeot_clock();
  rig.Open(hero, IsWaiting() ? GetWaitingView() : reeot::picture::GetView(), GetEyeShare());
  StopWaiting();
  if (lock.is_on) {
    lock.is_on = false;
    rig.Hold(reeot::picture::MakeView(lock.yaw, lock.pitch, lock.place));
  } else {
    ShowView();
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
  if (IsOwn(choice.view) && !rig.IsFree() && rig.GetPosition() != GetOwnPosition(is_close)) {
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
  reeot::picture::RestoreView();

  const reeot::picture::View& view = rig.GetView();
  if (rig.IsFree() && rig.IsHeld() && IsInReach(view.place)) {
    BeginLock({GetYaw(view.forward), GetPitch(view.forward), view.place});
  }
  SetView(choice.view);
  SetZoomedIn(is_close);
  const Rows lens = TryView(is_close, false);
  ShowEyes(GetEyeShare(), now.eye_distance);
  if (now.is_in_play) {
    Wait(ToView(lens));
  }
}

}  // namespace camera