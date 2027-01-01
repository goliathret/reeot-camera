#include "player.h"

#include "settings.h"

namespace camera {

using reeot::Text;

void Player::Open(reeot::engine::Object object, Hero hero) {
  if (hero != hero_) {
    for (uint32_t& chosen : chosen_) {
      chosen = 0;
    }
  }
  object_ = object;
  hero_ = hero;
  is_ready_ = false;
  speed_ = 1.0f;
  Hide();
}

void Player::Update(bool is_list_open, float seconds) {
  if (!is_ready_) {
    if (is_list_open) {
      Fill();
    }
    return;
  }
  if (is_list_open) {
    ReadControls(seconds);
  }
  if (wanted_ >= 0) {
    wanted_wait_ -= seconds;
    if (wanted_wait_ <= 0.0f) {
      Show(uint32_t(wanted_));
    }
  }
  if (!IsShown()) {
    return;
  }
  Advance(is_list_open, seconds);
  if (!reeot::picture::ShowClip(object_, GetShown().clip, time_)) {
    Hide();
  }
}

void Player::Hide() {
  shown_ = -1;
  wanted_ = -1;
  is_playing_ = false;
  reeot::picture::HideClip();
}

Text Player::WriteName(const Entry& entry, char* buffer, uint32_t size) {
  char name[64];
  float duration;
  char words[64];
  const Text shown =
      WriteClipName(reeot::picture::GetClip(entry.clip, name, duration), words, sizeof(words));
  char whole[80];
  const Text result = entry.copy > 1 ? reeot::Format(whole, "{} ({})", shown, entry.copy)
                                     : reeot::Format(whole, "{}", shown);
  const uint32_t length = reeot::Min(result.GetSize(), size);
  for (uint32_t i = 0; i < length; ++i) {
    buffer[i] = result[i];
  }
  return {buffer, length};
}

void Player::Fill() {
  const int32_t found = reeot::picture::FindClips(
      object_, hero_ == Hero::k2099 ? "BaseHero Base2099 BaseGameplay"
                                    : "BaseHero BaseAmazing BaseGameplay");
  if (found < 0) {
    return;  // still looking
  }
  is_ready_ = true;
  uint32_t filled = 0;
  for (size_t group = 0; group < kGroups; ++group) {
    first_[group] = filled;
    char last[64];
    Text last_name;
    uint8_t copy = 1;
    for (int32_t clip = 0; clip < found && filled < kMostEntries; ++clip) {
      char name[64];
      float duration;
      const Text full = reeot::picture::GetClip(uint32_t(clip), name, duration);
      if (!IsClipOf(hero_, full) || GetClipGroup(full) != ClipGroup(group)) {
        continue;
      }
      char words[64];
      const Text shown = WriteClipName(full, words, sizeof(words));
      copy = shown == last_name ? uint8_t(copy + 1) : uint8_t(1);
      for (uint32_t i = 0; i < shown.GetSize(); ++i) {
        last[i] = shown[i];
      }
      last_name = {last, shown.GetSize()};
      entries_[filled++] = {uint16_t(clip), copy, duration};
    }
    count_[group] = filled - first_[group];
    chosen_[group] = count_[group] == 0 ? 0 : reeot::Min(chosen_[group], count_[group] - 1);
  }
  if (GetCount() == 0) {
    ChooseGroup(1);
  }
}

void Player::Choose(int step) {
  const uint32_t count = GetCount();
  if (count == 0) {
    return;
  }
  uint32_t& chosen = chosen_[size_t(group_)];
  chosen = uint32_t(int(chosen) + step + int(count)) % count;
  // Each one comes from a file, so running through the list only the last one shows
  wanted_ = int32_t(first_[size_t(group_)] + chosen);
  wanted_wait_ = 0.12f;
}

void Player::ChooseGroup(int step) {
  size_t group = size_t(group_);
  for (size_t i = 0; i < kGroups; ++i) {
    group = size_t(int(group) + step + int(kGroups)) % kGroups;
    if (count_[group] != 0) {
      group_ = ClipGroup(group);
      break;
    }
  }
}

void Player::Show(uint32_t entry) {
  shown_ = int32_t(entry);
  wanted_ = -1;
  time_ = 0.0f;
  is_playing_ = true;
}

void Player::ReadControls(float seconds) {
  if (previous_.Update(seconds)) {
    Choose(-1);
  }
  if (next_.Update(seconds)) {
    Choose(1);
  }
  if (previous_group_.Update(seconds)) {
    ChooseGroup(-1);
  }
  if (next_group_.Update(seconds)) {
    ChooseGroup(1);
  }
  if (controls::play.IsPressed() && GetCount() != 0) {
    const uint32_t entry = first_[size_t(group_)] + GetChosen();
    if (shown_ != int32_t(entry)) {
      Show(entry);
    } else {
      is_playing_ = !is_playing_;
      if (is_playing_ && time_ >= GetShown().duration) {
        time_ = 0.0f;
      }
    }
  }
  if (controls::own_pose.IsPressed()) {
    Hide();
  }
  if (controls::slow.IsPressed()) {
    speed_ = speed_ > 0.75f ? 0.5f : speed_ > 0.4f ? 0.25f : speed_ > 0.2f ? 0.1f : 1.0f;
  }
}

void Player::Advance(bool is_list_open, float seconds) {
  constexpr float kPicture = 1.0f / 30.0f;
  const float duration = GetShown().duration;
  const int step =
      is_list_open ? int(controls::forward.IsHeld()) - int(controls::back.IsHeld()) : 0;
  if (step != 0) {
    is_playing_ = false;
    if (controls::forward.IsPressed() || controls::back.IsPressed()) {
      held_ = 0.0f;
      time_ += float(step) * kPicture;
    }
    held_ += seconds;
    if (held_ > 0.3f) {
      time_ += float(step) * 0.5f * seconds;
    }
    time_ = time_ < 0.0f ? duration : time_ > duration ? 0.0f : time_;
  } else if (is_playing_) {
    time_ += seconds * speed_;
    if (time_ >= duration) {
      is_playing_ = settings::repeat.IsOn();
      time_ = is_playing_ ? reeot::Mod(time_, duration) : duration;
    }
  }
}

}  // namespace camera
