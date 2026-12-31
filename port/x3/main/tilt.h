// How the motion sensor sits in the X3: which of its axes is which of ours, and which way round. Measured on the owner's X3 on 31 December 2026:
// flat on the table, glass up, it read (-830, 780, -16443); held upright (-16400, 0, -1600), and on its side with its top to the left (0, -16400, -1600)
#pragma once
#include "base.h"
struct TiltAxis { u8 axis; i8 sign; }; constexpr TiltAxis TILT[3] = {{1, -1}, {0, -1}, {2, -1}};
constexpr int tilted(const i16* raw, int a) { return TILT[a].sign * raw[TILT[a].axis] * 1000 / 16384; } // as core/hal.h wants it: 0 towards the right side key, 1 towards the top, 2 out of the glass
