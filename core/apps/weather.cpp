// The weather: five pages beside each other with one skeleton. A big figure with what it means, its 24 hours as a drawing, and the days with this one value. The sides change the page, the arrows the day.
#include "../shell.h"
using namespace gfx; using namespace ui;
enum { W_NOW, W_TEMP, W_RAIN, W_WIND, W_HUMID, W_N }; static const char* const TAB[W_N] = {"Now", "Temperature", "Rain", "Wind", "Humidity"};
struct Wea { int tab, sel, n, i0, k; }; static Wea& V() { return os::mem<Wea>(); } // the chosen day: 0 is today, and its hours begin now. i0, k: its hours in the forecast
void weatherOpen(int tab) { blank(V()); V().tab = clamp(tab, 0, W_N - 1); }
static int root(u32 v) { u32 r = 0; for (u32 b = 1u << 15; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return (int)r; }
static int dew(int t, int rh) { u32 q = (u32)(clamp(rh, 1, 100) * ((1 << 28) / 100)); for (int i = 0; i < 3; i++) q = (u32)root(q) << 14; const int s = (int)(q >> 14); return (int)((i64)s * (11200 + 9 * t) / 10 / 16384) + t / 10 - 1120; } // the eighth root of the humidity, in tenths of a degree
static const char* airWord(int t, int rh) { if (t < 180) return rh < 40 ? "Dry" : rh < 60 ? "Pleasant" : rh < 80 ? "Damp" : "Very damp"; const int d = dew(t, rh); return d < 100 ? "Dry" : d < 160 ? "Pleasant" : d < 190 ? "Humid" : d < 220 ? "Muggy" : "Oppressive"; } // when it is warm the dew point tells how it feels, when it is cold the share
static const char* windWord(int v) { static const u8 UP[12] = {2, 6, 12, 20, 29, 39, 50, 62, 75, 89, 103, 118}; static const char* const N[13] = {"Calm", "Light air", "Light breeze", "Gentle breeze", "Moderate breeze", "Fresh breeze", "Strong breeze", "Near gale", "Gale", "Strong gale", "Storm", "Violent storm", "Hurricane"}; int i = 0; while (i < 12 && v >= UP[i]) i++; return N[i]; }
static const char* from8(int d) { static const char* const N[8] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"}; return N[((d + 1) / 2) & 7]; }
static bool snowy(int c) { return (c >= 71 && c <= 77) || c == 85 || c == 86; }
static void arrow(int cx, int cy, int from, int len_, int c = 1) { // where the wind goes, in half pixels; from: sixteenths of a round, where it comes from
  static const i16 SI[16] = {0, 98, 181, 237, 256, 237, 181, 98, 0, -98, -181, -237, -256, -237, -181, -98}; const int s = SI[(from + 8) & 15], k = -SI[(from + 12) & 15], x1 = cx + s * len_ / 256, y1 = cy + k * len_ / 256, x0 = cx - s * len_ / 256, y0 = cy - k * len_ / 256; line(x0, y0, x1, y1, 4, c);
  for (int e = 0; e < 2; e++) { const int q = from + 8 + (e ? 6 : 10), a = SI[q & 15], b = -SI[(q + 4) & 15]; line(x1, y1, x1 + a * len_ * 8 / 10 / 256, y1 + b * len_ * 8 / 10 / 256, 4, c); }
}
static void stat(int x, int w, int y, const char* l, const S48& v) { const Font &a = font(T_SMALL), &b = font(T_BODYB); putf({x, y, w, b.cap}, v, sized(v, w - 8, b), 1, A_MID); putf({x, y + b.cap + 14, w, a.cap}, l, sized(l, w - 8, a), 1, A_MID); }

// ---- a day's values
struct Span { int lo_, hi_, sum, best, much, n; }; // the smallest and the largest, the sum, the most likely rain or the strongest gust, the hour of the largest
static int value(int i, int p) { const Hour& h = wx.hour[i]; return p == W_RAIN ? h.mm : p == W_WIND ? h.wind : p == W_HUMID ? h.humid : h.temp; }
static Span spanOf(int i0, int n, int p) { Span s = {1 << 20, -(1 << 20), 0, 0, i0, n}; for (int i = i0; i < i0 + n; i++) { const int v = value(i, p); s.lo_ = lo(s.lo_, v); if (v > s.hi_) s.hi_ = v, s.much = i; s.sum += v; s.best = hi(s.best, p == W_WIND ? (int)wx.hour[i].gust : (int)wx.hour[i].rain); } if (n <= 0) s.lo_ = s.hi_ = 0; return s; }
static int hoursOf(int day, int& i0) { i0 = weather::hourIndex(utcOf(day, 0)); int e = weather::hourIndex(utcOf(day + 1, 0)); if (e < 0) e = wx.nh; if (i0 < 0) { i0 = day == now().day ? hi(0, weather::hourIndex(hal_utc())) : 0; if (day != now().day) return 0; } else if (day == now().day) i0 = hi(i0, weather::hourIndex(hal_utc())); return hi(0, e - i0); } // what is left of today, or the whole of another day
static S48 hourAt(int i) { return fmtTime(clockAt(S.city, wx.h0 + (u32)i * 3600).h, 0, false); }
static S48 milli(int t) { S48 o; if (!t) o.ch('0'); else if (t < 100) o.num(t / 10).ch('.').num(t % 10); else o.num((t + 5) / 10); return o; } // tenths of a millimetre

// ---- 24 hours
struct Frame { int bx, bw, n; int X(int i) const { return 2 * bx + 2 * bw * i / (n - 1); } }; // in half pixels
static void label(int cx, int ty, const S48& t, const Font& f, bool clear = false) { /* clear: it may stand on the gray, and then on a place of its own */ const Ink q = ink(t, f); const int w = q.r - q.l; cx = clamp(cx, G + w / 2, W - G - w / 2); if (clear) rfill(cx - w / 2 - 6, ty - 6, w + 12, f.cap + 12, 6, 0); putf({cx - w / 2 - 2, ty, w + 4, f.cap}, t, f, 1, A_MID); }
static int axis(int by, int i0, const Frame& F) { // every sixth hour under the line; gives where it ends
  const Font& g = F_r22; fill(G, by, IN, 1); int last = -99; for (int i = 0; i < F.n; i++) { Clock t = clockAt(S.city, wx.h0 + (u32)(i0 + i) * 3600); if (t.h % 6) continue; S48 q = S.h12 ? fmtTime(t.h, 0, false) : S48(); if (!S.h12) q.num(t.h, 2); Ink k = ink(q, g); int w = k.r - k.l, cx = F.X(i) / 2; if (cx - w / 2 < G || cx + w / 2 > W - G || cx - w / 2 < last + 10) continue; last = cx + w / 2; fill(cx, by, 1, 6); putf({cx - w / 2 - 2, by + 13, w + 4, g.cap}, q, g, 1, A_MID); } return by + 13 + g.cap; }
static void curve(int y, int h, int i0, const Frame& F, int top, int span, int p, bool marks) { // a line through the hours, its highest and lowest point named
  const auto Yv = [&](int i) { return 2 * y + 2 * h * (top - value(i0 + i, p)) / span; }; int im = 0, ix = 0; for (int i = 0; i < F.n; i++) { if (i + 1 < F.n) line(F.X(i), Yv(i), F.X(i + 1), Yv(i + 1), 3); if (value(i0 + i, p) < value(i0 + im, p)) im = i; if (value(i0 + i, p) > value(i0 + ix, p)) ix = i; }
  if (marks) for (int k = 0; k < 2; k++) { const int i = k ? im : ix, v = value(i0 + i, p); S48 t = p == W_HUMID ? S48() : fmtTemp(v); if (p == W_HUMID) t.num(v).add("%"); disc(F.X(i), Yv(i), 10); label(F.X(i) / 2, k ? hi(Yv(i), p == W_TEMP && wx.more ? 2 * y + 2 * h * (top - wx.hour[i0 + i].feels) / span : 0) / 2 + 13 : Yv(i) / 2 - 13 - F_b22.cap, t, F_b22, p == W_HUMID); }
}
static int graph(int y, int p, int i0, int n, int h, int under) { // under: the room below the line on the first page, where the rain stands
  const Frame F = {G + 6, IN - 12, n}; const int a = y + 44, half = F.bw / n / 2 > 7 ? 5 : 4; int by = a + h + under; const Span s = spanOf(i0, n, p);
  if (p == W_NOW || p == W_TEMP) { int l = s.lo_, u = s.hi_; if (p == W_TEMP) for (int i = i0; i < i0 + n; i++) l = lo(l, (int)wx.hour[i].feels), u = hi(u, (int)wx.hour[i].feels); if (p == W_TEMP) by = a + h + 46; const int sp = hi(20, u - l), H_ = p == W_TEMP ? h + 6 : h; curve(a, H_, i0, F, u, sp, p, true);
    if (p == W_TEMP && wx.more) { const auto Y = [&](int i) { return 2 * a + 2 * H_ * (u - wx.hour[i0 + i].feels) / sp; }; for (int i = 0; i + 1 < n; i++) for (int k = 0; k < 3; k++) disc(F.X(i) + (F.X(i + 1) - F.X(i)) * k / 3, Y(i) + (Y(i + 1) - Y(i)) * k / 3, 4); } // what it feels like, in dots
    if (p == W_NOW) for (int i = 0; i < n; i++) { const int v = wx.hour[i0 + i].rain, bh = v * lo(24, under - 17 - F_b22.cap) / 100; /* under the name of the lowest */ if (bh) fill(F.X(i) / 2 - half, by - bh, 2 * half, bh); } }
  else if (p == W_HUMID) { by = a + h + 40; const int top = lo(100, s.hi_ + 5), span = hi(30, top - hi(0, s.lo_ - 5)), y1 = a + h * (top - 60) / span, y0 = a + h * (top - 40) / span, t = clamp(y1, a - 6, by), b = clamp(y0, a - 6, by); if (b - t > 4) tint(G, t, IN, b - t, 4); curve(a, h, i0, F, top, span, p, true); } // the band where it is pleasant
  else { const int H_ = by - a, top = p == W_RAIN ? hi(10, s.hi_) : hi(20, s.best); int g = 0; for (int i = 0; i < n; i++) if (wx.hour[i0 + i].gust > wx.hour[i0 + g].gust) g = i;
    for (int i = 0; i < n; i++) { const Hour& q = wx.hour[i0 + i]; const int v = value(i0 + i, p), bh = v ? hi(2, v * H_ / top) : 0, x = F.X(i) / 2; if (bh) fill(x - half, by - bh, 2 * half, bh); if (p == W_WIND && q.gust > q.wind) fill(x - half - 1, by - q.gust * H_ / top, 2 * half + 2, 3); }
    if (p == W_RAIN && s.best) for (int i = 0; i + 1 < n; i++) { const auto Y = [&](int k) { return 2 * by - 2 * H_ * wx.hour[i0 + k].rain / 100; }; for (int k = 0; k < 3; k++) disc(F.X(i) + (F.X(i + 1) - F.X(i)) * k / 3, Y(i) + (Y(i + 1) - Y(i)) * k / 3, 4); } // how likely it is, in dots: all the way up is certain
    S48 t; if (p == W_RAIN && s.hi_ > 0) label(F.X(s.much - i0) / 2, by - lo(H_, hi(H_ * wx.hour[s.much].rain / 100, s.hi_ * H_ / top)) - 13 - F_b22.cap, milli(s.hi_), F_b22); if (p == W_WIND) label(F.X(g) / 2, by - s.best * H_ / top - 13 - F_b22.cap, t.num(s.best), F_b22);
    if (p == W_WIND) { const int e = axis(by, i0, F); for (int i = 0; i < n; i++) if (clockAt(S.city, wx.h0 + (u32)(i0 + i) * 3600).h % 3 == 0) arrow(F.X(i), 2 * (e + 24), wx.hour[i0 + i].dir, 20); return e + 24 + 11; } }
  return axis(by, i0, F);
}

// ---- the days
static void days(int y, int d0, int today, int p, bool wide) {
  y = section(y, "Days", nullptr) + 4; const Font &b = font(T_BODYB), &g = font(T_BODY), &sm = font(T_SMALL); int first = hi(0, d0), cnt = 0; const int least = g.cap + 16; Span s[7]; while (first + cnt < wx.nd && cnt < 7) { int i0; const int n = hoursOf(wx.day0 + first + cnt, i0); if (!n && p != W_NOW && p != W_TEMP) break; s[cnt++] = spanOf(i0, n, p); }
  const int see = clamp((KEYS - 6 - y) / least, 0, cnt), rh = see ? lo(48, (KEYS - 6 - y) / see) : 0; Wea& v = V(); v.n = cnt; v.sel = clamp(v.sel, 0, hi(0, cnt - 1)); const int from = clamp(v.sel - see + 1, 0, hi(0, cnt - see)); // the ones further down come when the bar goes there
  int tl = 1 << 20, th = -tl; if (p <= W_TEMP) for (int i = 0; i < cnt; i++) tl = lo(tl, (int)wx.day[first + i].min), th = hi(th, (int)wx.day[first + i].max); else for (int i = 0; i < cnt; i++) tl = p == W_HUMID ? lo(tl, s[i].lo_) : 0, th = hi(th, p == W_RAIN ? s[i].sum : p == W_WIND ? s[i].best : s[i].hi_); if (p == W_RAIN) th = hi(th, 50); if (p == W_WIND) th = hi(th, 40); const int sp = hi(1, th - tl);
  const auto text_ = [&](const Span& e) { S48 o; if (p == W_RAIN) { if (e.sum) o = milli(e.sum), o.add(" mm"); else o.set("–"); } else { o.num(e.lo_); if (p == W_WIND) o.clear().num(e.hi_); const int u = p == W_WIND ? e.best : e.hi_; if (u != (p == W_WIND ? e.hi_ : e.lo_)) o.add("–").num(u); if (p == W_HUMID) o.add("%"); } return o; };
  const int q = S.big ? 12 : 0, r_ = wide && p == W_NOW ? 74 : 0; int tw = S.big ? 58 : 52; if (p > W_TEMP) for (int i = 0; i < cnt; i++) tw = hi(tw, ink(text_(s[i]), b).r + 2); // as wide as its widest value
  for (int k = 0; k < see; k++, y += rh) { const int i = from + k; const bool on = i == v.sel; const int c = !on; if (on) rfill(SM, y, W - 2 * SM, rh - 1, R_ROW); const DayW& d = wx.day[first + i]; S48 nm; int day = wx.day0 + first + i; if (day == today) nm.set("Today"); else nm.add(DAY[weekday(day)], 3); putf({G, y, 78 + q, rh}, nm, b, c); const int cx = 2 * (G + 104 + q), my = y + rh / 2;
    if (p == W_WIND) arrow(cx, 2 * y + rh, wx.hour[s[i].much].dir, 21, c); else { int ic = weather::icon(d.code, false); icon(ic, 24, cx, 2 * y + rh, c); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {G + 90 + q, y, 28, rh}, 0, 0, iconInk(ic, 24, cx, 2 * y + rh)); }
    if (!on && k + 1 < see && i + 1 != v.sel) dots(G, y + rh - 1, IN); const int x = G + 124 + q + r_;
    if (p <= W_TEMP) { S48 r; r.num(d.rain).add("%"); if (r_ && d.rain >= 10) putf({G + 124 + q, y, 64, rh}, r, sm, c, A_RIGHT); putf({x, y, tw, rh}, fmtTemp(d.min), g, c, A_RIGHT); putf({W - G - tw, y, tw, rh}, fmtTemp(d.max), b, c, A_RIGHT); int x0 = x + tw + 18, x1 = W - G - tw - 14, a = x0 + (x1 - x0) * (d.min - tl) / sp, z = x0 + (x1 - x0) * (d.max - tl) / sp; if (z - a < 10) z = lo(x1, a + 10), a = z - 10; if (!on) dots(x0, my, x1 - x0); rfill(a, my - 4, z - a, 8, 4, c); continue; }
    const S48 t = text_(s[i]); const int x0 = x + 8, x1 = W - G - tw - 14; if (!on) dots(x0, my, x1 - x0); const auto at = [&](int w) { return x0 + (x1 - x0) * (w - tl) / sp; }; if (p == W_RAIN) { if (s[i].sum) rfill(x0, my - 4, hi(8, at(s[i].sum) - x0), 8, 4, c); }
    else if (p == W_WIND) { rfill(x0, my - 4, hi(8, at(s[i].hi_) - x0), 8, 4, c); fill(clamp(at(s[i].best) - 2, x0, x1 - 3), my - 8, 3, 16, c); } // as far as the wind, and a stroke where its gusts reach
    else { int a = at(s[i].lo_), z = at(s[i].hi_); if (z - a < 10) z = lo(x1, a + 10), a = z - 10; rfill(a, my - 4, z - a, 8, 4, c); }
    putf({W - G - tw, y, tw, rh}, t, b, c, A_RIGHT); }
}

// ---- the big figure, what it is counted in, and two lines about it
struct Words { S48 big, unit, a, b, right; };
static void beside(S48& to, const S48& name, const char* l, const char* s) { const Font& c = font(T_CAPS); S48 u; for (const char* p = name; *p; p++) u.ch(*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p); to.set(ink(u, c, 1 << 30, 1).r + 20 + ink(l, font(T_SMALL)).r <= IN ? l : s); } // what the drawing shows, in as many words as there is room for beside the name
static Words words(int p, int d0) {
  Words o; Wea& v = V(); const bool today = !v.sel; const Hour& h = wx.hour[clamp(v.i0, 0, (int)COUNT(wx.hour) - 1)]; const Span s = spanOf(v.i0, v.k, p); const int d = hi(0, d0) + v.sel;
  if (p == W_TEMP) { const auto diff = [&](int a, int b, const char* than) { int q = (S.fahr ? (a - b) * 9 / 5 : a - b); q = (q + (q < 0 ? -5 : 5)) / 10; S48 r; if (!q) return r.set("As warm "), r.add(than), r; r.num(iabs(q)).add(q > 0 ? "° warmer " : "° colder ").add(than); return r; };
    if (today) { o.big = fmtTemp(weather::nowTemp()); o.a.add("Feels like ").add(fmtTemp(hal_utc() < wx.at + 5400 || !wx.more ? wx.feels : h.feels)); if (d + 1 < wx.nd) o.b = diff(wx.day[d + 1].max, wx.day[d].max, "tomorrow"); } else { o.big = fmtTemp(wx.day[d].max); o.a.add("Down to ").add(fmtTemp(wx.day[d].min)); if (d < wx.nd) o.b = diff(wx.day[d].max, wx.day[d - 1].max, "than before"); if (startsi(o.b, "As warm")) o.b.set("As warm as before"); } }
  else if (p == W_RAIN) { o.big = milli(s.sum); o.unit.set("mm"); const char* what = "Rain"; int b = -1, e = -1; for (int i = v.i0; i < v.i0 + v.k; i++) { if (wx.hour[i].mm && b < 0) { b = i; if (snowy(wx.hour[i].code)) what = "Snow"; } if (b >= 0 && e < 0 && !wx.hour[i].mm && !(i + 1 < v.i0 + v.k && wx.hour[i + 1].mm)) e = i; }
    if (b < 0) { o.a.set(s.best >= 30 ? "Perhaps a few drops" : "It stays dry"); o.b.set(today ? "The next 24 hours" : "All day"); } else { o.a.add(what); if (b == v.i0 && today) { if (e >= 0) o.a.add(" until ").add(hourAt(e)); else o.a.add(" all day"); } else o.a.add(" from ").add(hourAt(b)); o.b.add("Most around ").add(hourAt(s.much)); } }
  else if (p == W_WIND) { const int w = today ? (hal_utc() < wx.at + 5400 ? (wx.wind + 5) / 10 : (int)h.wind) : s.hi_; o.big.num(w); o.unit.set("km/h"); o.a.set(windWord(w)); o.b.add("From the ").add(from8(today ? h.dir : wx.hour[s.much].dir)); }
  else { const int rh = today ? (hal_utc() < wx.at + 5400 ? (int)wx.humid : (int)h.humid) : v.k ? (s.sum + v.k / 2) / v.k : 0; int t = weather::nowTemp(); if (!today) { t = 0; for (int i = v.i0; i < v.i0 + v.k; i++) t += wx.hour[i].temp; t /= hi(1, v.k); } o.big.num(rh).add("%"); o.a.set(airWord(t, rh)); o.b.add("Dew point ").add(fmtTemp(dew(t, rh))); o.right.set("Gray: pleasant"); }
  return o;
}
static void explained(Words& o, const S48& nm) { const int p = V().tab; if (p == W_TEMP && wx.more) beside(o.right, nm, "Dots: what it feels like", "Dots: felt"); if (p == W_WIND) { S48 l("Gusts up to "), s("Gusts "); const int b = spanOf(V().i0, V().k, p).best; if (b) beside(o.right, nm, l.num(b), s.num(b)); } if (p == W_RAIN) { S48 l("Dots: chance, up to "), s("Dots: "); const int b = spanOf(V().i0, V().k, p).best; if (b) beside(o.right, nm, l.num(b).add("%"), s.num(b).add("%")); } }
static void valuePage(int y, int d0, int today, const S48& nm) {
  Words o = words(V().tab, d0); if (!turn) explained(o, nm); const Font &g = font(T_TITLE), &h = font(T_BODY); int w; const int p = V().tab, i0 = V().i0, n = V().k;
  if (turn) { const int L = 300; fill(L - 1, y, 2, KEYS - y - MD); { Col col(0, L); const Font &g1 = sized(o.a, IN, g), &h1 = sized(o.b, IN, h); int y1 = y + (KEYS - y - 96 - 28 - g1.cap - 20 - h1.cap) / 2; figure(G, y1 + (96 - F_b96.cap) / 2, IN, o.big, o.unit, A_MID); y1 += 96 + 28; putf({G, y1, IN, g1.cap}, o.a, g1, 1, A_MID); y1 += g1.cap + 20; putf({G, y1, IN, h1.cap}, o.b, h1, 1, A_MID); }
    Col col(L, W - L); explained(o, nm); y = section(y, nm, n > 2 ? o.right.s : nullptr); y = n > 2 ? graph(y, p, i0, n, 48, 40) + 22 : y + 24; days(y, d0, today, p, false); return; }
  figure(G, y + (96 - F_b96.cap) / 2, IN, o.big, o.unit, A_LEFT, &w); const int x = G + w + 28, r = W - G - x, bh = g.cap + 20 + h.cap, ty = y + (96 - bh) / 2; putf({x, ty, r, g.cap}, o.a, sized(o.a, r, g)); putf({x, ty + g.cap + 20, r, h.cap}, o.b, sized(o.b, r, h)); y += 96 + 26; y = section(y, nm, n > 2 ? o.right.s : nullptr); y = n > 2 ? graph(y, p, i0, n, 84, 40) + 24 : y + 24; days(y, d0, today, p, true);
}

// ---- the page
void weatherDraw() {
  S48 s; if (sync::busy()) s.set("fetching"); else if (wx.ok) s = fmtAgo(wx.at); page(CITIES[S.city].name, s); Wea& v = V();
  if (!wx.ok) { empty(IC_CLOUD_SUN, "No weather yet", sync::busy() ? "It is on its way." : "Press OK to fetch it."); keys("Back", "Fetch", Hint(), Hint()); return; }
  int y = TOP + 16; tabs(y, TAB, W_N, v.tab); y += (S.big ? 52 : 46) + (turn ? 22 : 24); Clock c = now(); const int d0 = c.day - wx.day0; v.sel = clamp(v.sel, 0, hi(0, wx.nd - 1 - hi(0, d0))); /* a new day may have come while it stood here */ v.i0 = hi(0, weather::hourIndex(c.utc)); v.k = lo(24, wx.nh - v.i0); S48 nm("The next hours"); if (v.sel) { const int day = c.day + v.sel - lo(0, d0); v.k = lo(24, hoursOf(day, v.i0)); nm.clear().add(DAY[weekday(day)]); }
  if (v.tab > W_TEMP && !wx.more) { empty(IC_CLOUD_SUN, "Not fetched yet", sync::busy() ? "It is on its way." : "Press OK to fetch it."); keys("Back", "Fetch", Hint(IC_LEFT), Hint(IC_RIGHT)); return; }
  if (v.tab) { valuePage(y, d0, c.day, nm); listKeys("Fetch", 0, v.n > 1); return; }
  int code = weather::nowCode(), m = c.h * 60 + c.m; const char* word = weather::word(code); S48 t = fmtTemp(weather::nowTemp()), feels("Feels like "), a, b, e; feels.add(fmtTemp(wx.feels)); a.num((wx.wind + 5) / 10).add(" km/h"); b.num(wx.humid).add("%"); bool sun = d0 >= 0 && d0 < wx.nd, down = sun && m < wx.day[d0].set; if (sun) e = fmtMin(down ? wx.day[d0].set : wx.day[d0].rise); else e.set("–");
  const Font &F = F_b96, &g = font(T_TITLE), &h = font(T_BODY), &sb = font(T_BODYB); int ic = weather::icon(code, weather::nightAt(c.utc)); Rect k = iconInk(ic, 96, 0, 0); auto head = [&](int x, int y) { icon(ic, 96, 2 * x + k.w, 2 * y + 96); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {x, y, k.w, 96}, 0, 0, iconInk(ic, 96, 2 * x + k.w, 2 * y + 96)); };
  const int i0 = v.i0, n = v.k; S48 rn; { int best = 0; for (int i = 0; i < n; i++) best = hi(best, (int)wx.hour[i0 + i].rain); rn.add(turn ? "Rain " : "Rain up to ").num(best).add("%"); }
  if (turn) { // now on the left, what comes on the right
    const int L = 300; fill(L - 1, y, 2, KEYS - y - MD); { Col col(0, L); const Font &f1 = sized(t, IN - k.w - 18, F), &g1 = sized(word, IN, g), &h1 = sized(feels, IN, h); const int gap = S.big ? 16 : 20; int row = sb.cap + (S.big ? 24 : 30), y1 = y + (KEYS - y - 96 - gap - g1.cap - gap - h1.cap - gap - 3 * row) / 2, tw = ink(t, f1).r, x = (W - k.w - 18 - tw) / 2; head(x, y1); putf({x + k.w + 18, y1, tw, 96}, t, f1); y1 += 96 + gap; putf({G, y1, IN, g1.cap}, word, g1, 1, A_MID); y1 += g1.cap + gap; putf({G, y1, IN, h1.cap}, feels, h1, 1, A_MID); y1 += h1.cap + gap;
      const char* L[3] = {"Wind", "Humidity", down ? "Sun down" : "Sun up"}; const S48* V[3] = {&a, &b, &e}; for (int i = 0; i < 3; i++, y1 += row) { dots(G, y1, IN); int vw = ink(*V[i], sb).r; putf({G, y1, IN - vw - 14, row}, L[i], sized(L[i], IN - vw - 14, h)); putf({W - G - vw, y1, vw, row}, *V[i], sb, 1, A_RIGHT); } }
    Col col(L, W - L); y = section(y, nm, n > 2 ? rn.s : nullptr); y = n > 2 ? graph(y, W_NOW, i0, n, 36, 52) + 22 : y + 24; days(y, d0, c.day, W_NOW, false);
  } else {
    head(G, y); int x = G + 96 + 20, tw = ink(t, F).r; putf({x, y, tw, 96}, t, F); x += tw + 24; int w = W - G - x, bh = g.cap + 20 + h.cap, ty = y + (96 - bh) / 2; putf({x, ty, w, g.cap}, word, sized(word, w, g)); if (ink(feels, h).r > w) feels.set("Feels ").add(fmtTemp(wx.feels)); putf({x, ty + g.cap + 20, w, h.cap}, feels, sized(feels, w, h)); y += 96 + 24;
    bh = sb.cap + 14 + font(T_SMALL).cap; fill(G, y, IN, 1); y += 22; stat(G, IN / 3, y, "Wind", a); stat(G + IN / 3, IN / 3, y, "Humidity", b); stat(G + 2 * IN / 3, IN / 3, y, down ? "Sun down" : "Sun up", e); vdots(G + IN / 3, y - 4, bh + 8); vdots(G + 2 * IN / 3, y - 4, bh + 8); y += bh + 24;
    y = section(y, nm, n > 2 ? rn.s : nullptr); y = n > 2 ? graph(y, W_NOW, i0, n, 54, 54) + 24 : y + 24; days(y, d0, c.day, W_NOW, true);
  }
  listKeys("Fetch", 0, v.n > 1);
}
bool weatherKey(Key k, Press) { Wea& v = V(); if (k == K_BACK) return false; if (k == K_OK) sync::start(true); else if (!wx.ok) return true; else if (k == K_LEFT || k == K_RIGHT) v.tab = (v.tab + (k == K_LEFT ? W_N - 1 : 1)) % W_N; else if (v.n) v.sel = (v.sel + (k == K_UP ? v.n - 1 : 1)) % v.n; return true; }
