// The lock screen. It is drawn anew each minute; the glass moves only where something changed.
#include "pet.h"
using namespace gfx; using namespace ui;
const char* const FACE[9] = {"Tab", "Plain", "Big", "Agenda", "Words", "News", "Picture", "Dial", "Your own"};
static void mid(int y, const char* s, const Font& f, int c = 1) { putf({G, (i16)y, IN, f.cap}, s, f, c, A_MID); }
static int stamp(const Clock& c) { return weather::icon(weather::nowCode(), weather::nightAt(c.utc)); }
static S96 weatherLine() { S96 o; if (!wx.ok) return o; o.add(fmtTemp(weather::nowTemp())).add(" · ").add(weather::word(weather::nowCode())); int r = weather::rainIn(); if (r > 0) o.add(" · rain in ").num(r).add(" h"); return o; }
static void statusTop() { status(-1); if (S.codeN) { icon(IC_LOCK, 24, 2 * G + 20, 62); probeAdd(PR_ICON, 0, {G, 14, 24, 34}, 0, 0, iconInk(IC_LOCK, 24, 2 * G + 20, 62)); } }
static void iconLine(int y, int ic, const char* s, const Font& f) { // an icon and words, in the middle as one
  Ink k = ink(s, f); Rect i = iconInk(ic, 36, 0, 0); int room = IN - i.w - 14, tw = lo(k.r, room), w = i.w + 14 + tw, x = (W - w) / 2; icon(ic, 36, 2 * x + i.w, 2 * y + f.cap); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {(i16)x, (i16)y, i.w, f.cap}, 0, 0, iconInk(ic, 36, 2 * x + i.w, 2 * y + f.cap)); putf({(i16)(x + i.w + 14), (i16)y, (i16)tw, f.cap}, s, f);
}
static int eventRows(int y, int max, int end, const Event* ev, int n, int from) { // time on the left, what beside it
  const Font &f = font(T_BODYB), &g = font(T_BODY); int k = 0; const int tw = ink(fmtMin(22 * 60 + 38), f).r + 20;
  for (int i = from; i < n && k < max; i++) { const Event& e = ev[i]; const int most = IN - tw < 200 ? 3 : 2, th = para(0, 0, IN - tw, most, e.what, g, 1, A_LEFT, false); if (y + th > end) break; putf({G, (i16)y, (i16)(tw - 10), f.cap}, e.from < 0 ? S48("Day") : fmtMin(e.from), f); para(G + tw, y, IN - tw, most, e.what, g); y += th + 21; k++; } return y - (k ? 21 : 0); // a long name goes on in a second line
}
static void quoteAt(int y0, int y1, int day) { const Font& f = font(T_BODY); static Str<220> q; q.set(quoteOf(day)); int th = para(LG, 0, W - 2 * LG, 5, q, f, 1, A_MID, false); if (th > y1 - y0) return; para(LG, y0 + (y1 - y0 - th) / 2, W - 2 * LG, 5, q, f, 1, A_MID); }
static bool petAt(int y0, int y1) { // the Companion and what it says, where a thought would stand. It never says there that it wants something, and at night it sleeps
  if (!pet::on() || pet::s.quiet || y1 - y0 < 118) return false; pet::live(); const Rect a = pet::small(2), q = a.h <= y1 - y0 ? a : pet::small(3); if (q.h > y1 - y0) return false; const int less = q.h == a.h ? 2 : 3; const Clock c = now(); const pet::Say t = pet::asleep() ? pet::Say() : pet::idle(c.day * 5 + c.h); const Font& f = font(T_BODY); const bool below = IN < 340; const int w = below ? IN : IN - q.w - 24, th = t.n ? para(0, 0, w, 4, t, f, 1, A_LEFT, false) : 0; if (below) { const int all = q.h + (th ? MD + th : 0); if (all > y1 - y0) return false; const int y = y0 + (y1 - y0 - all) / 2; pet::drawSmall((W - q.w) / 2, y, less); if (th) para(G, y + q.h + MD, IN, 4, t, f, 1, A_MID); return true; }
  int tw = 0; for (const char* p = t; *p;) { int n; const int e = lineEnd(p, f, w, &n); tw = hi(tw, ink(p, f, e).r); if (n <= 0) break; p += n; } const int all = q.w + (tw ? 24 + tw : 0), x = (W - all) / 2, y = y0 + (y1 - y0 - q.h) / 2; pet::drawSmall(x, y, less); if (th) para(x + q.w + 24, y + (q.h - th) / 2, w, 4, t, f); return true;
}
static int firstEvent(int m) { for (int i = 0; i < cal::nToday; i++) if (cal::today[i].from < 0 || cal::today[i].to > m) return i; return cal::nToday; }

static int taskRows(int y, int max, int end) { const Font &bb = font(T_BODYB), &bd = font(T_BODY); int k = 0; for (; k < lo(todo::nTop, max); k++) { const Task& t = todo::top[k]; const Font& f = t.prio == 2 ? bb : bd; const int x = bb.cap + 14, th = para(0, 0, IN - x, 2, t.what, f, 1, A_LEFT, false); if (y + th > end) break; todoBox(G, y, bb.cap); para(G + x, y, IN - x, 2, t.what, f); y += th + 21; } return y - (k ? 21 : 0); }
static int todoPart(int y, int max, int end) { if (!S.lockTasks || !todo::nTop || y + 80 >= end) return y; S48 r; if (todo::due) r.num(todo::due).add(" due"); else r.num(todo::open).add(" open"); y = section(y, "To do", r) + 24; return taskRows(y, max, end) + 32; }
static int newsPart(int y, int end, int gl) { if (!S.lockNews || !news::nHead || y + 48 + font(T_BODYB).cap > end) return y; const Font& bb = font(T_BODYB); const news::Head& hd = news::head[((gl % news::nHead) + news::nHead) % news::nHead]; y = section(y, "News", hd.src) + 24; return y + para(G, y, IN, lo(3, 1 + (end - y - bb.cap) / pitch(bb)), hd.title, bb) + 32; }
static int eventsPart(int y, int max, int end, int m) { // today, and when that is over, tomorrow
  int fe = firstEvent(m), left = cal::nToday - fe; if (left > 0) { S48 r; left += cal::missing; if (left > max) r.num(left - max).add(" more"); y = section(y, "Today", r.n ? r.s : nullptr) + 24; return eventRows(y, max, end, cal::today, cal::nToday, fe) + 32; }
  if (cal::nTomorrow) { y = section(y, "Tomorrow") + 24; return eventRows(y, hi(2, max - 1), end, cal::tomorrow, cal::nTomorrow, 0) + 32; } return y;
}
static void weatherBox(int y, const Clock& c, int m) { // now on the left, the day on the right
  Rect r = {G, y, IN, 100}; card(r, false); int cy2 = 2 * y + 100; icon(stamp(c), 48, 2 * (G + 42), cy2); probeAdd(PR_BOX, PF_MIDY | PF_ICON, r, 0, 0, iconInk(stamp(c), 48, 2 * (G + 42), cy2)); const Font& f = F_b40; S48 t = fmtTemp(weather::nowTemp()); int tw = ink(t, f).r; putf({G + 84, y, tw, 100}, t, f);
  int x = G + 84 + tw + 24, w = r.r() - 18 - x; int d = c.day - wx.day0, rn = weather::rainIn(); S96 mm, l; const char* word = weather::word(weather::nowCode()); bool today = d >= 0 && d < wx.nd; if (today) mm.add(fmtTemp(wx.day[d].max)).add(" / ").add(fmtTemp(wx.day[d].min));
  if (weather::stale()) l.add("From ").add(fmtAgo(wx.at)); else if (rn > 0) l.add("Rain in ").num(rn).add(" h"); else if (today && wx.day[d].set && m < wx.day[d].set) { bool up = m < wx.day[d].rise; l.add(up ? "Sun up " : "Sun down ").add(fmtMin(up ? wx.day[d].rise : wx.day[d].set)); }
  if (mm.n && !weather::stale()) { if (l.n) { S96 both(mm); both.add(" · "); both.add(l); if (both.s[mm.n + 4] >= 'A' && both.s[mm.n + 4] <= 'Z') both.s[mm.n + 4] += 32; l = ink(both, F_r22).r <= w ? both : l; } else l = mm; } // both when they fit, else what is still to come
  const Font &b = sized(word, w, font(T_SMALLB)), &g = sized(l, w, font(T_SMALL)); int h = b.cap + (l.n ? 16 + g.cap : 0), ty = y + (100 - h) / 2; putf({x, ty, w, b.cap}, word, b); if (l.n) putf({x, ty + b.cap + 16, w, g.cap}, l, g);
}
static void faceTab(const Clock& c, int gl) {
  int m = c.h * 60 + c.m; page(longDate(c.day, false), nullptr, false); const Font& F = F_b176; S48 t = fmtTime(c.h, c.m, false); int y = TOP + LG; const int END = H - G;
  if (turn) { // time, weather and a story on the left, what there is to do on the right
    const int L = split(500); { Col k(0, L); if (!S.lockQuote && !(S.lockNews && news::nHead)) y = (TOP + H - F.cap - (wx.ok ? LG + 100 : 0)) / 2; /* nothing comes under them: they stand in the middle */ mid(y, t, F); y += F.cap + LG; if (wx.ok) weatherBox(y, c, m), y += 100 + 30; int was = y; y = newsPart(y, END, gl); if (S.lockQuote && y == was) quoteAt(y, END, c.day + gl); }
    Col k(L, W - L); y = TOP + MD; int was = y; y = eventsPart(y, S.lockTasks && todo::nTop ? 5 : 9, END, m); y = todoPart(y, 9, END); if (y == was && !petAt(TOP + MD, END)) { int h = 48 + 24 + font(T_BODY).cap; y = (TOP + H - h) / 2; icon(IC_LEAF, 48, W, 2 * y + 48); putf({G, y + 72, IN, font(T_BODY).cap}, "A free day", font(T_BODY), 1, A_MID); } return;
  }
  mid(y, t, F); y += F.cap + LG; if (wx.ok) weatherBox(y, c, m), y += 100 + 30; y = eventsPart(y, 3, END, m); y = todoPart(y, cal::nToday - firstEvent(m) > 1 ? 2 : 3, END - 1); y = newsPart(y, END, gl); if (!petAt(y, END) && S.lockQuote && END - y > 60) quoteAt(y, END, c.day + gl);
}
static void facePlain(const Clock& c, int gl) {
  statusTop(); const Font &F = F_b176, &d = F_b34, &g = font(T_BODY); S96 w = weatherLine(); int h = F.cap + 44 + d.cap + (w.n ? 40 + g.cap : 0), y = (H - h) / 2 - 40; mid(y, fmtTime(c.h, c.m, false), F); y += F.cap + 44; mid(y, fmtDate(c.day), d); y += d.cap + 40; if (w.n) iconLine(y, weather::icon(weather::nowCode(), weather::nightAt(c.utc)), w, g), y += g.cap + 40;
  if (!petAt(hi(y, H - 220), H - G) && S.lockQuote) quoteAt(hi(y, H - 200), H - LG, c.day + gl);
}
static void faceBig(const Clock& c) { // the hours over the minutes; turned, beside them
  statusTop(); const Font &F = turn ? F_b300 : F_b340, &d = font(T_BODYB); int gap = 44, h = (turn ? 1 : 2) * F.cap + (turn ? 0 : gap) + 50 + d.cap, y = 40 + (H - 40 - h) / 2; S48 a, b; a.num(S.h12 ? (c.h + 11) % 12 + 1 : c.h, S.h12 ? 1 : 2); b.num(c.m, 2);
  if (turn) { Ink p = ink(a, F), q = ink(b, F); int w1 = p.r - p.l, w2 = q.r - q.l, x = (W - w1 - w2 - 64) / 2; putf({x, y, w1, F.cap}, a, F, 1, A_MID); int cx = 2 * (x + w1 + 32); for (int k = 0; k < 2; k++) disc(cx, 2 * y + F.cap * (2 + 2 * k) / 3, 30); putf({x + w1 + 64, y, w2, F.cap}, b, F, 1, A_MID); y += F.cap + 50; }
  else { mid(y, a, F); mid(y + F.cap + gap, b, F); y += 2 * F.cap + gap + 50; } S96 l(DAY[weekday(c.day)]); Date t = dateOf(c.day); l.add(", ").num(t.d).ch(' ').add(MONTH[t.m - 1]); if (wx.ok) l.add(" · ").add(fmtTemp(weather::nowTemp())); mid(y, l, sized(l, IN, d));
}
static int smallWeather(int y, const Clock& c, int h_, bool left) { // the temperature with its picture, and the word under it
  const Font &f = F_b40; const char* word = weather::word(weather::nowCode()); const int room = left ? IN : 230; const Font& g = sized(word, room, font(T_SMALL)); S48 t = fmtTemp(weather::nowTemp()); int h = f.cap + 16 + g.cap, ty = h_ ? y + (h_ - h) / 2 : y, tw = ink(t, f).r; Rect k = iconInk(stamp(c), 36, 0, 0); int x = left ? G : W - G - tw - 14 - k.w; icon(stamp(c), 36, 2 * x + k.w, 2 * ty + f.cap); putf({x + k.w + 14, ty, tw, f.cap}, t, f); putf({left ? G : W - G - room, ty + f.cap + 16, room, g.cap}, word, g, 1, left ? A_LEFT : A_RIGHT); return ty + h;
}
static void allEvents(int y, int end, int m) {
  const Font& f = font(T_BODY); int fe = firstEvent(m); y = section(y, "Today") + 24; if (fe < cal::nToday) y = eventRows(y, 6, end, cal::today, cal::nToday, fe) + 32; else { putf({G, y, IN, f.cap}, cal::nToday ? "Nothing more today" : "Nothing planned", f); y += f.cap + 32; }
  if (cal::nTomorrow && y + 80 < end) { y = section(y, "Tomorrow") + 24; y = eventRows(y, 4, end, cal::tomorrow, cal::nTomorrow, 0) + 32; } if (!turn && S.lockTasks && todo::nTop && y + 80 < end) taskRows(section(y, "To do") + 24, 9, end);
}
static void faceAgenda(const Clock& c) {
  page(longDate(c.day, false), nullptr, false); const Font& F = F_b96; S48 t = fmtTime(c.h, c.m, false); int y = TOP + 30, m = c.h * 60 + c.m; const int END = H - G;
  if (turn) { const int L = split(324); { Col k(0, L); if (!wx.ok && !(S.lockTasks && todo::nTop)) mid((TOP + H - F.cap) / 2, t, F); /* alone in its half */ else putf({G, y, IN, F.cap}, t, F); y += F.cap + 30; if (wx.ok) y = smallWeather(y, c, 0, true) + 34; todoPart(y, 9, END); } Col k(L, W - L); allEvents(TOP + MD, END, m); return; }
  putf({G, y, 300, F.cap}, t, F); if (wx.ok) smallWeather(y, c, F.cap, false); allEvents(y + F.cap + 34, END, m);
}
void timeWords(const Clock& c, Str<40>& a, Str<40>& b, Str<40>& d) { // to the nearest five minutes: the glass moves twelve times an hour, not sixty
  static const char* const N[12] = {"twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"}; static const char* const M[7] = {"", "five", "ten", "a quarter", "twenty", "twenty-five", "half"};
  int m = (c.h * 60 + c.m + 2) / 5 * 5, h = m / 60 % 24, q = m % 60 / 5; a.set("It’s"); b.clear(); d.clear(); if (h == 0 && q == 0) b.set("midnight"); else if (h == 12 && q == 0) b.set("noon"); else if (q == 0) b.set(N[h % 12]), d.set("o’clock"); else if (q <= 6) b.set(M[q]).add(" past"), d.set(N[h % 12]); else b.set(M[12 - q]).add(" to"), d.set(N[(h + 1) % 12]);
}
static void faceWords(const Clock& c) {
  Str<40> a, b, d; timeWords(c, a, b, d); statusTop();
  const Font &F = F_b56, &g = F_b34, &s = font(T_BODY); int p = 84, n = 2 + (d.n > 0), hh = (n - 1) * p + F.cap + 60 + g.cap + 34 + s.cap, y = (H - hh) / 2; const char* const T[3] = {a, b, d}; for (const char* t : T) if (*t) { putf({LG, (i16)y, W - 2 * LG, F.cap}, t, F); y += p; } y += F.cap - p + 60; putf({LG, (i16)y, W - 2 * LG, g.cap}, fmtDate(c.day), g); y += g.cap + 34; S96 w = weatherLine(); if (w.n) putf({LG, (i16)y, W - 2 * LG, s.cap}, w, s); else putf({LG, (i16)y, W - 2 * LG, s.cap}, lunar(c.day), s);
}
static void headlines(int y, int gl, int day) {
  S48 u; if (news::unread) u.num(news::unread).add(" new"); y = section(y, "News", u.n ? u.s : nullptr) + 24; const Font &f = font(T_BODYB), &g = font(T_SMALL); if (!news::nHead) { put({G, y, IN, f.cap}, news::at ? "Everything is read" : "No stories yet", T_BODY); y += f.cap; if (S.lockQuote) quoteAt(y, H - G, day + gl); return; }
  for (int i = 0; i < news::nHead; i++) { const news::Head& h = news::head[(((i + gl) % news::nHead) + news::nHead) % news::nHead]; int th = para(G, 0, IN, 2, h.title, f, 1, A_LEFT, false); if (y + th + 16 + g.cap > H - G) break; if (i) { dots(G, y - 20, IN); } para(G, y, IN, 2, h.title, f); y += th + 16; putf({G, y, IN, g.cap}, h.src, g); y += g.cap + 40; }
}
static void faceNews(const Clock& c, int gl) {
  page(longDate(c.day, false), nullptr, false); const Font& F = F_b96; S48 t = fmtTime(c.h, c.m, false); int y = TOP + 30;
  if (turn) { const int L = split(324); { Col k(0, L); int y1 = y + F.cap + 30; if (wx.ok) y1 = smallWeather(y1, c, 0, true) + 34; if (eventsPart(y1, 5, H - G, c.h * 60 + c.m) == y1 && !wx.ok) mid((TOP + H - F.cap) / 2, t, F); /* alone in its half */ else putf({G, y, IN, F.cap}, t, F); } Col k(L, W - L); headlines(TOP + MD, gl, c.day); return; }
  putf({G, y, 300, F.cap}, t, F); if (wx.ok) smallWeather(y, c, F.cap, false); headlines(y + F.cap + 34, gl, c.day);
}
static void facePicture(const Clock& c) { // the picture stays; only the strip below it moves
  os::gray(pic::lockFile()); int y = pic::lockH(); if (!exists(pic::lockFile())) { os::gray(nullptr); const Font &f = font(T_TITLE), &g = font(T_BODY); const char* say = "In Files, open a picture and choose “On the lock screen”."; int th = para(LG, 0, W - 2 * LG, 3, say, g, 1, A_MID, false), yy = 40 + (y - 40 - 96 - 34 - f.cap - 24 - th) / 2; icon(IC_IMAGE, 96, W, 2 * yy + 96); yy += 96 + 34; mid(yy, "No picture yet", f); para(LG, yy + f.cap + 24, W - 2 * LG, 3, say, g, 1, A_MID); }
  fill(0, y, W, H - y, 0); fill(0, y, W, 2); const Font &F = F_b96, &b = font(T_BODYB), &g = font(T_SMALL); int h = H - y - 2; S48 t = fmtTime(c.h, c.m, false); int tw = ink(t, F).r; putf({G, y + 2, tw, h}, t, F); int x = G + tw + 28, w = W - G - x; Date d = dateOf(c.day); S48 l1(DAY[weekday(c.day)]), l2; l2.num(d.d).ch(' ').add(MONTH[d.m - 1]); if (ink(l2, g).r > w) l2.clear().num(d.d).ch(' ').add(MONTH[d.m - 1], 3); S96 l3; int m = c.h * 60 + c.m, e = cal::next(m); bool own = e >= 0; if (own) l3.add(fmtMin(cal::today[e].from)).ch(' ').add(cal::today[e].what); else if (wx.ok) l3.add(fmtTemp(weather::nowTemp())).add(", ").add(weather::word(weather::nowCode()));
  const Font& g3 = own ? g : sized(l3, w, g); const int th = l3.n ? para(x, 0, w, 2, l3, g3, 1, A_LEFT, false) : 0, hh = b.cap + 18 + g.cap + (th ? 18 + th : 0); int ty = y + 2 + (h - hh) / 2; putf({x, ty, w, b.cap}, l1, sized(l1, w, b)); ty += b.cap + 18; putf({x, ty, w, g.cap}, l2, sized(l2, w, g)); ty += g.cap + 18; if (th) para(x, ty, w, 2, l3, g3);
}
void dial(int cx, int cy, int d, const Clock& c) { // the lock's face and the clock on Home: the same drawing, 440 across there
  auto q = [&](int v) { return v * d / 440; }; ring(cx, cy, d, hi(4, q(6))); const bool all = d > 300; // small, only the hours have a mark
  for (int i = 0; i < 60; i++) { int a = i * 6, r1 = q(all ? 418 : 400), r0 = q(i % 5 ? 0 : i % 15 ? all ? 376 : 350 : all ? 356 : 320); if (r0) line(cx + sine(a) * r0 / 1000, cy - sine(a + 90) * r0 / 1000, cx + sine(a) * r1 / 1000, cy - sine(a + 90) * r1 / 1000, i % 15 ? all ? 6 : 4 : all ? 10 : 6); else if (all) disc(cx + sine(a) * 404 / 1000, cy - sine(a + 90) * 404 / 1000, 6); }
  auto hand = [&](int a, int len_, int back, int t) { line(cx - sine(a) * back / 1000, cy + sine(a + 90) * back / 1000, cx + sine(a) * len_ / 1000, cy - sine(a + 90) * len_ / 1000, t); }; hand(c.h % 12 * 30 + c.m / 2, q(220), 0, hi(8, q(16))); hand(c.m * 6, q(336), 0, hi(5, q(10))); disc(cx, cy, hi(24, q(44))); disc(cx, cy, hi(8, q(16)), 0);
}
static void faceDial(const Clock& c) {
  statusTop(); const Font &f = F_b34, &g = font(T_BODY); S96 w = weatherLine(); S48 d = fmtDate(c.day);
  if (turn) { { Col k(0, 500); dial(W, H, 440, c); } Col k(476, W - 476); const Font &t = font(T_TITLE), &F = F_b96; Date q = dateOf(c.day); S48 n; n.num(q.d); int h = t.cap + 28 + F.cap + 28 + g.cap + (wx.ok ? 40 + 48 + 18 + font(T_SMALL).cap : 0), y = 40 + (H - 40 - h) / 2;
    putf({G, y, IN, t.cap}, DAY[weekday(c.day)], t, 1, A_MID); y += t.cap + 28; putf({G, y, IN, F.cap}, n, F, 1, A_MID); y += F.cap + 28; putf({G, y, IN, g.cap}, MONTH[q.m - 1], g, 1, A_MID); y += g.cap + 40; if (!wx.ok) return; S48 tp = fmtTemp(weather::nowTemp()); int ic = stamp(c), tw = ink(tp, F_b40).r; Rect k2 = iconInk(ic, 48, 0, 0); int x = (W - k2.w - 14 - tw) / 2; icon(ic, 48, 2 * x + k2.w, 2 * y + 48); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {x, y, k2.w, 48}, 0, 0, iconInk(ic, 48, 2 * x + k2.w, 2 * y + 48)); putf({x + k2.w + 14, y, tw, 48}, tp, F_b40); y += 48 + 18; const char* word = weather::word(weather::nowCode()); putf({G, y, IN, font(T_SMALL).cap}, word, sized(word, IN, font(T_SMALL)), 1, A_MID); return; }
  int h = 440 + 52 + f.cap + (w.n ? 34 + g.cap : 0), y = 40 + (H - 40 - h) / 2; dial(W, 2 * y + 440, 440, c); y += 440 + 52; mid(y, d, f); y += f.cap + 34; if (w.n) iconLine(y, stamp(c), w, g);
}
void drawLock(int face, int gl) {
  Clock c = now(); switch (face) { case 1: facePlain(c, gl); break; case 2: faceBig(c); break; case 3: faceAgenda(c); break; case 4: faceWords(c); break; case 5: faceNews(c, gl); break; case 6: facePicture(c); break; case 7: faceDial(c); break; case F_OWN: drawOwn(); break; default: faceTab(c, gl); }
}
