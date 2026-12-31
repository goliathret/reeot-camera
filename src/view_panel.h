// The list of the views in the pause menu entry

#pragma once

#include "motion.h"

namespace camera {

class ViewPanel {
 public:
  void Draw(bool is_close, float shown, float seconds);

 private:
  Follower row_ = {-1.0f, -1.0f};
  Follower slots_;  // 1 is open
  Follower slot_;
};

}  // namespace camera