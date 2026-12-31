#include "waiting.h"

#include "motion.h"

namespace camera {
namespace {

bool is_waiting = false;
float waited = 0.0f;
reeot::picture::View waiting_view;
Vector game_place;

}  // namespace

void Wait(const reeot::picture::View& view) {
  is_waiting = true;
  waited = 0.0f;
  waiting_view = view;
  game_place = reeot::picture::GetView().place;
}

void ShowWaitingView() {
  // The bonus gallery has another camera
  if (GetLength(reeot::picture::GetView().place - game_place) < 0.01f) {
    reeot::picture::SetView(waiting_view);
  } else {
    reeot::picture::RestoreView();
  }
}

void StopWaiting() {
  if (is_waiting) {
    is_waiting = false;
    reeot::picture::RestoreView();
  }
}

bool IsWaiting() {
  return is_waiting;
}

const reeot::picture::View& GetWaitingView() {
  return waiting_view;
}

void UpdateWaiting(bool is_in_play, float seconds) {
  waited += seconds;
  if (is_in_play || waited > 0.5f) {
    StopWaiting();
  }
}

}  // namespace camera