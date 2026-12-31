// The shell: one page at a time, the lock, what runs behind (timers, reminders, sync), and what goes to the glass.
#pragma once
#include "ui.h"
#include "data.h"
#include "decode.h"
#include "update.h"
enum AppId { A_NEWS, A_TODAY, A_WEATHER, A_CALENDAR, A_TODO, A_NOTES, A_FILES, A_CLOCK, A_HABITS, A_FOCUS, A_CALC, A_SETTINGS, A_WALLET, A_LEVEL, A_GAMES, A_PET, A_SEARCH };
struct App { const char* name; u8 icon; void (*open)(int arg); void (*draw)(); bool (*key)(Key k, Press p); void (*close)(); }; // key: false lets the shell have it (Back goes Home)
constexpr int ALL_N = APP_N + 1; extern const App APPS[ALL_N]; // the last one, Search, has no place on Home: it is in quick settings, a held key away from every page
namespace os { int plain(int k);
constexpr int ARENA = 20 * 1024; extern u8 arena[ARENA];
template <class T> T& mem() { static_assert(sizeof(T) <= ARENA, "an app must fit the arena"); return *(T*)arena; } // one app at a time lives here, wiped when it opens: nothing can leak
void open(int app, int arg = 0); void openFrom(int from, int app, int arg); extern Path wanted; /* from there Back leads here again. wanted: the note or the file it is about, when arg is -1 */ void home(); void newCard(); /* the card is empty now: everything is read anew */ void lock(); bool locked(); int front();
void wakeIn(int ms);                                      // said while drawing: draw again after so long
void reading();                                           // said while drawing: someone looks at this for minutes without a key
void touched();                                           // somebody is here, though no key was pressed: a game that is played by tilting
void still();                                             // said while drawing: the page doesn't turn now, however the X3 is held
void alert(int icon, const char* title, const char* text, int app = -1, int arg = 0); // over everything, also over the lock; OK opens the app
void gray(const char* path);                              // said while drawing: the glass shows this picture, what is drawn stands on it
void busy();                                              // what comes now takes a while: a word on the glass before it
void grayNew();                                           // the picture's file has changed
void counts();                                            // what Home's icons and widgets say, read from the card again
void shot();
void changing(int how);                                   // another version goes into the chip: 1 nothing else goes on, 0 it came to nothing, 2 it starts now
void off(bool empty = false);                             // the last picture, and off. empty: because the battery is
void welcome();                                           // the first setup once more
}
// The first and the last thing on the glass: core/start.cpp
enum { L_NOTHING, L_LOGO, L_OFF, L_WORDS, L_FOUND, L_THOUGHT, L_PICTURE, LASTS }; extern const char* const LAST[LASTS];
void drawStart(int step); void drawLast(int what, bool look = false); void drawEmpty(); void drawChange(); bool updateNew(); // another version goes in; is there something to say about this one
struct Counts { i16 notes, habits, habitsDone, cards, focus; }; extern Counts cnt;
namespace timer { void clock(); // looks whether the clock was set                                         // 0 the timer, 1 focus
struct T { u32 end; int total, left; bool on; }; extern T t[2]; extern bool resting; // on: runs until end; not on and left > 0: paused
void start(int i, int seconds); void pause(int i); void stop(int i); int left(int i); bool set(int i);
S48 fmt(int seconds);
}
namespace remote { extern u32 till; constexpr int MOST = 12; void start(int hours); void stop(bool say); void begin(); void tick(); } // Remote testing: hours the owner chose, and it ends by itself. till: when, 0 while it is off
namespace power {                                         // the battery (core/power.cpp)
enum { BY_LOCK, BY_USE, BY_WIFI, BY_N, BY_CABLE = BY_N }; enum { T_OFF, T_WAITS, T_RUNS }; constexpr int USES = 8; extern const char* const DIR;
struct Life {                                             // what is known about it, in /x3os/power.txt. Charge is in mAh
  int since, made; u32 out; int tops; u32 charged;        // the day NoirOS first saw it, the day its owner says it is from (0: not said); what went out of it in all; how often it was topped up while it was full; when it last left the cable
  int took[BY_N], secs[BY_N];                             // since then: who took how much, in how much time
  struct { int day, out, minutes; } use[USES];            // the last days on the battery, the newest first
  u8 test; int testFrom, testOut, testPc, testDay; struct Done { int day, mah; bool whole; } done[3]; // the measuring: waits until it is full, then runs until it is empty. The newest result first; whole: it went all the way
}; extern Life life;
struct Sample { u32 minute; u8 pc, who; i16 ma, mv, mah, temp; }; // by the clock on the wall
extern u8 day[30]; extern int n, firstDay;                // one number a day
void load(); void note(int percent); void tick(); void rest(); int samples(const Sample** s); Path fileOf(int day); // samples: those that are not on the card yet
int daysLeft(); int minutesLeft(); int minutesFull(); S48 span(int minutes); S48 say(); bool saving(); bool empty(); // -1: not known. empty: it goes dark any moment. saving: nothing goes out by itself now, and the lock moves every five minutes
void startTest(); void stopTest(); void finish(); void setMade(int day);
}
namespace pic {                                           // pictures: any size and kind into the glass's grays, in files of their own
img::Why toView(const char* from); img::Why toLock(const char* from); img::Why toOwn(const char* from); img::Why toLast(const char* from); img::Why toWidget(const char* from); const char* why(img::Why w); // for the page as it stands; for the lock's strip face and behind the lock's own face, both ways up. Why not, in words
constexpr const char *LOCK = "/x3os/lock.x3g", *LOCKW = "/x3os/lock-wide.x3g", *VIEW = "/x3os/view.x3g", *OWN = "/x3os/own.x3g", *OWNW = "/x3os/own-wide.x3g", *OFF = "/x3os/off.x3g", *OFFW = "/x3os/off-wide.x3g"; constexpr int LOCKH = 616, LOCKHW = 384; constexpr const char *WID = "/x3os/widget.x3b", *WIDL = "/x3os/widget-large.x3b"; constexpr int WIDH = 260, WIDW = 240, WIDLW = 492; // the widget's, in black and white: as large as it is anywhere, and the middle of it where it is a little smaller
enum { P_LOCK, P_OWN, P_OFF, P_WID, P_N }; void daily(); bool chosen(int what, Path& path); // daily: another one, where that was asked for. chosen: which file it was made from
inline const char* ownFile() { return gfx::turn ? OWNW : OWN; } inline const char* lastFile() { return gfx::turn ? OFFW : OFF; }
inline const char* lockFile() { return gfx::turn ? LOCKW : LOCK; } inline int lockH() { return gfx::turn ? LOCKHW : LOCKH; }
}
void drawLock(int face, int glance); extern const char* const FACE[9]; constexpr int FACES = 9, F_PICTURE = 6, F_OWN = 8;
// Home: core/home.cpp lays it out, core/widgets.cpp draws what is on it
struct Widget { const char *name, *line; u8 icon, sizes; i8 app; int arg; void (*draw)(Rect r, int size); }; extern const Widget WIDGETS[WID_N]; int widApp(int w, int* arg); // sizes: a bit for each SZ_
void appIcon(int app, int look, int cx, int cy, int c); int looksOf(int app); u8* lookOf(int app); // 72 across; the middle in half pixels
extern Str<200> noteStart; void dial(int cx, int cy, int d, const Clock& c); void timeWords(const Clock& c, Str<40>& a, Str<40>& b, Str<40>& d);
int catIcon(const char* name); void catAsk(const char* start, int but, Got done); // a category's drawing; its name, asked for until it can be one
bool drawOwn(const char* notice = nullptr); void ownOpen(); void ownDraw(); bool ownKey(Key k, Press p); void ownClose(); // the lock's own face, and the page it is made on: like Home, but the whole glass
void drawHome(); bool keyHome(Key k, Press p); void drawQuick(); bool keyQuick(Key k, Press p); void quickOpen();
enum { W_HELLO, W_KEYS, W_LOOK, W_CARD, W_PLACE, W_WIFI, W_NEWS, W_LOCK, W_READY, W_STEPS }; void drawWelcome(int step); void welcomeOpen(int step); int welcomeKey(int step, Key k, Press p); /* gives where it goes from here: -1 back, 1 on, 0 it stays */ void welcomeGo(int by); inline bool welcomeAsks(int step) { return step >= W_LOOK && step <= W_LOCK; } // those are pages of Settings
