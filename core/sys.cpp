#include "sys.h"
const char* const DAY[7] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
const char* const MONTH[12] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
int daysOf(int y, int m, int d) { y = clamp(y, 0, 9999); m = clamp(m, 1, 12); d = clamp(d, -9999, 9999); y -= m <= 2; int era = (y >= 0 ? y : y - 399) / 400, yo = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return era * 146097 + yo * 365 + yo / 4 - yo / 100 + doy - 719468; }
Date dateOf(int z) { z += 719468; int era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097, yo = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yo + yo / 4 - yo / 100), mp = (5 * doy + 2) / 153, m = mp + (mp < 10 ? 3 : -9); return {yo + era * 400 + (m <= 2), m, doy - (153 * mp + 2) / 5 + 1}; }
int daysIn(int y, int m) { return m == 2 ? 28 + ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) : 30 + ((m + (m > 7)) & 1); }

const City CITIES[] = {
  {"Lisbon", 3872, -914, 0, 1}, {"Porto", 4115, -861, 0, 1}, {"Funchal", 3265, -1691, 0, 1}, {"Ponta Delgada", 3774, -2567, -60, 1}, {"London", 5151, -13, 0, 1}, {"Dublin", 5335, -626, 0, 1},
  {"Madrid", 4042, -370, 60, 1}, {"Barcelona", 4139, 217, 60, 1}, {"Paris", 4885, 235, 60, 1}, {"Brussels", 5085, 435, 60, 1}, {"Amsterdam", 5237, 490, 60, 1}, {"Berlin", 5252, 1340, 60, 1}, {"Munich", 4814, 1158, 60, 1},
  {"Zurich", 4738, 854, 60, 1}, {"Vienna", 4821, 1637, 60, 1}, {"Rome", 4190, 1250, 60, 1}, {"Milan", 4546, 919, 60, 1}, {"Prague", 5008, 1444, 60, 1}, {"Warsaw", 5223, 2101, 60, 1}, {"Copenhagen", 5568, 1257, 60, 1},
  {"Oslo", 5991, 1075, 60, 1}, {"Stockholm", 5933, 1807, 60, 1}, {"Helsinki", 6017, 2494, 120, 1}, {"Athens", 3798, 2373, 120, 1}, {"Bucharest", 4443, 2610, 120, 1}, {"Istanbul", 4101, 2898, 180, 0}, {"Reykjavik", 6415, -2194, 0, 0},
  {"Lagos", 645, 339, 60, 0}, {"Luanda", -884, 1323, 60, 0}, {"Johannesburg", -2620, 2804, 120, 0}, {"Maputo", -2597, 3258, 120, 0}, {"Nairobi", -129, 3682, 180, 0}, {"Dubai", 2507, 5530, 240, 0}, {"Delhi", 2861, 7721, 330, 0},
  {"Bangkok", 1375, 10050, 420, 0}, {"Singapore", 135, 10382, 480, 0}, {"Hong Kong", 2232, 11417, 480, 0}, {"Shanghai", 3123, 12147, 480, 0}, {"Tokyo", 3569, 13969, 540, 0}, {"Seoul", 3757, 12698, 540, 0},
  {"Sydney", -3387, 15121, 600, 3}, {"Auckland", -3685, 17476, 720, 4}, {"Honolulu", 2131, -15786, -600, 0}, {"Los Angeles", 3405, -11824, -480, 2}, {"Denver", 3974, -10498, -420, 2}, {"Chicago", 4188, -8763, -360, 2},
  {"Mexico City", 1943, -9913, -360, 0}, {"New York", 4071, -7401, -300, 2}, {"Toronto", 4365, -7938, -300, 2}, {"Bogotá", 471, -7407, -300, 0}, {"São Paulo", -2355, -4663, -180, 0}, {"Rio de Janeiro", -2291, -4317, -180, 0}, {"Buenos Aires", -3460, -5838, -180, 0},
};
const int CITY_N = COUNT(CITIES);
static int sunday(int y, int m, int nth) { if (nth < 0) { int d = daysOf(y, m, daysIn(y, m)); return d - (weekday(d) + 1) % 7; } int d = daysOf(y, m, 1); return d + (6 - weekday(d)) + 7 * (nth - 1); }
int offsetOf(int c, u32 utc) {
  const City& k = CITIES[c < CITY_N ? c : 0]; if (!k.rule) return k.offset;
  int y = dateOf((int)(utc / 86400)).y; auto at = [&](int m, int nth, int minute) { return (u32)((i64)sunday(y, m, nth) * 86400 + minute * 60); }; bool on;
  if (k.rule == 1) on = utc >= at(3, -1, 60) && utc < at(10, -1, 60);
  else if (k.rule == 2) on = utc >= at(3, 2, 120 - k.offset) && utc < at(11, 1, 60 - k.offset);
  else if (k.rule == 3) on = utc >= at(10, 1, 120 - k.offset) || utc < at(4, 1, 120 - k.offset);
  else on = utc >= at(9, -1, 120 - k.offset) || utc < at(4, 1, 120 - k.offset);
  return k.offset + (on ? 60 : 0);
}
Clock clockAt(int city, u32 utc) { Clock c; c.utc = utc; c.local = (u32)((i64)utc + offsetOf(city, utc) * 60); c.day = (int)(c.local / 86400); c.sod = (int)(c.local % 86400); c.h = c.sod / 3600; c.m = c.sod / 60 % 60; return c; }
Clock now() { return clockAt(S.city, hal_utc()); }
u32 utcOf(int day, int minute) { u32 l = (u32)day * 86400u + (u32)minute * 60u; u32 u = l - (u32)(offsetOf(S.city, l) * 60); return l - (u32)(offsetOf(S.city, u) * 60); }

S48 fmtTime(int h, int m, bool half) { S48 o; if (!S.h12) return o.num(h, 2).ch(':').num(m, 2), o; o.num((h + 11) % 12 + 1).ch(':').num(m, 2); if (half) o.add(h < 12 ? " AM" : " PM"); return o; }
S48 fmtMin(int t) { return fmtTime(t / 60 % 24, t % 60); }
S48 fmtRange(int a, int b) { // AM or PM once, when it is the same for both
  S48 o = fmtTime(a / 60 % 24, a % 60, b >= 1440 || a / 720 != b / 720); if (b <= a) return fmtMin(a); o.add(" – "); if (b >= 1440) o.add("midnight"); else o.add(fmtMin(b)); return o;
}
S48 fmtDate(int d, bool year) { Date t = dateOf(d); S48 o; o.add(DAY[weekday(d)]).add(", ").num(t.d).ch(' ').add(MONTH[t.m - 1]); if (year) o.ch(' ').num(t.y); return o; }
S48 fmtShort(int d) { Date t = dateOf(d); S48 o; o.add(DAY[weekday(d)], 3).ch(' ').num(t.d).ch(' ').add(MONTH[t.m - 1], 3); return o; }
S48 fmtRel(int d) { int k = d - now().day; if (k == 0) return S48("Today"); if (k == 1) return S48("Tomorrow"); if (k == -1) return S48("Yesterday"); if (k > 1 && k < 7) return S48(DAY[weekday(d)]); S48 o = fmtShort(d); if (dateOf(d).y != dateOf(now().day).y) o.ch(' ').num(dateOf(d).y); return o; }
S48 fmtSpan(int m) { S48 o; if (m < 60) return o.num(m).add(" min"), o; if (m < 1440) { o.num(m / 60).add(" h"); if (m % 60) o.ch(' ').num(m % 60).add(" min"); return o; } o.num(m / 1440).add(m / 1440 == 1 ? " day" : " days"); return o; }
S48 fmtAgo(u32 t) { u32 n = hal_utc(); if (!t || t > n + 60) return S48("just now"); u32 m = n > t ? (n - t) / 60 : 0; if (m < 1) return S48("just now"); if (m < 2880) { S48 o = m < 60 ? fmtSpan((int)m) : fmtSpan((int)(m / 60 * 60)); o.add(" ago"); return o; } return fmtShort(clockAt(S.city, t).day); }
S48 fmtSize(u32 b) { S48 o; if (b < 1000) return o.num((int)b).add(b == 1 ? " byte" : " bytes"), o; const char* u[] = {" KB", " MB", " GB"}; int k = 0; u32 t = b / 100; while (t >= 10000 && k < 2) t /= 1000, k++; if (t < 100) o.num((int)t / 10).ch('.').num((int)t % 10); else o.num((int)(t + 5) / 10); return o.add(u[k]), o; }
S48 fmtTemp(int t) { if (S.fahr) t = t * 9 / 5 + 320; int v = (t + (t >= 0 ? 5 : -5)) / 10; S48 o; o.num(v).add("°"); return o; }

// ---- settings: words in a file a person can read and change
Settings S;
const char* const APP_KEY[APP_N] = {"news", "today", "weather", "calendar", "todo", "notes", "files", "clock", "habits", "focus", "calculator", "settings", "wallet", "level", "games", "companion"};
static int appBy(const char* w) { if (eqi(w, "2048") || eqi(w, "mines")) w = "games"; for (int i = 0; i < APP_N; i++) if (eqi(w, APP_KEY[i])) return i; return -1; } // those two were apps of their own once
const char* const WID_KEY[WID_N] = {"weather", "next", "news", "today", "todo", "clock", "world", "month", "note", "habits", "focus", "sun", "battery", "thought", "date", "words", "moon", "companion", "picture"}; const char* const SIZE_KEY[SZ_N] = {"small", "wide", "square", "large"};
static void readHome(const char* v) { // names with spaces between, a widget as "weather.small"; an app that isn't named comes after the others, so none is ever lost
  S.homeN = 0; u32 used = 0; auto put = [&](int i) { if (S.homeN < HOME_MAX && !(used >> i & 1)) used |= 1u << i, S.home[S.homeN++] = (u8)i; }; const int room = HOME_MAX - APP_N; int wids = 0;
  while (*v) { Str<24> w; while (*v == ' ') v++; while (*v && *v != ' ') w.ch(*v++); int dot = find(w, '.'); if (dot < 0) { if (const int i = appBy(w); i >= 0) put(i); continue; } w.s[dot] = 0; for (int i = 0; i < WID_N; i++) if (eqi(w, WID_KEY[i])) for (int z = 0; z < SZ_N; z++) if (eqi(w.s + dot + 1, SIZE_KEY[z]) && widFits(i, z) && wids < room) wids++, S.home[S.homeN++] = (u8)widget(i, z); }
  for (int i = 0; i < APP_N; i++) put(i);
}
static void readOwn(const char* v) { // the same names; ":bare" is one without a frame
  S.ownN = 0; while (*v) { Str<30> w; while (*v == ' ') v++; while (*v && *v != ' ') w.ch(*v++); int dot = find(w, '.'), bare = find(w, ':'); if (dot < 0 || (bare >= 0 && (bare < dot || !eqi(w.s + bare, ":bare")))) continue; w.s[dot] = 0; if (bare >= 0) w.s[bare] = 0; for (int i = 0; i < WID_N; i++) if (eqi(w, WID_KEY[i])) for (int z = 0; z < SZ_N; z++) if (eqi(w.s + dot + 1, SIZE_KEY[z]) && widFits(i, z) && S.ownN < OWN_MAX) S.own[S.ownN++] = (u8)(widget(i, z) & (bare >= 0 ? 127 : 255)); }
}
void ownDefault() { readOwn("clock.large:bare weather.wide today.square todo.square news.wide"); S.ownPic = 0; }
void homeDefault() { readHome("weather.small next.small"); }
bool homeIsDefault() { static const u8 D[2] = {(u8)widget(0, SZ_S), (u8)widget(1, SZ_S)}; if (S.homeN != APP_N + 2 || memcmp(S.home, D, 2)) return false; for (int i = 0; i < APP_N; i++) if (S.home[i + 2] != i) return false; for (u8 l : S.look) if (l) return false; return true; }
int homeApp(int k) { for (int i = 0; i < S.homeN; i++) if (!isWid(S.home[i]) && k-- == 0) return S.home[i]; return 0; }
// ---- categories, as in KindleOS: an app is in one of them or only in All. A category of one's own is a name and what lies in it
static const char* const CATS[] = {"Essentials", "Productivity", "Reading", "Tools", "Fun", "System"}; static const u8 APP_CAT[APP_N] = {2, 1, 0, 0, 0, 0, 3, 0, 1, 1, 3, 5, 1, 3, 4, 4};
static int catBy(const char* n) { for (int i = 0; i < S.catN; i++) if (eqi(S.cats[i], n)) return i; return -1; }
int catUsual(int a) { int c = catBy(CATS[APP_CAT[a]]); return c < 0 ? CAT_NONE : c; }
void catDefault() { S.catN = COUNT(CATS); for (int i = 0; i < S.catN; i++) S.cats[i].set(CATS[i]); for (int a = 0; a < APP_N; a++) S.catOf[a] = APP_CAT[a]; S.cat = 0; }
bool catIsDefault() { if (S.catN != COUNT(CATS)) return false; for (int i = 0; i < S.catN; i++) if (!eq(S.cats[i], CATS[i])) return false; return !memcmp(S.catOf, APP_CAT, APP_N); }
int catSize(int c) { int n = 0; for (u8 k : S.catOf) n += k == c; return n; }
const char* catWrong(const char* n, int but) { if (!*n) return "It needs a name"; if (eqi(n, "All")) return "All is the one with every app"; int c = catBy(n); return c >= 0 && c != but ? "There is one called that" : nullptr; }
int catNew(const char* n) { if (S.catN >= CAT_MAX) return -1; S.cats[S.catN].set(n); return S.catN++; }
void catPut(int a, int c) { S.catOf[a] = (u8)c; if (S.cat && !catSize(S.cat - 1)) S.cat = 0; } // Home never shows an empty one
void catDrop(int c) { for (int i = c; i < S.catN - 1; i++) S.cats[i] = S.cats[i + 1]; S.catN--; S.cats[S.catN].clear(); bool lost[APP_N]; for (int a = 0; a < APP_N; a++) { lost[a] = S.catOf[a] == c; if (S.catOf[a] != CAT_NONE && S.catOf[a] > c) S.catOf[a]--; } for (int a = 0; a < APP_N; a++) if (lost[a]) S.catOf[a] = (u8)catUsual(a); if (S.cat == c + 1) S.cat = 0; else if (S.cat > c + 1) S.cat--; if (S.cat && !catSize(S.cat - 1)) S.cat = 0; }
void catMove(int f, int t) { const int d = f < t ? 1 : -1; auto swap = [&](int a, int b) { Str<24> n = S.cats[a]; S.cats[a] = S.cats[b]; S.cats[b] = n; for (u8& k : S.catOf) k = k == a ? (u8)b : k == b ? (u8)a : k; if (S.cat == a + 1) S.cat = (u8)(b + 1); else if (S.cat == b + 1) S.cat = (u8)(a + 1); }; for (; f != t; f += d) swap(f, f + d); }
static void readCat(const char* v, bool first) { // category=Games: games companion. The first such line takes the place of the built-in ones; one without a name holds what is only in All
  if (first) { S.catN = 0; memset(S.catOf, CAT_NONE - 1, APP_N); } Str<24> n; while (*v && *v != ':') n.ch(*v++); if (*v) v++; n.trimHalf(); n.trim(); int c = CAT_NONE; if (n.n) { c = catBy(n); if (c < 0 && !eqi(n, "All")) c = catNew(n); if (c < 0) return; }
  while (*v) { Str<24> w; while (*v == ' ') v++; while (*v && *v != ' ') w.ch(*v++); if (const int i = appBy(w); i >= 0 && S.catOf[i] == CAT_NONE - 1) S.catOf[i] = (u8)c; }
}
struct Field { const char* name; u8* v; u8 max; };
static const Field FIELDS[] = {{"dark", &S.dark, 1}, {"big_text", &S.big, 1}, {"lock_face", &S.face, 8}, {"city", &S.city, 255}, {"clock_12h", &S.h12, 1}, {"fahrenheit", &S.fahr, 1}, {"week_from_sunday", &S.sunday, 1}, {"auto_lock", &S.autoLock, 4},
  {"sync_every", &S.syncEvery, 3}, {"whole_articles", &S.whole, 2}, {"lock_keys", &S.lockKeys, 1}, {"lock_news", &S.lockNews, 1}, {"lock_tasks", &S.lockTasks, 1}, {"lock_quote", &S.lockQuote, 1}, {"clean_after", &S.clean, 2}, {"remind", &S.remind, 3}, {"wifi", &S.wifi, 1}, {"seen_welcome", &S.seen, 1},
  {"read_size", &S.readSize, 3}, {"settings_look", &S.setLook, 2}, {"battery_percent", &S.percent, 1}, {"system_files", &S.sysFiles, 1}, {"rotate", &S.rotate, 1}, {"bluetooth", &S.ble, 1}, {"keyboard_layout", &S.layout, 6}, {"quiet", &S.quiet, 1}, {"battery_warn", &S.warn, 3}, {"battery_saver", &S.saver, 2}, {"battery_unplug", &S.unplug, 3}, {"start_at_once", &S.atOnce, 1}, {"last_picture", &S.last, 6}, {"look_for_updates", &S.updates, 1}, {"icon_weather", &S.look[0], 1}, {"icon_calendar", &S.look[1], 1}, {"icon_clock", &S.look[2], 1}, {"icon_today", &S.look[3], 1}, {"icon_todo", &S.look[4], 1}, {"icon_habits", &S.look[5], 1}, {"category_shown", &S.cat, CAT_MAX}, {"own_picture", &S.ownPic, 1}, {"world_1", &S.world[0], 255}, {"world_2", &S.world[1], 255}, {"world_3", &S.world[2], 255}, {"world_4", &S.world[3], 255}};
extern const char VERSION[]; const char VERSION[] = OS_VERSION;
static const char* const SETFILE = "/x3os/settings.txt";
static int cityBy(const char* n) { if (eqi(n, "Sao Paulo")) n = "São Paulo"; if (eqi(n, "Bogota")) n = "Bogotá"; /* so they were written up to 0.1.0 */ for (int i = 0; i < CITY_N; i++) if (eqi(CITIES[i].name, n)) return i; return -1; }
static bool isCity(const Field& f) { return f.max == 255; }
static bool unread_; // the file is there and did not give all it holds: then it must not be written over with half of it
void loadSettings() {
  blank(S); S.autoLock = 2; S.syncEvery = 2; S.lockKeys = S.lockNews = S.lockTasks = S.lockQuote = 1; S.clean = 1; S.remind = 2; S.wifi = 1; S.readSize = 1; S.rotate = S.percent = 1; S.warn = 3; S.last = 2; S.updates = 1;
  S.world[0] = (u8)hi(0, cityBy("New York")); S.world[1] = (u8)hi(0, cityBy("London")); S.world[2] = (u8)hi(0, cityBy("Tokyo")); S.world[3] = (u8)hi(0, cityBy("Sydney"));
  homeDefault(); ownDefault(); catDefault(); Lines in(SETFILE); Lent<char[700]> lent_; auto& l = lent_.t; bool cats = false; // what stands on Home is one line: up to 40 names
  while (in.ok() && in.next(l, sizeof l)) {
    int e = find(l, '='); if (e < 1) continue; l[e] = 0; const char* v = l + e + 1;
    if (eq(l, "name")) { S.name.set(v); continue; } if (eq(l, "last_words")) { S.words.set(v); continue; } if (eq(l, "if_found")) { S.found.set(v); continue; } if (eq(l, "home")) { readHome(v); continue; } if (eq(l, "own_face")) { readOwn(v); continue; } if (eq(l, "category")) { readCat(v, !cats); cats = true; continue; }
    if (eq(l, "unlock_keys")) { S.codeN = 0; for (; *v && S.codeN < 8; v++) if (*v >= '0' && *v <= '5') S.code[S.codeN++] = (u8)(*v - '0'); continue; }
    for (const Field& f : FIELDS) if (eq(l, f.name)) { if (isCity(f)) { int c = cityBy(v); if (c >= 0) *f.v = (u8)c; } else if (isDigit(*v)) *f.v = (u8)clamp(toInt(v), 0, (int)f.max); }
  }
  for (int a = 0; a < APP_N; a++) if (S.catOf[a] == CAT_NONE - 1) S.catOf[a] = (u8)catUsual(a); if (S.cat > S.catN || (S.cat && !catSize(S.cat - 1))) S.cat = 0; // an app that no line names goes where it belongs
  unread_ = in.bad || (!in.ok() && (!hal_card() || exists(SETFILE)));
}
void saveSettings() {
  if (unread_) return; Lent<Str<3800>> lent_; auto& o = lent_.t; // the longest it can get: 40 lines of at most 32, the name, 270 for the words when it is off, the keys, 700 for what stands on Home, 500 for the lock's own face and 600 for the categories
  for (const Field& f : FIELDS) { o.add(f.name).ch('='); if (isCity(f)) o.add(CITIES[*f.v < CITY_N ? *f.v : 0].name); else o.num(*f.v); o.ch('\n'); }
  o.add("name=").add(S.name).add("\nlast_words=").add(S.words).add("\nif_found=").add(S.found).ch('\n').add("unlock_keys="); for (int i = 0; i < S.codeN; i++) o.num(S.code[i]); o.add("\nhome="); for (int i = 0; i < S.homeN; i++) { int h = S.home[i]; if (i) o.ch(' '); if (isWid(h)) o.add(WID_KEY[widOf(h)]).ch('.').add(SIZE_KEY[sizeOf_(h)]); else o.add(APP_KEY[h]); } o.ch('\n'); o.add("own_face="); for (int i = 0; i < S.ownN; i++) { int h = S.own[i]; if (i) o.ch(' '); o.add(WID_KEY[widOf(h)]).ch('.').add(SIZE_KEY[sizeOf_(h)]); if (!isWid(h)) o.add(":bare"); } o.ch('\n'); if (!catIsDefault()) for (int c = 0; c <= S.catN; c++) { const int k = c < S.catN ? c : CAT_NONE; if (k == CAT_NONE && !catSize(k)) break; o.add("category="); if (c < S.catN) o.add(S.cats[c]); o.ch(':'); for (int a = 0; a < APP_N; a++) if (S.catOf[a] == k) o.ch(' ').add(APP_KEY[a]); o.ch('\n'); }
  hal_mkdir(BASE); writeAll(SETFILE, o.s, o.n);
}

// ---- files
void heal(const char* p) { if (hal_stat(p) >= 0 || !hal_card()) return; Path o(p); o.add(".old"); if (hal_stat(o) == 0) hal_rename(o, p); }
Lines::Lines(const char* p) : h(-1), n(0), at(0), cut(false), bad(false) { heal(p); h = hal_open(p, 0); }
Lines::~Lines() { if (h >= 0) hal_close(h); }
bool Lines::next(char* out, int max) {
  int k = 0; bool any = false; cut = false;
  for (;;) {
    if (at >= n) { n = hal_read(h, b, sizeof b); at = 0; if (n <= 0) { bad = n < 0; n = 0; break; } }
    char c = b[at++]; any = true; if (c == '\n') break; if (c == '\r') continue; if (k < max - 1) out[k++] = c; else cut = true;
  }
  if (cut) while (k && ((u8)out[k - 1] & 0xc0) == 0x80) k--; // not half a letter
  if (cut && k && (u8)out[k - 1] >= 0xc0) k--; out[k] = 0; return any;
}
bool exists(const char* p) { return hal_stat(p) >= 0; }
char lineIn[1600]; Str<1600> lineOut; alignas(8) u8 scrap[SCRAP], bigRoom[BIGROOM]; bool lent;
static Path beside(const char* p) { Path t(p); t.add(".new"); return t; }
bool swapIn(const char* tmp, const char* path) { // the old one goes only when the new one is whole
  Path old(path); old.add(".old"); bool had = exists(path); if (had) { hal_remove(old); if (hal_rename(path, old) < 0) return false; }
  if (hal_rename(tmp, path) < 0) { if (had) hal_rename(old, path); return false; } if (had) hal_remove(old); return true;
}
bool writeAll(const char* path, const void* d, int n) { Path t = beside(path); int h = hal_open(t, 1); if (h < 0) return false; bool ok = hal_write(h, d, n) == n; ok = hal_close(h) >= 0 && ok; if (!ok) { hal_remove(t); return false; } return swapIn(t, path); }
bool appendLine(const char* path, const char* line) {
  heal(path);  int h = hal_open(path, 0); bool nl = false; if (h >= 0) { u32 z = hal_size(h); if (z) { char c; hal_seek(h, z - 1); nl = hal_read(h, &c, 1) == 1 && c != '\n'; } hal_close(h); }
  h = hal_open(path, 2); if (h < 0) return false; int n = len(line); bool ok = (!nl || hal_write(h, "\n", 1) == 1) && hal_write(h, line, n) == n && hal_write(h, "\n", 1) == 1; return hal_close(h) >= 0 && ok;
}
bool dropLines(const char* path, bool (*gone)(const char*)) {
  heal(path); int in = hal_open(path, 0); if (in < 0) return false; Path t = beside(path); int out = hal_open(t, 1); if (out < 0) { hal_close(in); return false; }
  char b[512], st[12]; int n, k = 0; bool ok = true, drop = false, known = false; // the first letters wait until it is clear what the line is
  auto rule = [&] { st[k] = 0; drop = gone(st); known = true; if (!drop) ok = ok && hal_write(out, st, k) == k; };
  while (ok && (n = hal_read(in, b, sizeof b)) != 0) {
    if (n < 0) { ok = false; break; } int from = 0;
    for (int i = 0; i < n; i++) {
      if (!known) { st[k++] = b[i]; if (k == COUNT(st) - 1 || b[i] == '\n') { rule(); from = i + 1; } }
      if (b[i] == '\n') { if (known && !drop && i + 1 > from) ok = ok && hal_write(out, b + from, i + 1 - from) == i + 1 - from; from = i + 1; k = 0; known = false; }
    }
    if (known && !drop && from < n) ok = ok && hal_write(out, b + from, n - from) == n - from;
  }
  if (ok && !known && k) rule(); hal_close(in); ok = hal_close(out) >= 0 && ok; if (!ok) { hal_remove(t); return false; } return swapIn(t, path);
}
bool replaceLine(const char* path, int no, const char* line) {
  heal(path);  int in = hal_open(path, 0); if (in < 0) return false; Path t = beside(path); int out = hal_open(t, 1); if (out < 0) { hal_close(in); return false; }
  char b[512]; int n, at = 0; bool ok = true, put = false;
  while (ok && (n = hal_read(in, b, sizeof b)) != 0) {
    if (n < 0) { ok = false; break; } int from = 0;
    for (int i = 0; i < n; i++) {
      if (at == no && !put) { put = true; if (line) { int k = len(line); ok = ok && hal_write(out, line, k) == k && hal_write(out, "\n", 1) == 1; } }
      if (b[i] == '\n') { if (at != no) ok = ok && hal_write(out, b + from, i + 1 - from) == i + 1 - from; from = i + 1; at++; }
    }
    if (from < n && at != no) ok = ok && hal_write(out, b + from, n - from) == n - from;
  }
  hal_close(in); ok = hal_close(out) >= 0 && ok; if (!ok || !put) { hal_remove(t); return false; } return swapIn(t, path);
}
bool copyFile(const char* from, const char* to) {
  int in = hal_open(from, 0); if (in < 0) return false; int out = hal_open(to, 1); if (out < 0) { hal_close(in); return false; } char b[512]; int n; bool ok = true;
  while (ok && (n = hal_read(in, b, sizeof b)) != 0) ok = n > 0 && hal_write(out, b, n) == n; hal_close(in); ok = hal_close(out) >= 0 && ok; if (!ok) hal_remove(to); return ok;
}
Path fileName(const char* t) { Path o; for (; *t; t++) { char c = *t; if ((u8)c < 32) continue; if (find("\\/:*?\"<>|", c) >= 0) c = '-'; o.ch(c); } o.trimHalf(); o.trim(); while (o.n && o.s[o.n - 1] == '.') o.s[--o.n] = 0; if (!o.n) o.set("Untitled"); return o; }
