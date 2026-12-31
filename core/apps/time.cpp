// Clock (the world, a timer, a stopwatch), Focus and Habits.
#include "../shell.h"
using namespace gfx; using namespace ui;
static void cityRow(int i, Row& r) { Clock c = clockAt(i, hal_utc()); r.title.set(CITIES[i].name); r.val.set(fmtMin(c.h * 60 + c.m)); if (i == S.city) r.check = 2; else r.check = 1; }
static u8 byName[64]; static Pick cityCb; // the list is in the order of the alphabet, the table is not
static void sortCities() { for (int i = 0; i < CITY_N; i++) { int k = i; while (k > 0) { const char *a = CITIES[i].name, *b = CITIES[byName[k - 1]].name; while (*a && *a == *b) a++, b++; if ((u8)*a >= (u8)*b) break; byName[k] = byName[k - 1]; k--; } byName[k] = (u8)i; } }
void cityMenu(const char* t, int at, Pick cb) { sortCities(); cityCb = cb; int s = 0; for (int i = 0; i < CITY_N; i++) if (byName[i] == at) s = i; pick(t, CITY_N, s, [](int i, Row& r) { cityRow(byName[i], r); r.check = 0; if (byName[i] == S.city) r.mark = IC_HOME; }, [](int i) { cityCb(byName[i]); }); }

// ---------------------------------------------------------------- Clock
static const char* const TABS[3] = {"World", "Timer", "Stopwatch"}; struct Clk { int tab, sel, min; }; static Clk& K() { return os::mem<Clk>(); }
static struct { u32 from, sum; bool run; u32 lap[20]; int n; } SW; static u32 swNow() { return SW.sum + (SW.run ? hal_ms() - SW.from : 0); } // it goes on while another app is open
void clockOpen(int tab) { K().tab = tab ? tab : SW.run ? 2 : timer::set(0) ? 1 : 0; K().min = 5; }
static S48 watch(u32 ms, bool tenths) { S48 o; u32 s = ms / 1000; if (s >= 3600) o.num((int)(s / 3600)).ch(':').num((int)(s / 60 % 60), 2); else o.num((int)(s / 60)); o.ch(':').num((int)(s % 60), 2); if (tenths) o.ch('.').num((int)(ms / 100 % 10)); return o; }
static void bigTime(int y, const char* s) { putf({G, y, IN, 128}, s, sized(s, IN, F_b176), 1, A_MID); }
static void worldRow(int i, int y, int rh, bool on, const Clock& c) { // a city: its name and its day on the left, its time on the right
  int q = !on, id = S.world[i]; if (on) rfill(SM, y + 1, W - 2 * SM, rh - 2, R_ROW); Clock w = clockAt(id, c.utc); const Font &b = font(T_BODYB), &t = font(T_TITLE); S48 tm = fmtTime(w.h, w.m); int tw = ink(tm, t).r, room = IN - tw - 20; S96 d(w.day == c.day ? "Today" : w.day > c.day ? "Tomorrow" : "Yesterday"); int df = offsetOf(id, c.utc) - offsetOf(S.city, c.utc);
  if (df) { d.add(df > 0 ? ", +" : ", –").num(iabs(df) / 60); if (iabs(df) % 60) d.ch(':').num(iabs(df) % 60, 2); d.add(" h"); } else if (ink("Today, the same time", font(T_SMALL)).r <= room) d.add(", the same time"); const Font &bn = sized(CITIES[id].name, room, b), &g = sized(d, room, font(T_SMALL)); int h = b.cap + 15 + g.cap, ty = y + (rh - h) / 2; putf({G, ty, room, b.cap}, CITIES[id].name, bn, q); putf({G, ty + b.cap + 15, room, g.cap}, d, g, q); putf({W - G - tw, y, tw, rh}, tm, t, q, A_RIGHT);
}
void clockDraw() {
  Clk& k = K(); page("Clock"); int y = TOP + 16; tabs(y, TABS, 3, k.tab); y += (S.big ? 52 : 46) + (turn ? 30 : 44); const Font &f = font(T_BODY), &b = font(T_BODYB);
  if (k.tab == 0) {
    Clock c = now(); bigTime(y, fmtTime(c.h, c.m, false)); y += 128 + (turn ? 24 : 32); S96 l(CITIES[S.city].name); l.add(", ").add(fmtDate(c.day)); if (ink(l, f).r > IN) l.set(fmtDate(c.day)); putf({G, y, IN, f.cap}, l, sized(l, IN, f), 1, A_MID); y += f.cap + (turn ? 24 : 33);
    if (turn) { int rh = lo(rowHigh(2), (KEYS - XS - y) / 2); for (int i = 0; i < 4; i++) { Col col(i / 2 * (W / 2), W / 2); worldRow(i, y + i % 2 * rh, rh, i == k.sel, c); if (i % 2 == 0 && k.sel / 2 != i / 2) dots(G, y + rh, IN); } vdots(W / 2, y + 16, 2 * rh - 32); }
    else { int rh = lo(rowHigh(2), (KEYS - XS - y) / 4); for (int i = 0; i < 4; i++, y += rh) { if (i && i != k.sel && i - 1 != k.sel) dots(G, y, IN); worldRow(i, y, rh, i == k.sel, c); } }
    listKeys("Change");
  } else if (k.tab == 1) {
    y += (KEYS - y - 128 - 48 - 18 - 48 - f.cap) / 2 - (turn ? 8 : 24); bool set = timer::set(0), on = timer::t[0].on; int left = set ? timer::left(0) : k.min * 60; bigTime(y, timer::fmt(left)); y += 128 + 48; bar({G, y, IN, 18}, set ? timer::t[0].total - left : 0, set ? timer::t[0].total : 1); y += 18 + 48; S96 l; if (on) { Clock e = clockAt(S.city, timer::t[0].end); l.add("Ends at ").add(fmtTime(e.h, e.m)); os::wakeIn(1000); } else l.set(set ? "Paused" : "Hold OK for the usual times"); putf({G, y, IN, f.cap}, l, f, 1, A_MID);
    { bool can = on || !set; keys("Back", on ? "Pause" : set ? "Go on" : "Start", can ? Hint(IC_MINUS) : Hint(), can ? Hint(IC_PLUS) : Hint(), can ? 3 : 7); }
  } else {
    u32 t = swNow(); if (SW.run) os::wakeIn((int)(1000 - t % 1000)); S48 w = watch(t, !SW.run); const char* say = t ? "Hold OK to set it back" : "While it runs it takes laps too";
    auto laps = [&](int y, int c1, int c2) { int step = f.cap + 22; for (int i = SW.n - 1; i >= 0 && y + f.cap < KEYS - 14; i--, y += step) { S48 a("Lap "); a.num(i + 1); putf({G, y, IN - c1 - c2, f.cap}, a, b); putf({W - G - c2 - c1, y, c1, f.cap}, watch(SW.lap[i] - (i ? SW.lap[i - 1] : 0), true), f, 1, A_RIGHT); putf({W - G - c2, y, c2, f.cap}, watch(SW.lap[i], true), f, 1, A_RIGHT); if (i) dots(G, y + f.cap + 10, IN); } };
    if (turn && SW.n) { const int L = 300; { Col c(0, L); bigTime(y + (KEYS - y - 128) / 2 - 12, w); } fill(L - 1, y, 2, KEYS - y - MD); Col c(L, W - L); laps(y, 108, 116); }
    else { if (!SW.n) y += (KEYS - y - 128 - 44 - f.cap) / 2 - (turn ? 8 : 24); bigTime(y, w); y += 128 + 44; if (SW.n) laps(y, 150, 200); else putf({G, y, IN, f.cap}, say, f, 1, A_MID); }
    keys("Back", SW.run ? "Stop" : "Start", SW.run ? Hint("Lap") : Hint(), Hint(), !SW.run && t ? 7 : 5);
  }
}
bool clockKey(Key k, Press p) {
  Clk& c = K(); if (k == K_BACK) return false; if (k == K_LEFT || k == K_RIGHT) { c.tab = (c.tab + (k == K_LEFT ? 2 : 1)) % 3; return true; }
  if (c.tab == 0) { if (k == K_UP) c.sel = (c.sel + 3) % 4; else if (k == K_DOWN) c.sel = (c.sel + 1) % 4; else cityMenu("Which city?", S.world[c.sel], [](int i) { S.world[K().sel] = (u8)i; saveSettings(); }); return true; }
  if (c.tab == 1) { bool set = timer::set(0), on = timer::t[0].on; if (k == K_OK) { if (p == P_LONG) { if (set) timer::stop(0); else { static const char* const M[6] = {"3 minutes", "5 minutes", "10 minutes", "15 minutes", "30 minutes", "1 hour"}; menu("Timer", M, 6, 1, [](int i) { static const u8 V[6] = {3, 5, 10, 15, 30, 60}; timer::start(0, V[i] * 60); }); } } else if (on) timer::pause(0); else timer::start(0, set ? timer::left(0) : c.min * 60); return true; }
    int d = k == K_UP ? 1 : -1; if (!set) { int s = c.min >= 30 + (d < 0) ? 5 : 1; c.min = clamp((c.min + d * s) / s * s, 1, 600); } else if (on) { int l = timer::left(0) + d * 60; if (l >= 60 || d > 0) timer::start(0, l); } return true; }
  if (k == K_OK) { if (p == P_LONG && !SW.run) { SW.sum = 0; SW.n = 0; } else if (SW.run) SW.sum = swNow(), SW.run = false; else SW.from = hal_ms(), SW.run = true; } else if (k == K_UP && SW.run && p != P_REPEAT) { if (SW.n == COUNT(SW.lap)) toast("Twenty laps is all it holds"); else SW.lap[SW.n++] = swNow(); } return true;
}

// ---------------------------------------------------------------- Focus: work, then a rest
static const char* const FFILE = "/x3os/focus.txt"; struct Foc { int min, day; u8 week[7]; }; static Foc& Q() { return os::mem<Foc>(); } using timer::resting;
static void focusWeek() { u8* const w = Q().week; memset(w, 0, 7); const int d = Q().day = now().day; Lines in(FFILE); char l[40]; while (in.ok() && in.next(l, sizeof l)) if (len(l) > 11) { int k = d - daysOf(toInt(l), toInt(l + 5), toInt(l + 8)); if (k >= 0 && k < 7) w[6 - k] = (u8)clamp(toInt(l + 11), 0, 99); } }
static void focusAdd() { // one line a day, the last sixty days
  { Lent<Str<1000>> lent_; auto& o = lent_.t; int d = now().day, n = 1; Date t = dateOf(d); { Lines in(FFILE); char l[40]; while (in.ok() && in.next(l, sizeof l)) if (len(l) > 11) { int q = daysOf(toInt(l), toInt(l + 5), toInt(l + 8)); if (q == d) n = toInt(l + 11) + 1; else if (d - q < 60 && q < d) o.add(l).ch('\n'); } if (in.bad) return; } o.num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2).ch(' ').num(n).ch('\n'); hal_mkdir(BASE); writeAll(FFILE, o.s, o.n); } os::counts();
}
void focusEnded(int total, bool late) { if (resting) { resting = false; os::alert(IC_FOCUS, "The rest is over", "Ready for another round?", A_FOCUS); } else { focusAdd(); S96 t; t.num(hi(1, total / 60)).add(" minutes without looking away"); if (late) t.set("It ended while the X3 was off"); os::alert(IC_CHECK, "Well done", t, A_FOCUS); resting = true; } if (os::front() == A_FOCUS) focusWeek(); }
void focusOpen(int how) { Q().min = 25; focusWeek(); if (how == 2 && !timer::t[1].on) timer::start(1, timer::set(1) ? timer::left(1) : (resting ? 5 : 25) * 60); } // 2: from quick settings, and off it goes
static int si(int a) { a %= 360; if (a < 0) a += 360; int g = 1; if (a >= 180) a -= 180, g = -1; int p = a * (180 - a); return g * 4 * p * 1000 / (40500 - p); }
static void focusRing(int y, int D, int total, int left, const char* l) { // the time that is left in a ring that closes, and a line below it
  const int cx = W, cy = 2 * y + D; ring(cx, cy, D, 3); int deg = total ? (int)((i64)(total - left) * 360 / total) : 0, R = D - 24; for (int a = 0; a < deg; a += 2) { int b = lo(a + 2, deg); line(cx + si(a) * R / 1000, cy - si(a + 90) * R / 1000, cx + si(b) * R / 1000, cy - si(b + 90) * R / 1000, 14); }
  S48 t; int m = (left + 59) / 60; t.num(m); const Font &F = F_b96, &g = font(T_BODY); int h = F.cap + 22 + g.cap, ty = y + (D - h) / 2; putf({W / 2 - 110, ty, 220, F.cap}, t, F, 1, A_MID); putf({W / 2 - 110, ty + F.cap + 22, 220, g.cap}, m == 1 ? "minute" : "minutes", g, 1, A_MID); const Font& gl = sized(l, IN, g); putf({G, y + D + 34, IN, g.cap}, l, gl, 1, A_MID);
}
static void focusChart(int y, const u8* week) {
  y = section(y, "This week") + 16; int base = KEYS - 46, room = base - y - 26, mx = 1; for (int i = 0; i < 7; i++) mx = hi(mx, (int)week[i]); int d0 = now().day - 6; const Font &c = font(T_CAPS), &f = F_r22;
  for (int i = 0; i < 7; i++) { int x = G + IN * i / 7, w = IN / 7, bh = week[i] * room / mx; if (bh) { int b = lo(40, w - 14) & ~1; rfill(x + (w - b) / 2, base - bh, b, bh, 4, 1, C_TL | C_TR); } Str<4> n; n.add(DAY[weekday(d0 + i)], 2); n.s[1] -= 32; putf({x, base + 14, w, c.cap}, n, c, 1, A_MID); if (week[i]) { S48 v; v.num(week[i]); putf({x, base - bh - 8 - f.cap, w, f.cap}, v, f, 1, A_MID); } } fill(G, base, IN, 2);
}
void focusDraw() {
  if (Q().day != now().day) focusWeek(); Foc& q = Q(); S48 s; int today = q.week[6]; if (today) s.num(today).add(" today"); page("Focus", s); bool set = timer::set(1), on = timer::t[1].on; int total = set ? timer::t[1].total : (resting ? 5 : q.min) * 60, left = set ? timer::left(1) : total; if (on) os::wakeIn(left % 60 ? (left % 60) * 1000 : 60000); const Font& g = font(T_BODY);
  S96 l; if (on) { Clock e = clockAt(S.city, timer::t[1].end); l.add(resting ? "Rest until " : "Until ").add(fmtTime(e.h, e.m)); } else l.set(set ? "Paused" : resting ? "Time for a rest" : "Then five minutes of rest");
  if (turn) { const int D = 300, L = split(348); { Col c(0, L); focusRing(TOP + (KEYS - TOP - D - 34 - g.cap) / 2, D, total, left, l); } Col c(L, W - L); focusChart(TOP + MD, q.week); }
  else { const int D = 340, y = TOP + 34; focusRing(y, D, total, left, l); focusChart(y + D + 34 + g.cap + 36, q.week); }
  keys("Back", on ? "Pause" : set ? "Go on" : "Start", resting && !set ? Hint("Skip") : set ? Hint() : Hint(IC_MINUS), set || resting ? Hint() : Hint(IC_PLUS), set ? 3 : 1);
}
bool focusKey(Key k, Press p) {
  Foc& q = Q(); if (k == K_BACK) return false; bool set = timer::set(1), on = timer::t[1].on; if (k == K_OK) { if (p == P_LONG) { if (set) timer::stop(1), resting = false; } else if (on) timer::pause(1); else timer::start(1, set ? timer::left(1) : (resting ? 5 : q.min) * 60); return true; }
  if (k == K_LEFT && resting && !set) resting = false; else if ((k == K_UP || k == K_DOWN) && !set && !resting) q.min = clamp(q.min + (k == K_UP ? 5 : -5), 5, 90); return true;
}

// ---------------------------------------------------------------- Habits: a square for every day
static const char* const HFILE = "/x3os/habits.txt"; struct Hb { Str<40> name; u32 bits[4]; u16 line; }; struct Hab { Hb h[24]; int n, sel, top, col, day; }; static Hab& A() { return os::mem<Hab>(); }
static bool bit(const Hb& h, int ago) { return ago >= 0 && ago < 128 && (h.bits[ago >> 5] >> (ago & 31) & 1); }
static void habLoad() { Hab& a = A(); a.n = 0; const int d = a.day = now().day; /* the days are counted from this one, until it is read again */ Lines in(HFILE); for (int no = 0; in.ok() && in.next(lineIn, sizeof lineIn); no++) { char* const wide = lineIn; int c = find(wide, ':'); if (c < 1 || *wide == '#') continue; if (a.n >= COUNT(a.h)) break; Hb& h = a.h[a.n++]; h = Hb(); memset(h.bits, 0, sizeof h.bits); wide[c] = 0; h.name.fit(wide); h.name.trim(); h.line = (u16)no; for (const char* p = wide + c + 1; *p; p++) if (isDigit(*p) && len(p) >= 10 && p[4] == '-') { int k = d - daysOf(toInt(p), toInt(p + 5), toInt(p + 8)); if (k >= 0 && k < 128) h.bits[k >> 5] |= 1u << (k & 31); p += 9; } } a.sel = clamp(a.sel, 0, hi(0, a.n - 1)); }
static bool habLine(int no) { Lines in(HFILE); for (int k = 0; in.ok() && in.next(lineIn, sizeof lineIn); k++) if (k == no) return !in.cut && find(lineIn, ':') > 0; return false; } // its whole line, in lineIn
static const char* habName(const Hb& h) { if (!habLine(h.line)) return h.name; lineIn[find(lineIn, ':')] = 0; return lineIn; } // all of it, also when the page shows less
static bool habSave(const Hb& h, const char* name = nullptr) { // what changed goes into its line; days that no longer fit there move to a file of their own: nothing anybody ticked is lost
  bool ok = habLine(h.line); const int c = ok ? find(lineIn, ':') : 0; ok = ok && c < 240; if (!ok) { toast("Too long to change here"); return false; } int d = A().day, k = 0; lineOut.clear().add(lineIn, c).ch(':');
  for (const char* p = lineIn + c; *p; p++) if (isDigit(*p) && len(p) >= 10 && p[4] == '-') { if (d - daysOf(toInt(p), toInt(p + 5), toInt(p + 8)) >= 120) lineOut.ch(' ').add(p, 10), k++; p += 9; } if (k) appendLine("/x3os/habits-old.txt", lineOut);
  lineOut.clear(); if (name) for (; *name; name++) lineOut.ch(*name == ':' || *name == '\n' ? ' ' : *name); else lineOut.add(lineIn, c); lineOut.ch(':'); for (int k = 0; k < 120; k++) if (bit(h, k)) { Date t = dateOf(d - k); lineOut.ch(' ').num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2); }
  for (const char* p = lineIn + c; *p; p++) if (isDigit(*p) && len(p) >= 10 && p[4] == '-') { if (daysOf(toInt(p), toInt(p + 5), toInt(p + 8)) > d) { if (lineOut.n + 12 < (int)sizeof lineOut.s) lineOut.ch(' ').add(p, 10); else { S96 o; o.add(lineIn, lo(c, 60)).add(": ").add(p, 10); appendLine("/x3os/habits-old.txt", o); } } p += 9; } // the clock was set back: what lies ahead of it was ticked too
  ok = replaceLine(HFILE, h.line, lineOut); habLoad(); os::counts(); if (!ok) toast("The card can’t be written"); return ok; }
static int streak(const Hb& h) { int k = bit(h, 0) ? 0 : 1, n = 0; while (bit(h, k)) k++, n++; return n; } // today still counts as open
void habitsOpen(int) { habLoad(); }
static void newHabit() { ask("New habit", "", false, [](const char* s) { Str<44> n; for (const char* p = s; *p && n.n < 38; p++) n.ch(*p == ':' || *p == '\n' ? ' ' : *p); n.trimHalf(); n.trim(); n.ch(':'); hal_mkdir(BASE); if (A().n >= COUNT(A().h)) toast("Twenty-four habits is all it holds"); else if (!appendLine(HFILE, n)) toast("The card can’t be written"); habLoad(); A().sel = hi(0, A().n - 1); os::counts(); }, false, 38); }
static void today() { if (A().day != now().day) habLoad(); } // it stood open past midnight
void habitsDraw() {
  today(); Hab& a = A(); S48 s; int done = 0; for (int i = 0; i < a.n; i++) done += bit(a.h[i], 0); if (a.n) s.num(done).add(" of ").num(a.n); page("Habits", s); if (!a.n) { empty(IC_HABIT, "No habits yet", "Press OK to write down what you want to do every day."); keys("Back", "New", Hint(), Hint(), 1); return; }
  const Font &c = font(T_CAPS), &b = font(T_BODYB), &g = font(T_SMALL); int y = TOP + 22, ND = turn ? 10 : 7, x0 = W - G - ND * 34 + 6, d = now().day; a.col = lo(a.col, ND - 1); for (int i = 0; i < ND; i++) { Str<4> n; n.add(DAY[weekday(d - ND + 1 + i)], 1); putf({(i16)(x0 + i * 34 - 3), (i16)y, 34, c.cap}, n, c, 1, A_MID); } sides(y + c.cap / 2, x0 - 16, W - G / 2); y += c.cap + 12;
  int rh = rowHigh(2), room = (KEYS - 8 - y) / rh; if (a.sel < a.top) a.top = a.sel; if (a.sel >= a.top + room) a.top = a.sel - room + 1; int y0 = y; for (int i = a.top; i < lo(a.n, a.top + room); i++, y += rh) { const Hb& h = a.h[i]; bool on = i == a.sel; int q = !on; if (on) rfill(SM, y + 1, W - 2 * SM, rh - 2, R_ROW); else if (i > a.top && i - 1 != a.sel) dots(G, y, IN); int st = streak(h), w = x0 - G - 16; S48 l; if (st) l.num(st).add(st == 1 ? " day" : " days"); else l.set(bit(h, 1) ? "" : "Start today"); int th = b.cap + 15 + g.cap, ty = y + (rh - th) / 2; putf({G, (i16)ty, (i16)w, b.cap}, h.name, b, q); putf({G, (i16)(ty + b.cap + 15), (i16)w, g.cap}, l, g, q);
    for (int k = 0; k < ND; k++) { int x = x0 + k * 34, yy = y + (rh - 28) / 2, ago = ND - 1 - k; bool me = on && a.col == ago; if (bit(h, ago)) { rfill(x, yy, 28, 28, R_SMALL, q); if (ago == a.col && on) icon(IC_CHECK, 24, 2 * x + 28, 2 * yy + 28, !q); } else rframe(x, yy, 28, 28, R_SMALL, me ? 4 : 2, q); if (me) fill(x + 4, yy + 32, 20, 3, q); } probeAdd(PR_BOX, PF_MIDY | PF_ICON, {x0, y, ND * 34 - 6, rh}, 0, 0, {x0, y + (rh - 28) / 2, ND * 34 - 6, 28}); }
  scroll(a.top, room, a.n, y0, KEYS); keys("Back", bit(a.h[a.sel], a.col) ? "Undo" : "Done", IC_UP, IC_DOWN, 3);
}
bool habitsKey(Key k, Press p) {
  today(); Hab& a = A(); if (k == K_BACK) return false; if (!a.n) { if (k == K_OK) newHabit(); return true; }
  if (k == K_LEFT) a.col = lo(turn ? 9 : 6, a.col + 1); else if (k == K_RIGHT) a.col = hi(0, a.col - 1); else if (k == K_UP) a.sel = (a.sel + a.n - 1) % a.n; else if (k == K_DOWN) a.sel = (a.sel + 1) % a.n; else if (p == P_LONG) { static const char* const it[3] = {"New habit", "Rename", "Delete"}; static const u8 ic[3] = {IC_PLUS, IC_TEXT, IC_TRASH}; menu(a.h[a.sel].name, it, 3, 0, [](int i) { Hab& a = A(); if (i == 0) newHabit(); else if (i == 1) ask("New name", habName(a.h[a.sel]), false, [](const char* s) { Hab& a = A(); const Hb h = a.h[a.sel]; habSave(h, s); }, false, 38); else confirm("Delete this habit?", "Its days go with it.", "Delete", [](int) { Hab& a = A(); replaceLine(HFILE, a.h[a.sel].line, nullptr); habLoad(); os::counts(); }); }, ic); }
  else { Hb h = a.h[a.sel]; h.bits[0] ^= 1u << a.col; habSave(h); } return true;
}
