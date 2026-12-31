// First person: where his eyes are, how much they see, and him, who is not in the picture then

#pragma once

#include "motion.h"

namespace camera {

Vector GetHead();
Vector FindEye(const Vector& middle, const Vector& head, const Vector& forward);

// @param share 1 is in first person. @param distance From the lens to his eyes
void ShowEyes(float share, float distance);
void SetEyeAngle(float share);

void SetOpacity(float opacity);
void SetAngle(float angle);

}  // namespace camera