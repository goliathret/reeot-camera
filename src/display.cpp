#include "display.h"

#include "choice.h"
#include "lock.h"
#include "scene.h"
#include "settings.h"
#include "style.h"
#include "view.h"

namespace camera {
namespace {

constexpr Rect kTab = {0.035f, 0.09f, kSide, 0.065f};  // closed
constexpr Rect kList = {0.035f, 0.09f, 0.27f, 0.62f};  // open
constexpr Rect kCamera = {0.965f - kSide, 0.09f, kSide, 0.165f};
constexpr Rect kData = {0.965f - kSide, 0.29f, kSide, 0.57f};
constexpr Rect kTimeline = {0.27f, 0.745f, 0.46f, 0.115f};
constexpr Rect kButtons = {0.035f, 0.9f, 0.93f, 0.055f};

}  // namespace

void Display::Open(const HeroData& hero) {
  hero_ = hero;
  is_hidden_ = false;
  has_data_ = settings::show_data.IsOn();
  shown_ = open_ = data_ = timeline_ = lock_ = {};
  views_ = {};
  group_ = ClipGroup::kCount;
}

void Display::SwitchHidden() {
  if (is_hidden_) {
    is_hidden_ = false;
    has_data_ = true;
  } else if (has_data_) {
    has_data_ = false;
  } else {
    is_hidden_ = true;
  }
}

void Display::SwitchData() {
  has_data_ = is_hidden_ || !has_data_;
  is_hidden_ = false;
}

void Display::Draw(const Rig& rig, const Player& player, bool is_close, bool is_list_open,
                   float seconds) {
  constexpr float kFadeTime = 0.09f;
  shown_.target = is_hidden_ ? 0.0f : 1.0f;
  open_.target = is_list_open ? 1.0f : 0.0f;
  timeline_.target = is_list_open && player.IsShown() ? 1.0f : 0.0f;
  data_.target = has_data_ ? 1.0f : 0.0f;
  shown_.Update(seconds, kFadeTime);
  open_.Update(seconds, kFadeTime);
  data_.Update(seconds, kFadeTime);
  timeline_.Update(seconds, kFadeTime);
  if (shown_.value <= 0.0f) {
    return;
  }
  DrawTab(player, is_list_open, seconds);
  views_.Draw(is_close, shown_.value * Ease(1.0f - 2.5f * open_.value), seconds);
  DrawCamera(rig, seconds);
  DrawData(rig);
  DrawTimeline(player);
  DrawButtons(rig, player, is_list_open);
}

void Display::DrawTab(const Player& player, bool is_list_open, float seconds) {
  const float shown = shown_.value;
  const float open = open_.value;
  const Rect panel = {kTab.x + (shown - 1.0f) * 0.05f, kTab.y,
                      reeot::Lerp(kTab.width, kList.width, open),
                      reeot::Lerp(kTab.height, kList.height, open)};
  const float left = panel.x + kPad;
  const float width = panel.width - 2.0f * kPad;
  DrawPanel(panel, shown);
  Icon(kReeotIconFigure, left + 0.011f, 0.1225f, 0.042f, Fade(kAccent, shown));
  PrintHeading("ANIMATIONS", "{animations}", left, 0.0975f, width, shown);
  if (open > 0.5f) {
    DrawList(player, panel, shown * Ease(open * 2.0f - 1.0f), seconds);
  } else if (!is_list_open) {
    group_ = ClipGroup::kCount;
  }
}

void Display::DrawList(const Player& player, const Rect& panel, float shown, float seconds) {
  constexpr float kRowsTop = 0.24f;
  constexpr float kRowHeight = 0.05f;
  constexpr int kRows = 9;
  const float left = panel.x + kPad;
  const float width = panel.width - 2.0f * kPad;
  const int count = int(player.GetCount());
  if (!player.IsReady() || count == 0) {
    Print(player.IsReady() ? "He has none here" : "Looking through the game ...",
          {left, 0.175f, width, 0.045f}, {Fade(kQuiet, shown), kSmall});
    return;
  }
  char text[96];
  Print("{previous_group}", {left, 0.175f, 0.03f, 0.045f}, {Fade(kWhite, shown), 1.0f});
  Print(reeot::Format(text, "{}  {} / {}", GetGroupName(player.GetGroup()), player.GetChosen() + 1,
                      count),
        {left + 0.03f, 0.175f, width - 0.06f, 0.045f},
        {Fade(kAccent, shown), 1.0f, kReeotTextCenter});
  Print("{next_group}", {left + width - 0.03f, 0.175f, 0.03f, 0.045f},
        {Fade(kWhite, shown), 1.0f, kReeotTextRight});
  Box({left, 0.228f, width, 0.0016f}, Fade(kLine, shown));

  const float last_top = reeot::Max(float(count - kRows), 0.0f);
  row_.target = float(player.GetChosen());
  top_.target = Clamp(row_.target - float(kRows / 2), 0.0f, last_top);
  if (group_ != player.GetGroup()) {
    group_ = player.GetGroup();
    group_fade_ = 0.0f;
    row_.Jump(row_.target);
    top_.Jump(top_.target);
  }
  row_.Update(seconds, 0.05f);
  top_.Update(seconds, 0.05f);
  group_fade_ = reeot::Min(group_fade_ + seconds * 6.0f, 1.0f);
  const float fade = shown * Ease(group_fade_);

  // Nothing cuts the rows off at the top and the bottom, so they fade
  const auto get_edge = [&](float row) {
    return Ease(reeot::Min(row - top_.value + 1.0f, float(kRows) - (row - top_.value)));
  };
  const float mark_y = kRowsTop + (row_.value - top_.value) * kRowHeight;
  Box({panel.x + 0.007f, mark_y, panel.width - 0.024f, kRowHeight},
      Fade(kMark, fade * get_edge(row_.value)), 0.008f);
  Box({panel.x + 0.007f, mark_y + 0.01f, 0.0022f, kRowHeight - 0.02f},
      Fade(kAccent, fade * get_edge(row_.value)));

  const int first = int(reeot::Floor(top_.value));
  for (int i = reeot::Max(first, 0); i <= first + kRows && i < count; ++i) {
    const Player::Entry& entry = player.Get(uint32_t(i));
    const float near = Clamp(1.0f - reeot::Abs(float(i) - row_.value), 0.0f, 1.0f);
    const float solid = fade * get_edge(float(i)) * reeot::Lerp(0.72f, 1.0f, near);
    const float y = kRowsTop + (float(i) - top_.value) * kRowHeight;
    const bool is_shown = player.IsShown() && player.GetShown().clip == entry.clip;
    Print(Player::WriteName(entry, text, sizeof(text)), {left, y, width - 0.052f, kRowHeight},
          {Fade(is_shown ? kAccent : kWhite, solid), 0.9f});
    char seconds_text[16];
    Print(reeot::Format(seconds_text, "{:.1f} s", entry.duration),
          {left + width - 0.052f, y, 0.044f, kRowHeight},
          {Fade(kQuiet, solid), kSmall, kReeotTextRight});
  }

  if (count > kRows) {
    const float all = kRowHeight * float(kRows);
    const float height = reeot::Max(all * float(kRows) / float(count), 0.03f);
    const float x = panel.x + panel.width - 0.01f;
    Box({x, kRowsTop, 0.0025f, all}, Fade(kLine, shown));
    Box({x, kRowsTop + (all - height) * top_.value / last_top, 0.0025f, height},
        Fade(kAccent, shown));
  }
}

void Display::DrawCamera(const Rig& rig, float seconds) {
  constexpr float kUpper = 0.115f;
  const float shown = shown_.value;
  const Rect panel = Move(kCamera, (1.0f - shown) * 0.05f, 0.0f);
  DrawPanel(panel, shown);
  Icon(rig.IsFree() ? kReeotIconFree : kReeotIconOrbit, panel.x + 0.03f, panel.y + kUpper * 0.5f,
       0.066f, Fade(kAccent, shown));

  const bool is_own = IsOwn(GetShownView()) && !rig.IsFree();
  const Rect hint = {panel.x + kPad, panel.y + kUpper, panel.width - 2.0f * kPad,
                     panel.height - kUpper};
  Box({hint.x, hint.y, hint.width, 0.0016f}, Fade(kLine, shown));
  const bool is_elsewhere = !now.is_in_play && !now.is_in_scene;
  Print(is_elsewhere && (rig.IsHeld() || is_own) ? "Begins when he can move again"
        : rig.IsEye() && now.is_in_scene         ? "Begins when this scene is over"
        : rig.IsHeld() ? (now.is_in_scene || IsInReach(rig.GetView().place)
                              ? "Stays here when you play on"
                              : "Too far away from him to stay")
        : rig.IsFree() ? "{RS} Look   {LS} Fly   {raise} {lower} Height"
        : rig.IsEye()  ? "{RS} Look"
                       : "{RS} Turn   {LS} Zoom   {raise} {lower} Height",
        hint, {Fade(kWhite, shown), kSmall, kReeotTextCenter});

  const float left = panel.x + 0.058f;
  const float width = panel.width - 0.058f - kPad;
  Print(rig.IsHeld()   ? "Locked Here"
        : rig.IsFree() ? "Free Camera"
                       : GetViewName(GetShownView()),
        {left, panel.y + 0.012f, width, 0.047f}, {Fade(kWhite, shown), 1.0f});
  char text[48];
  Print(rig.IsFree() ? reeot::Format(text, "{:.1f} m/s", rig.GetFlySpeed())
                     : reeot::Format(text, rig.IsAtWall() ? "{:.1f} m, at a wall" : "{:.1f} m",
                                     rig.GetDistance()),
        {left, panel.y + 0.058f, width - 0.03f, 0.042f},
        {Fade(kQuiet, rig.IsHeld() || rig.IsEye() ? 0.0f : shown), kSmall});

  const bool is_locked = rig.IsHeld() || is_own;
  lock_.target = is_locked ? 1.0f : 0.0f;
  lock_.Update(seconds, 0.08f);
  const float jump = 4.0f * lock_.value * (1.0f - lock_.value);
  Icon(is_locked ? kReeotIconLock : kReeotIconUnlock, panel.x + panel.width - 0.024f,
       panel.y + kUpper * 0.5f, 0.046f + jump * 0.014f,
       Fade(is_locked ? kAccent : kQuiet, shown));
}

void Display::DrawData(const Rig& rig) {
  constexpr float kRow = 0.0385f;
  constexpr float kGap = 0.01f;
  const float shown = shown_.value * data_.value;
  if (shown <= 0.0f) {
    return;
  }
  const Rect panel = Move(kData, (1.0f - shown) * 0.05f, 0.0f);
  DrawPanel(panel, shown);

  const float left = panel.x + kPad;
  const float width = panel.width - 2.0f * kPad;
  float y = panel.y + 0.012f;
  const auto part = [&](Text name) {
    Print(name, {left, y, width, kRow}, {Fade(kAccent, shown), kSmall});
    y += kRow;
    Box({left, y, width, 0.0016f}, Fade(kLine, shown));
    y += 0.004f;
  };
  const auto row = [&](Text name, Text value) {
    Print(name, {left, y, width * 0.5f, kRow}, {Fade(kQuiet, shown), kSmall});
    Print(value, {left + width * 0.25f, y, width * 0.75f, kRow},
          {Fade(kWhite, shown), kSmall, kReeotTextRight});
    y += kRow;
  };
  char text[64];
  const auto place = [&](const Vector& at) {
    row("X  Y  Z", reeot::Format(text, "{:.1f}   {:.1f}   {:.1f}", at.x, at.y, at.z));
  };

  part("Area");
  const AreaData& area = GetArea();
  if (area.name_size > 0) {
    row(area.is_2099 ? "2099" : "Present", area.GetName());
    row(reeot::Format(text, "Session {}{}", area.session, Text(&area.part, area.part ? 1 : 0)), "");
    y -= kRow;
    row("", area.number > 0 ? reeot::Format(text, "Section {}", area.number) : Text("Challenge"));
  } else {
    row("Not known yet", "");
  }

  y += kGap;
  part("Hero");
  place(hero_.place);
  row("Facing", reeot::Format(text, "{:.0f} deg", hero_.facing));
  row("Speed", reeot::Format(text, "{:.1f} m/s", hero_.speed));
  row("Above Floor",
      hero_.has_floor ? reeot::Format(text, "{:.1f} m", hero_.above_floor) : Text("-"));
  row("Action", hero_.action);
  if (hero_.full_health > 0) {
    row("Health", reeot::Format(text, "{} / {}", hero_.health, hero_.full_health));
    const float full = reeot::Min(float(hero_.health) / float(hero_.full_health), 1.0f);
    Box({left, y, width, 0.006f}, Fade(kLine, shown));
    Box({left, y, width * full, 0.006f}, Fade(kAccent, shown));
    y += 0.006f;
  }

  y += kGap;
  part("Camera");
  const reeot::picture::View& view = rig.GetView();
  place(view.place);
  const float turn = GetYaw(view.forward) / kDegrees;
  const float tilt = GetPitch(view.forward) / kDegrees;
  row("Turn / Tilt",
      reeot::Format(text, "{:.0f} / {:.0f} deg", turn < 0.0f ? turn + 360.0f : turn, tilt));
}

void Display::DrawTimeline(const Player& player) {
  const float shown = shown_.value * timeline_.value;
  if (shown <= 0.0f || !player.IsShown()) {
    return;
  }
  const Rect panel = Move(kTimeline, 0.0f, (1.0f - shown) * 0.05f);
  DrawPanel(panel, shown);
  const float middle = panel.y + panel.height * 0.5f;
  Icon(kReeotIconDisc, panel.x + 0.036f, middle, 0.078f, Fade(kAccent, shown));
  Icon(player.IsPlaying() ? kReeotIconPause : kReeotIconPlay, panel.x + 0.036f, middle, 0.04f,
       Fade(0x05090FFF, shown));

  const Player::Entry& entry = player.GetShown();
  const float left = panel.x + 0.07f;
  const float width = panel.width - 0.07f - kPad;
  char text[96];
  Print(Player::WriteName(entry, text, sizeof(text)),
        {left, panel.y + 0.012f, width - 0.15f, 0.047f}, {Fade(kWhite, shown), 1.0f});
  char numbers[64];
  Print(player.GetSpeed() < 1.0f
            ? reeot::Format(numbers, "{:.2g}x   {:.2f} / {:.2f} s", player.GetSpeed(),
                            player.GetTime(), entry.duration)
            : reeot::Format(numbers, "{:.2f} / {:.2f} s", player.GetTime(), entry.duration),
        {left + width - 0.15f, panel.y + 0.012f, 0.15f, 0.047f},
        {Fade(kQuiet, shown), kSmall, kReeotTextRight});

  constexpr float kThick = 0.007f;
  const float done = Clamp(player.GetTime() / entry.duration, 0.0f, 1.0f);
  const float y = panel.y + 0.081f;
  Box({left, y - kThick * 0.5f, width, kThick}, Fade(kLine, shown));
  Box({left, y - kThick * 0.5f, width * done, kThick}, Fade(kAccent, shown));
  Icon(kReeotIconDisc, left + width * done, y, 0.026f, Fade(kWhite, shown));
}

void Display::DrawButtons(const Rig& rig, const Player& player, bool is_list_open) {
  const float shown = shown_.value;
  const Rect panel = Move(kButtons, 0.0f, (1.0f - shown) * 0.05f);
  DrawPanel(panel, shown);
  // What moves the camera stands in its own panel, and the arrows beside the lists
  Text left;
  Text right = "{step} Step by Step     {reset} Reset All     {hide} Hide     {BACK} Back";
  if (is_list_open) {
    right = "{reset} Reset All     {hide} Hide     {BACK} Back";
  }
  if (is_list_open) {
    left = !player.IsShown()    ? "{play} Play"
           : player.IsPlaying() ? "{play} Pause     {back} {forward} Step     {stop} His Own Pose"
                                : "{play} Play     {back} {forward} Step     {stop} His Own Pose";
  } else if (rig.IsFree()) {
    left = rig.IsHeld() ? "{free} Back to the View     {lock} Unlock"
                        : "{free} Back to the View     {lock} Lock Here";
  } else {
    left = CanKeep(choice.view) ? "{free} Free Camera     {lock} Keep as One Position"
                                : "{free} Free Camera";
  }
  const float x = panel.x + kPad;
  const float width = panel.width - 2.0f * kPad;
  constexpr float kPart = 0.66f;
  Print(left, {x, panel.y, width * kPart, panel.height}, {Fade(kWhite, shown), 0.9f});
  Print(right, {x + width * kPart, panel.y, width * (1.0f - kPart), panel.height},
        {Fade(kWhite, shown), 0.9f, kReeotTextRight});
}

}  // namespace camera
