// The views, and which one the player has

#pragma once

#include "motion.h"

namespace camera {

// The numbers are in the saved data
enum View : uint32_t {
  kNormal,
  kCloseUp,
  kFirstPerson,
  kSecondPerson,
  kFar,
  kOnePosition,
  kTwoPositions,
  kShoulder,
  kAbove,
  kViewCount
};

// The order in the pause menu entry. The last two are the player's own
constexpr uint32_t kViews[kViewCount] = {kNormal,       kCloseUp,     kShoulder,
                                         kFirstPerson,  kSecondPerson, kFar,
                                         kAbove,        kOnePosition, kTwoPositions};

// Where the camera is, from the point it looks at
struct Position {
  float distance = 6.0f;
  float height = 0.0f;
  float side = 0.0f;

  bool operator==(const Position&) const = default;
};

struct Choice {
  uint32_t view = kNormal;
  uint32_t own = kNormal;  // the one of his own two that he set last
  Position one = {3.0f};
  Position regular = {6.0f};  // the two positions
  Position close = {1.5f};
};
extern Choice choice;

void LoadChoice();
void SetView(uint32_t view);

constexpr bool IsOwn(uint32_t view) {
  return view == kOnePosition || view == kTwoPositions;
}
Position& GetOwnPosition(bool is_close);
Position Limit(const Position& position);
bool CanKeep(uint32_t view);  // as One Position

reeot::Text GetViewName(uint32_t view);
uint32_t GetViewPlace(uint32_t view);
uint32_t GetNextView(uint32_t view);  // while you play

// How a view shows him
struct Shape {
  Position position;
  float eye = 0.0f;   // 1 is in his head
  float turn = 0.0f;  // around him
  float tilt = 0.0f;
};
Shape GetShape(uint32_t view, float zoom);  // from the first of the two positions to the second

}  // namespace camera