// When a new version may stay: somebody has looked at the glass and pressed five keys. A computer's keys, over cable or air, tell nothing about the glass, and one key held down is one key
#pragma once
#include "base.h"
struct Trial {
  int keys = 0; bool said = false;
  void key(bool hand, bool again) { if (hand && !again && keys < 5) keys++; }
  bool well(u32 ms) { if (said || keys < 5 || ms <= 20000) return false; return said = true; } // true once
  bool off() { if (said || keys < 2) return false; return said = true; } // switched off by hand: whoever found the way to that has seen the glass. Else the start after it would bring the version before
};
