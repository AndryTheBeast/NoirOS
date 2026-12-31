// A keyboard over Bluetooth sends which key went down, not which letter: the letter depends on what is printed on the keys.
#pragma once
#include "base.h"
namespace hid {
constexpr int LAYOUTS = 7; extern const char* const LAYOUT[LAYOUTS];
enum { CTRL = 0x11, SHIFT = 0x22, ALT = 0x04, ALTGR = 0x40, GUI = 0x88 };   // the modifiers, as USB numbers them; both sides count
struct Got { u32 c[2]; int n; };                                            // the letters one key gives: a mark that waited may come out before one
Got letters(int usage, int mods, int layout);                               // n 0: a key that writes nothing, or a mark that waits for its letter
bool caps(); void clear();                                                  // clear: forget a mark that waits
}
