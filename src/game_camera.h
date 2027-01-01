// The game's cameras. A manager for each hero blends them into one, which the lens shows

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

struct Rows {
  reeot::BigVector right;
  reeot::BigVector up;
  reeot::BigVector forward;
  reeot::BigVector place;
};
static_assert(sizeof(Rows) == 48);

inline Rows ToRows(const reeot::picture::View& view) {
  return {view.right, view.up, view.forward, view.place};
}
inline reeot::picture::View ToView(const Rows& rows) {
  return {rows.right, rows.up, rows.forward, rows.place};
}

namespace manager {

constexpr uint32_t kRows = 40;
constexpr uint32_t kActive = 1536;
constexpr uint32_t kHolder = 1544;  // the lens hangs on it
constexpr uint32_t kLens = 1548;
constexpr uint32_t kPriority = 1572;
constexpr uint32_t kLayer = 1576;
constexpr uint32_t kTransition = 1692;
constexpr uint32_t kHidden = 3308;  // things between him and the lens
constexpr uint32_t kFlags = 3364;
constexpr uint32_t kPlayer = 3368;
constexpr uint32_t kNoTransition = 1;

}  // namespace manager

// From the list of the hero
constexpr uint32_t kStandingStill = 4;
constexpr uint32_t kNormalCamera = 6;
uint32_t GetEntry(uint32_t machine, uint32_t camera);

// Scenes, falls, and what bosses do with him keep the camera of the game
bool IsInPlay(uint32_t manager, bool was_in_play);
bool IsInScene(uint32_t manager);  // and its camera may still be there after it

void SetHolder(uint32_t manager, const Rows& rows);

}  // namespace camera
