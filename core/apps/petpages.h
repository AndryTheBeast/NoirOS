// What the Companion's pages share: core/apps/companion.cpp has its room and its book, core/apps/petgames.cpp what one plays with it in turns.
#pragma once
#include "../pet.h"
enum { V_PICK, V_ROOM, V_FOOD, V_SHOP, V_GOODS, V_HOW, V_DIARY_, V_FOUND_, V_ABOUT, V_TURNS };
struct Turns { u8 which, at, n, seq[40], b[9], its, had, you, it; bool shown, over; i8 won; }; // which: 0 catch, 1 rock paper scissors, 2 three in a row, 3 the riddle of the day
struct Pt { u8 view, knob, tub, food, slot, good, pick; int nth; pet::Say say; List l; Turns g; int lines; u16 at[120]; char diary[12000]; };
inline Pt& P() { return os::mem<Pt>(); }
void turnsOpen(int which); void turnsDraw(); bool turnsKey(Key k, Press p);
