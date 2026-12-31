// Settings, Battery: four pages beside each other. How it is now, how it went, how healthy it is, and what may be set.
#include "../shell.h"
using namespace gfx; using namespace ui; using namespace power;
enum { B_NOW, B_PAST, B_HEALTH, B_SET, B_N }; constexpr int COLS = 240; static const char* const TAB[B_N] = {"Now", "History", "Health", "Options"};
struct Bat { u8 tab, range, read, test; u32 readAt; List l; u8 pc[COLS], who[COLS]; }; static Bat& B() { return *(Bat*)(os::arena + 4096); } // behind what Settings keeps
static int tabHigh() { return S.big ? 52 : 46; } static void rows();
void battOpen() { blank(B()); rows(); }

// ---- drawings
static Rect large(int x, int y, int w, int h, int pc) { // the battery of the top line, large: the charge stops before the lightning or goes on past it
  const int d = 6, g = h > 70 ? 14 : 12, z = h > 70 ? 48 : 36, in = w - 2 * g; const bool on = hal_charging() > 0; rframe(x, y, w, h, 18, d); rfill(x + w + 5, y + h / 2 - h / 6, 8, h / 6 * 2, 4, 1, C_TR | C_BR); const Rect k = iconInk(IC_BOLT, z, 2 * x + w, 2 * y + h); int f = pc <= 0 ? 0 : clamp((pc * in + 50) / 100, 10, in); const int before = k.x - 8 - x - g, past = k.r() + 8 - x - g; if (on && f > before && f < past) f = pc < 50 ? before : past;
  rfill(x + g, y + g, f, h - 2 * g, lo(8, f / 2)); if (on) icon(IC_BOLT, z, 2 * x + w, 2 * y + h, f < past); return {x, y, w + 13, h};
}
static int head(int y, bool draw = true) { // the battery, its percent, one sentence and one more; gives the height. Smaller in a half of a page
  const bool half = IN < 440; const int pc = hal_battery(), h = half ? 64 : 88, bw = half ? 112 : 150, gap = half ? 20 : 28; const Font &F = half ? F_b56 : F_b96, &t = font(T_TITLE), &b = font(T_BODY); S48 p; if (pc >= 0) p.num(pc).ch('%'); const S48 s = say(); S96 l; const int m = minutesFull(), left = minutesLeft(); const bool cable = hal_charging() > 0;
  if (pc < 0) l.set("The battery may be fine"); else if (cable && m > 0) l.add("In ").add(span(m)); else if (cable) l.set(pc >= 98 ? "Topped up now and then" : "It takes nothing just now"); else if (left >= 0) l.set("As you used it lately"); else l.set("It takes a day without the cable");
  const int all = h + 30 + t.cap + 18 + b.cap; if (!draw) return all; const Ink k = ink(p, F); const int pw = k.r - k.l, w = bw + 13 + (pw ? gap + pw : 0), x = (W - w) / 2, px = x + bw + 13 + gap; large(x, y, bw, h, pc); if (pw) text(p, px - k.l, y + (h + F.cap) / 2, F), probeAdd(PR_TEXT, PF_MIDY, {px, y, pw, h}, y + (h + F.cap) / 2, F.cap, {px, y + (h - F.cap) / 2, pw, F.cap}); probeAdd(PR_BOX, PF_MIDX, {0, y, W, h}, 0, 0, {x, y, w, h});
  y += h + 30; putf({G, y, IN, t.cap}, s, sized(s, IN, t), 1, A_MID); y += t.cap + 18; putf({G, y, IN, b.cap}, l, sized(l, IN, b), 1, A_MID); return all;
}
static S48 volts(int mv) { S48 v; return v.num(mv / 1000).ch('.').num(mv / 10 % 100, 2).add(" V"); }
static void figures(int y, int most) { // only what the gauge says
  struct { const char* n; S48 v; } f[6]; int k = 0; const int mv = hal_millivolts(), ma = hal_milliamps(), t = hal_gauge(GA_TEMP), a = hal_gauge(GA_LEFT), b = hal_gauge(GA_FULL); if (hal_battery() < 0) { f[k++] = {"Voltage", "Not known"}; f[k++] = {"Current", "Not known"}; }
  else { S48 v; f[k++] = {ma > 0 || (!ma && hal_charging() > 0) ? "Goes in" : "Goes out", v.num(iabs(ma)).add(" mA")}; if (mv > 0) f[k++] = {"Voltage", volts(mv)}; if (mv > 0) { const int mw = iabs(ma) * mv / 1000; f[k++] = {"Power", v.clear().num(mw / 1000).ch('.').num(mw / 10 % 100, 2).add(" W")}; } if (a >= 0) { v.clear().num(a); if (b > 0) v.add(" of ").num(b); f[k++] = {"Charge", v.add(" mAh")}; } if (t != GA_NONE) f[k++] = {"Temperature", fmtTemp(t)}; }
  k = lo(k, most); for (int i = 0; i < k; i++) fact(y, f[i].n, f[i].v, i == k - 1);
}
static void now_(int y) {
  os::wakeIn(10000); if (turn) { const int L = W / 2, room = KEYS - y; fill(L - 1, y, 2, room - MD); { Col c(0, L); head(y + (room - MD - head(0, false)) / 2); } Col c(L, W - L); figures(y + 8, (room - MD) / rowHigh(1)); return; }
  y += head(y) + 40; y = section(y, "Just now") + 24; figures(y, 5);
}

// ---- how it went: read from the table on the card, a column for each step of time
static const int SPAN[2] = {1440, 7 * 1440}; static const u8 NONE = 255;
static void put(u32 minute, int pc, int who, u32 from, int span, int& at, int& last) { // up to this sample it was as between the one before and this one; after three hours without any nobody knows
  if (minute < from) { at = -1; last = pc; return; } Bat& b = B(); const int c = lo((int)((i64)(minute - from) * COLS / span), COLS - 1), a = at < 0 ? (last >= 0 ? 0 : c) : at + 1; if (a > c) { b.pc[c] = (u8)pc; if (who == BY_CABLE) b.who[c] = 1; at = c; last = pc; return; }
  const bool far = at >= 0 && (c - at) * span / COLS > 180; for (int i = far ? c : a; i <= c; i++) b.pc[i] = (u8)(last < 0 || c == a ? pc : last + (pc - last) * (i - a + 1) / (c - a + 1)), b.who[i] = who == BY_CABLE; at = c; last = pc;
}
static void readPast() {
  Bat& b = B(); memset(b.pc, NONE, COLS); memset(b.who, 0, COLS); b.read = (u8)(b.range + 1); b.readAt = hal_ms(); const int span = SPAN[b.range]; const u32 to = now().local / 60, from = to - (u32)span; int at = -1, last = -1;
  const Path f0 = fileOf((int)(from / 1440)), f1 = fileOf((int)(to / 1440)); for (int k = eq(f0, f1); k < 2; k++) { Lines in(k ? f1 : f0); if (!in.ok()) continue; const u32 z = hal_size(in.h), tail = (u32)(span / 10 + 60) * 48; if (z > tail) hal_seek(in.h, z - tail); char l[96]; // its end is enough
    while (in.next(l, sizeof l)) { if (len(l) < 18 || l[4] != '-' || l[10] != ' ' || !isDigit(*l)) continue; const u32 m = (u32)daysOf(toInt(l), toInt(l + 5), toInt(l + 8)) * 1440u + (u32)(few(l + 11) * 60 + few(l + 14)); if (m <= to) put(m, clamp(toInt(l + 17), 0, 100), hasi(l + 17, ",cable") ? BY_CABLE : BY_USE, from, span, at, last); } }
  const Sample* s; const int k = samples(&s); for (int i = 0; i < k; i++) if (s[i].minute <= to) put(s[i].minute, s[i].pc, s[i].who, from, span, at, last);
}
static int graph(int y, int h) { // percent over time. Gray under the line: it was on the cable
  const Font& g = F_r22; const int lx = ink("100", g).r + 10, x0 = G + lx, w = IN - lx; for (int p = 0; p <= 100; p += 50) { S48 n; n.num(p); const int gy = y + h - h * p / 100; if (p) dots(x0, gy, w); else fill(x0, gy, w, 2); putf({G, gy - g.cap / 2, lx - 10, g.cap}, n, g, 1, A_RIGHT); }
  Bat& b = B(); const u32 to = now().local / 60; if (b.range == 2) { const int bw = w / 30, side = w - 30 * bw; for (int i = 0; i < n; i++) { const int bx = x0 + side + (30 - n + i) * bw, bh = hi(2, h * day[i] / 100); fill(bx + 2, y + h - bh, bw - 4, bh); } }
  else { const auto X = [&](int i) { return x0 + 2 + (w - 4) * i / (COLS - 1); }; const auto Yv = [&](int i) { return y + h - h * b.pc[i] / 100; }; for (int i = 0; i < COLS; i++) if (b.pc[i] != NONE && b.who[i]) { const int e = i + 1 < COLS ? X(i + 1) : X(i) + 1; tint(X(i), Yv(i), e - X(i), y + h - Yv(i), 2); } for (int i = 0; i + 1 < COLS; i++) if (b.pc[i] != NONE && b.pc[i + 1] != NONE) line(2 * X(i), 2 * Yv(i), 2 * X(i + 1), 2 * Yv(i + 1), 6); }
  const int span = b.range == 2 ? 30 * 1440 : SPAN[b.range], step = b.range == 0 ? 360 : b.range == 1 ? 1440 : 7 * 1440; const u32 from = to - (u32)span; int last = -99; for (u32 m = (from / (u32)step + 1) * (u32)step; m <= to; m += (u32)step) { // the hours, the days, or one day in each week
    const int cx = x0 + (int)((i64)(m - from) * w / span); S48 q; const Date d = dateOf((int)(m / 1440)); if (b.range == 0) q = fmtTime((int)(m / 60 % 24), 0, false); else if (b.range == 1) q.add(DAY[weekday((int)(m / 1440))], 3); else q.num(d.d).ch(' ').add(MONTH[d.m - 1], 3); const Ink k = ink(q, g); const int tw = k.r - k.l; if (cx - tw / 2 < x0 || cx + tw / 2 > W - G || cx - tw / 2 < last + 10) continue; last = cx + tw / 2; fill(cx, y + h, 1, 7); putf({cx - tw / 2 - 2, y + h + 14, tw + 4, g.cap}, q, g, 1, A_MID); }
  return y + h + 14 + g.cap;
}
static void takers(int y, int end) {
  static const char* const WHO[BY_N] = {"On the lock", "In use", "Wi-Fi"}; const Font &b = font(T_BODY), &v = font(T_BODYB); int all = 0, time = 0; for (int i = 0; i < BY_N; i++) all += life.took[i], time += life.secs[i]; S48 r; if (life.charged) r = span(time / 60); y = section(y, turn ? "Off the cable" : "Since it left the cable", life.charged && hal_charging() <= 0 ? r.s : nullptr) + 24;
  if (hal_charging() > 0 || !all) { para(G, y, IN, 4, hal_charging() > 0 ? "It is on the cable. When you take it off, this says who takes how much." : "Nothing yet.", b, 1, A_EVEN); return; }
  const int step = lo(b.cap + 14 + 12 + 30, (end - y + 30) / BY_N); for (int k = 0; k < BY_N; k++) { static const u8 ORDER[BY_N] = {BY_USE, BY_LOCK, BY_WIFI}; const int i = ORDER[k]; S48 t; t.num(life.took[i]).add(" mAh"); const int tw = ink(t, v).r; putf({G, y, IN - tw - 16, b.cap}, WHO[i], sized(WHO[i], IN - tw - 16, b)); putf({W - G - tw, y, tw, v.cap}, t, v, 1, A_RIGHT); bar({G, y + b.cap + 14, IN, 12}, life.took[i], all); y += step; }
}
static void past(int y) {
  Bat& b = B(); if (b.range < 2 && (b.read != b.range + 1 || hal_ms() - b.readAt > 300000)) readPast(); static const char* const NAME[3] = {"The last 24 hours", "The last 7 days", "The last 30 days"}; int kept = b.range == 2 ? n : 0; if (b.range < 2) for (u8 v : b.pc) kept += v != NONE; const bool any = kept > (b.range < 2 ? 2 : 0); /* one or two lines are no picture */ S48 at; at.num(b.range + 1).add(" of 3");
  const auto left = [&](int y, int h) { y = section(y, NAME[b.range], at) + 24; if (any) return graph(y, h); para(G, y, IN, 4, "It has only begun: a line is kept every ten minutes.", font(T_BODY), 1, A_EVEN); return y + h + 30; };
  if (turn) { const int L = W * 56 / 100; { Col c(0, L); left(y, KEYS - y - 130); } fill(L - 1, y, 2, KEYS - y - MD); Col c(L, W - L); takers(y, KEYS - MD); return; }
  y = left(y, S.big ? 200 : 230) + 40; takers(y, KEYS - MD);
}

// ---- how healthy it is
static int made() { const int d = hal_gauge(GA_DESIGN); return d >= 500 && d <= 800 ? d : 650; } // what the maker says about the X3, when the gauge was never told
static S48 age() { const int d = now().day - (life.made ? life.made : life.since); S48 s; if (d < 60) s.num(hi(0, d)).add(d == 1 ? " day" : " days"); else if (d < 730) s.num(d / 30).add(" months"); else s.num(d / 365).add(" years"); return s; }
static S48 shortDate(int d) { const Date t = dateOf(d); S48 s; return s.num(t.d).ch(' ').add(MONTH[t.m - 1], 3).ch(' ').num(t.y); }
static void healthRow(int i, Row& r) { r.own = r.plain = true; r.end = E_GO; if (!i) { r.title.set("Measure what it holds"); if (life.test == T_WAITS) r.val.set("Waits"); else if (life.test == T_RUNS) r.val.num(life.testPc).ch('%'); } else { r.title.set("In use since"); r.val.set(shortDate(life.made ? life.made : life.since)); } }
static void health(int y) {
  Bat& b = B(); const bool own = life.done[0].day; const int full = own ? life.done[0].mah : hal_gauge(GA_FULL), c = hal_gauge(GA_CYCLES), most = made(); const Font &F = F_b96, &t = font(T_BODY), &s = font(T_SMALL); const int end = KEYS - XS - 2 * rowHigh(1); S48 v, p; if (full > 0) v.num(full); else v.set("Not known"); if (full > 0) { p.num(full * 100 / most); if (turn) p.add("% of ").num(most).add(" when new"); else p.add("% of the ").num(most).add(" it was made for"); } else p.set("The gauge doesn’t say");
  const auto top = [&](int y) { if (full > 0) y += figure(G, y, IN, v, "mAh", A_MID); else { const Font& f = font(T_TITLE); putf({G, y, IN, f.cap}, v, f, 1, A_MID); y += f.cap; } y += 24; putf({G, y, IN, t.cap}, p, sized(p, IN, t), 1, A_MID); y += t.cap + 18; const char* by = own ? life.done[0].whole ? "Measured by yourself" : "Measured on a part of the way" : "As the gauge reckons"; putf({G, y, IN, s.cap}, by, sized(by, IN, s), 1, A_MID); return y + s.cap; };
  const auto times = [](int n) { S48 q; return q.num(n).add(n == 1 ? " time" : " times"); }; const auto facts = [&](int y, int end) { // as many as there is room for, the last of them always
    const int k = clamp((end - y - t.cap) / rowHigh(1) + 1, 2, 4); fact(y, turn ? "Charged" : "Charged whole", times(hi(c, (int)(life.out / (u32)most)))); if (k > 2) fact(y, turn ? "Topped up" : "Topped up while full", times(life.tops)); if (k > 3) { S48 q; q.num((int)(life.out / 1000)).ch('.').num((int)(life.out % 1000 / 100)).add(" Ah"); fact(y, "Went out of it", q); } fact(y, life.made ? "Age" : turn ? "With NoirOS" : "With NoirOS for", age(), true); };
  if (turn) { const int L = W / 2; fill(L - 1, y, 2, end - y - 2 * SM); { Col k(0, L); top(y + (end - SM - y - (full > 0 ? F.cap : font(T_TITLE).cap) - 42 - t.cap - s.cap) / 2); } { Col k(L, W - L); facts(y + 8, end - 2 * SM); } fill(G, end - SM, IN, 1); }
  else { y = top(y + 8) + 44; y = section(y, "Its life") + 24; facts(y, end - MD); } b.l.set(2, healthRow); b.l.draw(end);
}
static void testPage() { // measuring what it holds: three steps, and what came out the last times
  page("What it holds"); const int pc = hal_battery(); const bool cable = hal_charging() > 0; S48 t; Str<200> l; if (life.test == T_OFF) t.set("From full to empty"), l.set("Charge it until it is full, then use it as always until it is empty. Everything that goes out is added up. It takes days."); else if (life.test == T_WAITS && !(cable && pc >= 98)) t.set("Charge it until it is full"), l.add("It is at ").num(hi(0, pc)).add("%. Once it is full, take it off the cable: then it begins by itself."); else if (life.test == T_WAITS) t.set("It is full"), l.set("Take it off the cable, and it begins by itself."); else t.num(life.testOut).add(" mAh so far"), l.add("At ").num(life.testPc).add("%. Use it as always, and don’t charge it before it is empty: that would end it.");
  int k = 0; for (const auto& r : life.done) k += r.day != 0; const Font &f = font(T_TITLE), &g = font(T_BODY); const int th = para(LG, 0, W - 2 * LG, 6, l, g, 1, A_MID, false), room = KEYS - TOP - (k ? 40 + k * rowHigh(1) : 0), h = 96 + 28 + f.cap + 20 + th; int y = TOP + (room - h) / 2; icon(IC_BATTERY, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, y, W, 96}, 0, 0, iconInk(IC_BATTERY, 96, W, 2 * y + 96)); y += 96 + 28; putf({G, y, IN, f.cap}, t, sized(t, IN, f), 1, A_MID); y += f.cap + 20; para(LG, y, W - 2 * LG, 6, l, g, 1, A_MID);
  if (k) { y = section(TOP + room - 8, "Measured") + 24; for (int i = 0; i < k; i++) { S48 v; if (!life.done[i].whole) v.add("about "); v.num(life.done[i].mah).add(" mAh"); fact(y, shortDate(life.done[i].day), v, i == k - 1); } } listKeys(life.test == T_OFF ? "Start" : "Stop", 0, false);
}

// ---- what may be set
static const char *const WARN[4] = {"Never", "At 5%", "At 10 and 5%", "At 20, 10, 5%"}, *const SAVE[3] = {"Never", "Below 20%", "Always"}, *const PULL[4] = {"Never", "At 80%", "At 90%", "When full"};
enum { O_PC, O_WARN, O_SAVE, O_PULL, O_LOG, O_ALL };
static void setRow(int i, Row& r) { static const char* const N[O_ALL] = {"Percentage at the top", "Warn me", "Save power", "Remind to unplug", "The log as a table"}; r.title.set(N[i]); r.own = r.plain = true; if (i == O_PC) r.end = S.percent ? E_ON : E_OFF; else if (i == O_WARN) r.val.set(WARN[S.warn & 3]); else if (i == O_SAVE) r.val.set(SAVE[lo<int>(S.saver, 2)]); else if (i == O_PULL) r.val.set(PULL[S.unplug & 3]); else r.end = E_GO; }
static void options(int y) { // the list, and one sentence about the line that is chosen
  static const char* const SAY[O_ALL] = {"Beside the small battery, on every page.", "Once at each step, also over the lock.", "News come only when you ask, and the clock on the lock goes in steps of five minutes.", "A battery that is seldom quite full lives longest. The X3’s charger takes no orders: only you can stop it, by pulling the cable.", "A line for every ten minutes of the last three months, for any computer. It is put on the card as “Battery log.csv”."};
  Bat& b = B(); b.l.set(O_ALL, setRow); const Font& g = font(T_BODY); const char* s = SAY[b.l.sel]; const auto say = [&](int y, int room) { const int th = para(LG, 0, W - 2 * LG, 8, s, g, 1, A_MID, false); para(LG, y + (room - th) / 2, W - 2 * LG, 8, s, g, 1, A_MID); };
  if (turn) { const int L = W * 56 / 100; { Col c(0, L); b.l.draw(y); } fill(L - 1, y, 2, KEYS - y - MD); Col c(L, W - L); say(y, KEYS - y - MD); return; } const int end = y + O_ALL * rowHigh(1); b.l.draw(y, end + 1); fill(G, end + SM, IN, 1); para(LG, end + SM + LG, W - 2 * LG, 8, s, g, 1, A_MID);
}
static bool export_() { // the months one after another, their heading once
  static const char* const TO = "/Battery log.csv"; rest(); const Date t = dateOf(now().day); const int out = hal_open(TO, 1); if (out < 0) return false; bool ok = true, any = false; for (int k = 2; k >= 0; k--) { int m = t.m - k, y = t.y; if (m < 1) m += 12, y--; Lines in(fileOf(daysOf(y, m, 1))); char l[120]; bool first = true; while (in.ok() && ok && in.next(l, sizeof l)) { if (first && any) { first = false; continue; } first = false; any = true; const int n = len(l); l[n] = '\n'; ok = hal_write(out, l, n + 1) == n + 1; } ok = ok && !in.bad; } ok = hal_close(out) >= 0 && ok; if (!ok || !any) hal_remove(TO); return ok && any;
}
static void rows() { Bat& b = B(); b.l.sel = b.l.top = 0; if (b.tab == B_HEALTH) b.l.set(2, healthRow); else b.l.set(O_ALL, setRow); }

void battDraw() {
  Bat& b = B(); if (b.test) { testPage(); return; } page("Battery"); int y = TOP + 16; tabs(y, TAB, B_N, b.tab); y += tabHigh() + (turn ? 24 : 36);
  switch (b.tab) { case B_NOW: now_(y); keys("Back", Hint(), Hint(), Hint()); break; case B_PAST: past(y); listKeys(Hint()); break; case B_HEALTH: health(y); listKeys("Open"); break; default: options(y - (turn ? 12 : 18)); listKeys(b.l.sel == O_PC ? (S.percent ? "Turn off" : "Turn on") : b.l.sel == O_LOG ? "Whole" : "Change"); }
}
bool battKey(Key k, Press p) { // false: Back leaves it
  Bat& b = B(); if (b.test) { if (k == K_BACK) b.test = 0; else if (k == K_OK && p == P_SHORT) { if (life.test == T_OFF) startTest(); else confirm("Stop measuring?", life.test == T_RUNS ? "What came so far is reckoned up, if it was a fifth of the way at least." : "Nothing was measured yet.", "Stop", [](int) { stopTest(); }); } return true; }
  if (k == K_BACK) return false; if (k == K_LEFT || k == K_RIGHT) { b.tab = (u8)((b.tab + (k == K_LEFT ? B_N - 1 : 1)) % B_N); rows(); return true; } const int d = k == K_UP ? -1 : 1;
  if (b.tab == B_PAST) { if (k != K_OK) b.range = (u8)((b.range + d + 3) % 3); return true; } if (b.tab == B_NOW) return true; if (k != K_OK) { b.l.key(k); return true; } if (p != P_SHORT) return true;
  if (b.tab == B_HEALTH) { if (!b.l.sel) { b.test = 1; return true; } const Date t = dateOf(life.made ? life.made : life.since); S48 s; s.num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2); ask("In use since", s, false, [](const char* s) { const int y = toInt(s), m = len(s) > 6 ? toInt(s + 5) : 0, d = len(s) > 9 ? toInt(s + 8) : 0; if (y < 2015 || y > 2099 || m < 1 || m > 12 || d < 1 || d > daysIn(y, m) || daysOf(y, m, d) > now().day) { toast("Like this: 2026-05-31"); return; } setMade(daysOf(y, m, d)); }); return true; }
  switch (b.l.sel) { case O_PC: S.percent = !S.percent; saveSettings(); break; case O_WARN: menu("Warn me", WARN, 4, S.warn & 3, [](int i) { S.warn = (u8)i; saveSettings(); }); break; case O_SAVE: menu("Save power", SAVE, 3, lo<int>(S.saver, 2), [](int i) { S.saver = (u8)i; saveSettings(); }); break; case O_PULL: menu("Remind to unplug", PULL, 4, S.unplug & 3, [](int i) { S.unplug = (u8)i; saveSettings(); }); break; case O_LOG: if (!hal_card()) toast("There is no card"); else toast(export_() ? "“Battery log.csv” is on the card" : "Nothing is kept yet"); break; } return true;
}
void battBrief(int y) { // turned, beside the list of settings
  const int h = head(0, false); y += 24; head(y); y += h + 40; figures(y, (KEYS - MD - y) / rowHigh(1) + 1);
}
