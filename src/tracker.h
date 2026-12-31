// What the panel with the data shows

#pragma once

#include <reeot/reeot.hpp>

namespace camera {

struct AreaData {
  char name[48] = {};
  uint32_t name_size = 0;
  uint32_t session = 0;
  char part = 0;  // A, B ... X is an area of the challenges
  uint32_t number = 0;
  bool is_2099 = false;

  reeot::Text GetName() const { return {name, name_size}; }
};

struct HeroData {
  reeot::Vector place;
  float facing = 0.0f;
  float speed = 0.0f;
  float above_floor = 0.0f;
  bool has_floor = false;
  uint32_t health = 0;
  uint32_t full_health = 0;
  reeot::Text action;
};

HeroData ReadHero(reeot::engine::Object hero);

const AreaData& GetArea();

}  // namespace camera
