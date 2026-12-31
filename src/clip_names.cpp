#include "clip_names.h"

namespace camera {
namespace {

using reeot::Text;

constexpr char ToLower(char c) {
  return c >= 'A' && c <= 'Z' ? char(c + 32) : c;
}
constexpr char ToUpper(char c) {
  return c >= 'a' && c <= 'z' ? char(c - 32) : c;
}
constexpr bool IsUpper(char c) {
  return c >= 'A' && c <= 'Z';
}

bool IsEqual(Text a, Text b) {
  if (a.GetSize() != b.GetSize()) {
    return false;
  }
  for (uint32_t i = 0; i < a.GetSize(); ++i) {
    if (ToLower(a[i]) != ToLower(b[i])) {
      return false;
    }
  }
  return true;
}

Text GetBegin(Text text, uint32_t size) {
  return {text.GetData(), reeot::Min(size, text.GetSize())};
}
Text SkipBegin(Text text, uint32_t size) {
  const uint32_t skipped = reeot::Min(size, text.GetSize());
  return {text.GetData() + skipped, text.GetSize() - skipped};
}
bool Begins(Text text, Text with) {
  return IsEqual(GetBegin(text, with.GetSize()), with);
}

Text Take(Text& text, char until) {
  uint32_t end = 0;
  while (end < text.GetSize() && text[end] != until) {
    ++end;
  }
  const Text taken = GetBegin(text, end);
  text = SkipBegin(text, end + 1);
  return taken;
}

struct ClipName {
  Text hero;
  Text use;
  Text where;
  Text move;
  Text part;
};

bool IsPlace(Text text) {
  // The makers wrote one of them wrong
  constexpr Text kPlaces[] = {"Ground", "Gound", "Air", "Aerial", "Wall", "Web"};
  for (const Text& place : kPlaces) {
    if (IsEqual(text, place)) {
      return true;
    }
  }
  return false;
}

ClipName Split(Text name) {
  ClipName pieces;
  Text rest = name;
  Text move = Take(rest, '#');
  pieces.part = Take(rest, '#');

  pieces.hero = Take(move, '_');
  if (Begins(move, "2011_")) {
    move = SkipBegin(move, 5);
  }
  pieces.use = Take(move, '_');
  if (Begins(move, " ")) {
    move = SkipBegin(move, 1);
  }
  Text after = move;
  const Text where = Take(after, '_');
  if (IsPlace(where) && !after.IsEmpty()) {
    pieces.where = where;
    move = after;
  }
  pieces.move = move;

  // Some parts repeat the whole name. What is new in them begins after what is the same
  if (Begins(pieces.part, "SM")) {
    const Text whole = GetBegin(name, uint32_t(move.GetData() - name.GetData()) + move.GetSize());
    uint32_t same = 0;
    while (same < whole.GetSize() && same < pieces.part.GetSize() &&
           ToLower(whole[same]) == ToLower(pieces.part[same])) {
      ++same;
    }
    // Only whole words
    while (same > 0 && same < pieces.part.GetSize() && pieces.part[same - 1] != '_' &&
           pieces.part[same] != '_') {
      --same;
    }
    pieces.part = SkipBegin(pieces.part, same);
  }
  if (IsEqual(pieces.part, "Anim") || IsEqual(pieces.part, pieces.move)) {
    pieces.part = Text();
  }
  return pieces;
}

class Writer {
 public:
  Writer(char* buffer, uint32_t size) : buffer_(buffer), room_(size) {}

  void AddWords(Text text) {
    while (!text.IsEmpty()) {
      const Text word = Take(text, '_');
      if (GetSize() > 0 && (IsEqual(word, "tr") || IsEqual(word, "2"))) {
        for (const char* c = " to"; *c; ++c) {
          Add(*c);  // From one move to another: "Crawl_tr_Idle", "RunFootLeft_2_Idle"
        }
      } else {
        AddWord(word);
      }
    }
  }
  void AddWord(Text text) {
    char last = '_';
    for (uint32_t i = 0; i < text.GetSize(); ++i) {
      const char c = text[i];
      const char next = i + 1 < text.GetSize() ? text[i + 1] : '_';
      if (c == ' ') {
        last = '_';
        continue;
      }
      const bool is_small_next = next >= 'a' && next <= 'z';
      const bool begins = last == '_' || (IsDigit(c) && !IsDigit(last)) ||
                          (IsUpper(c) && (!IsUpper(last) || is_small_next));
      if (begins) {
        AddSpace();
      }
      // Capitals go on small, but a letter alone stays, as in "Combo A 01"
      Add(begins ? ToUpper(c) : ToLower(c));
      last = c;
    }
  }
  void Add(char c) {
    if (size_ < room_) {
      buffer_[size_++] = c;
    }
  }
  void AddSpace() {
    if (size_ > 0 && buffer_[size_ - 1] != ' ') {
      Add(' ');
    }
  }
  uint32_t GetSize() const { return size_; }
  Text GetText() const { return {buffer_, size_}; }

 private:
  char* buffer_;
  uint32_t room_;
  uint32_t size_ = 0;
};

bool Contains(Text text, Text word) {
  for (uint32_t i = 0; i + word.GetSize() <= text.GetSize(); ++i) {
    if (Begins(SkipBegin(text, i), word)) {
      return true;
    }
  }
  return false;
}

}  // namespace

Text WriteWords(Text name, char* buffer, uint32_t size) {
  Writer writer(buffer, size);
  writer.AddWords(name);
  return writer.GetText();
}

Text GetGroupName(ClipGroup group) {
  constexpr Text kNames[] = {"On the Ground", "On Walls",   "In the Air", "Web Swinging",
                             "Ground Combat", "Air Combat", "Web Shots",  "Evading",
                             "Getting Hurt",  "Other"};
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == size_t(ClipGroup::kCount));
  return kNames[size_t(group)];
}

bool IsClipOf(Hero hero, Text name) {
  Text rest = name;
  const Text owner = Take(rest, '_');
  if (Contains(name, "HUD")) {
    return false;
  }
  return IsEqual(owner, "SM") || IsEqual(owner, hero == Hero::k2099 ? "SM99" : "SMA");
}

ClipGroup GetClipGroup(Text name) {
  const ClipName pieces = Split(name);
  if (IsEqual(pieces.use, "Stun") || Contains(pieces.move, "Hurt") ||
      Contains(pieces.move, "Grabbed") || Contains(pieces.move, "Knockback") ||
      Contains(pieces.move, "Death")) {
    return ClipGroup::kHurt;
  }
  if (IsEqual(pieces.use, "Evade") || IsEqual(pieces.use, "Evd") ||
      Contains(pieces.move, "Evade")) {
    return ClipGroup::kEvade;
  }
  if (IsEqual(pieces.use, "WebShot") || Contains(pieces.move, "WebShot")) {
    return ClipGroup::kWebShot;
  }
  if (IsEqual(pieces.use, "Combat") || IsEqual(pieces.use, "WebGrab")) {
    return IsEqual(pieces.where, "Aerial") ? ClipGroup::kAirFight : ClipGroup::kGroundFight;
  }
  if (IsEqual(pieces.where, "Wall")) {
    return ClipGroup::kWall;
  }
  if (IsEqual(pieces.use, "Web")) {
    return ClipGroup::kWeb;
  }
  if (IsEqual(pieces.where, "Air")) {
    return ClipGroup::kAir;
  }
  if (IsEqual(pieces.use, "Mov") || IsEqual(pieces.use, "Def")) {
    return ClipGroup::kGround;
  }
  return ClipGroup::kOther;
}

Text WriteClipName(Text name, char* buffer, uint32_t size) {
  const ClipName pieces = Split(name);
  Writer writer(buffer, size);
  if (Begins(pieces.move, "End") || Begins(pieces.move, "Linker")) {
    writer.AddWords("Combo");  // They belong to one, but the name leaves that out
  }
  writer.AddWords(pieces.move);
  if (writer.GetSize() == 0) {
    writer.AddWords(pieces.use);
  }
  if (!pieces.part.IsEmpty()) {
    writer.AddSpace();
    writer.Add('-');
    writer.AddWords(pieces.part);
  }
  return writer.GetText();
}

}  // namespace camera
