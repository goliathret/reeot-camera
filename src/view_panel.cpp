#include "view_panel.h"

#include "choice.h"
#include "style.h"

namespace camera {
namespace {

constexpr Rect kViewList = {0.035f, 0.19f, kSide, 0.535f};
constexpr float kRowsTop = 0.06f;  // from the top of the panel
constexpr float kRow = 0.044f;
constexpr float kOwnTop = 0.05f;  // more for the heading of his own two
constexpr float kSlots = 0.055f;
constexpr float kMotion = 0.05f;

float GetRowTop(float place) {
  const float own = Clamp(place - float(GetViewPlace(kOnePosition)) + 1.0f, 0.0f, 1.0f);
  return kViewList.y + kRowsTop + place * kRow + own * kOwnTop;
}

void WriteDistance(uint32_t view, const Rect& rect, float solid) {
  char text[32];
  if (view == kOnePosition) {
    Print(reeot::Format(text, "{:.1f} m", choice.one.distance), rect,
          {Fade(kQuiet, solid), kSmall, kReeotTextRight});
  } else if (view == kTwoPositions) {
    Print(reeot::Format(text, "{:.1f} / {:.1f} m", choice.regular.distance, choice.close.distance),
          rect, {Fade(kQuiet, solid), kSmall, kReeotTextRight});
  }
}

}  // namespace

void ViewPanel::Draw(bool is_close, float shown, float seconds) {
  const uint32_t chosen = GetViewPlace(choice.view);
  if (row_.value < 0.0f) {
    row_.Jump(float(chosen));
  }
  row_.target = float(chosen);
  slots_.target = choice.view == kTwoPositions ? 1.0f : 0.0f;
  slot_.target = is_close ? 1.0f : 0.0f;
  row_.Update(seconds, kMotion);
  slots_.Update(seconds, kMotion);
  slot_.Update(seconds, kMotion);
  if (shown <= 0.0f) {
    return;
  }

  Rect panel = Move(kViewList, (shown - 1.0f) * 0.05f, 0.0f);
  panel.height += kSlots * slots_.value;
  const float left = panel.x + kPad;
  const float width = panel.width - 2.0f * kPad;
  DrawPanel(panel, shown);
  Icon(kReeotIconOrbit, left + 0.011f, panel.y + 0.0325f, 0.042f, Fade(kAccent, shown));
  PrintHeading("VIEWS", "{previous} {next}", left, panel.y + 0.0075f, width, shown);

  const float mark_y = GetRowTop(row_.value);
  Box({panel.x + 0.007f, mark_y, panel.width - 0.014f, kRow}, Fade(kMark, shown), 0.008f);
  Box({panel.x + 0.007f, mark_y + 0.009f, 0.0022f, kRow - 0.018f}, Fade(kAccent, shown));
  for (uint32_t i = 0; i < kViewCount; ++i) {
    const float near = Clamp(1.0f - reeot::Abs(float(i) - row_.value), 0.0f, 1.0f);
    const float solid = shown * reeot::Lerp(0.72f, 1.0f, near);
    const float y = GetRowTop(float(i));
    Print(GetViewName(kViews[i]), {left, y, width, kRow}, {Fade(kWhite, solid), 0.9f});
    WriteDistance(kViews[i], {left + width * 0.5f, y, width * 0.5f, kRow}, solid);
  }

  const float heading = GetRowTop(float(GetViewPlace(kOnePosition))) - 0.039f;
  Box({left, heading - 0.004f, width, 0.0016f}, Fade(kLine, shown));
  Print("My Camera", {left, heading, width, 0.036f}, {Fade(kAccent, shown), kSmall});

  // Which one of the two positions the player adjusts
  const float open = shown * Ease(slots_.value * 2.0f - 1.0f);
  if (open <= 0.0f) {
    return;
  }
  constexpr float kArrow = 0.024f;
  const float y = GetRowTop(float(kViewCount - 1)) + kRow + 0.008f;
  const float half = (width - 2.0f * kArrow) * 0.5f;
  Print("{previous_group}", {left, y, kArrow, 0.042f}, {Fade(kWhite, open), 0.9f});
  Print("{next_group}", {left + width - kArrow, y, kArrow, 0.042f},
        {Fade(kWhite, open), 0.9f, kReeotTextRight});
  Box({left + kArrow + half * slot_.value, y, half, 0.042f}, Fade(kMark, open), 0.008f);
  Print("Regular", {left + kArrow, y, half, 0.042f},
        {Fade(is_close ? kQuiet : kWhite, open), kSmall, kReeotTextCenter});
  Print("Zoomed In", {left + kArrow + half, y, half, 0.042f},
        {Fade(is_close ? kWhite : kQuiet, open), kSmall, kReeotTextCenter});
}

}  // namespace camera