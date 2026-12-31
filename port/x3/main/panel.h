// The X3's glass: 528 x 792 dots behind one of two panel chips. The chip counts the other way round than the page: each of its 528
// lines is one column of the glass, 99 bytes from top to bottom.
#pragma once
#include "base.h"
namespace panel {
enum Kind { NONE = -1, UC8253, UC8279 };
int start(int kind);                                  // what the glass shows is unknown after that: a full refresh comes first. If it does not answer, that one counts faults
void show(int x, int y, int w, int h, int mode);      // hal_present
int gray(int planes);                                 // hal_gray
void rest();                                          // no voltage on the glass until the next refresh; the chip keeps its memory
void off();                                           // deep sleep: only start() wakes it
extern int faults;                                    // how often it did not answer in time
}
// What it needs from the wires. On the X3 board.cpp answers, in the tests a panel chip made of code (tests/panel.js)
extern "C" {
void epd_send(int c, const u8* d, int n);             // a command and what belongs to it
void epd_reset();
int epd_wait(int begin, int most);                    // milliseconds: until it says "busy", and until it is done. 0 done, 1 it never was busy, 2 not done in time
void epd_pause(int ms);
u8* epd_room(int* bytes);                             // memory for a moment, as much as there is; 0 when there is none to spare
void epd_room_back(u8* p);
}
