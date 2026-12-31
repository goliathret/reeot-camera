// The names of the animations, and words for the list out of them

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

enum class Hero : uint8_t { k2099 = 0, kAmazing = 1 };  // As the game counts them

enum class ClipGroup : uint8_t {
  kGround,
  kWall,
  kAir,
  kWeb,
  kGroundFight,
  kAirFight,
  kWebShot,
  kEvade,
  kHurt,
  kOther,
  kCount
};

reeot::Text GetGroupName(ClipGroup group);
ClipGroup GetClipGroup(reeot::Text name);
bool IsClipOf(Hero hero, reeot::Text name);

constexpr bool IsDigit(char c) {
  return c >= '0' && c <= '9';
}

// "SMA_Mov_Ground_RunFootLeft_2_Idle#Anim" becomes "Run Foot Left to Idle"
reeot::Text WriteClipName(reeot::Text name, char* buffer, uint32_t size);
reeot::Text WriteWords(reeot::Text name, char* buffer, uint32_t size);

}  // namespace camera
