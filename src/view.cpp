#include "view.h"

#include "close_up.h"
#include "eyes.h"
#include "lock.h"
#include "scene.h"

namespace camera {

namespace engine = reeot::engine;

using reeot::At;
using reeot::BigU32;

Now now;

float GetEyeShare() {
  return lock.is_on || IsSceneTaken() ? 0.0f
                                      : Ease(now.shape.eye) * Ease(now.share) * Ease(now.unlock);
}

void LetGo() {
  if (now.is_hidden) {
    SetOpacity(1.0f);
  }
  if (now.has_angle && engine::IsThere(now.lens)) {
    SetAngle(now.game_angle);
  }
  now.is_hidden = now.has_angle = now.has_lens = false;
  now.share = now.eye_time = 0.0f;
  now.unlock = 1.0f;
}

void EndLock() {
  if (lock.is_on) {
    lock.is_on = false;
    now.unlock = 0.0f;
    now.unlock_from = now.shown;
  }
}

void PutRowsBack(uint32_t manager) {
  if (now.has_rows && now.manager == manager) {
    At<Rows>(manager, manager::kRows) = now.game_rows;
    now.has_rows = false;
  }
}

void PutStickRows() {
  At<Rows>(now.manager, manager::kRows) = now.stick_rows;
  now.has_rows = true;
}

namespace {

constexpr float kChangeTime = 0.35f;
constexpr float kMostTilt = 50.0f * kDegrees;

Place FindView(const Rows& rows, bool is_new, float seconds) {
  const Vector game_place = rows.place;
  const Vector game_forward = rows.forward;
  const float share = Ease(now.share);
  Place result = {GetYaw(game_forward) + now.shape.turn * share,
                  Clamp(GetPitch(game_forward) + now.shape.tilt * share, -kSteepest, kSteepest),
                  {}};
  const reeot::picture::View view =
      reeot::picture::MakeView(result.yaw, result.pitch, Vector());
  now.aim = GetAim(rows, now.hero);
  const float straight = 1.0f - Clamp(now.shape.turn / reeot::kPi, 0.0f, 1.0f);
  now.aim.side *= straight;
  now.aim.above *= straight;
  result.place = now.arm.Place(now.aim, now.shape.position, view, now.hero, is_new, seconds);

  if (now.shape.eye > 0.0f) {
    const Vector hero_place = engine::GetPosition(now.hero);
    const Vector head = GetHead() - hero_place;
    now.head = is_new || GetLength(head - now.head) > 3.0f
                   ? head
                   : Mix(now.head, head, GetShare(seconds, 0.08f));
    const Vector eye = FindEye(now.aim.middle, hero_place + now.head, view.forward);
    result.place = Mix(result.place, eye, Ease(now.shape.eye));
    now.eye_distance = GetLength(Mix(game_place, result.place, share) - eye);
  }
  result.place = Mix(game_place, result.place, share);
  return result;
}

void UpdateShape(bool is_new, float seconds) {
  const float zoom = now.is_close ? 1.0f : 0.0f;
  now.zoom = is_new ? zoom : Approach(now.zoom, zoom, seconds / (now.is_close ? 0.9f : 0.6f));
  // Back to the game's camera he stays in the view that he had
  const Shape wanted = choice.view == kNormal ? now.shape : GetShape(choice.view, Ease(now.zoom));
  if (is_new) {
    now.shape = wanted;
    return;
  }
  now.shape.eye = Approach(now.shape.eye, wanted.eye, seconds / kChangeTime);
  now.shape.turn = Approach(now.shape.turn, wanted.turn, reeot::kPi * seconds / kChangeTime);
  now.shape.tilt = Approach(now.shape.tilt, wanted.tilt, kMostTilt * seconds / kChangeTime);
  const float share = GetShare(seconds, 0.1f);
  Position& position = now.shape.position;
  position.distance += (wanted.position.distance - position.distance) * share;
  position.height += (wanted.position.height - position.height) * share;
  position.side += (wanted.position.side - position.side) * share;
}

void UpdateUnlock(float seconds) {
  constexpr float kFarthest = 12.0f;
  const Place& from = now.unlock_from;
  now.unlock = !now.is_in_play || GetLength(from.place - now.shown.place) > kFarthest
                   ? 1.0f
                   : reeot::Min(now.unlock + seconds / 0.4f, 1.0f);
  const float share = Ease(now.unlock);
  now.eye_distance += GetLength(from.place - now.shown.place) * (1.0f - share);
  now.shown.yaw = reeot::Lerp(TurnNear(from.yaw, now.shown.yaw), now.shown.yaw, share);
  now.shown.pitch = reeot::Lerp(from.pitch, now.shown.pitch, share);
  now.shown.place = Mix(from.place, now.shown.place, share);
}

// Gets the rows of the game's camera, and gives those of the lens
void UpdateView(Rows& rows, bool is_shown, bool is_cut, float seconds) {
  const float target = is_shown && choice.view != kNormal ? 1.0f : 0.0f;
  const bool is_new = is_cut || now.share <= 0.0f;
  now.share = is_cut ? target : Approach(now.share, target, seconds / kChangeTime);
  UpdateShape(is_new, seconds);
  if (lock.is_on && now.is_in_play && !TurnLock(seconds)) {
    EndLock();
  }
  if (is_cut) {
    now.unlock = 1.0f;
  }
  const bool is_locked = lock.is_on && now.is_in_play;

  now.shown = {GetYaw(rows.forward), GetPitch(rows.forward), rows.place};
  if (now.share <= 0.0f && !is_locked && now.unlock >= 1.0f) {
    LetGo();
    return;
  }
  if (now.share > 0.0f) {
    now.shown = FindView(rows, is_new, seconds);
  }
  if (is_locked) {
    now.shown = {lock.yaw, lock.pitch, lock.place};
    now.unlock = 1.0f;
  } else if (now.unlock < 1.0f) {
    UpdateUnlock(seconds);
  }
  if (!IsFinite(now.shown.place)) {
    return;
  }

  now.game_rows = now.stick_rows = now.lens_rows = rows;
  now.lens_rows.place = now.shown.place;
  const bool is_turned = is_locked || now.unlock < 1.0f;
  if (is_turned || now.shape.turn > 0.0f || now.shape.tilt != 0.0f) {
    now.lens_rows =
        ToRows(reeot::picture::MakeView(now.shown.yaw, now.shown.pitch, now.shown.place));
  }
  if (is_turned) {
    now.stick_rows = now.lens_rows;
  } else if (now.shape.turn * now.share > 1.5f) {
    // He comes towards the player, but right stays right
    now.stick_rows.right = -Vector(now.game_rows.right);
  }
  rows = now.lens_rows;
  now.has_lens = now.has_rows = true;
}

}  // namespace

void PlaceView(uint32_t manager, float seconds) {
  if (now.manager != manager) {
    LetGo();
    lock.is_on = false;
    now = {};
    now.manager = manager;
  }
  Rows& rows = At<Rows>(manager, manager::kRows);
  const uint32_t camera = At<BigU32>(manager, manager::kActive);
  const bool is_cut =
      camera != now.camera && At<BigU32>(manager, manager::kTransition) == manager::kNoTransition;
  now.camera = camera;
  now.hero = engine::GetHero();
  now.lens = At<BigU32>(manager, manager::kLens);
  now.is_in_play = engine::IsThere(now.hero) && IsInPlay(manager, now.is_in_play);
  now.is_in_scene = !now.is_in_play && engine::IsThere(now.hero) && IsInScene(manager);
  ++now.step;
  now.is_close = IsZoomedIn(manager, rows, seconds);
  UpdateView(rows, now.is_in_play, is_cut, seconds);
}

Rows TryView(bool is_close, bool is_tried) {
  if (!engine::IsThere(now.lens) || !engine::IsThere(now.hero)) {
    return ToRows(reeot::picture::GetView());
  }
  PutRowsBack(now.manager);
  Rows& rows = At<Rows>(now.manager, manager::kRows);
  now.is_close = is_close;
  UpdateView(rows, is_tried || now.is_in_play, true, 0.0f);
  const Rows result = rows;
  if (now.has_lens) {
    PutStickRows();
  }
  return result;
}

}  // namespace camera