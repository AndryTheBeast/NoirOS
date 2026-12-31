// What a keyboard's messages mean. Each keyboard brings a description of its own (USB HID 1.11, chapter 6.2.2); one with a touchpad or
// with keys for the volume sends those in messages of their own, and they must not be taken for letters
#pragma once
#include "base.h"
struct HidMap {
  struct Part { u8 report, size; bool list; u16 bit, count, usage; i16 low; } part[12]; int n = 0; bool ids = false;
  void read(const u8* d, int len);
  int keys(int report, const u8* d, int len, u8* out, int max, u8* mods) const; // which keys are down; -1 when this message is not about keys. report 0: it didn't tell its number, so it counts as the first one with keys
};
struct KeysDown { // from "these are down" to "this one was pressed", and pressed again while it is held
  u8 was[14]; int n = 0; u8 mods = 0, held = 0; u32 at = 0; void (*typed)(int usage, int mods, int again) = nullptr;
  void feed(u32 ms, const u8* now, int count, u8 m); void tick(u32 ms, bool idle); void clear() { n = 0; held = mods = 0; }
};
