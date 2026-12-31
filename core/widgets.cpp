// What stands on Home besides names: the drawings that move with the day, and the widgets.
#include "pet.h"
using namespace gfx; using namespace ui;

// ---------------------------------------------------------------- live icons. One is 72 across, on the same 24 lines as every other icon: a line is 6 thick
// Looks: 0 live, 1 as drawn. Weather shows the sky, Calendar the day in its page
static const u8 LIVE[6] = {A_WEATHER, A_CALENDAR, A_CLOCK, A_TODAY, A_TODO, A_HABITS}; static const u8 LOOKS[6] = {2, 2, 2, 2, 2, 2};
int looksOf(int app) { for (int i = 0; i < 6; i++) if (LIVE[i] == app) return LOOKS[i]; return 1; }
u8* lookOf(int app) { for (int i = 0; i < 6; i++) if (LIVE[i] == app) return &S.look[i]; return nullptr; }
static int sky() { return wx.ok ? weather::icon(weather::nowCode(), weather::nightAt(hal_utc())) : IC_CLOUD_SUN; }
static void word_(int cx, int y, const char* s, const Font& f, int c) { putf({(cx >> 1) - 50, y, 100 + (cx & 1), f.cap}, s, f, c, A_MID, false); } // its ink in the middle
static void sunPath(int cx, int cy, int c) { // the sun over the horizon: half of it when it rises, all of it at noon, half again when it sets, then the moon
  Clock n = now(); int m = n.h * 60 + n.m, d = n.day - wx.day0, up = 420, dn = 1140; if (wx.ok && d >= 0 && d < wx.nd && wx.day[d].set) up = wx.day[d].rise, dn = wx.day[d].set; const bool day = m >= up && m < dn;
  Rect k = iconInk(IC_SUN, 48, 0, 0); const int top = (cy >> 1) - (k.h + 14) / 2, foot = top + k.h; line(cx - 60, 2 * foot + 22, cx + 60, 2 * foot + 22, 6, c); if (!day) { icon(IC_MOON, 48, cx, 2 * top + k.h, c); return; } // 8 white between the two
  int high = sine(180 * (m - up) / hi(1, dn - up)), drop = k.h * (1000 - high) / 2000; clip(0, 0, W, foot); icon(IC_SUN, 48, cx, 2 * (top + drop) + k.h, c); noClip();
}
void appIcon(int app, int look, int cx, int cy, int c) { // the middle in half pixels
  if (app == A_PET) { icon(pet::faceIcon(), 72, cx, cy, c); return; } const int n = looksOf(app); if (look < n - 1) switch (app) {
    case A_WEATHER: if (!wx.ok) break; icon(sky(), 72, cx, cy, c); return;
    case A_CALENDAR: { Date d = dateOf(now().day); S48 s; s.num(d.d); icon(IC_DAY, 72, cx, cy, c); word_(cx, (cy + 20 - F_b30.cap) >> 1, s, F_b30, c); return; } // its page is 34 high, from 20 above the middle's 27 below: 6 over the number and 6 under it
    case A_CLOCK: { Clock t = now(); ring(cx, cy, 66, 6, c); auto hand = [&](int a, int l, int w) { line(cx, cy, cx + sine(a) * l / 500, cy - sine(a + 90) * l / 500, w, c); }; hand(t.h % 12 * 30 + t.m / 2, 13, 6); hand(t.m * 6, 21, 4); disc(cx, cy, 8, c); return; }
    case A_TODAY: sunPath(cx, cy, c); return;
    case A_TODO: { int k = todo::due ? todo::due : todo::open; if (!k) break; S48 s; if (k > 99) s.set("99"); else s.num(k); rframe((cx >> 1) - 33, (cy >> 1) - 33, 66, 66, 12, 6, c); word_(cx, (cy - F_b34.cap) >> 1, s, F_b34, c); return; }
    case A_HABITS: { if (!cnt.habits) break; ring(cx, cy, 66, 2, c); arc(cx, cy, 66, 8, 0, 360 * cnt.habitsDone / cnt.habits, c); icon(IC_CHECK, 36, cx, cy, c); return; }
  }
  if (app == A_FOCUS && timer::t[1].on) { int all = hi(1, timer::t[1].total), left = timer::left(1); ring(cx, cy, 66, 2, c); arc(cx, cy, 66, 8, 0, clamp(360 * left / all, 1, 360), c); disc(cx, cy, 24, c); return; } // what is left of it
  icon(APPS[app].icon, 72, cx, cy, c); if (app == A_SETTINGS && update::calls()) disc(cx + 56, cy - 56, 36, !c), disc(cx + 56, cy - 56, 24, c); // there is something newer
}

// ---------------------------------------------------------------- the parts of a widget
constexpr int PAD = 18; // from the frame to what is in it
static void label(Rect r, const char* s, const char* right) { // the head of a larger one
  const Font &f = font(T_CAPS), &g = font(T_SMALL); Str<40> u; for (const char* p = s; *p; p++) u.ch(*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p); const int x = r.x + PAD, y = r.y + PAD, w = r.w - 2 * PAD; int rw = right && *right ? ink(right, g).r : 0; if (rw && ink(u, f).r + 14 + rw > w) rw = 0; // both, or the name alone
  putf({x, y, rw ? w - rw - 14 : w, f.cap}, u, sized(u, rw ? w - rw - 14 : w, f)); if (rw) putf({x + w - rw, y, rw, f.cap}, right, g, 1, A_RIGHT);
}
static Rect under(Rect r) { const int h = font(T_CAPS).cap + 18; return {r.x + PAD, r.y + PAD + h, r.w - 2 * PAD, r.h - 2 * PAD - h}; } // what is left below its head
static void middle(Rect r, const char* s) { const Font& f = font(T_SMALL); int th = para(r.x, 0, r.w, 3, s, f, 1, A_MID, false); para(r.x, r.y + (r.h - th) / 2, r.w, 3, s, f, 1, A_MID); }
static void beside(Rect r, const char* big, const char* line_) { // a number and what it is, right of the drawing
  const int x = r.x + PAD + 48 + 16, w = r.r() - x - PAD; const Font &f = sized(big, w, F_b34), &g = sized(line_, w, font(T_SMALL)); int h = f.cap + 15 + g.cap, y = r.y + (r.h - h) / 2; putf({x, y, w, f.cap}, big, f); putf({x, y + f.cap + 15, w, g.cap}, line_, g);
}
static void drawn(Rect r, int ic) { int cx = 2 * (r.x + PAD + 24), cy = 2 * r.y + r.h; icon(ic, 48, cx, cy); probeAdd(PR_BOX, PF_MIDY | PF_ICON, r, 0, 0, iconInk(ic, 48, cx, cy)); }
static void share(Rect r, int part, int all, int ic) { int cx = 2 * (r.x + PAD + 24), cy = 2 * r.y + r.h; ring(cx, cy, 48, 2); if (all > 0 && part > 0) arc(cx, cy, 48, 6, 0, lo(360, 360 * part / all)); if (ic) icon(ic, 24, cx, cy); else disc(cx, cy, 14); }
static void events(Rect r, const Event* e, int n, int from, bool wide) { // wide: the hour beside what it is, else over it
  const Font &b = font(T_SMALLB), &g = font(T_SMALL); const int tw = wide ? ink(fmtMin(22 * 60 + 38), b).r + 18 : 0, top = wide ? 0 : b.cap + 10; // a long name goes on in a second line, and what doesn't fit whole is left for the app
  for (int i = from, y = r.y; i < n; i++) { const Event& v = e[i]; const int th = hi((int)b.cap, top + para(0, 0, r.w - tw, 2, v.what, g, 1, A_LEFT, false)); if (i > from && y + th > r.b()) break; putf({r.x, y, wide ? tw - 10 : r.w, b.cap}, v.from < 0 ? S48(wide ? "Day" : "All day") : fmtMin(v.from), b); para(r.x + tw, y + top + (wide ? (b.cap - g.cap) / 2 : 0), r.w - tw, 2, v.what, g); y += th + (wide ? 20 : 21); }
}
static int coming() { Clock c = now(); int m = c.h * 60 + c.m; for (int i = 0; i < cal::nToday; i++) if (cal::today[i].from < 0 || cal::today[i].to > m) return i; return cal::nToday; }
static void agenda(Rect r, bool wide) { // today, and when that is over, tomorrow
  int i = coming(), left = cal::nToday - i; S48 k; if (left > 0) { left += cal::missing; k.num(left).add(left == 1 ? " event" : " events"); label(r, "Today", k); events(under(r), cal::today, cal::nToday, i, wide); }
  else if (cal::nTomorrow) { label(r, "Tomorrow", nullptr); events(under(r), cal::tomorrow, cal::nTomorrow, 0, wide); } else { label(r, "Today", nullptr); middle(under(r), "Nothing planned"); }
}
static void weatherNow(Rect r) { drawn(r, wx.ok ? sky() : IC_CLOUD); const char* w = wx.ok ? weather::word(weather::nowCode()) : "Not fetched"; if (eq(w, "Thunderstorm") && ink(w, F_r22).r > r.w - 2 * PAD - 64) w = "Thunder"; beside(r, wx.ok ? fmtTemp(weather::nowTemp()).s : "Weather", w); }
static void month(Rect r) { // the whole month, today in black
  const Font &a = F_b18, &f = font(T_CAPS); Clock c = now(); Date d = dateOf(c.day); int first = daysOf(d.y, d.m, 1), off = (weekday(first) + (S.sunday ? 1 : 0)) % 7, nd = daysIn(d.y, d.m), rows = (off + nd + 6) / 7, cw = (r.w - 2 * PAD + 12) / 7, x0 = r.x + (r.w - 7 * cw) / 2;
  Str<16> u; for (const char* p = MONTH[d.m - 1]; *p; p++) u.ch(*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p); int y = r.y + PAD, lx = r.x + PAD; putf({lx, y, r.r() - PAD - lx, f.cap}, u, f); y += f.cap + 18; const int end = r.b() - PAD, rh = (end - y - a.cap) / rows; // from the letters of the week to the last row, evenly, down to the same margin as at the top
  y = end - rows * rh - a.cap; for (int i = 0; i < 7; i++) { Str<4> s; s.add(DAY[(i + (S.sunday ? 6 : 0)) % 7], 1); putf({x0 + i * cw, y, cw, a.cap}, s, a, 1, A_MID); } dots(x0 + 2, y + (rh + a.cap) / 2, 7 * cw - 4); y += rh;
  for (int i = 0; i < nd; i++) { int q = off + i; Rect k = {x0 + q % 7 * cw, y + q / 7 * rh, cw, a.cap}; bool on = i + 1 == d.d; if (on) rfill(k.x, k.y - 6, k.w, k.h + 12, R_SMALL); S48 s; s.num(i + 1); putf(k, s, a, !on, A_MID); }
}
static void tasks(Rect r) {
  S48 k; if (todo::due) k.num(todo::due).add(" due"); else if (todo::open) k.num(todo::open).add(" open"); label(r, "To do", k); Rect q = under(r); if (!todo::nTop) { middle(q, "All done"); return; }
  const Font &b = font(T_SMALLB), &g = font(T_SMALL); for (int i = 0, y = q.y; i < todo::nTop; i++) { const Task& t = todo::top[i]; const Font& f = t.prio == 2 ? b : g; const int th = para(0, 0, q.w - 28, 2, t.what, f, 1, A_LEFT, false); if (i && y + th > q.b()) break; todoBox(q.x, y, b.cap); para(q.x + 28, y, q.w - 28, 2, t.what, f); y += th + 20; }
}

// ---------------------------------------------------------------- the widgets
static struct { Str<24> label, big; Str<60> line; u8 app; bool own; int arg; } nx; // what comes next: the small one with three lines
static void findNext() {
  Clock c = now(); int m = c.h * 60 + c.m; nx.arg = 0; nx.own = true;
  for (int i = 1; i >= 0; i--) if (timer::t[i].on) { Clock e = clockAt(S.city, timer::t[i].end); nx.label.set(i ? "Focus until" : "Timer until"); nx.big.set(fmtTime(e.h, e.m)); nx.line.set(i ? "Stay with it" : "Running"); nx.own = false; nx.app = i ? A_FOCUS : A_CLOCK; nx.arg = 1; return; }
  nx.app = A_TODAY; int i = cal::next(m); if (i >= 0) { const Event& e = cal::today[i]; nx.label.set(e.from <= m ? "Now, until" : "Next"); nx.big.set(fmtMin(e.from <= m ? e.to : e.from)); nx.line.set(e.what); return; }
  for (int k = 0; k < cal::nToday; k++) if (cal::today[k].from < 0) { nx.label.set("Next"); nx.big.set("Today"); nx.line.set(cal::today[k].what); return; }
  if (cal::nTomorrow) { const Event& e = cal::tomorrow[0]; nx.label.set("Tomorrow"); nx.big.set(e.from < 0 ? S48("All day") : fmtMin(e.from)); nx.line.set(e.what); return; }
  if (todo::nTop) { nx.app = A_TODO; nx.label.set("To do"); nx.big.clear().num(todo::open).add(" open"); nx.line.set(todo::top[0].what); return; }
  nx.label.set("Next"); nx.big.set("Free"); nx.line.set("Nothing planned"); nx.own = false;
}
static void wWeather(Rect r, int z) {
  if (z == SZ_S || !wx.ok) { if (z == SZ_S) weatherNow(r); else { label(r, "Weather", nullptr); middle(under(r), "Not fetched yet"); } return; }
  const Font &b = font(T_SMALLB), &g = font(T_SMALL); Clock c = now(); int d = c.day - wx.day0, m = c.h * 60 + c.m; const int CW2 = 234;
  if (z == SZ_Q) { // the sky large, then the day in words
    S48 t = fmtTemp(weather::nowTemp()); const Font& f = F_b56; const char* w = weather::word(weather::nowCode()); S96 l, l2; if (d >= 0 && d < wx.nd) { l.add(fmtTemp(lo((int)wx.day[d].min, weather::nowTemp()))).add(" to ").add(fmtTemp(hi((int)wx.day[d].max, weather::nowTemp()))); int rn = weather::rainIn(); if (rn > 0) l2.add("Rain in ").num(rn).add(" h"); else if (rn == 0) l2.set("Rain now"); else if (wx.day[d].set && m < wx.day[d].set) { bool up = m < wx.day[d].rise; l2.add(up ? "Sun up " : "Sun down ").add(fmtMin(up ? wx.day[d].rise : wx.day[d].set)); } }
    int iw = r.w - 2 * PAD, tw = ink(t, f).r; const Font &l1 = sized(l, iw, g), &q = sized(l2, iw, g), &s = l1.size < q.size ? l1 : q; /* one size for the two */ Rect k = iconInk(sky(), 72, 0, 0); int x = r.x + (r.w - k.w - 14 - tw) / 2, h = 66 + 22 + b.cap + (l.n ? 14 + s.cap : 0) + (l2.n ? 14 + s.cap : 0), y = r.y + (r.h - h) / 2; icon(sky(), 72, 2 * x + k.w, 2 * y + 66); putf({x + k.w + 14, y, tw, 66}, t, f); y += 66 + 22;
    putf({r.x + PAD, y, iw, b.cap}, w, sized(w, iw, b), 1, A_MID); y += b.cap + 14; if (l.n) putf({r.x + PAD, y, iw, s.cap}, l, s, 1, A_MID), y += s.cap + 14; if (l2.n) putf({r.x + PAD, y, iw, s.cap}, l2, s, 1, A_MID); return;
  }
  Rect top = {r.x, r.y, CW2, z == SZ_L ? (i16)112 : r.h}; weatherNow(top); // now, the next hours beside it
  { const Font& s = F_b18; int x0 = r.x + CW2 + 6, n = turn ? 3 : 4 /* turned it is narrower */, cw = (r.r() - PAD + 8 - x0) / n, i0 = weather::hourIndex(c.utc), h = s.cap + 10 + 28 + 10 + s.cap, y = top.y + (top.h - h) / 2; for (int i = 0; i < n; i++) { int q = i0 + 1 + i * 2; if (i0 < 0 || q >= wx.nh) break; Clock t = clockAt(S.city, wx.h0 + q * 3600); int x = x0 + i * cw, ic = weather::icon(wx.hour[q].code, weather::nightAt(t.utc)); S48 a; if (S.h12) a.num((t.h + 11) % 12 + 1).add(t.h < 12 ? "AM" : "PM"); /* four stand side by side: no room for a space */ else a.num(t.h, 2).add(":00"); putf({x, y, cw, s.cap}, a, s, 1, A_MID); icon(ic, 28, 2 * x + cw, 2 * (y + s.cap + 10) + 28); putf({x, y + s.cap + 48, cw, s.cap}, fmtTemp(wx.hour[q].temp), s, 1, A_MID); } }
  if (z != SZ_L) return; dots(r.x + PAD, top.b(), r.w - 2 * PAD); int n = clamp(wx.nd - d - 1, 0, 5); if (d < 0 || !n) return; const auto pair = [&](int i) { S48 t = fmtTemp(wx.day[d + 1 + i].max); t.ch(' ').add(fmtTemp(wx.day[d + 1 + i].min)); return t; }; for (int i = 0; i < n; i++) if (n > 3 && ink(pair(i), F_r22).r > (r.w - 2 * SM) / n - 20) n--, i = -1; // “-24° -27°”: a day less before the letters get too small
  int cw = (r.w - 2 * SM) / n, y0 = top.b(), H_ = r.b() - y0, h = b.cap + 12 + 32 + 12 + g.cap, y = y0 + (H_ - h) / 2;
  const Font* sm = &g; for (int i = 0; i < n; i++) { const Font& f = sized(pair(i), cw - 20 /* more air between two days than inside one */, g); if (f.size < sm->size) sm = &f; } // one size for all of them
  for (int i = 0; i < n; i++) { const DayW& q = wx.day[d + 1 + i]; int x = r.x + SM + i * cw; Str<4> a; a.add(DAY[weekday(c.day + 1 + i)], 3); putf({x, y, cw, b.cap}, a, b, 1, A_MID); icon(weather::icon(q.code, false), 36, 2 * x + cw, 2 * (y + b.cap + 12) + 32); putf({x, y + b.cap + 56, cw, g.cap}, pair(i), *sm, 1, A_MID); }
}
static void wNext(Rect r, int) { findNext(); const Font &a = font(T_CAPS), &f = F_b34; const int x = r.x + PAD, w = r.w - 2 * PAD; const Font& g = nx.own ? font(T_SMALL) : sized(nx.line, w, font(T_SMALL)); Str<24> u; for (const char* p = nx.label; *p; p++) u.ch(*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p);
  if (nx.own && ink(nx.line, g).r > w) { const int n = para(0, 0, w, 2, nx.line, g, 1, A_LEFT, false), all = f.cap + 15 + n, y = r.y + (r.h - all) / 2; const char* const brief = eq(u, "NOW, UNTIL") ? "UNTIL" : u.s; const int k = ink(brief, a).r; putf({x, y, w - k - SM, f.cap}, nx.big, sized(nx.big, w - k - SM, f)); putf({x + w - k, y, k, f.cap}, brief, a, 1, A_RIGHT); para(x, y + f.cap + 15, w, 2, nx.line, g); return; } // a long name of yours takes two lines; then what it is stands beside the time
  int h = a.cap + 15 + f.cap + 15 + g.cap, y = r.y + (r.h - h) / 2; putf({x, y, w, a.cap}, u, a); y += a.cap + 15; putf({x, y, w, f.cap}, nx.big, f); y += f.cap + 15; putf({x, y, w, g.cap}, nx.line, g); }
static void wNews(Rect r, int z) {
  S48 k; if (news::unread) k.num(news::unread).add(" new"); const bool any = news::nHead > 0; label(r, any && z == SZ_W ? news::head[0].src.s : "News", k); Rect q = under(r); if (!any) { middle(q, news::at ? "Everything is read" : "No stories yet"); return; }
  const Font& f = font(T_SMALLB); const int p = pitch(f); if (z == SZ_W) { para(q.x, q.y, q.w, 1 + (q.h - f.cap) / p, news::head[0].title, f); return; }
  int y = q.y; for (int i = 0; i < news::nHead; i++) { const int most = z == SZ_L ? 2 : 4; int th = para(q.x, 0, q.w, most, news::head[i].title, f, 1, A_LEFT, false); if (y + th > q.b()) { const int n = (q.b() - y - f.cap) / p + 1; if (y + f.cap <= q.b() && n > 0) para(q.x, y, q.w, n, news::head[i].title, f); break; } para(q.x, y, q.w, most, news::head[i].title, f); y += th + 24; if (y + f.cap <= q.b() && i + 1 < news::nHead) dots(q.x, y - 12, q.w); }
}
static void wToday(Rect r, int z) { agenda(r, z == SZ_L); }
static void wTodo(Rect r, int z) { if (z != SZ_S) { tasks(r); return; } S48 a; int n = todo::due ? todo::due : todo::open; if (n) a.num(n).add(todo::due ? " due" : " open"); else a.set("All done"); drawn(r, IC_TODO); beside(r, a, n ? "To do" : "Well done"); }
static void clockWide(Rect r, const Clock& c); static void clockLarge(Rect r, const Clock& c);
static void wClock(Rect r, int z) {
  Clock c = now(); if (z == SZ_W) { clockWide(r, c); return; } if (z == SZ_L) { clockLarge(r, c); return; } if (z == SZ_Q) { dial(2 * r.x + r.w, 2 * r.y + r.h, lo((int)r.w, (int)r.h) - 2 * PAD, c); return; }
  const Font &f = F_b56, &g = font(T_SMALL); S48 t = fmtTime(c.h, c.m, false), d; Date q = dateOf(c.day); d.add(DAY[weekday(c.day)], 3).add(", ").num(q.d).ch(' ').add(MONTH[q.m - 1], 3); int h = f.cap + 16 + g.cap, y = r.y + (r.h - h) / 2; putf({r.x, y, r.w, f.cap}, t, f, 1, A_MID); putf({r.x, y + f.cap + 16, r.w, g.cap}, d, g, 1, A_MID);
}
static void clockWide(Rect r, const Clock& c) { // the time, and the date beside it, as one in the middle
  const Font &f = F_b96, &a = font(T_BODYB), &b = font(T_BODY); S48 t = fmtTime(c.h, c.m, false), d; Date q = dateOf(c.day); d.num(q.d).ch(' ').add(MONTH[q.m - 1]); const char* w = DAY[weekday(c.day)]; const int l = ink(t, f).l, tw = ink(t, f).r, room = r.w - 2 * PAD - tw - 28, dw = hi(ink(w, sized(w, room, a)).r, ink(d, sized(d, room, b)).r), x = r.x + (r.w + l - tw - 28 - dw) / 2 - l, h = a.cap + 18 + b.cap, y = r.y + (r.h - h) / 2;
  putf({x, r.y, tw, r.h}, t, f); putf({x + tw + 28, y, dw, a.cap}, w, sized(w, room, a)); putf({x + tw + 28, y + a.cap + 18, dw, b.cap}, d, sized(d, room, b));
}
static void clockLarge(Rect r, const Clock& c) { const Font &f = F_b176, &g = font(T_TITLE); S48 t = fmtTime(c.h, c.m, false), d = fmtDate(c.day); const int h = f.cap + 32 + g.cap, y = r.y + (r.h - h) / 2; putf({r.x, y, r.w, f.cap}, t, f, 1, A_MID); putf({r.x + PAD, y + f.cap + 32, r.w - 2 * PAD, g.cap}, d, sized(d, r.w - 2 * PAD, g), 1, A_MID); }
static void wDate(Rect r, int z) { // the day large, its name and the month
  Clock c = now(); Date q = dateOf(c.day); S48 n; n.num(q.d); const char *w = DAY[weekday(c.day)], *m = MONTH[q.m - 1]; if (z == SZ_S) { const Font &f = F_b56, &a = font(T_SMALLB), &b = font(T_SMALL); const int tw = ink(n, f).r, room = r.w - 2 * PAD - tw - 16; const Font &wa = sized(w, room, a), &wb = sized(m, room, b); const int dw = hi(ink(w, wa).r, ink(m, wb).r), l = ink(n, f).l, x = r.x + (r.w + l - tw - 16 - dw) / 2 - l, h = a.cap + 16 + b.cap, y = r.y + (r.h - h) / 2; putf({x, r.y, tw, r.h}, n, f); putf({x + tw + 16, y, dw, a.cap}, w, wa); putf({x + tw + 16, y + a.cap + 16, dw, b.cap}, m, wb); return; }
  const Font &a = font(T_BODYB), &f = F_b96, &b = font(T_BODY); const int iw = r.w - 2 * PAD, h = a.cap + 28 + f.cap + 28 + b.cap; int y = r.y + (r.h - h) / 2; putf({r.x + PAD, y, iw, a.cap}, w, sized(w, iw, a), 1, A_MID); y += a.cap + 28; putf({r.x + PAD, y, iw, f.cap}, n, f, 1, A_MID); y += f.cap + 28; putf({r.x + PAD, y, iw, b.cap}, m, sized(m, iw, b), 1, A_MID);
}
static void wWords(Rect r, int z) { // the time as one says it, to the nearest five minutes
  Str<40> a, b, d; timeWords(now(), a, b, d); const int iw = r.w - 2 * PAD; S96 l(a); l.ch(' ').add(b); if (z == SZ_W) { if (d.n) l.ch(' ').add(d); const Font& f = sized(l, iw, F_b40); putf({r.x + PAD, r.y, iw, r.h}, l, f, 1, A_MID); return; }
  S96 u; int cut = b.n; while (cut && b.s[cut - 1] != ' ') cut--; if (cut) { u.add(b.s + cut).ch(' ').add(d); l.s[l.n -= b.n - cut + 1] = 0; } else u.add(d); // "It's twenty" and "past one", as one breathes; "It's one" and "o'clock"
  const Font& f = sized(l, iw, F_b56); const int step = f.cap + 34, h = (d.n ? step : 0) + f.cap; int y = r.y + (r.h - h) / 2; putf({r.x + PAD, y, iw, f.cap}, l, f, 1, A_MID); if (d.n) putf({r.x + PAD, y + step, iw, f.cap}, u, f, 1, A_MID);
}
static void wMoon(Rect r, int) { // as it stands in the sky: its dark part is black. South of the equator it is the other way round
  const int a = moonAt(now().utc) / 1000, co = sine(a + 90), D = 48, R0 = D / 2, cx = r.x + PAD + 24, cy = r.y + r.h / 2; const bool left = (a < 180) == (CITIES[S.city].lat >= 0); // left: the dark is on the left
  for (int y = -R0; y < R0; y++) { const int q = 4 * R0 * R0 - (2 * y + 1) * (2 * y + 1); int w = 0; while ((2 * w + 1) * (2 * w + 1) <= q) w++; const int t = w * co / 1000; /* the edge of the light, from the middle */ if (left) fill(cx - w, cy + y, w + t, 1); else fill(cx - t, cy + y, w + t, 1); }
  ring(2 * cx, 2 * cy, D, 2); probeAdd(PR_BOX, PF_MIDY | PF_ICON, r, 0, 0, {cx - R0, cy - R0, D, D}); S48 l; l.num((1010 - co) / 20).ch('%'); beside(r, l, lunar(now().day, true));
}
static void wWorld(Rect r, int) { // the four cities of Clock, two and two, all in the largest letters that hold the longest name
  const int cw = (r.w - 2 * PAD - 16) / 2; const Font *b = &F_b18, *g = &F_b18; S48 t[4]; const char* n[4]; for (int i = 0; i < 4; i++) { Clock c = clockAt(S.world[i], hal_utc()); t[i] = fmtTime(c.h, c.m, S.h12); n[i] = CITIES[S.world[i]].name; }
  const Font* const T[3] = {&font(T_SMALLB), &F_b22, &F_b18}; const Font* const N[3] = {&font(T_SMALL), &F_r22, &F_b18}; bool found = false; for (int k = 0; k < 18 && !found; k++) { if (k == 9) for (S48& q : t) if (S.h12) q.s[q.n - 3] = q.s[q.n - 2], q.s[q.n - 2] = 'M', q.s[--q.n] = 0; /* 1:20PM */ b = T[k % 9 / 3]; g = N[k % 3]; found = true; for (int i = 0; i < 4; i++) if (ink(n[i], *g).r + 10 + ink(t[i], *b).r > cw) { found = false; break; } }
  int step = T[0]->cap + 22, y = r.y + (r.h - T[0]->cap - step) / 2; for (int i = 0; i < 4; i++) { int x = r.x + PAD + i % 2 * (cw + 16), yy = y + i / 2 * step, tw = ink(t[i], *b).r; putf({x, yy, cw - tw - 10, T[0]->cap}, n[i], *g); putf({x + cw - tw, yy, tw, T[0]->cap}, t[i], *b); }
}
static void wMonth(Rect r, int z) { if (z == SZ_Q) { month(r); return; } const int w = 234; month({r.x, r.y, w, r.h}); vdots(r.x + w, r.y + PAD, r.h - 2 * PAD); agenda({r.x + w, r.y, r.w - w, r.h}, false); }
static void wNote(Rect r, int z) { // the one written last
  if (!cnt.notes) { label(r, "Notes", nullptr); middle(under(r), "No notes yet"); return; } Rect q = under(r); label(r, "Last note", nullptr); const Font& f = font(T_SMALL); para(q.x, q.y, q.w, 1 + (q.h - f.cap) / pitch(f), noteStart, f);
}
static void wHabits(Rect r, int) { share(r, cnt.habitsDone, cnt.habits, IC_CHECK); S48 a; if (cnt.habits) a.num(cnt.habitsDone).add(" of ").num(cnt.habits); else a.set("Habits"); beside(r, a, cnt.habits ? "Habits" : "Start one"); }
static void wFocus(Rect r, int) { if (timer::t[1].on) { Clock e = clockAt(S.city, timer::t[1].end); share(r, timer::left(1), timer::t[1].total, 0); beside(r, fmtTime(e.h, e.m, false), "Focus until"); return; } S48 a; a.num(cnt.focus).add(" today"); drawn(r, IC_FOCUS); beside(r, a, "Focus"); }
static void wSun(Rect r, int) { // what the sun does next
  Clock c = now(); int m = c.h * 60 + c.m, d = c.day - wx.day0; bool ok = wx.ok && d >= 0 && d < wx.nd && wx.day[d].set; if (ok && m >= wx.day[d].set) { d++; ok = d < wx.nd && wx.day[d].set; m = -1; } if (!ok) { drawn(r, IC_SUN); beside(r, "Sun", "Not fetched"); return; }
  bool up = m < wx.day[d].rise; drawn(r, up ? IC_SUN : IC_MOON); beside(r, fmtMin(up ? wx.day[d].rise : wx.day[d].set), up ? "Sun up" : "Sun down");
}
static void wBattery(Rect r, int) { const int pc = hal_battery(); S48 a, b; const int m = power::minutesLeft(); if (pc < 0) a.set("–"); else a.num(pc).add("%"); if (hal_charging()) b.set("Charging"); else if (m > 0) b.add(power::span(m)).add(" left"); else b.set("Battery"); probeAdd(PR_BOX, PF_MIDY | PF_ICON, r, 0, 0, ui::battery(r.x + PAD, r.y + r.h / 2, pc, true)); beside(r, a, b); }
static void wThought(Rect r, int) { static Str<220> q; q.set(quoteOf(now().day)); const int w = r.w - 2 * PAD - 12, room = r.h - 2 * PAD; const Font* f = &F_r34; const Font* const T[4] = {f, &F_r30, &F_r26, &F_r22}; for (const Font* t : T) { f = t; if (para(0, 0, w, 9, q, *t, 1, A_MID, false) <= room) break; } int th = para(0, 0, w, 9, q, *f, 1, A_MID, false); para(r.x + PAD + 6, r.y + (r.h - th) / 2, w, 9, q, *f, 1, A_MID); }
static void wPet(Rect r, int z) { // its face, its name and how it is
  if (!pet::any()) { drawn(r, IC_PET); beside(r, "Companion", "Choose one"); return; } pet::live(); const Font &f = font(T_BODYB), &g = font(T_SMALL); const char *n = pet::s.name, *h = pet::how();
  if (z != SZ_Q) { int less = z == SZ_S ? 4 : 3; Rect q = pet::small(less); while (q.h > r.h - 16) q = pet::small(++less); pet::drawSmall(r.x + PAD, r.y + (r.h - q.h) / 2, less); const int x = r.x + PAD + q.w + 14, w = r.r() - PAD - x; const Font &a = sized(n, w, f), &b = sized(h, w, g); const int y = r.y + (r.h - a.cap - 16 - b.cap) / 2; putf({x, y, w, a.cap}, n, a); putf({x, y + a.cap + 16, w, b.cap}, h, b); return; }
  int less = 2; Rect q = pet::small(2); const int words = 18 + f.cap + 14 + g.cap, iw = r.w - 2 * PAD; while (q.h + words > r.h - 2 * PAD || q.w > iw) q = pet::small(++less); int y = r.y + (r.h - q.h - words) / 2; pet::drawSmall(r.x + (r.w - q.w) / 2, y, less); y += q.h + 18; putf({r.x + PAD, y, iw, f.cap}, n, sized(n, iw, f), 1, A_MID); y += f.cap + 14; putf({r.x + PAD, y, iw, g.cap}, h, sized(h, iw, g), 1, A_MID);
}

static void wPicture(Rect r, int z) { // one of the owner's, in dots of black and white. The card's frame stays, and its round corners
  const int fw = z == SZ_L ? pic::WIDLW : pic::WIDW, bytes = (fw + 7) / 8; int h = hal_open(z == SZ_L ? pic::WIDL : pic::WID, 0); if (h < 0) { label(r, "Picture", nullptr); middle(under(r), "Choose one in Files"); return; }
  const int e = at(r.x + r.w / 2, r.y) ? 2 : 0, rad = R_CARD - e, x0 = r.x + e, y0 = r.y + e, w = lo(r.w - 2 * e, fw), hh = lo(r.h - 2 * e, pic::WIDH), ox = (fw - w) / 2; static u8 b[8 * 62]; hal_seek(h, 4 + (u32)((pic::WIDH - hh) / 2 * bytes));
  for (int y = 0; y < hh; y++) { if (!(y & 7) && hal_read(h, b, lo(8, hh - y) * bytes) <= 0) break; const u8* p = b + (y & 7) * bytes; const int k = lo(y, hh - 1 - y); int cut = 0; if (k < rad) { const int d = 2 * (rad - k) - 1; while (cut < rad && (2 * (rad - cut) - 1) * (2 * (rad - cut) - 1) + d * d > 4 * rad * rad) cut++; }
    for (int x = cut; x < w - cut; x++) px(x0 + x, y0 + y, (p[(ox + x) >> 3] >> (7 - ((ox + x) & 7)) & 1) != (int)gfx::dark); }
  hal_close(h);
}

constexpr u8 S_ = 1 << SZ_S, W_ = 1 << SZ_W, Q_ = 1 << SZ_Q, L_ = 1 << SZ_L;
const Widget WIDGETS[WID_N] = {
  {"Weather", "Now, the next hours, the next days", IC_CLOUD_SUN, S_ | W_ | Q_ | L_, A_WEATHER, 0, wWeather}, {"Up next", "The next event, task or timer", IC_BELL, S_, A_TODAY, 0, wNext}, {"News", "The newest headlines", IC_NEWS, W_ | Q_ | L_, A_NEWS, 0, wNews},
  {"Today", "What is still to come today", IC_SUN, Q_ | L_, A_TODAY, 0, wToday}, {"To-Do", "What is due, and what is open", IC_TODO, S_ | Q_ | L_, A_TODO, 0, wTodo}, {"Clock", "The time, in numbers or with hands", IC_CLOCK, S_ | W_ | Q_ | L_, A_CLOCK, 0, wClock},
  {"World clock", "Your four cities", IC_GLOBE, W_, A_CLOCK, 0, wWorld}, {"Calendar", "The month, and today beside it", IC_CALENDAR, Q_ | L_, A_CALENDAR, 0, wMonth}, {"Note", "How your last note begins", IC_NOTES, W_ | Q_ | L_, A_NOTES, 0, wNote},
  {"Habits", "How many are done today", IC_HABIT, S_, A_HABITS, 0, wHabits}, {"Focus", "Today’s rounds, or the time left", IC_FOCUS, S_, A_FOCUS, 0, wFocus}, {"Sun", "When it goes up or down", IC_SUN, S_, A_WEATHER, 0, wSun},
  {"Battery", "What is left, in days too", IC_BATTERY, S_, A_SETTINGS, 1, wBattery}, {"A thought", "Another one each day", IC_QUOTE, L_, -1, 0, wThought}, {"Date", "The day, large", IC_DAY, S_ | Q_, A_CALENDAR, 0, wDate}, {"In words", "The time as you would say it", IC_TEXT, W_ | L_, A_CLOCK, 0, wWords},
  {"Moon", "How much of it is lit", IC_MOON, S_, A_WEATHER, 0, wMoon}, {"Companion", "Its face, and how it is", IC_PET, S_ | W_ | Q_, A_PET, 0, wPet},
  {"Picture", "One of yours, from Files", IC_IMAGE, Q_ | L_, A_FILES, 0, wPicture}};
bool widFits(int w, int z) { return WIDGETS[w].sizes >> z & 1; }
int widApp(int w, int* arg) { *arg = 0; if (w == 1) { findNext(); *arg = nx.arg; return nx.app; } *arg = WIDGETS[w].arg; if (w == 18 && pic::chosen(pic::P_WID, os::wanted)) *arg = -1; /* large, and in grays */ return WIDGETS[w].app; }
