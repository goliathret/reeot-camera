#include "scene.h"

#include "controls.h"
#include "rig.h"
#include "view.h"

namespace camera {

namespace engine = reeot::engine;

using reeot::At;
using reeot::BigF32;
using reeot::BigU32;

namespace {

bool is_taken = false;
uint32_t scene_view = kNormal;  // normal while it is free
double frame_time = 0.0;
double moved_at = 0.0;
uint32_t last_step = 0;

// He gets no input in a scene, but the game still has the numbers of the controller. Slow near the
// middle, so that small turns are easy
float ReadStick(uint32_t number) {
  const uint32_t numbers = At<BigU32>(At<BigU32>(0x824C79F8));
  const float value = numbers != 0 ? float(At<BigF32>(numbers + number * 4)) : 0.0f;
  return value * reeot::Abs(value);
}

ReeotScreenInput ReadInput() {
  ReeotScreenInput input = {};
  input.move_x = ReadStick(8);
  input.move_y = -ReadStick(9);
  input.look_x = ReadStick(10);
  input.look_y = -ReadStick(11);
  return input;
}

void Take() {
  if (is_taken) {
    return;
  }
  is_taken = true;
  rig.Open(now.hero, reeot::picture::GetView(), 0.0f);
}

void TakeFree() {
  Take();
  rig.SetFree();
  scene_view = kNormal;
}

// Around him, from the side where the scene has its camera
void TakeView(uint32_t wanted) {
  Take();
  scene_view = wanted;
  const Shape shape = GetShape(scene_view, 0.0f);
  const reeot::picture::View scene = reeot::picture::GetView();
  const float pitch = Clamp(GetPitch(scene.forward) + shape.tilt, -kSteepest, kSteepest);
  rig.Show(ToRows(reeot::picture::MakeView(GetYaw(scene.forward) + shape.turn, pitch, scene.place)),
           {rig.GetMiddle()}, shape);
}

// Not in first person, because his head turns too fast in scenes
uint32_t GetNextSceneView() {
  const uint32_t next = GetNextView(scene_view);
  return next == kFirstPerson ? GetNextView(next) : next;
}

bool IsPaused(double time) {
  if (now.step != last_step) {
    last_step = now.step;
    moved_at = time;
  }
  return time - moved_at > 0.1;
}

}  // namespace

// Any of four buttons brings up how to skip the scene, and some of them fly the camera
REEOT_HOOK(AskToSkip, 0x881E2AB8, void, (uint32_t player, float seconds)) {
  constexpr reeot::Function<float(uint32_t, uint32_t)> kGetAxis{
      reeot::function::eot_Input_GetAxis};
  constexpr uint32_t kSkip = 5;
  constexpr uint32_t kAny = 6;
  if (!is_taken || kGetAxis(1, kAny) == 0.0f || kGetAxis(1, kSkip) != 0.0f) {
    original.Continue();
  }
}

bool IsSceneTaken() {
  return is_taken;
}

void KeepInScene() {
  if (rig.IsFree()) {
    scene_view = kNormal;
  } else if (!is_taken) {
    scene_view = choice.view;
  }
  is_taken = true;
}

uint32_t GetShownView() {
  return is_taken && !rig.IsFree() ? scene_view : choice.view;
}

void LetSceneGo() {
  if (is_taken) {
    is_taken = false;
    reeot::picture::RestoreView();
  }
  scene_view = kNormal;
}

void UpdateScene() {
  const double time = reeot_clock();
  const float seconds = reeot::Min(float(time - frame_time), 0.1f);
  frame_time = time;
  if (!now.is_in_scene) {
    LetSceneGo();
    return;
  }
  if (!IsPaused(time)) {
    UpdateTaken(ReadInput(), seconds);
  }
}

void UpdateTaken(const ReeotScreenInput& input, float seconds) {
  if (controls::view.IsPressed()) {
    const uint32_t next = GetNextSceneView();
    if (next == kNormal) {
      LetSceneGo();
    } else {
      TakeView(next);
    }
  } else if (controls::hold.IsPressed()) {
    if (is_taken && rig.IsFree()) {
      LetSceneGo();
    } else {
      TakeFree();
    }
  } else if (controls::normal.IsPressed()) {
    LetSceneGo();
  }
  if (!is_taken) {
    return;
  }
  if (controls::lock.IsPressed() && rig.IsFree()) {
    rig.SetHeld(!rig.IsHeld());
  }
  rig.Update(input, seconds);
}

}  // namespace camera