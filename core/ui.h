// The parts every screen is made of. Nothing here is rebuilt in an app (docs/DESIGN.md).
#pragma once
#include "gfx.h"
#include "sys.h"
enum Role { T_CAPS, T_SMALL, T_SMALLB, T_BODY, T_BODYB, T_TITLE, T_H2, T_H1 };
enum Align { A_LEFT, A_MID, A_RIGHT, A_EVEN }; // A_EVEN: on the left, with lines of about one length: for the system’s own sentences, which end in no lonely word
constexpr int G = 24, XS = 6, SM = 12, MD = 24, LG = 36;  // the page's side, and the steps between things
constexpr int R_CARD = 14, R_ROW = 10, R_SMALL = 6;       // corners
constexpr int TOP = 58;                                   // the page's body lies between TOP and KEYS
#define IN (W - 2 * G)
constexpr int KEYX[4] = {66, 198, 330, 462};              // the middles of the four equal cells beside the front keys (the keys' own are 91, 207, 321, 437: each label still stands at its key)

struct Hint { const char* t; u8 ic; constexpr Hint() : t(nullptr), ic(0) {} constexpr Hint(const char* s) : t(s), ic(0) {} constexpr Hint(Icon i) : t(nullptr), ic(i) {} constexpr Hint(const char* s, Icon i) : t(s), ic(i) {} };
struct Row {                                              // one row of a list, filled in by whoever has the list
  Str<200> title; Str<96> sub; Str<40> val; u8 icon, check, end, lines, mark; bool head, plain, done, off, own; // own: the OS's words, which are never cut. mark: a small drawing before the value
  // check: 0 none, 1 empty, 2 ticked. end: E_*. lines: the title may take that many. head: a section's name. A name is bold where
  // something stands under it and regular where it stands alone; plain: regular there too, because it is read, over or done
};
enum { E_NONE, E_GO, E_ON, E_OFF }; int rowHigh(int lines); // how high a row is, with one line or two: the same in every list, menu and app
typedef void (*RowFn)(int i, Row& r);
struct List {
  i16 n, sel, top, shown, y0_, y1_; RowFn fn;            // y0_, y1_: the room it was drawn in last, 0 before that
  void set(int count, RowFn f) { n = (i16)count; fn = f; if (sel >= n) sel = (i16)hi(0, n - 1); if (top > sel) top = sel; settle(1); }
  void draw(int y0 = TOP + XS, int y1 = 0);               // y1 0: as far as the page goes
  bool key(Key k);                                        // up and down one, left and right a page
  void settle(int dir); int heightAt(int i); void go(int d); void page(int d); bool head(int i);
};
typedef void (*Pick)(int i);
typedef void (*Got)(const char* s);
namespace ui {
void fact(int& y, const char* what, const char* value, bool last = false); // “Voltage … 4.08 V”: y is the top of the words, and goes on to the next
const Font& font(Role r);
int pitch(const Font& f);                                 // from line to line in running text
Rect page(const char* title, const char* sub = nullptr, bool clock = true); // the tab, the status, the lines; gives the body
S48 longDate(int day, bool clock);                         // as much of the date as the tab has room for, never cut
void status(int left);                                     // left: where the page's name ends, the clock stands in the middle from there; -1 no clock
void keys(Hint back, Hint ok, Hint left, Hint right, int holds = 0); // holds: bit 0 Back, bit 1 OK have more when held
void listKeys(Hint ok = "Open", int holds = 0, bool any = true); // a list: the arrows move the black bar up and down, the two sides go a page at a time. any: is there something to move over
extern i16 strip;                                        // how high a strip stands at the foot of the page: a few words at the foot stand above it
extern u8 hints;                                           // a bit for each of the four front keys that has a drawing; 16: ‹ and › stand on the page, 32: they stand on the front arrows as well, and the two sides do the same
extern u8 pair;                                          // what the front arrows do, as the bar draws them: 0 left and right, 1 up and down, 2 less and more. The two sides do the other direction
void put(Rect box, const char* s, Role r, int c = 1, Align a = A_LEFT);       // one line, cut with … when it must be
void putf(Rect box, const char* s, const Font& f, int c = 1, Align a = A_LEFT, bool mayCut = true);
int para(int x, int y, int w, int max, const char* s, const Font& f, int c = 1, Align a = A_LEFT, bool draw = true); // wrapped; gives the height from the first capital to the last baseline
int lineEnd(const char* s, const Font& f, int w, int* next); // where a wrapped line stops
int section(int y, const char* label, const char* right = nullptr); // gives where the content starts
void card(Rect r, bool sel);
void tile(Rect r, int icon, const char* label, const char* state, bool sel);
void button(Rect r, int icon, const char* label, bool on, bool sel); // the icon alone in the middle, black means on, a ring means chosen; the name small below
void sides(int cy, int x0 = 0, int x1 = 0);             // small arrows in the two margins: here the keys on the sides go to and fro
void tabs(int y, const char* const* names, int n, int sel);
void bar(Rect r, int v, int max, int c = 1);
Rect battery(int x, int cy, int percent, bool big, int c = 1);
void tick(int x, int cy, bool on, int c = 1);
void todoBox(int x, int y, int d);                        // the same box beside small words, as high as they are
void toggle(int right, int cy, bool on, int c = 1);
void empty(int icon, const char* title, const char* line);
void logo(int x, int y, int s, int at);                    // day and night: an N in a square of s dots, light where night has come, dark where day still is. at: how far the night reaches from the left
int brand(int y, int s, bool beside = false, bool draw = true, int night = -1); // the logo and the name under it or beside it, in the middle; gives their height. night: how far it reaches, else half
void noCard(const char* line);                       // the same where the card should be: it is missing (then this line), or it can't be read
void scroll(int from, int shown, int n, int y0, int y1);
// on top of a page
void menu(const char* title, const char* const* items, int n, int sel, Pick cb, const u8* icons = nullptr);
void confirm(const char* title, const char* text, const char* yes, Pick cb);   // 1 for yes; nothing for no
void tell(const char* title, const char* text);
void amount(const char* title, int v, int lo, int hi, int step, void (*fmt)(int, S48&), Pick cb);
void ask(const char* title, const char* start, bool lines, Got cb, bool raw = false, int max = 0); // the keyboard; raw: a password or an address, no capitals and no words offered. max: what the one who asks can keep, so that nobody writes for nothing
void edit(const char* title, char* text, int cap, Got cb); // the same for a longer text, in a place of its own
void draft(int how); constexpr const char* DRAFT = "/x3os/draft.txt"; // what is being written, in case the power goes before it is kept. how: 1 now, 2 now, and it stays there, 0 it goes once nobody writes any more
bool writing(); void typed(u32 c); bool typedNav(int usage, bool ctrl); // from a keyboard over Bluetooth
void pick(const char* title, int n, int sel, RowFn fn, Pick cb);                // a whole page to choose from
void toast(const char* s);
void pill(const char* s, int y, bool up = false);                          // a few words over whatever is there
extern u8 faint; extern bool edge; // edge: the bar that says how far a list goes stands on the line between two halves
                                          // a list that is only looked at: 1 its chosen row in a frame, 2 none is chosen
int figure(int x, int y, int w, const char* big, const char* unit, Align a = A_LEFT, int* wide = nullptr); // the one number a page is about, with what it is counted in beside it; gives the height of its digits
const Font& sized(const char* s, int w, const Font& f);   // the font, or the largest smaller one in which it fits: the OS never cuts its own words
int split(int at = 300, int top = TOP);                             // turned: the line between the two halves of a page, 24 from both; top: where the page begins, 0 when nothing stands over it. Columns: Col(0, at) and Col(at, W - at)
// the page has another shape now
bool modal(); void closeModal(); void drawModal(bool toastOnly = false); bool keyModal(Key k, Press p); bool tickToast(); u32 toastLeft();
}
