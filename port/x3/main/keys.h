// From voltages to keys. Four keys hang on one wire, two on another, each with a resistor of its own; Power has a wire to itself.
#pragma once
#include "hal.h"
struct Keys {
  static constexpr u32 SURE = 12, LONG_AT = 500, AGAIN_AT = 450, AGAIN = 140;
  // every 10 ms or so: the two wires as the chip measures them (0 to 4095), and whether Power is down. idle: nothing waits to be done, so a held key may repeat
  void feed(u32 ms, int front, int side, bool power, bool idle);
  bool down() const { return f[0].k >= 0 || f[1].k >= 0 || f[2].k >= 0 || f[0].seen >= 0 || f[1].seen >= 0 || f[2].seen >= 0; } // a key is touched: keep looking
  void (*key)(int k, int press); void (*shot)();
  static int frontKey(int v) { return v > 3900 ? -1 : v > 3100 ? K_BACK : v > 2090 ? K_OK : v > 750 ? K_LEFT : K_RIGHT; } // the thresholds CrossPoint uses on its X3s
  static int sideKey(int v) { return v > 3900 ? -1 : v > 1120 ? K_UP : K_DOWN; }
private:
  struct Finger { int k = -1, seen = -1; bool done = false; u32 since = 0, next = 0, at = 0; } f[3]; static bool sure(const Finger& g, u32 ms, int now) { return now == g.seen && ms - g.at >= SURE; } void one(Finger& g, u32 ms, int now, bool idle);
};
