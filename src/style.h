// How the panels of the pause menu entry look

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

using reeot::Text;
using reeot::screen::Box;
using reeot::screen::Color;
using reeot::screen::Fade;
using reeot::screen::Icon;
using reeot::screen::Print;
using reeot::screen::Rect;

inline constexpr Color kLine = 0xFFFFFF22;
inline constexpr Color kAccent = 0x38B6FFFF;
inline constexpr Color kMark = 0x38B6FF3C;
inline constexpr Color kWhite = 0xFFFFFFFF;
inline constexpr Color kQuiet = 0xA9B7C6FF;

inline constexpr float kSide = 0.225f;  // the panels at the left and the right
inline constexpr float kPad = 0.014f;
inline constexpr float kSmall = 0.8f;

constexpr Rect Move(Rect rect, float x, float y) {
  rect.x += x;
  rect.y += y;
  return rect;
}

// The bar of the panel is above the rect
inline void DrawPanel(const Rect& rect, float shown) {
  constexpr float kBar = reeot::screen::kPanelBar;
  reeot::screen::Panel({rect.x, rect.y - kBar, rect.width, rect.height + kBar}, shown);
}

// A title behind an icon, and its buttons at the right
inline void PrintHeading(Text title, Text buttons, float x, float y, float width, float shown) {
  constexpr float kIcon = 0.028f;
  constexpr float kButtons = 0.056f;
  Print(title, {x + kIcon, y, width - kIcon - kButtons, 0.05f},
        {Fade(kWhite, shown), 1.0f, kReeotTextTitle});
  Print(buttons, {x + width - kButtons, y, kButtons, 0.05f},
        {Fade(kWhite, shown), 0.9f, kReeotTextRight});
}

}  // namespace camera