// What the pause menu entry draws: the tab with the animations, the views, the camera, the data and
// the buttons

#pragma once

#include <reeot/reeot.hpp>

#include "motion.h"
#include "player.h"
#include "rig.h"
#include "tracker.h"
#include "view_panel.h"

namespace camera {

class Display {
 public:
  void Open(const HeroData& hero);
  void Draw(const Rig& rig, const Player& player, bool is_close, bool is_list_open, float seconds);

  void SwitchHidden();  // first the data, then everything
  void SwitchData();

 private:
  void DrawTab(const Player& player, bool is_list_open, float seconds);
  void DrawList(const Player& player, const reeot::screen::Rect& panel, float shown, float seconds);
  void DrawCamera(const Rig& rig, float seconds);
  void DrawData(const Rig& rig);
  void DrawTimeline(const Player& player);
  void DrawButtons(const Rig& rig, const Player& player, bool is_list_open);

  ViewPanel views_;
  bool is_hidden_ = false;
  bool has_data_ = true;
  HeroData hero_;
  Follower shown_;
  Follower open_;
  Follower data_;
  Follower timeline_;
  Follower lock_;
  Follower row_;
  Follower top_;
  ClipGroup group_ = ClipGroup::kCount;
  float group_fade_ = 1.0f;
};

}  // namespace camera
