// Another version of this system. The list of all of them is one file on the project's page: the project's seal in its first line, then the versions, the
// latest first, each with its size, its sum and what is new in it. The seal says that the list is ours, the sums in it say that a version is. Nothing goes
// into the chip before all of it lies on the card and its sum is right, and then only into the place this version doesn't run from: whatever happens on
// the way, the X3 starts as before. A new version that doesn't come up, or on which nobody presses a key, makes room for this one again (port/x3)
//   NoirOS versions 1 (the seal: 128 signs)
//   version 1.1.0 2027-01-20 2446000 (the sum: 64 signs) noiros-1.1.0.bin 1
//   A line of what is new, as long as it wants.
#include "shell.h"
#include "update.h"
namespace update {
State state; Why why; Version goal; Str<12> came, fell; Str<96> from("https://andrythebeast.github.io/NoirOS/updates/"); u32 looked; int since; bool stands;
static const char *const NEW = "/x3os/update/versions.new", *const NOTE = "/x3os/update/state.txt"; static bool hand, again, waits; static u32 asked, had, wrote; static u8 tries, shown; static Str<12> ran, to, told, bad, latest; // bad: it fell. waits: for the news to be through. ran: the version at the last start. to: the one the next start should bring. told: the newer one the owner has heard of. latest: in the list
u32 number(const char* v) { u32 n = 0; for (int i = 0; i < 3; i++) { int u; n = n * 1000 + (u32)clamp(toInt(v, &u), 0, 999); v += u; if (*v == '.') v++; } return n; }
static int nibble(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
static bool read(char* l, Version& v) { // one line of the list. A version with anything odd about it is none
  if (!starts(l, "version ")) return false; blank(v); char *p = l + 8, *w[6]; int n = 0; while (n < 6 && *p) { w[n++] = p; while (*p && *p != ' ') p++; if (*p) *p++ = 0; } if (n < 6 || len(w[1]) != 10 || len(w[3]) != 64 || !*w[4] || len(w[4]) >= 40 || ::find(w[4], '/') >= 0 || *w[4] == '.') return false;
  v.v.set(w[0]); v.day = daysOf(toInt(w[1]), clamp(toInt(w[1] + 5), 1, 12), toInt(w[1] + 8)); v.size = (u32)toInt(w[2]); v.file.set(w[4]); v.data = (i16)toInt(w[5]); if (!number(v.v) || v.size < 1000 || v.size > 16u << 20) return false; for (int i = 0; i < 32; i++) { const int a = nibble(w[3][2 * i]), b = nibble(w[3][2 * i + 1]); if (a < 0 || b < 0) return false; v.sum[i] = (u8)(a << 4 | b); } return true;
}
template <class F> static void each(F f) { static char l[220]; Lines q(LIST); static Version v; while (q.ok() && q.next(l, sizeof l)) if (read(l, v) && !f(v)) break; }
int versions(Version* out, int most) { int n = 0; each([&](const Version& v) { out[n++] = v; return n < most; }); return n; }
bool find(const char* name, Version& out) { bool ok = false; each([&](const Version& v) { if (eq(v.v, name)) out = v, ok = true; return !ok; }); return ok; }
static void readLatest() { latest.clear(); each([&](const Version& v) { latest.set(v.v); return false; }); }
const char* newer() { return latest.n && number(latest) > number(VERSION) ? latest.s : nullptr; } bool calls() { return newer() && !eq(latest, bad); }
static void note() { Str<220> t; t.add("looked=").num((int)(looked / 86400)).ch(' ').num((int)(looked % 86400)).add("\nran=").add(ran).add("\nsince=").num(since).add("\nto=").add(to).add("\ntold=").add(told).add("\nbad=").add(bad).ch('\n'); hal_mkdir(BASE); hal_mkdir(DIR); writeAll(NOTE, t.s, t.n); }
static Path path(const Version& v) { Path p(DIR); p.ch('/').add(v.file); return p; }
static u32 have(const Version& v) { const int h = hal_open(path(v), 0); if (h < 0) return 0; const u32 n = hal_size(h); hal_close(h); return n; }
static void tidy() { for (int guard = 0; guard < 40; guard++) { const int h = hal_dir(DIR); if (h < 0) return; static DirEnt e; Path p; while (hal_next(h, &e) > 0) if (!e.dir && endsi(e.name, ".bin")) { p.set(DIR); p.ch('/').add(e.name); break; } hal_close(h); if (!p.n || hal_remove(p) < 0) return; } } // versions that are in the chip by now need no room on the card
void begin() { // once after a start, and when a card came
  state = IDLE; why = FINE; came.clear(); fell.clear(); ran.clear(); to.clear(); told.clear(); bad.clear(); waits = false; looked = 0; since = 0; stands = false; if (!hal_card()) { latest.clear(); return; }
  { Lines q(NOTE); char l[64]; while (q.ok() && q.next(l, sizeof l)) { const int e = ::find(l, '='); if (e < 1) continue; l[e] = 0; const char* v = l + e + 1; if (eq(l, "looked")) { int u; const int day = toInt(v, &u); looked = v[u] == ' ' ? (u32)clamp(day, 0, 49000) * 86400 + (u32)clamp(toInt(v + u + 1), 0, 86399) : 0; } else if (eq(l, "ran")) ran.set(v); else if (eq(l, "since")) since = clamp(toInt(v), 0, 99999); else if (eq(l, "to")) to.set(v); else if (eq(l, "told")) told.set(v); else if (eq(l, "bad")) bad.set(v); } }
  readLatest(); if (eq(ran, VERSION) && !to.n) return; if (eq(VERSION, ran)) fell = to; else { if (ran.n) { if (eq(VERSION, to) || number(VERSION) > number(ran)) came.set(VERSION), tidy(); else fell = ran; } since = now().day; ran.set(VERSION); } to.clear(); if (fell.n) told = bad = fell; if (eq(bad, VERSION)) bad.clear(); note();
}
bool net() { return state == LOOKS || state == FETCHES; }
bool busy() { return state != IDLE; }
u32 done() { return state == WRITES ? wrote : state == CHECKS ? goal.size : goal.size ? lo(have(goal), goal.size) : 0; }
static void end(Why w) { const bool was = net(); state = IDLE; waits = false; why = w; if (was && !sync::busy()) hal_net_set(0); if (w != FINE && w != STOPPED && (hand || stands)) ui::toast(say(w)); }
const char* say(Why w) {
  static const char* const T[] = {"", "There is no card in the X3", "Wi-Fi is switched off", "The page did not answer", "That list is not from NoirOS", "It needs more than 20% of battery", "The card is too full", "What came was damaged", "The card stopped answering", "The chip did not take it", "Stopped"}; return T[w];
}

// ---- is there a newer one
bool due() { const u32 t = hal_utc(); return S.updates && state == IDLE && hal_card() && S.wifi && (t > looked + 20 * 3600 || t < looked); } // together with the news: Wi-Fi is on then anyway
static bool ask() { waits = sync::busy(); if (waits) return true; Str<128> u(from); u.add("versions.txt"); hal_mkdir(BASE); hal_mkdir(DIR); hal_net_set(1); asked = hal_ms(); hal_fetch(u, NEW); return true; }
bool look(bool byHand) {
  if (busy()) return false; hand = byHand; goal.size = 0; why = FINE; if (!hal_card()) { end(NO_CARD); return false; } if (!S.wifi) { if (hal_signed(LIST) == 1) { readLatest(); if (byHand) ui::toast(newer() ? "The card holds a newer list" : "Nothing newer on the card"); return true; } end(NO_WIFI); return false; } state = LOOKS; return ask();
}
static void listed(int got) {
  if (got <= 0) { end(SILENT); return; } if (hal_signed(NEW) != 1) { hal_remove(NEW); end(NOT_OURS); return; } hal_remove(LIST); if (hal_rename(NEW, LIST) < 0) { end(CARD_GONE); return; } looked = hal_utc(); readLatest(); end(FINE);
  const char* n = newer(); if (hand) { if (!n && !stands) ui::toast("This is the newest"); } else if (n && !eq(n, told) && !os::locked()) { S48 t("NoirOS "); t.add(n).add(" is here"); ui::toast(t); } if (n) told.set(n); note();
}

// ---- fetch it, check it, write it
bool isIn(const Version& v) { return hal_card() && have(v) == v.size; }
Why missing(const Version& v) { if (!hal_card()) return NO_CARD; if (hal_battery() <= ENOUGH) return BATTERY; const bool in = isIn(v); if (!in && hal_space(0) < (v.size - lo(have(v), v.size)) / 1000000 + 2) return ROOM; if (!in && !S.wifi) return NO_WIFI; return FINE; }
static void more() { // the next piece, from where the file on the card ends
  had = have(goal); if (had > goal.size) hal_remove(path(goal)), had = 0; if (had == goal.size) { state = CHECKS; shown = 0; if (!sync::busy()) hal_net_set(0); return; } waits = sync::busy(); if (waits) return; Str<160> u(from); u.add(goal.file); hal_net_set(1); asked = hal_ms(); hal_fetch_on(u, path(goal), had, lo(PIECE, goal.size - had));
}
bool start(const Version& v) { if (busy()) return false; if (const Why w = missing(v); w != FINE) { hand = true; end(w); return false; } goal = v; hand = true; again = false; tries = 0; why = FINE; hal_mkdir(BASE); hal_mkdir(DIR); state = FETCHES; more(); return true; }
void stop() { if (net()) end(STOPPED); else if (state == CHECKS) state = IDLE, why = STOPPED; } // what is there stays there, and the next time goes on with it
bool event(int got) { // true: this was meant for us
  if (!net() || waits) return false; if (state == LOOKS) { listed(got); return true; } if (state != FETCHES) return true; if (!hal_card()) { end(CARD_GONE); return true; } if (have(goal) > had) tries = 0; else if (++tries >= 4) { end(SILENT); return true; } more(); return true;
}
static bool fits() { u8 s[32]; return hal_sum(path(goal), s) == 0 && !memcmp(s, goal.sum, 32); }
void tick() {
  if (net() && !hal_card()) { end(CARD_GONE); return; } if (waits) { if (!sync::busy()) { waits = false; if (state == LOOKS) ask(); else more(); } return; } if (net() && hal_ms() - asked > (state == LOOKS ? 25000u : 100000u)) { event(-1); return; }
  if (state == CHECKS) { if (!shown) { shown = 1; return; } // the page says so first: it takes a few seconds
    if (!hal_card()) { end(CARD_GONE); return; } if (!fits()) { hal_remove(path(goal)); if (again) { end(BROKEN); return; } again = true; if (!S.wifi) { end(BROKEN); return; } state = FETCHES; more(); return; }
    if (!stands) { state = IDLE; why = FINE; Str<48> t("NoirOS "); t.add(goal.v).add(" is ready to be put in"); ui::toast(t); return; } if (hal_battery() <= ENOUGH) { end(BATTERY); return; } state = WRITES; wrote = 0; shown = 0; os::changing(1); return; }
  if (state == WRITES) { if (!shown) { shown = 1; return; } const int n = hal_place(path(goal), wrote, goal.size, goal.sum); if (n <= (int)wrote) { os::changing(0); end(hal_card() ? NOT_WRITTEN : CARD_GONE); return; } wrote = (u32)n; if (wrote >= goal.size) { to = goal.v; note(); os::changing(2); if (hal_go() < 0) { to.clear(); note(); os::changing(0); end(NOT_WRITTEN); } } }
}

// ---- the one before
bool back(Str<12>& v) { char n[24]; v.clear(); if (hal_other(n, sizeof n) != 1) return false; v.set(n); return !eq(v, VERSION) && number(v) > 0; }
bool goBack() { Str<12> v; if (busy() || !back(v)) return false; to = v; note(); goal.v = v; goal.size = wrote = 1; state = WRITES; os::changing(1); os::changing(2); if (hal_go() == 0) return true; state = IDLE; os::changing(0); to.clear(); note(); ui::toast(say(NOT_WRITTEN)); return false; }
}
