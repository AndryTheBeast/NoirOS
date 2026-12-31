// The Companion: who it is, how it is, and how it is drawn. Its pages are in core/apps/companion.cpp. It lives by the clock: what happened since
// the last look is reckoned when somebody looks, so nothing runs for it meanwhile. It never dies and never runs away.
#pragma once
#include "shell.h"
#include "gen/pets.h"
namespace pet {
constexpr const char *FILE = "/x3os/companion.txt", *DIARY = "/x3os/companion-diary.txt";
enum { N_FOOD, N_REST, N_CLEAN, N_FUN, N_CLOSE, N_N }; constexpr int FULL = 600000; // a need goes from 0 to this: 6000 are one of a hundred, and a minute takes as much as an hour takes hundredths of it
enum { SICK_NO, SICK_COLD, SICK_TUMMY }; enum { TUB_NO, TUB_SOAP, TUB_RINSED, TUB_TOWEL }; enum { AT_ROOM, AT_GARDEN, AT_LIBRARY, AT_KITCHEN, AT_BATH, AT_N };
enum { B_READ, B_HABIT, B_FOCUS, B_GAME, B_CARE, B_FED, B_WASH, B_PLAY, B_CUDDLE, B_N }; // what a day holds, counted
enum { SLOT_HAT, SLOT_EYES, SLOT_NECK, SLOT_WALL, SLOT_RUG, SLOT_SHELF, SLOT_WINDOW, SLOT_TOY, SLOTS }; constexpr int GOODS = 36;
struct Good { const char *name, *line; u8 slot; i16 price; i8 season; }; extern const Good GOOD[GOODS]; // season: 0 spring … 3 winter, the only one it is in the shop in; -1 always
struct Food { const char* name; u8 group, fill; }; extern const Food FOOD[FD_N];
struct State {
  int kind, egg, warm, hatched, at, seed;                 // egg, hatched and all other times: minutes since 1970; 0 not yet
  int need[N_N], bed, tucked, nap, tub, foam, tubAt, sick, well, found, due, trained, mess, grumpy, touched, where, fat, aged, shape;
  int leaves, earned, wear[SLOTS], own, own2, tasted, known, been, skies, seasons, feasts, sweets, sweetAt, day, first, seen; // seen: when its owner last looked in (at moves on with the lock's clock, too). tasted: what it ate, known: whose taste is known; bits. day: the last one it was looked at, first: the leaves of that day's first look were given
  int today[B_N], care[B_N], toys[7], wins[3], losses[3], best, riddle, quiet; // care: over its whole life. quiet: not on the lock
  Str<28> name;
}; extern State s;
void load(); void save(); extern bool unread; inline bool on() { return s.hatched != 0; } inline bool any() { return s.egg != 0; } // on: it has hatched
void live(); void visit(); void earn(int what);           // live: brings it to now. visit: its owner looks in. earn: something was done on the X3
void choose(int kind, const char* name); bool warmIt(); void goodbye(); // warmIt: true when it hatches
int days(); int age(); int percent(int need); int health(); const char* word(int need); const char* how(); int wish(); // how: in a word. wish: a need, or -1
bool asleep(); bool night(); int season(); int sky(); int taste(int food); int hasMess(); bool owns(int good); int millimetres(); int grams(); int found(int* of); // sky: 0 clear, cloud, fog, rain, snow, storm. taste: 2 loves, 1 likes, -1 no thanks
// what is done with it: each gives what it says to it, or why it won't
typedef Str<140> Say; Say feed(int food); Say play(int what); Say heal(int what); Say bath(int step); Say brush(); Say tidy(); Say potty(); Say sleep(); Say wake(); Say stroke(); Say tickle(); Say go(int where); Say game(int which, int won); Say buy(int good); Say put(int good);
Say line(int nth); Say idle(int nth);                    // what it has to say now; the same without what it needs
enum { DO_NOTHING, DO_EAT, DO_PLAY, DO_HELD, DO_GLAD, DO_BRUSH, DO_POTTY, DO_HEAL, DO_CAKE }; extern int doing, with; void does(int what, int with, int seconds = 6); int stillDoes(); // for a moment. stillDoes: ms left
// the pictures: layers over each other, each only what it changes
struct Pile { const Layer* l[18]; u8 g[18]; i8 up[18]; int n; void add(const Layer& x, int group, int dy = 0) { if (x.w && n < 18) l[n] = &x, g[n] = (u8)group, up[n++] = (i8)dy; } };
constexpr int SW = 480, SH = 392; void draw(const Pile& p, int x, int y, Rect part, int less = 1); // part: of the scene. less: that many dots become one
void scene(int x, int y); Rect small(int less); void drawSmall(int x, int y, int less, bool calm = false); void picture(const Layer& l, int x, int y); // small: how large it is then, without its room
int faceIcon();
}
