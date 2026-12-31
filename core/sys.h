// Time, places, settings and files.
#pragma once
#include "hal.h"
struct Date { int y, m, d; };
int daysOf(int y, int m, int d); Date dateOf(int days); inline int weekday(int days) { return ((days % 7) + 10) % 7; } // 0 = Monday
int daysIn(int y, int m);
struct City { const char* name; i16 lat, lon, offset; u8 rule; };           // hundredths of a degree, minutes, 0 no summer time 1 EU 2 US 3 Sydney 4 Auckland
extern const City CITIES[]; extern const int CITY_N;
int offsetOf(int city, u32 utc);                                             // minutes
struct Clock { u32 utc; u32 local; int day, sod, h, m; };                    // day: days since 1970, sod: second of the day
Clock clockAt(int city, u32 utc); Clock now();
u32 utcOf(int day, int minute);                                              // our own city's wall clock, back to UTC
extern const char* const DAY[7]; extern const char* const MONTH[12];
typedef Str<48> S48; typedef Str<96> S96; typedef Str<260> Path; // a path on the card and the few letters a swap adds to it
S48 fmtTime(int h, int m, bool half = true); S48 fmtMin(int minute); S48 fmtRange(int from, int to); S48 fmtDate(int day, bool year = false); S48 fmtShort(int day); S48 fmtSpan(int minutes); S48 fmtAgo(u32 utc); S48 fmtSize(u32 bytes);
S48 fmtTemp(int tenths); S48 fmtRel(int day);

constexpr int APP_N = 16, WID_N = 19, HOME_MAX = 40, OWN_MAX = 24; extern const char* const APP_KEY[APP_N];           // the apps' names in the settings file, in the order of AppId (shell.h)
enum { SZ_S, SZ_W, SZ_Q, SZ_L, SZ_N }; extern const char *const WID_KEY[WID_N], *const SIZE_KEY[SZ_N]; // a widget: two cells of Home, four in a row, two by two, or four by two
inline bool isWid(int i) { return i & 128; } inline int widOf(int i) { return i >> 2 & 31; } inline int sizeOf_(int i) { return i & 3; } inline int widget(int w, int z) { return 128 | w << 2 | z; } // a thing on Home is one byte: an app's number, or a widget with its size
constexpr int CAT_MAX = 9, CAT_NONE = 255;
struct Settings {
  u8 dark, big, face, city, h12, fahr, sunday, autoLock, syncEvery, lockKeys, lockNews, lockTasks, lockQuote, clean, remind, wifi, seen, readSize, percent, whole, sysFiles, rotate, ble, layout, quiet, warn, saver, unplug, atOnce, last, updates, setLook, world[4], code[8], codeN, homeN, home[HOME_MAX], look[6];
  u8 ownN, own[OWN_MAX], ownPic; // the lock's own face: widgets like Home's, but the first bit says with a frame. ownPic: a picture behind them
  u8 catN, catOf[APP_N], cat; Str<24> cats[CAT_MAX]; // the categories: their names in order, each app's (CAT_NONE: only in All), and the one Home shows (0 all, 1 the first)
  Str<32> name; Str<120> words, found; // the owner; what stands under the logo when it is off, and how to reach the owner
};
extern Settings S; void loadSettings(); void homeDefault(); void ownDefault(); bool homeIsDefault(); int homeApp(int nth); bool widFits(int widget, int size); void saveSettings();
void catDefault(); bool catIsDefault(); int catSize(int c); const char* catWrong(const char* name, int but = -1); // what is wrong with a name, or null
int catNew(const char* name); void catDrop(int c); void catMove(int from, int to); void catPut(int app, int c); int catUsual(int app); // usual: where it belongs by itself

// Files. Whoever changes one writes a new one beside it and swaps them: a battery that dies in the middle loses nothing.
constexpr const char* BASE = "/x3os";
struct Lines { int h; int n, at; char b[512]; bool cut, bad; explicit Lines(const char* path); ~Lines(); bool ok() const { return h >= 0; } bool next(char* out, int max); }; // cut: the line was longer than max. bad: the card stopped answering in the middle, so what was read is not all
bool exists(const char* path);
void heal(const char* path);                                                // the power went between the two halves of a swap: the old file comes back
bool dropLines(const char* path, bool (*gone)(const char* start));           // every line that gone() says yes to, in one pass; start: its first letters
bool swapIn(const char* fresh, const char* path);                            // the old one goes only when the new one is whole
bool appendLine(const char* path, const char* line);
bool replaceLine(const char* path, int no, const char* line);                // null takes the line away; every other line stays as it is, byte for byte
bool writeAll(const char* path, const void* data, int n);                    // beside, then swapped
bool copyFile(const char* from, const char* to);
// One place for what is put together in a moment and then written or thrown away. Whoever borrows it has it until the end of the
// block; two at once would write over each other, so that stops the whole thing: the tests would see it at once
constexpr int BIGROOM = 14896; extern u8 bigRoom[BIGROOM]; // a picture that is made ready, the stories of a sync, or a page an article is taken from: see news::aside
constexpr int SCRAP = 3808; extern u8 scrap[SCRAP]; extern bool lent;
template <class T> struct Lent { static_assert(sizeof(T) <= SCRAP, "too large to be borrowed"); T& t; Lent() : t(*(T*)scrap) { if (lent) __builtin_trap(); lent = true; blank(t); } ~Lent() { lent = false; } Lent(const Lent&) = delete; };
extern char lineIn[1600]; extern Str<1600> lineOut;                           // one line of a file, whole: what a list shows may be shorter, what is written back never is. Good until the next one is read
Path fileName(const char* title);                                             // what a card may be called
