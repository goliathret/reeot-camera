#include "still.h"

#include "controls.h"
#include "eyes.h"
#include "rig.h"
#include "scene.h"
#include "style.h"
#include "view.h"
#include "waiting.h"

namespace camera {
namespace {

constexpr uint32_t kLeftTrigger = 0x10000;
constexpr uint32_t kRightTrigger = 0x20000;

struct ButtonName {
  uint32_t button;
  Text name;
};
constexpr ButtonName kButtonNames[] = {
    {kReeotButtonA, "{A}"},
    {kReeotButtonB, "{B}"},
    {kReeotButtonX, "{X}"},
    {kReeotButtonY, "{Y}"},
    {kReeotButtonLeftShoulder, "{LB}"},
    {kReeotButtonRightShoulder, "{RB}"},
    {kLeftTrigger, "{LT}"},
    {kRightTrigger, "{RT}"},
    {kReeotButtonLeftStick, "{L3}"},
    {kReeotButtonRightStick, "{R3}"},
    {kReeotButtonUp, "{UP}"},
    {kReeotButtonDown, "{DOWN}"},
    {kReeotButtonLeft, "{LEFT}"},
    {kReeotButtonRight, "{RIGHT}"},
    {kReeotButtonStart, "Start"},
    {kReeotButtonBack, "Select"},
};

struct Stick {
  float x = 0.0f;
  float y = 0.0f;

  float GetLength() const { return reeot::Sqrt(x * x + y * y); }
  bool IsPushed() const { return GetLength() > 0.6f; }
};

// What the game gets with the next steps
struct Chosen {
  uint32_t held = 0;
  uint32_t once = 0;  // goes up again after a short press
  int once_steps = 0;
  Stick left;
  Stick right;

  bool IsEmpty() const {
    return (held | once) == 0 && !left.IsPushed() && !right.IsPushed();
  }
};

// The player presses what he wants, and lets it go
struct Question {
  bool is_on = false;
  float time = 0.0f;  // so long something is down
  uint32_t buttons = 0;
  Stick left;
  Stick right;

  bool IsLong() const { return time > 0.4f; }
};

bool is_still = false;
bool is_stop_wanted = false;
bool is_question_wanted = false;
uint32_t menu_step = 0;
double stop_time = 0.0;

double frame_start = 0.0;
int steps = 0;
bool is_display_hidden = false;
Chosen chosen;
Question question;
controls::Repeater one_step(controls::step);

class Line {
 public:
  void Add(Text text) {
    for (uint32_t i = 0; i < text.GetSize() && size_ < sizeof(text_); ++i) {
      text_[size_++] = text.GetData()[i];
    }
  }
  void AddButtons(uint32_t buttons, Text after) {
    for (const ButtonName& name : kButtonNames) {
      if ((buttons & name.button) != 0) {
        Add("   ");
        Add(name.name);
        Add(after);
      }
    }
  }
  void AddStick(const Stick& stick, Text name) {
    if (!stick.IsPushed()) {
      return;
    }
    constexpr float kPart = 0.38f;
    const float length = stick.GetLength();
    Add("   ");
    Add(name);
    Add(stick.y > kPart * length ? " Up" : stick.y < -kPart * length ? " Down" : "");
    Add(stick.x > kPart * length ? " Right" : stick.x < -kPart * length ? " Left" : "");
  }
  Text Get() const { return {text_, size_}; }

 private:
  char text_[200];
  uint32_t size_ = 0;
};

void KeepFarthest(Stick& stick, float x, float y) {
  const Stick now = {x, y};
  if (now.GetLength() > stick.GetLength()) {
    stick = now;
  }
}

void Choose() {
  const uint32_t again = question.buttons & (chosen.held | chosen.once);
  const uint32_t fresh = question.buttons & ~again;
  chosen.held &= ~again;
  chosen.once &= ~again;
  if (question.IsLong()) {
    chosen.held |= fresh;
  } else if (fresh != 0) {
    chosen.once |= fresh;
    chosen.once_steps = 2;
  }
  if (question.left.IsPushed()) {
    chosen.left = question.left;
  }
  if (question.right.IsPushed()) {
    chosen.right = question.right;
  }
  question = {};
}

void UpdateQuestion(float seconds) {
  ReeotGameInput input;
  if (!reeot::standstill::Ask(input)) {
    question = {};
    return;
  }
  constexpr float kPressed = 0.3f;
  const uint32_t buttons = input.buttons | (input.left_trigger > kPressed ? kLeftTrigger : 0) |
                           (input.right_trigger > kPressed ? kRightTrigger : 0);
  const Stick left = {input.left_x, input.left_y};
  const Stick right = {input.right_x, input.right_y};
  if (buttons != 0 || left.IsPushed() || right.IsPushed()) {
    question.time += seconds;
    question.buttons |= buttons;
    KeepFarthest(question.left, left.x, left.y);
    KeepFarthest(question.right, right.x, right.y);
  } else if (question.buttons != 0 || question.left.IsPushed() || question.right.IsPushed()) {
    Choose();
  }
}

void GoOneStep() {
  const uint32_t down = chosen.held | chosen.once;
  const ReeotGameInput input = {
      .buttons = down & 0xFFFF,
      .left_x = chosen.left.x,
      .left_y = chosen.left.y,
      .right_x = chosen.right.x,
      .right_y = chosen.right.y,
      .left_trigger = (down & kLeftTrigger) != 0 ? 1.0f : 0.0f,
      .right_trigger = (down & kRightTrigger) != 0 ? 1.0f : 0.0f,
  };
  if (!reeot::standstill::Step(input)) {
    return;
  }
  ++steps;
  if (chosen.once_steps > 0 && --chosen.once_steps == 0) {
    chosen.once = 0;
  }
}

void Draw() {
  constexpr Rect kPanel = {0.035f, 0.9f, 0.93f, 0.055f};
  constexpr float kLeft = 0.47f;
  Line left;
  Line right;
  if (question.is_on) {
    left.Add("Press a button for the game. Hold it to keep it down");
    right.AddButtons(question.buttons, question.IsLong() ? " Held" : "");
    right.AddStick(question.left, "{LS}");
    right.AddStick(question.right, "{RS}");
  } else {
    char text[32];
    left.Add(reeot::Format(text, steps == 1 ? "{} Step" : "{} Steps", steps));
    left.Add("     Next:");
    left.AddButtons(chosen.once, "");
    left.AddButtons(chosen.held, " Held");
    left.AddStick(chosen.left, "{LS}");
    left.AddStick(chosen.right, "{RS}");
    left.Add(chosen.IsEmpty() ? " no button" : "     {reset} Let Go");
    right.Add("{press} Press     {step} Step     ");
    right.Add(IsSceneTaken() ? "{normal} Game Camera" : "{hold} Free Camera");
    right.Add("     {hide} Hide     {BACK} Play On");
  }
  DrawPanel(kPanel, 1.0f);
  const float x = kPanel.x + kPad;
  const float width = kPanel.width - 2.0f * kPad;
  Print(left.Get(), {x, kPanel.y, width * kLeft, kPanel.height}, {kWhite, 0.9f});
  Print(right.Get(), {x + width * kLeft, kPanel.y, width * (1.0f - kLeft), kPanel.height},
        {kWhite, 0.9f, kReeotTextRight});
}

}  // namespace

bool IsStill() {
  return is_still;
}

bool IsStopWanted() {
  return is_stop_wanted;
}

void StopAfterMenu(bool asks) {
  is_stop_wanted = true;
  is_question_wanted = asks;
  menu_step = now.step;
  stop_time = reeot_clock();
  reeot::screen::PlayOn();
}

bool UpdateStop() {
  if (!is_stop_wanted) {
    if (!controls::stop.IsPressed() || !reeot::engine::IsThere(now.hero)) {
      return false;
    }
    is_question_wanted = controls::press.IsHeld();
    return reeot::standstill::Begin();
  }
  constexpr double kLongest = 3.0;
  if (IsWaiting()) {
    ShowWaitingView();
  } else if (IsSceneTaken()) {
    reeot::picture::SetView(rig.GetView());
  }
  if (now.step != menu_step) {
    is_stop_wanted = !reeot::standstill::Begin();
  } else if (reeot_clock() - stop_time > kLongest) {
    is_stop_wanted = false;
  }
  return true;
}

void OpenStill() {
  is_still = true;
  is_display_hidden = false;
  steps = 0;
  chosen = {};
  question = {.is_on = is_question_wanted};
  frame_start = reeot_clock();
  StopWaiting();
}

void UpdateStill() {
  const double time = reeot_clock();
  const float seconds = reeot::Min(float(time - frame_start), 0.1f);
  frame_start = time;
  if (question.is_on) {
    UpdateQuestion(seconds);
  } else {
    if (controls::press.IsPressed()) {
      question.is_on = true;
    } else if (one_step.Update(seconds)) {
      GoOneStep();
    }
    if (controls::reset.IsPressed()) {
      chosen = {};
    }
    if (controls::hide.IsPressed()) {
      is_display_hidden = !is_display_hidden;
    }
    UpdateTaken(reeot::screen::GetInput(), seconds);
    ShowEyes(GetEyeShare(), now.eye_distance);
  }
  if (!is_display_hidden || question.is_on) {
    Draw();
  }
}

void CloseStill() {
  is_still = false;
  if (!now.is_in_scene) {
    LetSceneGo();
  }
}

}  // namespace camera
