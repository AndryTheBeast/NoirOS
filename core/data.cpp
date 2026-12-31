#include "data.h"
#include "ui.h"
#include "update.h"

// ---------------------------------------------------------------- weather (Open-Meteo's JSON)
Weather wx;
namespace weather {
// a reader of just enough JSON: finds "key" inside "group" and hands over its values one by one
struct J { int h; char b[512]; int n, at; int get() { if (at >= n) { n = hal_read(h, b, sizeof b); at = 0; if (n <= 0) { n = 0; return -1; } } return (u8)b[at++]; } int peek() { int c = get(); if (c >= 0) at--; return c; } };
static int tenths(const char* s) { int sg = 1, v = 0, f = 0, k = 0; if (*s == '-') sg = -1, s++; for (; isDigit(*s); s++) v = lo(v * 10 + *s - '0', 99999); if (*s == '.') { s++; while (isDigit(*s) && k < 1) f = f * 10 + *s++ - '0', k++; } return sg * (v * 10 + f); }
static int clockOf(const char* t) { int i = find(t, 'T'); return i < 0 ? 0 : few(t + i + 1) * 60 + few(t + i + 4); }
static int dayOf(const char* t) { return daysOf(toInt(t), toInt(t + 5), toInt(t + 8)); }
static void value(const char* g, const char* k, int i, const char* v, Weather& w) {
  if (eq(g, "current")) { if (eq(k, "temperature_2m")) w.temp = (i16)tenths(v), w.ok = true; else if (eq(k, "apparent_temperature")) w.feels = (i16)tenths(v); else if (eq(k, "wind_speed_10m")) w.wind = (i16)tenths(v); else if (eq(k, "relative_humidity_2m")) w.humid = (i16)toInt(v); else if (eq(k, "weather_code")) w.code = (u8)toInt(v); else if (eq(k, "is_day")) w.night = v[0] == '0'; else if (eq(k, "time")) w.at = utcOf(dayOf(v), clockOf(v)); }
  else if (eq(g, "hourly")) { if (i >= COUNT(w.hour)) return; Hour& h = w.hour[i]; if (eq(k, "time")) { if (!i) w.h0 = utcOf(dayOf(v), clockOf(v)); w.nh = (u8)(i + 1); } else if (eq(k, "temperature_2m")) h.temp = (i16)tenths(v); else if (eq(k, "weather_code")) h.code = (u8)toInt(v); else if (eq(k, "precipitation_probability")) h.rain = (u8)clamp(toInt(v), 0, 100);
    else if (eq(k, "apparent_temperature")) h.feels = (i16)tenths(v); else if (eq(k, "precipitation")) h.mm = (u16)clamp(tenths(v), 0, 9999); else if (eq(k, "wind_speed_10m")) h.wind = (u8)clamp((tenths(v) + 5) / 10, 0, 255), w.more = true; else if (eq(k, "wind_gusts_10m")) h.gust = (u8)clamp((tenths(v) + 5) / 10, 0, 255); else if (eq(k, "wind_direction_10m")) h.dir = (u8)((clamp(toInt(v), 0, 360) * 16 + 180) / 360 & 15); else if (eq(k, "relative_humidity_2m")) h.humid = (u8)clamp(toInt(v), 0, 100); }
  else if (eq(g, "daily")) { if (i >= COUNT(w.day)) return; DayW& d = w.day[i]; if (eq(k, "time")) { if (!i) w.day0 = dayOf(v); w.nd = (u8)(i + 1); } else if (eq(k, "temperature_2m_max")) d.max = (i16)tenths(v); else if (eq(k, "temperature_2m_min")) d.min = (i16)tenths(v); else if (eq(k, "weather_code")) d.code = (u8)toInt(v); else if (eq(k, "precipitation_probability_max")) d.rain = (u8)clamp(toInt(v), 0, 100); else if (eq(k, "sunrise")) d.rise = (u16)clockOf(v); else if (eq(k, "sunset")) d.set = (u16)clockOf(v); }
}
bool load() {
  J j; j.h = hal_open("/x3os/weather.json", 0); j.n = j.at = 0; if (j.h < 0) return false; Lent<Weather> lent_; Weather& w = lent_.t; Str<32> g, k, v; int depth = 0, i = 0, c; bool inArr = false, key = true;
  while ((c = j.get()) >= 0) {
    if (c == '{') { depth++; if (depth == 2) g = k; key = true; continue; } if (c == '}') { depth--; key = true; continue; } if (c == '[') { inArr = true; i = 0; continue; } if (c == ']') { inArr = false; continue; }
    if (c == ',') { if (inArr) i++; else key = true; continue; } if (c == ':') { key = false; continue; } if (c <= ' ') continue;
    v.clear(); if (c == '"') { while ((c = j.get()) >= 0 && c != '"') { if (c == '\\') c = j.get(); v.ch((char)c); } } else { v.ch((char)c); while ((c = j.peek()) >= 0 && c != ',' && c != ']' && c != '}' && c > ' ') v.ch((char)j.get()); }
    if (key && !inArr) k = v; else if (depth == 2) value(g, k, inArr ? i : 0, v, w);
  }
  hal_close(j.h); if (!w.ok || depth != 0) return false; for (Hour& h : w.hour) h.gust = hi(h.gust, h.wind); /* a gust that was not told is as strong as the wind: the bars stay in their frame */ wx = w; return true; // half a file is no weather: the last good one stays
}
const char* word(int c) { if (c == 0) return "Clear"; if (c == 1) return "Mostly clear"; if (c == 2) return "Partly cloudy"; if (c == 3) return "Cloudy"; if (c == 45 || c == 48) return "Fog"; if (c >= 51 && c <= 57) return "Drizzle"; if (c == 61 || c == 80) return "Light rain"; if (c == 63 || c == 81) return "Rain"; if (c == 65 || c == 82) return "Heavy rain"; if (c == 66 || c == 67) return "Icy rain"; if ((c >= 71 && c <= 77) || c == 85 || c == 86) return "Snow"; if (c >= 95) return "Thunderstorm"; return "Unknown"; }
int icon(int c, bool n) { if (c <= 1) return n ? IC_MOON : IC_SUN; if (c == 2) return n ? IC_CLOUD_MOON : IC_CLOUD_SUN; if (c == 3) return IC_CLOUD; if (c == 45 || c == 48) return IC_FOG; if (c <= 57) return IC_DRIZZLE; if (c <= 67 || (c >= 80 && c <= 82)) return IC_RAIN; if (c <= 77 || c == 85 || c == 86) return IC_SNOW; return IC_STORM; }
int hourIndex(u32 t) { if (!wx.ok || !wx.nh || t < wx.h0) return -1; u32 i = (t - wx.h0) / 3600; return i < wx.nh ? (int)i : -1; }
bool nightAt(u32 t) { Clock c = clockAt(S.city, t); int d = c.day - wx.day0, m = c.sod / 60; if (d < 0 || d >= wx.nd || !wx.day[d].set) return m < 420 || m >= 1200; return m < wx.day[d].rise || m >= wx.day[d].set; }
bool stale() { return !wx.ok || hal_utc() > wx.at + 12 * 3600; }
int nowTemp() { u32 t = hal_utc(); int i = hourIndex(t); return t < wx.at + 5400 || i < 0 ? wx.temp : wx.hour[i].temp; }   // hours after a sync the forecast knows better than the last reading
int nowCode() { u32 t = hal_utc(); int i = hourIndex(t); return t < wx.at + 5400 || i < 0 ? wx.code : wx.hour[i].code; }
int rainIn() { int i = hourIndex(hal_utc()); if (i < 0) return -1; for (int k = 0; k < 12 && i + k < wx.nh; k++) if (wx.hour[i + k].rain >= 50) return k; return -1; }
}

// ---------------------------------------------------------------- calendar: one event, one line
//   2026-12-30 20:00-22:00 Dinner with Maria | The old harbour      every mon 09:30-10:00 Team standup
//   yearly 05-14 Ana's birthday                                      every day 07:30 Walk
namespace cal {
Event today[16], tomorrow[6]; int nToday, nTomorrow, cachedDay, rev, all, missing;
static bool clockAhead(const char*& p, i16& v) { int u; int h = toInt(p, &u); if (!u || u > 2 || p[u] != ':' || !isDigit(p[u + 1]) || !isDigit(p[u + 2]) || h > 24) return false; int m = few(p + u + 1); if (m > 59) return false; v = (i16)(h * 60 + m); p += u + 3; return true; }
static void sp(const char*& p) { while (*p == ' ' || *p == '\t') p++; }
// does the line stand for this day? then what follows the day
static const char* match(const char* p, int day, bool* yearly) {
  sp(p); Date d = dateOf(day); *yearly = false;
  if (startsi(p, "every ")) { p += 6; sp(p); if (startsi(p, "day")) { p += 3; return p; } for (int i = 0; i < 7; i++) if (low(p[0]) == low(DAY[i][0]) && low(p[1]) == low(DAY[i][1]) && low(p[2]) == low(DAY[i][2])) { if (weekday(day) != i) return nullptr; while (*p && *p != ' ') p++; return p; } return nullptr; }
  if (startsi(p, "yearly ")) { p += 7; sp(p); if (!isDigit(p[0]) || p[2] != '-') return nullptr; int m = toInt(p), q = toInt(p + 3); if (m != d.m || (q != d.d && !(m == 2 && q == 29 && d.d == 28 && daysIn(d.y, 2) == 28))) return nullptr; *yearly = true; return p + 5; }
  if (!isDigit(p[0]) || len(p) < 10 || p[4] != '-' || p[7] != '-') return nullptr; return toInt(p) == d.y && toInt(p + 5) == d.m && toInt(p + 8) == d.d ? p + 10 : nullptr;
}
static char* trimmed(char* p) { while (*p && (u8)*p <= ' ') p++; int n = len(p); while (n && (u8)p[n - 1] <= ' ') p[--n] = 0; return p; }
static void parse(char* q, Event& e, const char** what = nullptr, const char** where = nullptr) { // what, where: the words themselves, whole, in the line that was read
  e.from = e.to = -1; const char* p = q; sp(p); if (clockAhead(p, e.from)) { if (*p == '-') { p++; if (!clockAhead(p, e.to)) e.to = -1; } if (e.to < 0) e.to = (i16)(e.from + 30); else if (e.to < e.from) e.to = 1440; /* into the next day: today it goes on to the end */ } q += p - q; int bar = find(q, '|'); char* w = q + len(q); if (bar >= 0) q[bar] = 0, w = trimmed(q + bar + 1);
  q = trimmed(q); if (*q) e.what.fit(q); else e.what.set("Untitled"); e.where.fit(w); if (what) *what = q; if (where) *where = w;
}
int on(int day, Event* out, int max, int after) {
  Lines in(FILE); int n = 0, no = 0; all = 0; if (!in.ok()) return 0;
  for (; in.next(lineIn, sizeof lineIn); no++) { bool y; if (!*lineIn || *lineIn == '#') continue; const char* p = match(lineIn, day, &y); if (!p) continue; Event e; e.again = !isDigit(*trimmed(lineIn)); parse(lineIn + (p - lineIn), e); if (after > -2 && e.from >= 0 && e.to <= after) continue; all++; e.line = (u16)no; e.yearly = y; int k = n < max ? n++ : (out[max - 1].from > e.from ? max - 1 : -1); if (k < 0) continue; while (k > 0 && out[k - 1].from > e.from) { out[k] = out[k - 1]; k--; } out[k] = e; }
  return n;
}
int from(int line, Event& e, int& day, bool (*has)(const char*, const char*)) {
  Lines in(FILE); const int d0 = now().day; for (int no = 0; in.ok() && in.next(lineIn, sizeof lineIn); no++) { if (no < line) continue; char* p = trimmed(lineIn); if (!*p || *p == '#') continue; bool y = false; const char* q = nullptr; if (isDigit(*p) && len(p) >= 10) day = daysOf(toInt(p), toInt(p + 5), toInt(p + 8)), q = match(p, day, &y); else for (day = d0; day < d0 + 367 && !(q = match(p, day, &y));) day++;
    if (!q) continue; e.again = !isDigit(*p); const char *a, *b; parse(p + (q - p), e, &a, &b); e.line = (u16)no; e.yearly = y; if (has(a, b)) return no; }
  return -1;
}
u32 monthDots(int y, int m) { Lines in(FILE); char l[40]; u32 bits = 0; int d0 = daysOf(y, m, 1), nd = daysIn(y, m); while (in.ok() && in.next(l, sizeof l)) { if (!*l || *l == '#' || startsi(l, "every day")) continue; for (int i = 0; i < nd; i++) { bool q; if (match(l, d0 + i, &q)) bits |= 1u << i; } } return bits; }
void refresh() { // on a day with more than there is room for, what is over makes room for what comes: a reminder must never be missing
  Clock c = now(); cachedDay = c.day; nToday = on(c.day, today, COUNT(today)); missing = all - nToday; if (missing > 0) { const int k = on(c.day, today, COUNT(today), c.h * 60 + c.m); missing = all - k; nToday = k ? k : on(c.day, today, COUNT(today)); } nTomorrow = on(c.day + 1, tomorrow, COUNT(tomorrow));
}
void minute(int m) { if (missing > 0) for (int i = 0; i < nToday; i++) if (today[i].from >= 0 && today[i].to <= m) { refresh(); return; } }
int next(int minute) { for (int i = 0; i < nToday; i++) if (today[i].from >= 0 && today[i].to > minute) return i; return -1; }
bool add(int day, int from, int to, const char* what, const char* where, int rep) {
  Str<1600>& o = lineOut.clear(); Date d = dateOf(day); if (rep == 1) o.add("every ").add(DAY[weekday(day)], 3); else if (rep == 3) o.add("every day"); else if (rep == 2) o.add("yearly ").num(d.m, 2).ch('-').num(d.d, 2); else o.num(d.y, 4).ch('-').num(d.m, 2).ch('-').num(d.d, 2);
  if (from >= 0) { o.ch(' ').num(from / 60, 2).ch(':').num(from % 60, 2); if (to > from) o.ch('-').num(to / 60, 2).ch(':').num(to % 60, 2); } o.ch(' '); for (const char* p = what; *p; p++) o.ch(*p == '\n' || *p == '|' ? ' ' : *p); if (where && *where) o.add(" | ").add(where); hal_mkdir(BASE); bool ok = appendLine(FILE, o); rev++; refresh(); return ok;
}
// the file may have been changed on a computer since: the line must still say the same event. Then it lies in lineIn, and what is said about it is the only thing that changes
constexpr const char *CHANGED = "The calendar has changed, look again", *LONG_ = "Too long to change here", *NOCARD = "The card can’t be written";
static const char* again(const Event& e, int day, const char** what, const char** where) {
  { Lines in(FILE); int no = 0; bool there = false; for (; in.ok() && in.next(lineIn, sizeof lineIn); no++) if (no == e.line) { there = true; break; } if (!there) return CHANGED; if (in.cut) return LONG_; }
  bool y; const char* p = match(lineIn, day, &y); if (!p) return CHANGED; Event x; parse(lineIn + (p - lineIn), x, what, where); return eq(x.what, e.what) && x.from == e.from ? nullptr : CHANGED;
}
const char* words(const Event& e, int day) { const char *a, *b, *no = again(e, day, &a, &b); return no ? no == LONG_ ? nullptr : e.what.s : len(a) > 1000 ? nullptr : a; }
const char* change(const Event& e, int day, const char* words, int from, int to) {
  const char *a, *b; if (const char* no = again(e, day, &a, &b)) return no; bool y; const char* p = match(lineIn, day, &y); lineOut.clear().add(lineIn, (int)(p - lineIn));
  if (from == e.from && to == e.to) lineOut.add(p, (int)(a - p)); else { if (from >= 0) { lineOut.ch(' ').num(from / 60, 2).ch(':').num(from % 60, 2); if (to > from) lineOut.ch('-').num(to / 60, 2).ch(':').num(to % 60, 2); } lineOut.ch(' '); }
  if (words) for (; *words; words++) lineOut.ch(*words == '\n' || *words == '|' ? ' ' : *words); else lineOut.add(a); if (*b) lineOut.add(" | ").add(b); bool ok = replaceLine(FILE, e.line, lineOut); rev++; refresh(); return ok ? nullptr : NOCARD;
}
const char* remove(const Event& e, int day) { const char *a, *b, *no = again(e, day, &a, &b); if (no == CHANGED) return no; bool ok = replaceLine(FILE, e.line, nullptr); rev++; refresh(); return ok ? nullptr : NOCARD; }
}

// ---------------------------------------------------------------- tasks:  - [ ] !! Finish the lock screen @2026-12-30     - [ ] Water the plants @2026-12-30 every week
namespace todo {
Task top[6]; int nTop, open, due, rev; const char* const EVERY[R_ALL] = {"", "every day", "every week", "every 2 weeks", "every month", "every year"};
void next(Task& t) { const int today = now().day; for (int guard = 0; t.rep && guard < 50000 && (!guard || t.due <= today); guard++) { if (t.rep <= R_TWO) { t.due += t.rep == R_DAY ? 1 : t.rep == R_WEEK ? 7 : 14; continue; } Date d = dateOf(t.due); const int want = hi(d.d, (int)t.on); if (t.rep == R_YEAR) d.y++; else if (++d.m > 12) d.m = 1, d.y++; const int most = daysIn(d.y, d.m); t.on = (u8)(want > most ? want : 0); t.due = daysOf(d.y, d.m, lo(want, most)); } } // the 31st is the 28th in February and the 31st again in March
static void repeats(char* p, Task& t) { // behind the date, and nothing after it: anything else belongs to the words
  char* q = p; while (*q == ' ') q++; for (int r = R_ALL - 1; r > 0; r--) if (startsi(q, EVERY[r])) { char* e = q + len(EVERY[r]); int on = 0; if (r >= R_MONTH && startsi(e, ", the ") && isDigit(e[6])) { int n; on = toInt(e + 6, &n); e += 6 + n; } while (*e && (u8)*e <= ' ') e++; if (*e) continue; t.rep = (u8)r; t.on = (u8)(on > 0 && on < 32 ? on : 0); *p = 0; return; }
}
static bool parse(char* p, Task& t, const char** words = nullptr) { // words: all of them, in the line that was read
  while (*p == ' ') p++; if (!starts(p, "- [") || !p[3] || p[4] != ']') return false; t.done = p[3] != ' '; p += 5; while (*p == ' ') p++; t.prio = 0; while (*p == '!' && t.prio < 2) t.prio++, p++; while (*p == ' ') p++; t.due = 0; t.rep = t.on = 0; int n = len(p);
  for (int i = n - 11; i >= 0; i--) if (p[i] == '@' && isDigit(p[i + 1]) && p[i + 5] == '-' && p[i + 8] == '-') { t.due = daysOf(toInt(p + i + 1), toInt(p + i + 6), toInt(p + i + 9)); repeats(p + i + 11, t); n = len(p); memmove(p + i, p + i + 11, n - i - 10); n -= 11; break; } while (n && (u8)p[n - 1] <= ' ') p[--n] = 0; while (*p && (u8)*p <= ' ') p++; t.what.fit(p); if (words) *words = p; return *p;
}
static void write(const Task& t, const char* words, int in) { Str<1600>& o = lineOut.clear(); while (in--) o.ch(' '); o.add(t.done ? "- [x] " : "- [ ] "); for (int i = 0; i < t.prio; i++) o.ch('!'); if (t.prio) o.ch(' '); for (; *words; words++) o.ch(*words == '\n' ? ' ' : *words); if (t.due) { Date d = dateOf(t.due); o.add(" @").num(d.y, 4).ch('-').num(d.m, 2).ch('-').num(d.d, 2); if (t.rep) o.ch(' ').add(EVERY[t.rep]); if (t.rep >= R_MONTH && t.on) o.add(", the ").num(t.on); } }
static int rank(const Task& t, int day) { if (t.done) return 9; if (t.due && t.due < day) return 0; if (t.due == day) return 1; if (t.prio) return 4 - t.prio; return t.due ? 4 : 5; }
int load(Task* out, int max, int* total, int only) {
  Lines in(FILE); int n = 0, no = 0, all = 0, day = now().day; open = due = 0; if (in.ok()) for (; in.next(lineIn, sizeof lineIn); no++) { Task t; if (!parse(lineIn, t)) continue; t.line = (u16)no; if (!t.done) { open++; if (t.due && t.due <= day) due++; } if (only && t.due != only && !(only == day && t.due && t.due < day && !t.done)) continue; all++;
    int k = n < max ? n++ : (rank(out[max - 1], day) > rank(t, day) ? max - 1 : -1); if (k < 0) continue; while (k > 0 && rank(out[k - 1], day) > rank(t, day)) { out[k] = out[k - 1]; k--; } out[k] = t; }
  if (total) *total = all; return n;
}
int from(int line, Task& t, bool (*has)(const char*, const char*)) { Lines in(FILE); for (int no = 0; in.ok() && in.next(lineIn, sizeof lineIn); no++) { const char* w; if (no < line || !parse(lineIn, t, &w) || (has && !has(w, nullptr))) continue; t.line = (u16)no; return no; } return -1; }
void refresh() { nTop = load(top, COUNT(top), nullptr); while (nTop && top[nTop - 1].done) nTop--; }
bool add(const char* what, int d, int prio) { Task t; t.done = false; t.prio = (u8)prio; t.rep = t.on = 0; t.due = d; write(t, what, 0); hal_mkdir(BASE); bool ok = appendLine(FILE, lineOut); rev++; refresh(); return ok; }
// the file may have been changed on a computer since: the line must still say the same task
constexpr const char *CHANGED = "The list has changed, look again", *LONG_ = "Too long to change here", *NOCARD = "The card can’t be written";
static const char* again(int line, const char* was, const char** words, int* in_) { Lines in(FILE); int no = 0; Task t; for (; in.ok() && in.next(lineIn, sizeof lineIn); no++) if (no == line) { int k = 0; while (lineIn[k] == ' ') k++; *in_ = k; return !parse(lineIn, t, words) || !eq(t.what, was) ? CHANGED : in.cut ? LONG_ : nullptr; } return CHANGED; }
const char* words(const Task& t) { const char* w; int k; const char* no = again(t.line, t.what, &w, &k); return no ? no == LONG_ ? nullptr : t.what.s : len(w) > 1000 ? nullptr : w; }
const char* put(const Task& t, const char* was, const char* words) { const char* w; int k; if (const char* no = again(t.line, was, &w, &k)) return no; write(t, words ? words : w, k); bool ok = replaceLine(FILE, t.line, lineOut); rev++; refresh(); return ok ? nullptr : NOCARD; }
const char* remove(const Task& t) { const char* w; int k; if (again(t.line, t.what, &w, &k) == CHANGED) return CHANGED; bool ok = replaceLine(FILE, t.line, nullptr); rev++; refresh(); return ok ? nullptr : NOCARD; }
bool clearDone() { bool ok = dropLines(FILE, [](const char* s) { while (*s == ' ') s++; return starts(s, "- [") && s[3] && s[3] != ' ' && s[4] == ']'; }); rev++; refresh(); return ok; }
}

// ---------------------------------------------------------------- news: RSS and Atom into plain text
namespace news {
Feed feeds[FEEDS]; int nFeeds; Head head[6]; int nHead, unread, slot, pinned = -1; u32 at;
void loadFeeds() { nFeeds = 0; Lines in(LIST); for (int no = 0; in.ok() && nFeeds < FEEDS && in.next(lineIn, sizeof lineIn); no++) { int b = find(lineIn, '|'); if (*lineIn == '#' || b < 1) continue; lineIn[b] = 0; Feed& f = feeds[nFeeds]; f.name.set(cal::trimmed(lineIn)); f.url.set(cal::trimmed(lineIn + b + 1)); f.line = (u16)no; if (f.name.n && f.url.n) nFeeds++; } }
S96 bodyFile(int k) { S96 o("/x3os/news/stories-"); o.num(k).add(".txt"); return o; }
S96 keptFile(u32 h) { S96 o("/x3os/news/kept-"); for (int i = 28; i >= 0; i -= 4) o.ch("0123456789abcdef"[h >> i & 15]); o.add(".txt"); return o; }
struct IndexHead { char mark[4]; u32 at; i32 n, size, slot; };
static int openIndex(const char* path, IndexHead& k) { heal(path); int h = hal_open(path, 0); if (h < 0) return -1; if (hal_read(h, &k, sizeof k) == (int)sizeof k && !memcmp(k.mark, "X3N3", 4) && k.size == (int)sizeof(Story)) return h; hal_close(h); return -1; }
int load(Story* o, int max, bool kept) { IndexHead k; int n = 0, h = openIndex(kept ? KEPT : INDEX, k); if (h < 0) return 0; if (!kept) at = k.at, slot = k.slot; while (n < k.n && n < max && hal_read(h, o + n, sizeof(Story)) == (int)sizeof(Story)) n++; hal_close(h); return n; }
bool nth(int i, bool kept, Story& s) { IndexHead k; int h = openIndex(kept ? KEPT : INDEX, k); if (h < 0) return false; if (!kept) slot = k.slot; bool ok = i < k.n && hal_seek(h, (u32)(sizeof k + (u32)i * sizeof(Story))) >= 0 && hal_read(h, &s, sizeof s) == (int)sizeof s; hal_close(h); return ok; }
bool here(u32 hash) { static Story s; for (int i = 0; nth(i, false, s); i++) if (s.hash == hash) return true; return false; } // also among those that were fetched last
bool save(const Story* s, int n, bool kept) {
  hal_mkdir(BASE); hal_mkdir(DIR); const char* path = kept ? KEPT : INDEX; S96 t(path); t.add(".new"); int h = hal_open(t, 1); if (h < 0) return false; IndexHead k = {{'X', '3', 'N', '3'}, at, n, (int)sizeof(Story), slot};
  bool ok = hal_write(h, &k, sizeof k) == (int)sizeof k && hal_write(h, s, n * (int)sizeof(Story)) == n * (int)sizeof(Story); ok = hal_close(h) >= 0 && ok; if (!ok) { hal_remove(t); return false; } return swapIn(t, path);
}
void refresh() { IndexHead k; nHead = unread = 0; int h = openIndex(INDEX, k); if (h < 0) return; at = k.at; slot = k.slot; static Story s; for (int i = 0; i < k.n && hal_read(h, &s, sizeof s) == (int)sizeof s; i++) if (!(s.flags & ST_READ)) { unread++; if (nHead < COUNT(head)) { head[nHead].title = s.title; head[nHead++].src = s.src; } } hal_close(h); }

// one story changed, or one more, or one less: written beside, one by one, then swapped
static bool rewrite(bool kept, const Story* add, u32 gone, bool (*fn)(Story& s, const void* a), const void* a) {
  const char* path = kept ? KEPT : INDEX; IndexHead k; int in = openIndex(path, k); if (in < 0) { if (!add) return false; k = {{'X', '3', 'N', '3'}, at, 0, (int)sizeof(Story), 0}; } static Story s; int n = 0; hal_mkdir(DIR);
  if (in >= 0) { for (int i = 0; i < k.n && hal_read(in, &s, sizeof s) == (int)sizeof s; i++) if (!gone || s.hash != gone) n++; hal_seek(in, sizeof k); } S96 t(path); t.add(".new"); int out = hal_open(t, 1); if (out < 0) { if (in >= 0) hal_close(in); return false; }
  int old = k.n; k.n = lo(n, MAX - (add ? 1 : 0)) + (add ? 1 : 0); bool ok = hal_write(out, &k, sizeof k) == (int)sizeof k; if (add) ok = ok && hal_write(out, add, sizeof(Story)) == (int)sizeof(Story);
  for (int i = 0, w = add ? 1 : 0; ok && in >= 0 && i < old && w < k.n && hal_read(in, &s, sizeof s) == (int)sizeof s; i++) { if (gone && s.hash == gone) continue; if (fn) fn(s, a); ok = hal_write(out, &s, sizeof s) == (int)sizeof s; w++; }
  if (in >= 0) hal_close(in); ok = hal_close(out) >= 0 && ok; if (!ok) { hal_remove(t); return false; } return swapIn(t, path);
}
void flag(const Story& s, u8 on, bool all) { struct A { u32 h; u8 on; bool all; } a = {s.hash, on, all}; rewrite(false, nullptr, 0, [](Story& x, const void* p) { const A& q = *(const A*)p; if (q.all || x.hash == q.h) x.flags |= q.on; return true; }, &a); refresh(); }
int kept() { IndexHead k; const int h = openIndex(KEPT, k); if (h < 0) return 0; hal_close(h); return k.n; }
static bool copyPart(int in, u32 from, u32 n, int out) { char b[256]; hal_seek(in, from); while (n) { int k = hal_read(in, b, (int)lo<u32>(n, sizeof b)); if (k <= 0 || hal_write(out, b, k) != k) return false; n -= (u32)k; } return true; }
bool keep(Story s, bool on, int from) { // a kept story gets a file of its own: the next sync doesn't take it away. from: the file its list came from, when a newer one came in meanwhile
  u32 h = s.hash; if (!on) { bool ok = rewrite(true, nullptr, h, nullptr, nullptr); hal_remove(keptFile(h)); struct A { u32 h; } a = {h}; rewrite(false, nullptr, 0, [](Story& x, const void* p) { if (x.hash == ((const A*)p)->h) x.flags &= ~ST_KEPT; return true; }, &a); return ok; }
  int in = hal_open(bodyFile(from < 0 ? slot : from), 0); if (in < 0) return false; int out = hal_open(keptFile(h), 1); if (out < 0) { hal_close(in); return false; } bool ok = copyPart(in, s.off, s.len, out) && copyPart(in, s.link, s.linkN, out); hal_close(in); ok = hal_close(out) >= 0 && ok; s.off = 0; s.link = s.len; s.flags |= ST_KEPT;
  if (!ok || !rewrite(true, &s, h, nullptr, nullptr)) { hal_remove(keptFile(h)); return false; } flag(s, ST_KEPT); return true;
}
Str<240> linkOf(const Story& s, bool kept, int from) { Str<240> o; int h = hal_open(kept ? keptFile(s.hash) : bodyFile(from < 0 ? slot : from), 0); if (h < 0) return o; hal_seek(h, s.link); int n = hal_read(h, o.s, lo((int)s.linkN, 239)); hal_close(h); o.n = hi(0, n); o.s[o.n] = 0; return o; }
// one line more or one line less: what somebody else wrote into the file stays as it is
bool addFeed(const char* n, const char* u) { hal_mkdir(BASE); if (!exists(LIST) && !appendLine(LIST, "# One source a line: Name | address of its RSS or Atom feed")) return false; Str<1600>& o = lineOut.clear(); for (; *n; n++) o.ch(*n == '|' || *n == '\n' ? ' ' : *n); o.add(" | ").add(u); bool ok = appendLine(LIST, o); loadFeeds(); return ok; }
bool dropFeed(int i) { const Str<200> u(feeds[i].url); const int no = feeds[i].line; loadFeeds(); if (i >= nFeeds || feeds[i].line != no || !eq(feeds[i].url, u)) return false; bool ok = replaceLine(LIST, no, nullptr); loadFeeds(); return ok; }

// The words come out letter by letter, so a feed of any size needs a few hundred bytes.
static struct { int out; u32 off; char b[256]; int n; bool ok; } W_;
static void wr(char c) { W_.b[W_.n++] = c; W_.off++; if (W_.n == sizeof W_.b) { W_.ok = W_.ok && hal_write(W_.out, W_.b, W_.n) == W_.n; W_.n = 0; } }
static void wrFlush() { if (W_.n) W_.ok = W_.ok && hal_write(W_.out, W_.b, W_.n) == W_.n; W_.n = 0; }
u32 entity(const char* e) { if (!*e) return 0;
  if (*e == '#') { u32 v = 0; if (low(e[1]) == 'x') { for (e += 2; *e; e++) { char c = low(*e); if (isDigit(c)) v = v * 16 + (u32)(c - '0'); else if (c >= 'a' && c <= 'f') v = v * 16 + (u32)(c - 'a' + 10); else return 0; } } else for (e++; isDigit(*e); e++) v = v * 10 + (u32)(*e - '0'); return v < 0x110000 ? v : 0; }
  static const struct { const char* n; u16 c; } T[] = {{"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}, {"rsquo", 0x2019}, {"lsquo", 0x2018}, {"sbquo", 0x201a}, {"rdquo", 0x201d}, {"ldquo", 0x201c}, {"bdquo", 0x201e}, {"lsaquo", 0x2039}, {"rsaquo", 0x203a}, {"ndash", 0x2013}, {"mdash", 0x2014}, {"minus", 0x2212}, {"hellip", 0x2026}, {"euro", 0x20ac}, {"bull", 0x2022}, {"trade", 0x2122}, {"ensp", ' '}, {"emsp", ' '}, {"thinsp", ' '}, {"zwnj", 0x200c}, {"OElig", 0x152}, {"oelig", 0x153}, {"Scaron", 0x160}, {"scaron", 0x161}, {"rarr", 0x2192}, {"larr", 0x2190}};
  for (auto& t : T) if (eq(t.n, e)) return t.c;
  static const char L[] = "nbsp iexcl cent pound curren yen brvbar sect uml copy ordf laquo not shy reg macr deg plusmn sup2 sup3 acute micro para middot cedil sup1 ordm raquo frac14 frac12 frac34 iquest Agrave Aacute Acirc Atilde Auml Aring AElig Ccedil Egrave Eacute Ecirc Euml Igrave Iacute Icirc Iuml ETH Ntilde Ograve Oacute Ocirc Otilde Ouml times Oslash Ugrave Uacute Ucirc Uuml Yacute THORN szlig agrave aacute acirc atilde auml aring aelig ccedil egrave eacute ecirc euml igrave iacute icirc iuml eth ntilde ograve oacute ocirc otilde ouml divide oslash ugrave uacute ucirc uuml yacute thorn yuml";
  u32 c = 160; for (const char* p = L; *p; c++) { int k = 0; while (p[k] && p[k] != ' ' && p[k] == e[k]) k++; if (!e[k] && (!p[k] || p[k] == ' ')) return c; while (*p && *p != ' ') p++; if (*p) p++; } return 0; // the letters from 160 to 255, in their order
}
// second half: HTML into plain text with a few marks: 1 heading, 2 and 3 bold on and off, 4 a quotation
struct Html {
  char q; Str<16> tag; bool in, attr, close, ent; Str<10> e; int skip; bool space, fresh, started; u8 mark; u32 n; Str<150>* title; bool bold, quot;
  void begin(Str<150>* t) { q = 0; tag.clear(); in = attr = close = ent = space = bold = quot = started = false; skip = 0; fresh = true; mark = 0; n = 0; title = t; e.clear(); }
  void emit(u32 c) { if (skip || n > 60000) return; if (c == 160 || c <= ' ') { space = !fresh; return; } if (fresh) { if (started && !title) { wr('\n'); wr('\n'); n += 2; } if (mark && !title) { wr((char)mark); n++; } if (bold && !title) { wr(2); n++; } fresh = false; started = true; space = false; } if (space) { if (title) title->ch(' '); else wr(' '), n++; space = false; } char u[4]; int k = putUtf8(u, c); if (title) title->uni(c); else for (int i = 0; i < k; i++) wr(u[i]), n++; }
  void block(u8 m) { if (bold && !fresh && !title) { wr(3); n++; } fresh = true; space = false; mark = m; }
  void done() {
    bool sk = eq(tag, "script") || eq(tag, "style") || eq(tag, "figcaption") || eq(tag, "iframe") || eq(tag, "svg"); if (sk) { skip = close ? hi(0, skip - 1) : skip + 1; return; } if (title) return; char a = tag.s[0], b = tag.s[1];
    if (eq(tag, "b") || eq(tag, "strong")) { if (skip) return; if (close == bold && !fresh && !(mark == 1)) { if (space && !close) { wr(' '); n++; space = false; } wr(close ? 3 : 2); n++; } bold = !close; }
    else if (a == 'h' && b >= '1' && b <= '6') block(close ? 0 : 1); else if (eq(tag, "blockquote")) { quot = !close; block(quot ? 4 : 0); } else if (eq(tag, "li")) { block(0); if (!close) { emit(0x2022); space = true; } } else if (eq(tag, "p") || eq(tag, "div") || eq(tag, "ul") || eq(tag, "ol") || eq(tag, "tr") || eq(tag, "figure") || eq(tag, "section") || eq(tag, "br") || eq(tag, "hr") || eq(tag, "table")) block(quot ? 4 : 0);
  }
  void put(u32 c) {
    if (in) { if (q) { if (c == (u8)q) q = 0; return; } if (attr && (c == '"' || c == '\'')) { q = (char)c; return; } if (c == '>') { in = false; done(); } else if (c == '/' && !tag.n) close = true; else if (c <= ' ' || c == '/') attr = true; else if (!attr) tag.ch(low((char)c)); return; }
    if (ent) { if (c == ';') { ent = false; u32 v = entity(e); if (v) emit(v); else { emit('&'); for (const char* p = e; *p;) emit(utf8(p)); emit(';'); } return; } if (c > ' ' && c != '&' && c != '<' && e.n < 9) { e.uni(c); return; } ent = false; emit('&'); for (const char* p = e; *p;) emit(utf8(p)); }
    if (c == '<') { in = true; attr = close = false; tag.clear(); return; } if (c == '&') { ent = true; e.clear(); return; } emit(c);
  }
};
static u32 when(const char* s) { // "Wed, 30 Dec 2026 17:42:00 +0100" or "2026-12-30T17:42:00Z"
  while (*s == ' ') s++; int y, m = 0, d, h = 0, mi = 0, off = 0; if (isDigit(s[0]) && isDigit(s[3]) && s[4] == '-') { y = toInt(s); m = toInt(s + 5); d = toInt(s + 8); s += 10; if (*s) s++; } else { int c = find(s, ','); if (c >= 0) s += c + 1; while (*s == ' ') s++; int u; d = toInt(s, &u); s += u; while (*s == ' ') s++; for (int i = 0; i < 12; i++) if (startsi(s, Str<4>().add(MONTH[i], 3))) m = i + 1; while (*s && *s != ' ') s++; while (*s == ' ') s++; y = toInt(s, &u); s += u; while (*s == ' ') s++; if (y < 100) y += 2000; }
  if (m < 1 || m > 12 || d < 1 || d > 31 || y < 1990) return 0; if (isDigit(*s)) { h = few(s); int c = find(s, ':'); if (c > 0) mi = few(s + c + 1); while (isDigit(*s) || *s == ':' || *s == '.') s++; while (*s == ' ') s++; if ((*s == '+' || *s == '-') && isDigit(s[1])) { int sg = *s == '-' ? -1 : 1; off = sg * (((s[1] - '0') * 10 + s[2] - '0') * 60 + few(s + (s[3] == ':' ? 4 : 3))); } else if (startsi(s, "EST")) off = -300; else if (startsi(s, "EDT")) off = -240; else if (startsi(s, "PST")) off = -480; else if (startsi(s, "PDT")) off = -420; }
  return (u32)((i64)daysOf(y, m, d) * 86400 + h * 3600 + (mi - off) * 60);
}
static_assert(sizeof(Story) * MAX <= BIGROOM); static Story* const list = (Story*)bigRoom; static int nList; static u32 fresh; // while a sync runs; fresh: which feeds answered. The list lies where a picture is made ready too:
static bool gathering; static const char* const ASIDE = "/x3os/news/list.tmp"; // from begin() to end(), and then it steps aside for a picture that somebody wants to see meanwhile
bool aside() { if (!gathering || !nList) return true; const int h = hal_open(ASIDE, 1); if (h < 0) return false; bool ok = hal_write(h, list, nList * (int)sizeof(Story)) == nList * (int)sizeof(Story); ok = hal_close(h) >= 0 && ok; if (!ok) hal_remove(ASIDE); return ok; }
void back() { if (!gathering || !nList) return; const int h = hal_open(ASIDE, 0), size = nList * (int)sizeof(Story); const bool ok = h >= 0 && hal_read(h, list, size) == size; if (h >= 0) hal_close(h), hal_remove(ASIDE); if (!ok) nList = 0, fresh = 0; } // lost: then every source so far counts as one that didn't answer, and keeps what it had
static void insert(const Story& s) { int k = nList < MAX ? nList++ : (list[MAX - 1].time < s.time ? MAX - 1 : -1); if (k < 0) return; while (k > 0 && list[k - 1].time < s.time) { list[k] = list[k - 1]; k--; } list[k] = s; }
static int target() { int k = 0; while (k == slot || k == pinned) k++; return k; } static int into;
static struct { u32 h; u8 why; } silent_[FEEDS]; // by its address, so that it stays with its source when another one goes
int trouble(const Feed& f) { const u32 h = hashOf(f.url); for (auto& m : silent_) if (m.why && m.h == h) return m.why; return SPOKE; }
void note(const Feed& f, int why) { const u32 h = hashOf(f.url); for (auto& m : silent_) if (m.why && m.h == h) m.why = 0; if (why) for (auto& m : silent_) if (!m.why) { m.h = h; m.why = (u8)why; return; } }
void forgive() { memset(silent_, 0, sizeof silent_); }
void begin() { hal_mkdir(BASE); hal_mkdir(DIR); refresh(); nList = 0; fresh = 0; into = target(); W_.out = hal_open(bodyFile(into), 1); W_.off = 0; W_.n = 0; W_.ok = W_.out >= 0; gathering = true; }

// first half: XML. One letter at a time, whatever the feed's size.
struct Xml {
  enum { OUT, TITLE, BODY, DATE, LINK }; int f, depth, rank, bodyRank, br, got; Letters u; bool item, in, comment, cdata, attrs, slash, ent, any; char q, c1, c2; Str<24> tag; Str<48> date; Str<240> link, href, val; Str<12> attr; bool alt; Str<10> e; u32 part; Story s; Html html; const char* src;
  void field(u32 c) { if (f == DATE) date.uni(c); else if (f == LINK) link.uni(c); else if (f == TITLE || f == BODY) html.put(c); }
  void raw(char c) { u.put(c, [&](u32 v) { field(v); }); } void rest() { u.flush([&](u32 v) { field(v); }); }
  void words(const char* p) { while (*p) field(utf8(p)); }
  void endField() { if (f == TITLE) { s.title.trim(); if (s.title.n > 145) { int k = 142; while (k > 90 && s.title.s[k] != ' ') k--; while (k && (u8)s.title.s[k - 1] <= ' ') k--; s.title.s[s.title.n = k] = 0; s.title.trimHalf(); s.title.uni(0x2026); } } else if (f == BODY && html.n) { if (html.bold && !html.fresh) wr(3), html.n++; if (rank > bodyRank || (rank == bodyRank && html.n > s.len)) s.off = part, s.len = html.n, bodyRank = rank; } f = OUT; }
  void endItem() { if (f != OUT) endField(); if (item && s.title.n) { u32 t = when(date), n = hal_utc(); s.time = !t || t > n ? n : t; s.src.set(src); link.trim(); { u32 k = hashOf(s.title); for (int i = 0; i < link.n && link.s[i] != '?' && link.s[i] != '#'; i++) k = (k ^ (u8)link.s[i]) * 16777619u; s.hash = k; } /* “Morning briefing” is another one every day */ s.link = W_.off; s.linkN = (u8)link.n; for (int i = 0; i < link.n; i++) wr(link.s[i]); insert(s); got++; } item = false; }
  void tagDone() {
    const char* t = tag; bool cl = *t == '/'; if (cl) t++; any = true; if (*t == '?' || *t == '!') return;
    if (eq(t, "item") || eq(t, "entry")) { if (cl) endItem(); else { item = true; f = OUT; depth = bodyRank = 0; s.off = s.len = s.time = s.hash = 0; s.flags = 0; s.title.clear(); date.clear(); link.clear(); } return; }
    if (!item) return; if (f == OUT && !cl && eq(t, "link") && href.n && (!link.n || alt)) link = href; if (f != OUT) { if (cl && !depth) endField(); else { if (!slash) depth += cl ? -1 : 1; if (f == BODY) { html.tag.set(t); html.close = cl; html.done(); } } return; } if (cl || slash) return;
    u.n = 0; depth = 0; if (eq(t, "title")) { f = TITLE; s.title.clear(); html.begin(&s.title); } else if (eq(t, "content:encoded") || eq(t, "content") || eq(t, "description") || eq(t, "summary")) { f = BODY; rank = *t == 'c' ? 2 : 1; part = W_.off; html.begin(nullptr); } else if (eq(t, "link") && !link.n) f = LINK; else if (eq(t, "pubdate") || eq(t, "published") || eq(t, "dc:date") || (eq(t, "updated") && !date.n)) { f = DATE; date.clear(); }
  }
  void put(char c) {
    if (comment) { if (c == '>' && c1 == '-' && c2 == '-') comment = false; c2 = c1; c1 = c; return; }
    if (cdata) { if (c == ']') { if (br == 2) raw(']'); else br++; return; } if (c == '>' && br == 2) { cdata = false; br = 0; return; } while (br) raw(']'), br--; raw(c); return; }
    if (in) { if (q) { if (c == q) { q = 0; if (eq(attr, "rel=")) alt = eq(val, "alternate"); else if (eq(attr, "href=")) { href.clear(); for (const char* p = val; *p; p++) { href.ch(*p); if (starts(p, "&amp;")) p += 4; } } attr.clear(); } else val.ch(c); return; } if (attrs && (c == '"' || c == '\'')) { q = c; slash = false; val.clear(); return; } if (c == '>') { in = false; if (slash && tag.n && tag.s[tag.n - 1] == '/') tag.s[--tag.n] = 0; tagDone(); return; } slash = c == '/'; if ((u8)c <= ' ') { attrs = true; attr.clear(); } else if (attrs) attr.ch(low(c)); else { tag.ch(low(c)); if (eq(tag, "![cdata[")) in = false, cdata = true, br = 0; else if (eq(tag, "!--")) in = false, comment = true, c1 = c2 = 0; } return; }
    if (ent) { if (c == ';') { ent = false; u32 v = entity(e); if (v) field(v); else field('&'), words(e), field(';'); return; } if (e.n < 9 && (u8)c > ' ' && c != '<' && c != '&') { e.ch(c); return; } ent = false; field('&'); words(e); }
    if (c == '<') { rest(); in = true; attrs = slash = alt = false; q = 0; tag.clear(); href.clear(); attr.clear(); return; } if (f == OUT) return; if (c == '&') { rest(); ent = true; e.clear(); return; } raw(c);
  }
};
int take(const char* path, const Feed& fd) {
  Lent<Xml> lent_; Xml& x = lent_.t; int h = hal_open(path, 0); if (h < 0 || !W_.ok) { if (h >= 0) hal_close(h); return -1; } x.f = Xml::OUT; x.depth = x.rank = x.bodyRank = x.br = x.u.n = x.got = 0; x.item = x.in = x.comment = x.cdata = x.attrs = x.slash = x.ent = x.any = false; x.q = 0; x.tag.clear(); x.date.clear(); x.link.clear(); x.href.clear(); x.val.clear(); x.attr.clear(); x.alt = false; x.e.clear(); x.src = fd.name;
  char b[512]; int n; while ((n = hal_read(h, b, sizeof b)) > 0) for (int i = 0; i < n; i++) x.put(b[i]); hal_close(h); if (x.got) fresh |= 1u << (&fd - feeds); return x.got;
}
bool full() { return !W_.ok; } // the card took no more of them
bool end() { // what was read stays read; a feed that didn't answer keeps the stories it had
  gathering = false;
  IndexHead k; int h = openIndex(INDEX, k), old = h >= 0 ? hal_open(bodyFile(k.slot), 0) : -1; static Story s;
  if (h >= 0) { for (int i = 0; i < k.n && hal_read(h, &s, sizeof s) == (int)sizeof s; i++) {
    int f = -1; for (int j = 0; j < nFeeds; j++) if (eq(feeds[j].name, s.src)) f = j; if (f < 0) continue;
    if (fresh >> f & 1) { for (int j = 0; j < nList; j++) if (list[j].hash == s.hash && eq(list[j].src, s.src)) list[j].flags |= s.flags; continue; }
    u32 from = s.off, left = s.len; s.off = W_.off; if (old < 0) s.len = left = 0; else hal_seek(old, from); u32 lk = s.link; char b[256]; while (left) { int n = hal_read(old, b, (int)lo<u32>(left, sizeof b)); if (n <= 0) { s.len -= left; break; } for (int j = 0; j < n; j++) wr(b[j]); left -= (u32)n; } s.link = W_.off; left = s.linkN; if (old >= 0) { hal_seek(old, lk); while (left) { int n = hal_read(old, b, (int)lo<u32>(left, sizeof b)); if (n <= 0) break; for (int j = 0; j < n; j++) wr(b[j]); left -= (u32)n; } } s.linkN = (u8)(s.linkN - left); insert(s);
  } hal_close(h); } if (old >= 0) hal_close(old);
  wrFlush(); bool ok = W_.ok && fresh; if (W_.out >= 0) ok = hal_close(W_.out) >= 0 && ok; W_.out = -1; if (!ok) { hal_remove(bodyFile(into)); return false; } int was = slot; u32 wasAt = at; slot = into; at = hal_utc(); if (!save(list, nList, false)) { slot = was; at = wasAt; W_.ok = false; return false; } refresh(); return true;
}
// ---- whole articles
u32 got, held; // the list of a sync is written and done with by the time an article comes in, so an article has its place
S96 wholeFile(u32 h) { S96 o("/x3os/news/whole-"); for (int i = 28; i >= 0; i -= 4) o.ch("0123456789abcdef"[h >> i & 15]); o.add(".txt"); return o; }
int hasWhole(u32 h) { int f = hal_open(wholeFile(h), 0); if (f < 0) return 0; const u32 n = hal_size(f); hal_close(f); return n ? 1 : -1; }
bool story(u32 h, Story& s, bool& kept) { for (int i = 0; i < 2; i++) { IndexHead k; int f = openIndex(i ? KEPT : INDEX, k); if (f < 0) continue; if (!i) slot = k.slot; bool found = false; for (int j = 0; !found && j < k.n && hal_read(f, &s, sizeof s) == (int)sizeof s; j++) found = s.hash == h; hal_close(f); if (found) { kept = i; return true; } } return false; }
int wanted(u32* o, int max) { // the newest ones that are only a summary, and that nobody has read yet
  IndexHead k; int n = 0, f = openIndex(INDEX, k); if (f < 0) return 0; static Story s; for (int i = 0; n < max && i < k.n && hal_read(f, &s, sizeof s) == (int)sizeof s; i++) if (!(s.flags & ST_READ) && s.linkN && s.len < 1500 && !hasWhole(s.hash)) o[n++] = s.hash; hal_close(f); return n;
}
bool takeWhole(u32 h, const char* page) { // a page that gives no more than the feed did leaves an empty file: it isn't asked for by itself again
  static Story s; bool kept; if (!story(h, s, kept)) return false; const S96 to = wholeFile(h); const int n = article(page, to, s.title, (char*)bigRoom, BIGROOM); const bool more = n > 200 && n > (int)s.len * 6 / 5; if (!more) { int f = hal_open(to, 1); if (f >= 0) hal_close(f); } if (more) got = h; return more;
}
void tidy() { // the articles whose story is gone go too. One pass over the folder for every 32 of them, so a card with many is no matter
  for (int turn = 0; turn < 8; turn++) { int d = hal_dir(DIR), n = 0; if (d < 0) return; static u32 gone[32]; DirEnt e; while (n < COUNT(gone) && hal_next(d, &e) > 0) if (starts(e.name, "whole-")) { u32 h = 0; for (int i = 6; i < 14; i++) { const char c = low(e.name[i]); h = h << 4 | (u32)(isDigit(c) ? c - '0' : c - 'a' + 10); } static Story s; bool kept; if (h != held && !story(h, s, kept)) gone[n++] = h; } hal_close(d); for (int i = 0; i < n; i++) hal_remove(wholeFile(gone[i])); if (n < COUNT(gone)) return; }
}
}

// ---------------------------------------------------------------- sync: one thing after another, then Wi-Fi off
namespace sync {
u32 last; bool failed; static int step = -1, good, bad; static bool hand; static u32 asked; static Str<40> what; static const char *const STAMP = "/x3os/sync.txt", *const PAGE = "/x3os/news/page.html"; static u32 queue[news::MAX]; static int nQueue; static Str<40> who; static int why; static bool one, begun, asking, noRoom; // one: a single article that was asked for. begun: the stories have a file open. asking: the sources are through, now whole articles
bool busy() { return step >= 0; } const char* state() { return what; }
static void ask() {
  asked = hal_ms(); if (step == 0) {
    const City& c = CITIES[S.city < CITY_N ? S.city : 0]; static Str<640> u; u.set("https://api.open-meteo.com/v1/forecast?latitude="); auto deg = [&](int v) { if (v < 0) u.ch('-'); v = iabs(v); u.num(v / 100).ch('.').num(v % 100, 2); }; deg(c.lat); u.add("&longitude="); deg(c.lon);
    u.add("&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,wind_speed_10m&hourly=temperature_2m,precipitation_probability,weather_code,apparent_temperature,precipitation,wind_speed_10m,wind_gusts_10m,wind_direction_10m,relative_humidity_2m&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,precipitation_probability_max&timezone=auto&forecast_days=7&forecast_hours=168"); what.set("Weather"); hal_fetch(u, "/x3os/weather.new"); return;
  }
  if (step <= news::nFeeds) { what.set(news::feeds[step - 1].name); hal_fetch(news::feeds[step - 1].url, "/x3os/news/feed.xml"); return; }
  if (step > news::nFeeds && !one && !asking) { asking = true; step = news::nFeeds + 1; /* the list of sources may have become shorter meanwhile */ nQueue = 0; if (begun) { begun = false; news::end(); noRoom = news::full(); news::tidy(); static const u8 MANY[3] = {0, 10, news::MAX}; const int pc = hal_battery(); if (S.whole && !(pc >= 0 && pc < 15 && hal_charging() <= 0)) nQueue = news::wanted(queue, MANY[S.whole]); } }
  for (; step - news::nFeeds - 1 < nQueue; step++) { static Story s; bool kept; if (!news::story(queue[step - news::nFeeds - 1], s, kept)) continue; const Str<240> link = news::linkOf(s, kept); if (!startsi(link, "http")) continue; what.set("Articles"); hal_fetch(link, PAGE); return; }
  what.clear(); step = -1; if (!(update::due() && update::look(false))) hal_net_set(0); /* Wi-Fi is on anyway */ if (one) { one = false; if (!good) ui::toast(bad ? "The article could not be fetched" : "Its page shows no more than this"); return; } failed = good == 0 || noRoom;
  if (good) { last = hal_utc(); char b[12]; int k = 0; u32 v = last; Str<16> t; do b[k++] = (char)('0' + v % 10), v /= 10; while (v); while (k) t.ch(b[--k]); writeAll(STAMP, t.s, t.n); }
  if (!good) news::forgive(); // nothing at all came in: that is the network's fault, not a source's
  if (hand) { Str<96> t; if (noRoom) t.set("The card can’t be written"); else if (!bad) t.set("Everything is up to date"); else if (!good) t.set("Nothing could be fetched"); else if (bad == 1) t.set(who), t.add(why == news::EMPTY_ ? " sent no stories" : " did not answer"); else t.num(bad).add(" sources did not answer"); ui::toast(t); }
}
void loadStamp() { Lines in(STAMP); char l[16]; last = 0; if (in.ok() && in.next(l, sizeof l)) for (const char* p = l; isDigit(*p); p++) last = last * 10 + (u32)(*p - '0'); }
static bool ready() { if (!hal_card()) { if (hand) ui::toast(hal_card_odd() ? "This card can’t be read" : "There is no card in the X3"); return false; } if (!S.wifi) { if (hand) ui::toast("Wi-Fi is switched off"); return false; } return true; }
void article(u32 h) { hand = true; if (busy() || update::net()) { ui::toast(busy() ? "The news is still on its way" : "An update is on its way"); return; } if (!ready()) return; news::loadFeeds(); one = true; queue[0] = h; nQueue = 1; good = bad = 0; hal_mkdir(BASE); hal_mkdir(news::DIR); hal_net_set(1); step = news::nFeeds + 1; ask(); if (busy()) ui::toast("Fetching the whole article"); }
void start(bool byHand) {
  if (busy()) return; if (update::net()) { if (byHand) ui::toast("An update is on its way"); return; } hand = byHand; one = false; if (!ready()) return;
  news::loadFeeds(); asking = noRoom = false; begun = news::nFeeds > 0; if (begun) news::begin(); hal_mkdir(BASE); hal_net_set(1); good = bad = 0; step = 0; ask();
}
static bool takeWeather() { // the new one is read first; only a good one takes the old one's place
  const char *N = "/x3os/weather.new", *J = "/x3os/weather.json", *O = "/x3os/weather.old"; bool had = exists(J); if (had) { hal_remove(O); if (hal_rename(J, O) < 0) return false; }
  if (hal_rename(N, J) >= 0 && weather::load()) { if (had) hal_remove(O); return true; } hal_remove(J); if (had) hal_rename(O, J); return false;
}
void event(int got) { if (!busy()) return; if (step > news::nFeeds) { const bool in = got > 0 && news::takeWhole(queue[step - news::nFeeds - 1], PAGE); if (one) good += in, bad += got <= 0; hal_remove(PAGE); step++; ask(); return; } bool ok; if (step == 0) ok = got > 0 && takeWeather(); else { const news::Feed& f = news::feeds[step - 1]; ok = got > 0 && news::take("/x3os/news/feed.xml", f) > 0; hal_remove("/x3os/news/feed.xml"); if (!news::full()) news::note(f, ok ? news::SPOKE : got > 0 ? news::EMPTY_ : news::SILENT); } if (ok) good++; else bad++, why = step && got > 0 ? news::EMPTY_ : news::SILENT, who.set(step ? news::feeds[step - 1].name.s : "The weather"); step++; ask(); }
void tick() { if (busy() && hal_ms() - asked > 25000) event(-1); } // a network that never answers must not keep it waiting for ever
}
static const char* const QUOTES[] = {"Be kind. Work hard. Rest well.", "Small steps every day.", "Done is better than perfect. Then make it perfect.", "Look up from the screen now and then.", "What you do every day matters most.", "Slow is smooth, smooth is fast.", "A calm mind sees further.", "Begin. The rest is easier.", "One thing at a time.", "Make it simple, then make it better.", "The best time was yesterday. The next best is now.", "Leave things better than you found them.", "Good things take the time they take.", "Ask the question.", "Go for a walk.", "Drink some water."};
const char* quoteOf(int d) { return QUOTES[((d % COUNT(QUOTES)) + COUNT(QUOTES)) % COUNT(QUOTES)]; }
// The moon: how far it is ahead of the sun, in thousandths of a degree: 0 new, 90000 first quarter, 180000 full. The mean way and its six largest swings (Meeus, chapter 48): good to half a degree, an hour
int moonAt(u32 utc) {
  const i64 s = (i64)utc - 946728000; auto way = [&](i64 at0, i64 perDay) { i64 v = (at0 + s * perDay / 86400) % 360000000; return (int)((v < 0 ? v + 360000000 : v) / 1000); }; // millionths of a degree since noon, 1 January 2000
  const int d = way(297850192, 12190749), sun = way(357529109, 985600), m = way(134963396, 13064993); auto sw = [](int a, int k) { return gfx::sine((a + 500) / 1000) * k / 1000; }; int e = d + sw(m, 6289) - sw(sun, 2100) + sw(2 * d - m + 360000, 1274) + sw(2 * d, 658) + sw(2 * m, 214) + sw(d, 110); return (e + 360000) % 360000;
}
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_moon"))) int t_moon(u32 utc) { return moonAt(utc); }
#endif
Str<96> lunar(int day, bool brief) { // a quarter has its name on the one day it falls on, where you are
  const u32 at = (u32)((i64)day * 86400 - offsetOf(S.city, (u32)day * 86400u) * 60); const int a = moonAt(at) / 90000, b = moonAt(at + 86400) / 90000; static const char* const P[] = {"New moon", "Waxing crescent", "First quarter", "Waxing moon", "Full moon", "Waning moon", "Last quarter", "Waning crescent"}; if (a == b && brief) return Str<96>(a < 2 ? "Waxing" : "Waning"); return Str<96>(P[a != b ? b * 2 : a * 2 + 1]);
}
