#include "tracker.h"

#include "clip_names.h"
#include "machine.h"
#include "motion.h"

namespace camera {
namespace {

using reeot::At;
using reeot::BigU16;
using reeot::BigU32;
using reeot::Text;
using reeot::Vector;
namespace function = reeot::function;

AreaData area;

// What he does, by the function that his state runs in each step
struct Action {
  uint32_t function;
  Text name;
};
constexpr Action kActions[] = {
    {function::eot_BaseHeroSM_UpdateIdle, "Standing"},
    {function::eot_BaseHeroSM_UpdateRun, "Running"},
    {function::eot_BaseHeroSM_UpdateForceWalkIdle, "Standing"},
    {function::eot_BaseHeroSM_UpdateForceWalkMove, "Walking"},
    {function::eot_BaseHeroSM_UpdateLedgeIdle, "On a Ledge"},
    {function::eot_BaseHeroSM_UpdateLedgeRun, "Along a Ledge"},
    {function::eot_BaseHeroSM_UpdateCrawlIdle, "On a Wall"},
    {function::eot_BaseHeroSM_UpdateCrawlMove, "Crawling"},
    {function::eot_BaseHeroSM_UpdateCrawlToRoof, "Climbing Up"},
    {function::eot_BaseHeroSM_UpdateCrawlToFloor, "Climbing Down"},
    {function::eot_BaseHeroSM_UpdateCrawlToJump, "Leaping Off"},
    {function::eot_BaseHeroSM_UpdateJump, "Jumping"},
    {function::eot_BaseHeroSM_UpdateJumpOut, "Leaping Off"},
    {function::eot_BaseHeroSM_UpdateJumpToWebSwing, "Into a Swing"},
    {function::eot_BaseHeroSM_UpdateDoubleJump, "Double Jump"},
    {function::eot_BaseHeroSM_UpdateFall, "Falling"},
    {function::eot_BaseHeroSM_UpdateHurtFall, "Falling"},
    {function::eot_BaseHeroSM_UpdateLand, "Landing"},
    {0x882CE8E8, "Web Zip"},
    {function::eot_BaseHeroSM_UpdateWebZipPerch, "Perching"},
    {0x882CF768, "Into a Swing"},
    {function::eot_BaseHeroSM_UpdateWebClimb, "On a Web"},
    {function::eot_BaseHeroSM_UpdateWebSwing, "Web Swinging"},
    {0x882D0990, "Out of a Swing"},
    {function::eot_BaseHeroSM_UpdateWebThrow, "Web Throw"},
    {function::eot_BaseHeroSM_UpdatePickUp, "Picking Up"},
    {function::eot_BaseHeroSM_UpdateExternalControl, "In a Scene"},
};

struct ActionRange {
  uint32_t first;
  uint32_t last;
  Text name;
};
constexpr ActionRange kActionRanges[] = {
    {0x882CBA68, 0x882CDDE7, "Hit"},
    {0x882F3348, 0x882F9FFF, "Fighting"},
};

Text FindAction(uint32_t machine) {
  constexpr Text kUnknown = "-";
  const uint32_t slot = machine != 0 ? uint32_t(At<BigU32>(machine, 20)) : 0;
  const uint32_t states = machine != 0 ? uint32_t(At<BigU32>(machine, 8)) : 0;
  if (slot == 0 || states == 0 || At<BigU16>(slot) >= At<BigU16>(machine, 16)) {
    return kUnknown;
  }
  const uint32_t update = At<BigU32>(states + At<BigU16>(slot) * 104 + 48);
  for (const Action& action : kActions) {
    if (action.function == update) {
      return action.name;
    }
  }
  for (const ActionRange& range : kActionRanges) {
    if (update >= range.first && update <= range.last) {
      return range.name;
    }
  }
  return kUnknown;
}

// "03A_SMA_010_Hallway" is Session 3A, Section 10, Hallway
void ReadArea(Text package) {
  AreaData next;
  uint32_t at = 0;
  const auto read_number = [&] {
    uint32_t value = 0;
    while (at < package.GetSize() && IsDigit(package[at])) {
      value = value * 10 + uint32_t(package[at++] - '0');
    }
    return value;
  };
  const auto skip_word = [&] {
    while (at < package.GetSize() && package[at] != '_') {
      ++at;
    }
    at = reeot::Min(at + 1, package.GetSize());
  };

  next.session = read_number();
  if (at < package.GetSize() && package[at] != '_') {
    next.part = package[at];
  }
  skip_word();
  skip_word();
  if (at < package.GetSize() && IsDigit(package[at])) {
    next.number = read_number();
    skip_word();
  } else if (at + 1 < package.GetSize() && package[at] == 'X' && package[at + 1] == 'X') {
    skip_word();
  }

  uint32_t end = package.GetSize();
  if (end >= at + 2 && package[end - 2] == '_' && package[end - 1] == 'T') {
    end -= 2;
  }
  if (end >= at + 2 && package[end - 2] == '9' && package[end - 1] == '9') {
    end -= 2;
    next.is_2099 = true;
  }
  const Text name(package.GetData() + at, end - at);
  next.name_size = WriteWords(name, next.name, sizeof(next.name)).GetSize();
  area = next;
}

}  // namespace

const AreaData& GetArea() {
  return area;
}

HeroData ReadHero(reeot::engine::Object hero) {
  HeroData data;
  data.place = reeot::engine::GetPosition(hero);
  data.speed = GetLength(reeot::engine::GetVelocity(hero));
  data.facing = GetYaw(reeot::engine::GetDirections(hero).front) / kDegrees;
  if (data.facing < 0.0f) {
    data.facing += 360.0f;
  }

  // His feet are often just inside the floor
  reeot::engine::Hit hit;
  data.has_floor = reeot::engine::Raycast(data.place + kUp * 0.3f, kUp * -200.0f, hit);
  if (data.has_floor) {
    data.above_floor = reeot::Max(data.place.y - hit.place.y, 0.0f);
  }

  // A second object keeps his health
  const reeot::engine::Object keeper = GetPlayer() < 2
                                           ? uint32_t(At<BigU32>(0x883EBDE0 + GetPlayer() * 204))
                                           : reeot::engine::kNoObject;
  if (reeot::engine::IsThere(keeper)) {
    data.health = reeot::engine::Ask(0x2E1EBE05, keeper);
    data.full_health = reeot::engine::Ask(0x7DFECF4A, keeper);
  }
  data.action = FindAction(GetMachine());
  return data;
}

REEOT_ON(kReeotEventSection) {
  ReadArea(text);
}

}  // namespace camera
