#include "choice.h"

#include "close_up.h"
#include "settings.h"

namespace camera {

Choice choice;

namespace {

bool IsGood(const Position& position) {
  return reeot::IsFinite(position.distance) && reeot::IsFinite(position.height) &&
         reeot::IsFinite(position.side);
}

}  // namespace

void LoadChoice() {
  Choice loaded;
  if (reeot::LoadData("choice", loaded)) {
    if (loaded.view < kViewCount && IsGood(loaded.one) && IsGood(loaded.regular) &&
        IsGood(loaded.close)) {
      choice = {loaded.view, IsOwn(loaded.own) ? loaded.own : uint32_t(kNormal),
                Limit(loaded.one), Limit(loaded.regular), Limit(loaded.close)};
    }
  }
}

void SetView(uint32_t view) {
  choice.view = view;
  if (IsOwn(view)) {
    choice.own = view;
  }
  reeot::SaveData("choice", choice);
  EndIdleCloseUp();
}

Position& GetOwnPosition(bool is_close) {
  return choice.view == kOnePosition ? choice.one : is_close ? choice.close : choice.regular;
}

Position Limit(const Position& position) {
  return {Clamp(position.distance, 0.6f, 25.0f), Clamp(position.height, -1.2f, 2.5f),
          Clamp(position.side, -2.0f, 2.0f)};
}

bool CanKeep(uint32_t view) {
  const Shape shape = GetShape(view, 0.0f);
  return !IsOwn(view) && shape.eye == 0.0f && shape.turn == 0.0f && shape.tilt == 0.0f;
}

reeot::Text GetViewName(uint32_t view) {
  constexpr reeot::Text kNames[kViewCount] = {
      "Normal", "Close-Up",     "First Person",  "Second Person",     "Far",
      "One Position", "Two Positions", "Over the Shoulder", "From Above"};
  return kNames[view];
}

uint32_t GetViewPlace(uint32_t view) {
  uint32_t place = 0;
  while (place + 1 < kViewCount && kViews[place] != view) {
    ++place;
  }
  return place;
}

uint32_t GetNextView(uint32_t view) {
  uint32_t next = view;
  do {
    next = kViews[(GetViewPlace(next) + 1) % kViewCount];
  } while (IsOwn(next) && next != choice.own);
  return next;
}

Shape GetShape(uint32_t view, float zoom) {
  switch (view) {
    case kCloseUp:
      return {.position = {settings::close_distance.GetFloat()}};
    case kShoulder:
      return {.position = {1.9f, 0.05f, 0.45f}};
    case kFirstPerson:
      return {.position = {0.6f}, .eye = 1.0f};
    case kSecondPerson:
      return {.position = {2.5f}, .turn = reeot::kPi};
    case kFar:
      return {.position = {settings::far_distance.GetFloat()}};
    case kAbove:
      return {.position = {7.0f}, .tilt = -50.0f * kDegrees};
    case kOnePosition:
      return {.position = choice.one};
    case kTwoPositions:
      return {.position = {
                  reeot::Lerp(choice.regular.distance, choice.close.distance, zoom),
                  reeot::Lerp(choice.regular.height, choice.close.height, zoom),
                  reeot::Lerp(choice.regular.side, choice.close.side, zoom),
              }};
    default:
      return {};
  }
}

}  // namespace camera