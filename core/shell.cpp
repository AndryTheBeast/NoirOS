#include "shell.h"
#include "pet.h"
#include "hid.h"
using namespace gfx;
Counts cnt; Str<200> noteStart;
extern void newsOpen(int), newsDraw(), newsClose(), todayOpen(int), todayDraw(), weatherOpen(int), weatherDraw(), calOpen(int), calDraw(), todoOpen(int), todoDraw(), notesOpen(int), notesDraw(), filesOpen(int), filesDraw(), clockOpen(int), clockDraw(), habitsOpen(int), habitsDraw(), focusOpen(int), focusDraw(), calcOpen(int), calcDraw(), setOpen(int), setDraw(), setClose(), walletOpen(int), walletDraw(), levelOpen(int), levelDraw(), gamesOpen(int), gamesDraw(), gamesClose(), gamesKeep(), petOpen(int), petDraw(), petClose(), searchOpen(int), searchDraw(), searchClose();
extern bool newsKey(Key, Press), todayKey(Key, Press), weatherKey(Key, Press), calKey(Key, Press), todoKey(Key, Press), notesKey(Key, Press), filesKey(Key, Press), clockKey(Key, Press), habitsKey(Key, Press), focusKey(Key, Press), calcKey(Key, Press), setKey(Key, Press), walletKey(Key, Press), levelKey(Key, Press), gamesKey(Key, Press), petKey(Key, Press), searchKey(Key, Press);
const App APPS[ALL_N] = {
  {"News", IC_NEWS, newsOpen, newsDraw, newsKey, newsClose}, {"Today", IC_SUN, todayOpen, todayDraw, todayKey, nullptr}, {"Weather", IC_CLOUD_SUN, weatherOpen, weatherDraw, weatherKey, nullptr}, {"Calendar", IC_CALENDAR, calOpen, calDraw, calKey, nullptr},
  {"To-Do", IC_TODO, todoOpen, todoDraw, todoKey, nullptr}, {"Notes", IC_NOTES, notesOpen, notesDraw, notesKey, nullptr}, {"Files", IC_FOLDER, filesOpen, filesDraw, filesKey, nullptr}, {"Clock", IC_CLOCK, clockOpen, clockDraw, clockKey, nullptr},
  {"Habits", IC_HABIT, habitsOpen, habitsDraw, habitsKey, nullptr}, {"Focus", IC_FOCUS, focusOpen, focusDraw, focusKey, nullptr}, {"Calculator", IC_CALCULATOR, calcOpen, calcDraw, calcKey, nullptr}, {"Settings", IC_SETTINGS, setOpen, setDraw, setKey, setClose},
  {"Wallet", IC_WALLET, walletOpen, walletDraw, walletKey, nullptr}, {"Level", IC_LEVEL, levelOpen, levelDraw, levelKey, nullptr}, {"Games", IC_GAME, gamesOpen, gamesDraw, gamesKey, gamesClose}, {"Companion", IC_PET, petOpen, petDraw, petKey, petClose},
  {"Search", IC_SEARCH, searchOpen, searchDraw, searchKey, searchClose},
};

// ---------------------------------------------------------------- the glass: only what changed, and a clean when it has earned one
static constexpr int TILES = 11 * 18; // tiles of 48 x 44; turned, of 72 x 48: whole bytes of the glass both ways
static u32 seen[TILES]; static u8 wear[TILES]; static bool gone; static int stage = -1; /* of the start and of power off: core/start.cpp */ static bool unknown = true, afresh, wipe, grayOn; static const char* grayPath; // afresh: nothing on the glass is known to be right, but it needs no flash. wipe: also before a picture in grays, whose own push is too weak to take away what stood there
static u32 mix(u32 h, u32 a) { h = (h ^ a) * 16777619u; return h ^ h >> 15; }
static u32 tileHash(int x, int y, int bytes, int high) { u32 h = 2166136261u; for (int j = 0; j < high; j++) { const u8* p = fb + (y + j) * STRIDE + x; int i = 0; for (; i + 4 <= bytes; i += 4) h = mix(h, p[i] | p[i + 1] << 8 | p[i + 2] << 16 | (u32)p[i + 3] << 24); u32 a = 0; for (; i < bytes; i++) a = a << 8 | p[i]; h = mix(h, a); } return h; }
static constexpr u32 ASKING = 60000, ALERT = 120000; // ASKING: how long it waits for the unlock keys before the lock comes back. ALERT: // an alert that nobody answers gives the glass back to the clock
static void toGlass(int& x, int& y, int& w, int& h) { if (!turn) return; const int a = x; x = turn == 1 ? PW - y - h : y; y = turn == 1 ? a : PH - a - w; swap(w, h); } // from the page to the glass
// Pictures in grays. The glass shows one below, and the page's cards on it. Only cards are refreshed after that, so the picture stays while the clock on it goes on
static gfx::Card shown[COUNT(gfx::cards)], blink[COUNT(gfx::cards)]; static int shownN, blinkN; static const char* shownPath; static bool turnedOver; static int grayH = -1, grayAt; static bool grayBad;
static bool grays() { // the whole glass anew: the picture, and what stands on it
  u16 t[16]; const int n = hal_tones(t); int planes = 0; while (1 << planes < n) planes++; u8 head[4]; grayH = hal_open(grayPath, 0); if (grayH < 0) return false; bool ok = hal_read(grayH, head, 4) == 4 && head[0] == 'X' && head[1] == '3' && head[2] == 'G' && head[3] == planes && hal_size(grayH) == 4 + (u32)PBYTES * (u32)planes;
  const bool was = grayOn; if (ok) { grayOn = true; grayBad = false; grayAt = -1; ok = hal_gray(planes) == 0 && !grayBad; } hal_close(grayH); grayH = -1; if (!ok) grayOn = was; return ok;
}
static void coat(u8* o, const u8* p, const u8* under, int y) { u8 m[PSTRIDE], f[PSTRIDE]; gfx::coverRow(gfx::cards, gfx::cardN, y, m); if (turnedOver) gfx::coverRow(blink, blinkN, y, f); for (int i = 0; i < PSTRIDE; i++) { const u8 v = turnedOver ? p[i] ^ f[i] : p[i]; o[i] = (u8)((v & m[i]) | ((under ? under[i] : gfx::dark ? 0xff : 0) & ~m[i])); } }
static const u8* grayRow(int plane, int y) { static u8 out[PSTRIDE], b[8 * PSTRIDE]; const bool flip = turn == 3; const int r = flip ? PH - 1 - y : y, at = plane * (PH / 8) + r / 8; if (at != grayAt) { grayAt = at; hal_seek(grayH, 4 + (u32)at * sizeof b); if (hal_read(grayH, b, sizeof b) != (int)sizeof b) grayBad = true, memset(b, 0, sizeof b); }
  const u8* p = b + (r & 7) * PSTRIDE; u8 back[PSTRIDE]; if (flip) { for (int i = 0; i < PSTRIDE; i++) { u8 v = p[PSTRIDE - 1 - i]; v = (u8)(v >> 4 | v << 4); v = (u8)((v >> 2 & 0x33) | (v & 0x33) << 2); back[i] = (u8)((v >> 1 & 0x55) | (v & 0x55) << 1); } p = back; } coat(out, glassRow(y), p, y); return out; }
static bool had(const gfx::Card* l, int n, const gfx::Card& c) { while (n--) if (!memcmp(l++, &c, sizeof c)) return true; return false; }
static void present() {
  if (hal_waiting() && stage < 0) return; // more keys have come in while the last page went out: the one after them is the one to see
  static u32 now_[TILES]; const int TW = turn ? 72 : 48, TH = turn ? 48 : 44, TX = CW / TW, TY = CH / TH, N = TX * TY; for (int i = 0; i < N; i++) now_[i] = tileHash(i % TX * TW / 8, i / TX * TH, TW / 8, TH); blinkN = 0;
  if (grayPath) {
    bool again = !grayOn || afresh || unknown || grayPath != shownPath; for (int i = 0; i < shownN && !again; i++) again = !had(gfx::cards, gfx::cardN, shown[i]); // a card that is gone leaves a hole in the picture
    if (again) { if (wipe) { const bool was = grayOn; grayOn = true; hal_present(0, 0, PW, PH, R_CLEAN); grayOn = was; wipe = false; } /* what stands on it comes first, on an even ground */ if (grays()) { shownPath = grayPath; memcpy(shown, gfx::cards, sizeof shown); shownN = gfx::cardN; memcpy(seen, now_, sizeof seen); memset(wear, 0, sizeof wear); unknown = afresh = false; return; } grayPath = nullptr; } // the cards went out with it
    else for (int i = 0; i < gfx::cardN; i++) if (!had(shown, shownN, gfx::cards[i])) blink[blinkN++] = gfx::cards[i]; // a new one has grays below it
  }
  if (!grayPath && grayOn) grayOn = false, unknown = true;
  int x0 = TX, y0 = TY, x1 = -1, y1 = -1, n = 0, worst = 0; bool all = unknown || afresh;
  for (int i = 0; i < N; i++) if (all || now_[i] != seen[i]) { seen[i] = now_[i]; int x = i % TX, y = i / TX; x0 = lo(x0, x); x1 = hi(x1, x); y0 = lo(y0, y); y1 = hi(y1, y); n++; if (wear[i] < 255) wear[i]++; worst = hi(worst, (int)wear[i]); }
  if (!n && !blinkN) return; static const u8 SOFT[3] = {6, 14, 28}, HARD[3] = {20, 45, 90}; const int soft = SOFT[S.clean], hard = HARD[S.clean];
  int x = x0 * TW, y = y0 * TH, w = (x1 + 1 - x0) * TW, h = (y1 + 1 - y0) * TH;
  if (grayOn) { // a clean refresh would wipe the picture away, so a card is cleaned by turning it over and back
    if (n) toGlass(x, y, w, h); int a = PW, b = PH, c = 0, d = 0; if (n && worst >= hard) { for (int i = 0; i < gfx::cardN; i++) { const gfx::Card& k = gfx::cards[i]; if (k.x < x + w && k.x + k.w > x && k.y < y + h && k.y + k.h > y && !had(blink, blinkN, k)) blink[blinkN++] = k; } for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) wear[j * TX + i] = 0; }
    for (int i = 0; i < blinkN; i++) { const gfx::Card& k = blink[i]; a = lo(a, k.x & ~7); b = lo(b, (int)k.y); c = hi(c, (k.x + k.w + 7) & ~7); d = hi(d, k.y + k.h); } a = hi(a, 0); b = hi(b, 0); c = lo(c, PW); d = lo(d, PH);
    if (blinkN) { turnedOver = true; hal_present(a, b, c - a, d - b, R_FAST); turnedOver = false; if (n) c = hi(c, x + w), d = hi(d, y + h), a = lo(a, x), b = lo(b, y); x = a; y = b; w = c - a; h = d - b; } memcpy(shown, gfx::cards, sizeof shown); shownN = gfx::cardN; hal_present(x, y, w, h, R_FAST); return; }
  int mode = unknown ? stage >= 0 ? R_FIRST : R_FULL : afresh ? R_CLEAN : R_FAST; if (!all && n * 2 >= N && worst >= soft) mode = R_CLEAN; // a new page is the moment nobody minds it
  if (mode != R_FAST) { x = y = 0; w = CW; h = CH; memset(wear, 0, sizeof wear); }
  else if (worst >= hard) { mode = R_CLEAN; for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) wear[j * TX + i] = 0; } // the same small place again and again: only that place
  unknown = afresh = wipe = false; toGlass(x, y, w, h); hal_present(x, y, w, h, mode);
}

// ---------------------------------------------------------------- state
enum View { V_HOME, V_APP, V_LOCK, V_CODE, V_WELCOME, V_START, V_CHANGE };
static u8 view, app_, under; static bool quick; static u32 lastKey, codeAt; static int wake, wStep, glance, wrong, codeGot; static bool longRead; static u8 typed[8];
static struct Alert { bool on; u8 icon; i8 app; u8 blinks, arg; u32 at; Str<76> title; Str<120> text; } al, older; static Str<112> missed; static int nMissed; // older: what a newer one came on top of, it comes again after that. missed: what nobody answered, it stands on the lock until that is opened
static void miss(Alert& a) { if (!a.on) return; a.on = false; const Clock c = now(); missed.clear(); if (++nMissed > 1) missed.num(nMissed).add(" missed, "); missed.add(fmtMin((c.h * 60 + c.m - (int)((hal_ms() - a.at) / 60000) % 1440 + 1440) % 1440)).add("  ").add(a.title); }
alignas(8) u8 os::arena[ARENA];
int os::front() { return view == V_APP ? app_ : -1; }
bool os::locked() { return view == V_LOCK || view == V_CODE; }
void os::wakeIn(int ms) { if (wake < 0 || ms < wake) wake = hi(20, ms); }
void os::reading() { longRead = true; } void os::touched() { lastKey = hal_ms(); } static bool stays; void os::still() { stays = true; }
void os::gray(const char* p) { grayPath = p; gfx::over = p; gfx::cardN = 0; }
void os::grayNew() { if (grayOn) unknown = true; }
void os::busy() { ui::pill("One moment", (KEYS - 54) / 2); present(); }
void os::alert(int ic, const char* t, const char* x, int a, int g) { if (al.on) miss(older), older = al; al.on = true; al.icon = (u8)ic; al.app = (i8)a; al.arg = (u8)g; al.blinks = 6; al.at = hal_ms(); al.title.fit(t); al.text.fit(x); }
static void leave() { if (view == V_APP || (os::locked() && under == V_APP)) if (APPS[app_].close) APPS[app_].close(); }
static i8 cameFrom = -1; Path os::wanted; void os::openFrom(int from, int a, int arg) { open(a, arg); cameFrom = (i8)from; }
void os::open(int a, int arg) { leave(); cameFrom = -1; app_ = (u8)a; view = V_APP; memset(arena, 0, sizeof arena); ui::closeModal(); APPS[a].open(arg); }
void os::home() { leave(); view = V_HOME; ui::closeModal(); counts(); }
void os::lock() { if (locked()) return; ui::draft(1); if (!ui::writing()) ui::closeModal(); if (view == V_APP && app_ == A_GAMES) gamesKeep(); /* whatever happens on the lock, the game is safe */ quick = false; under = view; view = V_LOCK; glance = 0; cal::refresh(); todo::refresh(); }
static void opened() { missed.clear(); nMissed = 0; view = under; } static void unlock() { if (!S.codeN) { opened(); return; } view = V_CODE; codeGot = 0; codeAt = hal_ms(); }
void os::shot() { // what the glass shows, as a picture every computer opens
  hal_mkdir("/screenshots"); Clock c = now(); Date d = dateOf(c.day); S96 p("/screenshots/"); p.num(d.y, 4).ch('-').num(d.m, 2).ch('-').num(d.d, 2).ch(' ').num(c.h, 2).ch('.').num(c.m, 2).ch('.').num(c.sod % 60, 2).add(".bmp"); int h = hal_open(p, 1); if (h < 0) { ui::toast("There is no card to keep it on"); return; }
  const int sb = (STRIDE + 3) / 4 * 4; u8 head[62] = {'B', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 62, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x26, 0x28, 0, 0, 0x26, 0x28, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 255, 255, 255, 0, 0, 0, 0, 0}; auto le = [&](int at, int v) { head[at] = (u8)v; head[at + 1] = (u8)(v >> 8); }; le(2, 62 + sb * CH); le(18, CW); le(22, CH); le(34, sb * CH);
  bool ok = hal_write(h, head, 62) == 62; u8 line_[(PH / 8 + 3) / 4 * 4] = {}; for (int y = CH - 1; y >= 0 && ok; y--) { memcpy(line_, fb + y * STRIDE, (__SIZE_TYPE__)STRIDE); ok = hal_write(h, line_, sb) == sb; } ok = hal_close(h) >= 0 && ok; if (!ok) hal_remove(p); ui::toast(ok ? "Screenshot saved" : "The card is full");
}

// ---------------------------------------------------------------- timers: they end at a time, so sleep and a restart don't touch them
namespace timer {
T t[2]; bool resting; static const char* const FILE = "/x3os/timers.txt"; // resting: what runs next in Focus, or runs now, is the rest after a round. It has to outlive a restart, or a rest would count as work
static void keep() { Str<120> o; for (T& k : t) { o.num((int)(k.end / 100000)).ch(' ').num((int)(k.end % 100000)).ch(' ').num(k.total).ch(' ').num(k.left).ch(' ').num(k.on).ch('\n'); } o.add(resting ? "rest\n" : ""); hal_mkdir(BASE); writeAll(FILE, o.s, o.n); }
static void load() { memset(t, 0, sizeof t); Lines in(FILE); char l[60]; for (int i = 0; i < 2 && in.ok() && in.next(l, sizeof l); i++) { const char* p = l; int v[5] = {}, u; for (int& x : v) { x = toInt(p, &u); p += u; if (*p == ' ') p++; } t[i] = {(u32)v[0] * 100000 + (u32)v[1], clamp(v[2], 0, 360000), clamp(v[3], 0, 360000), v[4] == 1}; } resting = in.ok() && in.next(l, sizeof l) && eq(l, "rest") && (t[1].on || t[1].left > 0); }
void clock() { // the clock was set, by hand or by the net: what runs goes on for as long as it was meant to. In half a minute the chip's own count is never that far off
  static u32 ms0, utc0; static bool had; const u32 ms = hal_ms(), utc = hal_utc(); const i32 jump = (i32)(utc - utc0) - (i32)((ms - ms0) / 1000); bool any = false; if (had && iabs(jump) > 30) for (T& k : t) if (k.on) k.end += (u32)jump, any = true; had = true; ms0 = ms; utc0 = utc; if (any) keep();
}
int left(int i) { clock(); if (!t[i].on) return t[i].left; u32 n = hal_utc(); return t[i].end > n ? lo((int)(t[i].end - n), hi(1, t[i].total)) : 0; } // the clock set back must not make it longer
bool set(int i) { return t[i].on || t[i].left > 0; }
void start(int i, int s) { clock(); t[i].total = hi(t[i].on || t[i].left ? t[i].total : 0, s); t[i].end = hal_utc() + (u32)s; t[i].left = 0; t[i].on = true; keep(); }
void pause(int i) { if (!t[i].on) return; t[i].left = left(i); t[i].on = false; keep(); }
void stop(int i) { t[i] = T(); keep(); }
S48 fmt(int s) { S48 o; if (s >= 3600) o.num(s / 3600).ch(':').num(s / 60 % 60, 2).ch(':').num(s % 60, 2); else o.num(s / 60).ch(':').num(s % 60, 2); return o; }
}

// ---------------------------------------------------------------- what goes on behind
void os::counts() {
  static DirEnt e; static Path last; u32 when = 0; last.clear(); noteStart.clear(); cnt.notes = cnt.cards = cnt.habits = cnt.habitsDone = 0; int h = hal_dir("/Notes"); if (h >= 0) { while (hal_next(h, &e) == 1) if (!e.dir && e.name[0] != '.') { cnt.notes++; if (e.time >= when && len(e.name) < 240) when = e.time, last.set(e.name); } hal_close(h); }
  if (last.n) { Path f("/Notes/"); f.add(last); h = hal_open(f, 0); if (h >= 0) { char b[200]; int n = hal_read(h, b, sizeof b - 1); hal_close(h); b[hi(0, n)] = 0; bool gap = false; for (const char* q = b; *q; q++) { if ((u8)*q <= ' ') { gap = noteStart.n > 0; continue; } if (gap) noteStart.ch(' '), gap = false; noteStart.ch(*q); } noteStart.trimHalf(); } }
  char l[200]; { Lines in("/x3os/wallet.txt"); while (in.ok() && in.next(l, sizeof l)) if (*l && *l != '#' && find(l, '|') > 0) cnt.cards++; }
  { Lines in("/x3os/habits.txt"); Date d = dateOf(now().day); Str<12> t; t.num(d.y, 4).ch('-').num(d.m, 2).ch('-').num(d.d, 2); char* const w = lineIn; while (in.ok() && in.next(w, sizeof lineIn)) if (*w && *w != '#') { cnt.habits++; for (const char* p = w; *p; p++) if (*p == '2' && starts(p, t)) { cnt.habitsDone++; break; } } }
  cnt.focus = 0; { Lines in("/x3os/focus.txt"); while (in.ok() && in.next(l, sizeof l)) if (len(l) > 11 && daysOf(toInt(l), toInt(l + 5), toInt(l + 8)) == now().day) cnt.focus = (i16)toInt(l + 11); }

}
// ---------------------------------------------------------------- Remote testing. Two clocks watch over its end: the time of day, and the hours since it was turned on, in case somebody sets the clock back
u32 remote::till; static u32 remoteEnd;
void remote::start(int hours) { hours = clamp(hours, 1, MOST); till = hal_utc() + (u32)hours * 3600; remoteEnd = hal_ms() + (u32)hours * 3600000; S.wifi = 1; saveSettings(); hal_remote_set(till); }
void remote::stop(bool say) { if (!till) return; hal_remote_set(till = 0); if (say && !os::locked()) ui::toast("Remote testing is off"); }
void remote::begin() { // after a start
  till = hal_remote_till(); if (!till) return; const u32 t = hal_utc(); if (t >= till || till - t > MOST * 3600u) { stop(false); return; } remoteEnd = hal_ms() + (till - t) * 1000; hal_remote_set(till);
}
void remote::tick() { if (!till) return; const int pc = hal_battery(); if (hal_utc() >= till || (i32)(hal_ms() - remoteEnd) >= 0 || !S.wifi || (pc >= 0 && pc < 10 && hal_charging() <= 0)) stop(true); }
static void readCard(); extern void picsLoad(), binDaily();
void os::newCard() { readCard(); }
static void readCard() { loadSettings(); weather::load(); news::refresh(); cal::refresh(); todo::refresh(); sync::loadStamp(); power::load(); timer::load(); os::counts(); pet::load(); update::begin(); picsLoad(); }
static int minuteSeen = -1; static const i16 AHEAD[4] = {-1, 0, 10, 30};
extern bool rescued(); // core/apps/files.cpp
static int step() { // on the lock, saving power: how many minutes until the page has something else to say. The clock goes in fives, a reminder comes when it is due
  if (view != V_LOCK || al.on || !power::saving()) return 1; const Clock c = now(); const int m = c.h * 60 + c.m, a = AHEAD[S.remind & 3]; int k = 5 - m % 5; if (a >= 0 && !S.quiet) { const auto look = [&](const Event* e, int n, int late) { for (int i = 0; i < n; i++) if (const int d = e[i].from + late - a - m; e[i].from >= 0 && d > 0) k = lo(k, d); }; look(cal::today, cal::nToday, 0); look(cal::tomorrow, cal::nTomorrow, 1440); } return k;
}
static void behind() { // every tick
  if (view == V_CHANGE) { update::tick(); return; } // nothing may come between
  timer::clock(); Clock c = now(); ui::tickToast(); sync::tick(); update::tick(); remote::tick(); power::tick();
  for (int i = 0; i < 2; i++) if (timer::t[i].on && timer::left(i) == 0) {
    int total = timer::t[i].total; bool late = hal_utc() > timer::t[i].end + 90; timer::stop(i); extern void focusEnded(int, bool); if (i == 1) focusEnded(total, late); else { S48 x = fmtSpan(hi(1, total / 60)); if (total < 60) x.clear().num(total).add(" seconds"); x.add(late ? " ended while the X3 was off" : " are over"); os::alert(IC_TIMER, "Time is up", x, A_CLOCK); }
  }
  if (al.on && hal_ms() - al.at >= ALERT) { miss(older); miss(al); lastKey = hal_ms() - 1800000; }
  int mn = (int)(c.local / 60); if (mn == minuteSeen) return; ui::draft(1); bool first = minuteSeen < 0; int was = minuteSeen; minuteSeen = mn; static u32 seenAt; const u32 gone = hal_utc() / 60 - seenAt; seenAt += gone; // the minutes that really went by: in the night the clocks go forward the hands jump an hour, and nothing else does
  if (cal::cachedDay != c.day) { cal::refresh(); todo::refresh(); os::counts(); power::note(hal_battery()); }
  if (!first && !power::saving() && (hal_battery() < 0 || hal_battery() >= 15) && hal_card() && !sync::busy() && !update::busy() && !ui::writing() && view != V_WELCOME && (os::locked() || hal_ms() - lastKey > 60000)) pic::daily(), binDaily(); // while nobody waits
  int m = c.h * 60 + c.m, a = AHEAD[S.remind];
  cal::minute(m); if (!first && a >= 0 && !S.quiet && mn > was && gone < 6 && mn - was <= (int)gone + 60) { // every event that is due in this minute, also one just after midnight, in one message
    const Event* one = nullptr; int more = 0; auto look = [&](const Event* e, int n, int late) { for (int i = 0; i < n; i++) if (e[i].from >= 0 && e[i].from + late - a <= m && e[i].from + late - a > m - (mn - was)) { if (one) more++; else one = e + i; } }; look(cal::today, cal::nToday, 0); look(cal::tomorrow, cal::nTomorrow, 1440);
    if (one) { const int in = lo(a, (one->from - m + 1440) % 1440); Str<120> x; if (in) x.add("In ").num(in).add(in == 1 ? " minute, at " : " minutes, at "); else x.add("Now, "); x.add(fmtMin(one->from)); if (more) x.add(", and ").num(more).add(" more"); else if (one->where.n) x.add(" · ").add(one->where); os::alert(IC_BELL, one->what, x, A_TODAY); } }
  static const u8 EVERY[4] = {0, 1, 3, 6}; int ev = EVERY[S.syncEvery], pc = hal_battery(); if (power::saving()) ev = 0; else if (pc >= 0 && pc < 15) ev *= 2; static u32 tried; u32 t = hal_utc();
  if (ev && S.wifi && !sync::busy() && !update::busy() && (c.h >= 6 || !sync::last) && (t >= sync::last + (u32)ev * 3600 || t < sync::last) && (t >= tried + 1800 || t < tried)) { tried = t; sync::start(false); } // nobody reads the news at night
}

// ---------------------------------------------------------------- drawing
static void drawAlert() {
  clear(); if (al.blinks & 1) flood(1); int c = al.blinks & 1 ? 0 : 1; const Font &f = F_b40, &g = ui::font(T_BODY); int th = ui::para(LG, 0, W - 2 * LG, 3, al.title, f, 1, A_MID, false), xh = al.text.n ? ui::para(LG, 0, W - 2 * LG, 3, al.text, g, 1, A_MID, false) + 24 : 0, h = 96 + 36 + th + xh, y = (KEYS - h) / 2;
  icon(al.icon, 96, W, 2 * y + 96, c); y += 96 + 36; ui::para(LG, y, W - 2 * LG, 3, al.title, f, c, A_MID); y += th + 24; if (al.text.n) ui::para(LG, y, W - 2 * LG, 3, al.text, g, c, A_MID);
  if (!(al.blinks & 1)) ui::keys("Back", al.app >= 0 && !ui::writing() ? "Open" : "Fine", Hint(), Hint());
}
static void drawCode() {
  ui::page("Locked"); const int N_ = S.codeN, w = N_ * 28 + (N_ - 1) * 20, bot = turn ? H : KEYS; int y = TOP + (bot - TOP - (96 + 40 + 29 + 40 + 28 + 40 + 19)) / 2; icon(IC_LOCK, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, (i16)W, 96}, 0, 0, iconInk(IC_LOCK, 96, W, 2 * y + 96)); y += 96 + 40; ui::put({G, (i16)y, (i16)IN, 29}, "Your keys", T_H2, 1, A_MID); y += 29 + 40; for (int i = 0; i < N_; i++) { int cx = W - w + 2 * i * 48 + 28; if (i < codeGot) disc(cx, 2 * y + 28, 28); else ring(cx, 2 * y + 28, 28, 2); }
  y += 28 + 40; bool wait = wrong >= 5 && hal_ms() - codeAt < 30000; if (wait) { S48 t("Wait "); t.num((int)(30000 - (hal_ms() - codeAt) + 999) / 1000).add(" seconds"); ui::put({G, (i16)y, (i16)IN, 19}, t, T_BODY, 1, A_MID); os::wakeIn(1000); } else if (wrong) ui::put({G, (i16)y, (i16)IN, 19}, "That was not it. Once more", T_BODY, 1, A_MID);
}
// Which way up. The sensor has no line to call with, so it is asked: twice a second while someone presses keys, less when they read, and on the lock with each minute.
static int cand = -1; static u32 realAt; static bool planned; // when something is due that is more than a look at the sensor: a look never moves it
static void stands(int t) { if (t == turn) return; gfx::stand(t, true); afresh = true; }
static int leaning() { if (!S.rotate) return 0; if (stays && view == V_APP) return turn; int x = hal_tilt(0), y = hal_tilt(1); if (x == -9999) return 0; if (iabs(x) > 650 && iabs(y) < 500) return x > 0 ? 1 : 3; if (y > 650 && iabs(x) < 500) return 0; return turn; } // flat on a table it stays as it was
static bool turning() { int t = leaning(); if (t == turn) { cand = -1; return false; } if (t != cand) { cand = t; return false; } cand = -1; stands(t); return true; } // seen twice: not a hand that only shook
static void render() {
  static bool onLock; const bool lockNow = view == V_LOCK && !al.on; if (lockNow && !onLock) afresh = wipe = true; onLock = lockNow; // the lock stands there for hours: nothing of what was there before may shine through, a page, a reminder or the unlock keys
  if (gone) return; ui::draft(0); wake = -1; ui::pair = ui::hints = 0; ui::strip = 0; longRead = stays = false; os::gray(nullptr); gfx::dark = S.dark; if (!S.rotate) stands(0); gfx::stand(turn, al.on || (!os::locked() && view != V_START && view != V_CHANGE)); clear();
  if (al.on) drawAlert();
  else { switch (view) { case V_HOME: drawHome(); break; case V_APP: APPS[app_].draw(); break; case V_LOCK: { bool said = false; if (S.face == F_OWN) said = drawOwn(missed); else drawLock(S.face, glance); if (missed.n && !said) ui::pill(missed, S.face == F_PICTURE ? 24 : H - 24, S.face != F_PICTURE); break; } case V_CODE: drawCode(); break; case V_WELCOME: drawWelcome(wStep); break; case V_CHANGE: drawChange(); break; case V_START: if (stage < 6) drawStart(stage); else if (stage == 6) drawLast(S.last); else drawEmpty(); break; } if (quick) drawQuick(); if (!os::locked()) ui::drawModal(quick); }
  present();
}

void os::off(bool empty) { // the night goes on until it covers the logo, then the picture that stays
  ui::draft(2); leave(); ui::closeModal(); al.on = older.on = quick = false; view = V_START; afresh = true; if (!empty && !S.atOnce) for (stage = 3; stage < 6; stage++) render(); stage = empty ? 7 : 6; unknown = wipe = true; render(); power::rest(); gone = true; hal_off();
}
void os::changing(int how) { static u8 before; if (how == 1) before = view, ui::closeModal(), al.on = older.on = quick = false, view = V_CHANGE, afresh = true, render(); else if (how == 2) render(), power::rest(), gone = true; else gone = false, view = before, afresh = true; } // it may have been locked meanwhile
void os::welcome() { leave(); ui::closeModal(); quick = false; view = V_WELCOME; wStep = W_HELLO; }
void welcomeGo(int by) { // to the page before or after; the one about the card only comes when something is wrong with it
  if (welcomeAsks(wStep)) setClose(); int to = wStep + by; if (to == W_CARD && hal_card()) to += by; if (to < 0) { if (S.seen) os::home(); return; } if (to >= W_STEPS) { S.seen = 1; saveSettings(); view = V_HOME; ui::closeModal(); os::counts(); return; }
  wStep = to; memset(os::arena, 0, sizeof os::arena); ui::closeModal(); welcomeOpen(to);
}
void cleanGlass() { unknown = true; } u8 shotSoon; // the picture is of the page below, so first that one is drawn

// ---------------------------------------------------------------- from outside
#ifdef __wasm__
extern "C" void __wasm_call_ctors();
#define OUT(n) extern "C" __attribute__((export_name(#n)))
#else
#define OUT(n) extern "C"
#endif
static void keyCode(Key k) {
  u32 t = hal_ms(); if (wrong >= 5) { if (t - codeAt < 30000) return; wrong = 0; } typed[codeGot++] = (u8)k; if (codeGot < S.codeN) return; bool ok = true; for (int i = 0; i < S.codeN; i++) ok = ok && typed[i] == S.code[i]; codeGot = 0; if (ok) wrong = 0, opened(); else { wrong++; codeAt = t; }
}
OUT(x3_init) void x3_init() {
#ifdef __wasm__
  __wasm_call_ctors();
#endif
  gone = false; unknown = true; lastKey = hal_ms(); readCard(); remote::begin(); stands(leaning()); if (S.ble) hal_ble_set(1); minuteSeen = -1; if (power::empty()) { os::off(true); return; }
  if (!S.atOnce) { view = V_START; for (stage = 0; stage < 3; stage++) render(); stage = -1; afresh = true; } view = V_HOME; behind(); view = S.seen ? V_HOME : V_WELCOME; if (!S.seen) welcomeOpen(wStep = W_HELLO); if (S.seen && update::came.n) { if (updateNew()) os::open(A_SETTINGS, 2); else { S48 t("This is " OS_NAME " " OS_VERSION); ui::toast(t); } } if (S.seen && S.codeN) under = view, view = V_LOCK;
  if (S.seen && rescued()) os::alert(IC_NOTES, "Your words are still here", "What was being written when the X3 went off lies in Notes.", A_NOTES);
  if (S.seen && update::fell.n) { S48 t(VERSION); t.add(" is here again"); S96 l(update::fell); l.add(" did not start as it should. Nothing of yours is lost."); os::alert(IC_UNDO, t, l, A_SETTINGS, 3); } render();
}
static void act(Key k, Press p); static int raw = -1; int os::plain(int k) { return raw >= 0 ? raw : k; } // the key itself, for the unlock keys: those stay the same however the X3 is held
OUT(x3_key) void x3_key(int key, int press) {
  if (key < 0 || key > K_POWER) return; if (S.rotate && (os::locked() || hal_ms() - lastKey > 5000)) stands(leaning()); static const u8 TURNED[7] = {K_BACK, K_OK, K_RIGHT, K_LEFT, K_DOWN, K_UP, K_POWER}; // its top to the left, the right side key is the upper one, and in the rail the last front key stands first
  raw = key; int k = turn == 1 ? TURNED[key] : key; if (ui::pair && k >= K_LEFT && k <= K_DOWN) { static const u8 GO[2][4] = {{K_UP, K_DOWN, K_LEFT, K_RIGHT}, {K_DOWN, K_UP, K_LEFT, K_RIGHT}}; k = GO[ui::pair - 1][k - K_LEFT]; } else if (ui::hints & 32 && !ui::modal() && (k == K_UP || k == K_DOWN)) k = k == K_UP ? K_LEFT : K_RIGHT; // a front arrow does what the bar draws on it, the two sides do the other direction
  act((Key)k, (Press)press); raw = -1;
  render(); if (shotSoon) { shotSoon = 0; os::shot(); render(); }
}
static void act(Key k, Press p) {
  if (view == V_CHANGE || gone) return; lastKey = hal_ms(); planned = false; bool dir = k >= K_LEFT && k <= K_DOWN; if (p == P_REPEAT && !dir) return;
  if (al.on) { if (p == P_REPEAT) return; /* an arrow that is held must not wipe it away before it was seen */ bool o = k == K_OK && al.app >= 0 && !(os::locked() && S.codeN) && !ui::writing(); al.on = false; if (o) { if (os::locked()) opened(); quick = false; if (view != V_WELCOME) os::open(al.app, al.arg); } if (older.on) al = older, older.on = false, al.at = hal_ms(); }
  else if (k == K_POWER) { if (view == V_WELCOME) { if (!welcomeAsks(wStep)) welcomeKey(wStep, k, p); } else if (view == V_LOCK) unlock(); else if (view == V_CODE) view = V_LOCK; else if (p == P_LONG) { quick = !quick; if (quick) quickOpen(); } else os::lock(); }
  else if (view == V_LOCK) { if (dir) glance += k == K_LEFT || k == K_UP ? -1 : 1; }
  else if (view == V_CODE) { if (p != P_REPEAT) keyCode((Key)os::plain(k)); }
  else if (view == V_WELCOME && !ui::modal()) { if (k == K_BACK && p == P_LONG && S.seen) { if (welcomeAsks(wStep)) setClose(); os::home(); } else if (const int by = welcomeKey(wStep, welcomeAsks(wStep) ? k : (Key)os::plain(k), p)) welcomeGo(by); }
  else if (quick) { if (!keyQuick(k, p)) quick = false; }
  else if (ui::keyModal(k, p)) {}
  else if (k == K_BACK && p == P_LONG && view == V_APP) os::home();
  else if (view == V_APP) { if (!APPS[app_].key(k, p) && k == K_BACK) { if (cameFrom >= 0) os::open(cameFrom, 1); else os::home(); } }
  else if (!keyHome(k, p) && k == K_BACK) { quick = true; quickOpen(); }
}
static u32 lockMs() { static const u8 MIN[5] = {0, 1, 3, 5, 10}; int m = MIN[S.autoLock]; if (m && longRead) m = hi(m, 10); return (u32)m * 60000; }
OUT(x3_tick) void x3_tick() {
  if (S.rotate && !turning() && planned && (i32)(realAt - hal_ms()) > 4) return; // only the sensor was due
  planned = false;
  if (al.on && al.blinks) al.blinks--; behind();
  u32 l = lockMs(); if (l && !os::locked() && view != V_WELCOME && view != V_CHANGE && !al.on && !timer::t[1].on && hal_ms() - lastKey >= l) os::lock();
  if (view == V_CODE && !al.on && hal_ms() - lastKey >= ASKING) view = V_LOCK; render();
}
OUT(x3_next) int x3_next() { // milliseconds until something changes by itself
  u32 t = hal_utc(); int n = step() * 60000 - (int)(t % 60) * 1000; auto at = [&](int ms) { n = lo(n, hi(20, ms)); }; if (wake >= 0) at(wake); if (al.on) { u32 d = hal_ms() - al.at; at(d < ALERT ? (int)(ALERT - d) : 20); if (al.blinks) at(700); } if (ui::toastLeft()) at((int)ui::toastLeft()); if (sync::busy() || update::net()) at(1000); else if (update::busy()) return 20;
  for (auto& k : timer::t) if (k.on) at(k.end > t ? (int)lo<u32>(k.end - t, 60) * 1000 : 20); u32 l = lockMs(); if (l && !os::locked() && view != V_WELCOME && !al.on && !timer::t[1].on) { u32 d = hal_ms() - lastKey; at(d < l ? (int)(l - d) : 20); } if (view == V_CODE && !al.on) { const u32 d = hal_ms() - lastKey; at(d < ASKING ? (int)(ASKING - d) : 20); }
  if (u32 r = hal_ms() + (u32)n; !planned || (i32)(r - realAt) < 0) realAt = r, planned = true; n = hi(1, (int)(realAt - hal_ms())); if (S.rotate && cand >= 0) at(400); else if (S.rotate && !os::locked()) { u32 d = hal_ms() - lastKey; at(d < 60000 ? 500 : 2000); } return n;
}
// ---- from a keyboard over Bluetooth: in a text it writes, everywhere else it is the seven keys and a few short cuts
extern void newEvent(int), newTodo(), notesNew(), categories(); extern bool calcType(u32), notesType(u32), searchType(u32);
void bleSwitch(int on) { S.ble = on != 0; hal_ble_set(on); hid::clear(); saveSettings(); }
static bool shortcut(int u) { // with Ctrl
  switch (u) { case 0x0f: os::lock(); return true; case 0x0b: if (view == V_HOME) categories(); else os::home(); return true; case 0x11: os::open(A_NOTES); notesNew(); return true; case 0x17: ui::closeModal(); newTodo(); return true; case 0x09: os::open(A_SEARCH); return true; case 0x08: ui::closeModal(); newEvent(now().day); return true; case 0x36: os::open(A_SETTINGS); return true; }
  if (u >= 0x1e && u <= 0x26) { os::open(homeApp(u - 0x1e)); return true; } return false; // Ctrl and 1 to 9: the first nine apps on Home
}
static void typing(int a) {
  int u = a & 255, m = a >> 8 & 255; bool again = a >> 16 & 1, ctrl = (m & hid::CTRL) && !(m & (hid::ALT | hid::ALTGR)), sh = m & hid::SHIFT; if (view == V_CHANGE) return; lastKey = hal_ms(); if (u < 4 || u >= 0xe0) return; if (u == 0x46) { if (!again) os::shot(); return; }
  static const u8 GO[4] = {K_RIGHT, K_LEFT, K_DOWN, K_UP}; int k = u >= 0x4f && u <= 0x52 ? GO[u - 0x4f] : u == 0x28 || u == 0x58 || u == 0x65 ? K_OK : u == 0x29 || u == 0x2a ? K_BACK : u == 0x4b ? K_LEFT : u == 0x4e ? K_RIGHT : u == 0x2b ? (sh ? K_LEFT : K_RIGHT) : -1; Press p = again ? P_REPEAT : (u == 0x28 && sh) || u == 0x65 ? P_LONG : P_SHORT;
  if (al.on) { if (!again) act(k == K_OK || u == 0x2c ? K_OK : K_BACK, P_SHORT); return; } if (view == V_LOCK) { if (k >= K_LEFT) act((Key)k, p); else if (!again && (k >= 0 || u == 0x2c)) act(K_POWER, P_SHORT); return; }
  if (view != V_CODE && (view != V_WELCOME || ui::writing()) && !quick) {
    if (ui::writing()) { if (ctrl && u == 0x0f && !again) { os::lock(); return; } if (ctrl && u == 0x16) u = 0x28; if (ui::typedNav(u, ctrl)) return; hid::Got g = hid::letters(u, m, S.layout); for (int i = 0; i < g.n; i++) ui::typed(g.c[i]); return; }
    if (ctrl) { if (!again) shortcut(u); return; } if (again && k < K_LEFT) return; if (u == 0x3e) { sync::start(true); return; } if (u == 0x4a) { os::home(); return; }
    if (!ui::modal() && view == V_APP) { if (app_ == A_CALC && (u == 0x28 || u == 0x58 || u == 0x2a)) { calcType(u == 0x2a ? 8 : '\n'); return; } if (k < 0 && (app_ == A_CALC || app_ == A_NOTES || app_ == A_SEARCH)) { hid::Got g = hid::letters(u, m, S.layout); bool took = false; for (int i = 0; i < g.n; i++) { if (ui::writing()) ui::typed(g.c[i]), took = true; else took = app_ == A_CALC ? calcType(g.c[i]) : app_ == A_NOTES ? notesType(g.c[i]) : searchType(g.c[i]) && (ui::typed(g.c[i]), true); } if (took) return; } }
  }
  if (u == 0x2c) k = K_OK; if (k >= 0) act((Key)k, p);
}
static void typedKey(int a) { typing(a); if (!hal_waiting()) render(); }
OUT(x3_event) void x3_event(int type, int a) {
  planned = false; if (type == EV_TYPED) { typedKey(a); return; }
  if (type == EV_FETCHED) { if (!update::event(a)) sync::event(a); } else if (type == EV_BLE) { if ((os::front() == A_SETTINGS || view == V_WELCOME) && a) ui::toast(a > 0 ? "The keyboard is connected" : "The keyboard said no"); hid::clear(); }
  else if (type == EV_CARD) { if (ui::writing()) {} else { if (view == V_APP) os::home(); else if (os::locked()) { leave(); under = V_HOME; } ui::closeModal(); } if (hal_card()) readCard(); else ui::toast(hal_card_odd() ? "This card can’t be read" : "The card was taken out"); } else if (type == EV_SHOT) os::shot(); render();
}
OUT(x3_fb) u8* x3_fb() { return fb; }
OUT(x3_row) const u8* x3_row(int y) { y = clamp(y, 0, PH - 1); const u8* p = glassRow(y); if (!grayOn) return p; static u8 out[PSTRIDE]; coat(out, p, nullptr, y); return out; }
OUT(x3_cols) int x3_cols(int x, u8* out) { if (grayOn) return 0; gfx::glassCols(clamp(x & ~7, 0, PW - 8), out); return 1; } // the same picture by columns, eight at a time, the quick way for the X3; 0: only x3_row knows, a picture in grays lies below
OUT(x3_gray) const u8* x3_gray(int plane, int y) { return grayRow(plane, clamp(y, 0, PH - 1)); }
// for the tests and the simulator: where are we. 0 view 1 app 2 modal 3 alert 4 quick 5 which way up 6 what the front arrows do
OUT(x3_where) int x3_where(int what) { return what == 0 ? view : what == 1 ? os::front() : what == 2 ? ui::modal() : what == 3 ? al.on : what == 4 ? quick : what == 5 ? turn : what == 6 ? ui::pair : ui::hints; }
#if defined(X3_PROBE) || defined(X3_EMULATOR)
OUT(t_open) void t_open(int a) { al.on = older.on = false; quick = false; if (os::locked()) view = V_HOME; os::open(a % 100, a / 100); render(); } // hundreds: where in it
#endif
