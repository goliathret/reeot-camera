// Plays the animations of the hero in the pause menu

#pragma once

#include <reeot/reeot.hpp>

#include "clip_names.h"
#include "controls.h"

namespace camera {

class Player {
 public:
  struct Entry {
    uint16_t clip;
    uint8_t copy;  // 2 for the second one with the same name
    float duration;
  };

  void Open(reeot::engine::Object object, Hero hero);
  void Update(bool is_list_open, float seconds);
  void Hide();

  bool IsReady() const { return is_ready_; }
  ClipGroup GetGroup() const { return group_; }
  uint32_t GetCount() const { return count_[size_t(group_)]; }
  uint32_t GetChosen() const { return chosen_[size_t(group_)]; }
  const Entry& Get(uint32_t place) const { return entries_[first_[size_t(group_)] + place]; }
  static reeot::Text WriteName(const Entry& entry, char* buffer, uint32_t size);

  bool IsShown() const { return shown_ >= 0; }  // if not, he has his own pose
  bool IsPlaying() const { return is_playing_; }
  const Entry& GetShown() const { return entries_[shown_]; }
  float GetTime() const { return time_; }
  float GetSpeed() const { return speed_; }

 private:
  void Fill();
  void Choose(int step);
  void ChooseGroup(int step);
  void Show(uint32_t entry);
  void ReadControls(float seconds);
  void Advance(bool is_list_open, float seconds);

  static constexpr uint32_t kMostEntries = 1024;
  static constexpr size_t kGroups = size_t(ClipGroup::kCount);

  reeot::engine::Object object_ = reeot::engine::kNoObject;
  Hero hero_ = Hero::kAmazing;
  bool is_ready_ = false;

  Entry entries_[kMostEntries];  // those of a group are together
  uint32_t first_[kGroups] = {};
  uint32_t count_[kGroups] = {};
  uint32_t chosen_[kGroups] = {};
  ClipGroup group_ = ClipGroup::kGround;

  int32_t shown_ = -1;
  int32_t wanted_ = -1;
  float wanted_wait_ = 0.0f;
  float time_ = 0.0f;
  float speed_ = 1.0f;
  float held_ = 0.0f;
  bool is_playing_ = false;

  controls::Repeater previous_{controls::previous};
  controls::Repeater next_{controls::next};
  controls::Repeater previous_group_{controls::previous_group};
  controls::Repeater next_group_{controls::next_group};
};

}  // namespace camera
