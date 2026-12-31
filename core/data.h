// What the OS knows: weather, news, calendar, tasks. Read from the card once, kept small in memory,
// so that the lock screen's minute never has to wake the card.
#pragma once
#include "sys.h"
#include "gfx.h"
struct Hour { i16 temp, feels; u16 mm; u8 code, rain, wind, gust, dir, humid; }; // tenths of a degree, tenths of a millimetre, WMO code, percent, km/h, where the wind comes from in sixteenths, percent
struct DayW { i16 min, max; u8 code, rain; u16 rise, set; };    // minutes of the day
struct Weather { bool ok, more /* the values of the pages came too: a file from before them has none */; u32 at, h0; i16 temp, feels, wind, humid; u8 code; bool night; u8 nh, nd; int day0; Hour hour[168]; DayW day[7]; };
extern Weather wx;
namespace weather {
bool load(); const char* word(int code); int icon(int code, bool night); int hourIndex(u32 utc); bool nightAt(u32 utc); int nowTemp(); int nowCode(); bool stale();
int rainIn(); // hours until it probably rains: 0 now, -1 not today
}
struct Event { i16 from, to; Str<72> what; Str<48> where; u16 line; bool yearly, again; }; // again: on more than this day // minutes; from -1: the whole day
namespace cal {
constexpr const char* FILE = "/x3os/calendar.txt";
int on(int day, Event* out, int max, int after = -2);             // sorted by time; after: those that are over by then are left out
int from(int line, Event& e, int& day, bool (*has)(const char*, const char*)); // the first event from this line of the file on that has the words, and its next day, or the one it was on; -1: there is none
extern int all;                                                   // how many the last on() found, also those there was no room for
u32 monthDots(int y, int m);                                      // bit d-1: something on that day
void refresh(); void minute(int m); extern Event today[16], tomorrow[6]; extern int nToday, nTomorrow, cachedDay, rev, missing; // missing: what today has beyond those kept here. // rev: counts the changes, for a page that shows them
int next(int minute);                                             // index in today of what is on or comes next, -1
bool add(int day, int from, int to, const char* what, const char* where, int repeat); // 0 once 1 week 2 year 3 day
const char* change(const Event& e, int day, const char* words, int from, int to); const char* remove(const Event& e, int day); // null when it is done, or what to say. words null: they stay as they are
const char* words(const Event& e, int day);                       // all of them, also when the list shows less; null: too long to be written on here
}
struct Task { u16 line; u8 prio, rep, on; bool done; int due; Str<100> what; }; // due: a day, 0 none. rep: how often it comes back (R_), on: the day of the month it means, when this month had none such
namespace todo {
enum { R_ONCE, R_DAY, R_WEEK, R_TWO, R_MONTH, R_YEAR, R_ALL }; extern const char* const EVERY[R_ALL]; void next(Task& t); // next: its day after this one, never one that is over
constexpr const char* FILE = "/x3os/todo.txt";
int load(Task* out, int max, int* total, int day = 0);            // day: only what belongs to it. open ones first: overdue, today, important, then the file's order
void refresh(); extern Task top[6]; extern int nTop, open, due, rev; bool clearDone();
bool add(const char* what, int due, int prio); const char* put(const Task& t, const char* was, const char* words = nullptr); const char* remove(const Task& t); // null when it is done, or what to say. was: what the list said when it was read. words: new ones
int from(int line, Task& t, bool (*has)(const char*, const char*)); // the first task from this line of the file on that has the words; -1: there is none
const char* words(const Task& t);                                 // all of them, also when the list shows less; null: too long to be written on here
}
struct Story { u32 off, len, link, time, hash; u8 flags, linkN; Str<30> src; Str<150> title; }; // link: where its address lies in the file, linkN letters long
enum { ST_READ = 1, ST_KEPT = 2 };
namespace news {
constexpr int MAX = 60, FEEDS = 12; constexpr const char *DIR = "/x3os/news", *INDEX = "/x3os/news/index.bin", *KEPT = "/x3os/news/kept.bin", *LIST = "/x3os/feeds.txt";
struct Feed { Str<30> name; Str<200> url; u16 line; }; extern Feed feeds[FEEDS]; extern int nFeeds; void loadFeeds();
enum { SPOKE, SILENT, EMPTY_ }; int trouble(const Feed& f); void note(const Feed& f, int why); void forgive(); // what came from a source the last time: stories, nothing, or a page without any
bool nth(int i, bool kept, Story& s); bool here(u32 hash); int load(Story* out, int max, bool kept); bool save(const Story* s, int n, bool kept);
void flag(const Story& s, u8 on, bool all = false); bool keep(Story s, bool on, int from = -1); int kept(); // written at once, so nothing is lost with the battery
bool addFeed(const char* name, const char* url); bool dropFeed(int i);
void refresh(); struct Head { Str<150> title; Str<30> src; }; extern Head head[6]; extern int nHead, unread; extern u32 at;
extern int slot, pinned;                                          // the stories lie in one of three files; the one being read is left alone
S96 bodyFile(int slot); S96 keptFile(u32 hash); Str<240> linkOf(const Story& s, bool kept, int from = -1);
// The whole article, from its own page: fetched when it is asked for or with the news, and kept beside the story for as long as the story is there
u32 entity(const char* name); int article(const char* page, const char* to, const char* title, char* room, int size); // letters written, 0 when the page holds no article
S96 wholeFile(u32 hash); int hasWhole(u32 hash); // 1 it is there, 0 not yet, -1 its page gave no more than the feed
bool story(u32 hash, Story& s, bool& kept); int wanted(u32* hash, int max); bool takeWhole(u32 hash, const char* page); bool aside(); void back(); // the list that a sync gathers makes room for a picture, and comes back; false: the card took it not
bool aside(); void back(); // the list a sync gathers makes room for a picture, and comes back afterwards; false: the card did not take it
extern u32 got, held; void tidy(); // got: the one that came in last. held: the one that is being read, its file stays
void begin(); int take(const char* path, const Feed& f); bool end(), full(); // one sync: every feed's file in turn, then the swap
}
namespace sync { void start(bool byHand); void article(u32 hash); void loadStamp(); bool busy(); void event(int got); void tick(); extern u32 last; extern bool failed; const char* state(); }
const char* quoteOf(int day);
int moonAt(u32 utc); Str<96> lunar(int day, bool brief = false);                                           // the moon's phase
