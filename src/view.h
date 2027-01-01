// Puts the lens where the chosen view has it

#pragma once

#include "arm.h"
#include "choice.h"
#include "game_camera.h"
#include "motion.h"

namespace camera {

struct Now {
  uint32_t manager = 0;
  reeot::engine::Object hero = reeot::engine::kNoObject;
  reeot::engine::Object lens = reeot::engine::kNoObject;
  uint32_t camera = reeot::engine::kNoObject;
  bool is_in_play = false;
  bool is_in_scene = false;
  uint32_t step = 0;
  bool is_close = false;  // which of the two positions
  float zoom = 0.0f;      // on the way to the second one
  float share = 0.0f;     // 0 is the game's camera, 1 the other view
  Shape shape;
  Aim aim;
  Arm arm;
  Vector head;  // from his place
  Place shown;
  float unlock = 1.0f;  // on the way from a lock, 1 is there
  Place unlock_from;
  float eye_distance = 0.0f;  // from the lens to his eyes
  float eye_time = 0.0f;      // so long in first person
  bool is_hidden = false;
  bool has_angle = false;
  float game_angle = 0.0f;

  // The lens is where this mod put it
  bool has_lens = false;
  bool has_rows = false;  // and the manager has the rows for the stick
  Rows game_rows;
  Rows lens_rows;
  Rows stick_rows;
};
extern Now now;

void PlaceView(uint32_t manager, float seconds);  // in each step of the game
void EndLock();
void LetGo();

float GetEyeShare();  // 1 is in first person

// Between the steps the manager has the rows for the stick
void PutRowsBack(uint32_t manager);
void PutStickRows();

// While the game stands still: where the lens will be. Also in a scene when the view is only tried
Rows TryView(bool is_close, bool is_tried);

}  // namespace camera