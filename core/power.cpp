// The battery: what the gauge says, kept over time. A line every ten minutes in a table on the card, what went out since it was last charged and who took it,
// how long it lasts, when to warn, and the measuring of what it holds. It looks once a minute, when the X3 is awake for the minute anyway.
#include "shell.h"
namespace power {
u8 day[30]; int n, firstDay; Life life; static const char *const DAYS = "/x3os/battery.txt", *const FILE = "/x3os/power.txt"; const char* const DIR = "/x3os/battery";
static u32 at, plugged, saidAt; static int was = -1, left = GA_NONE, warned = 101, sampled = -1, savedPc = -1; static bool full, unsaid, dirty; static int in; // at: when it last looked, and was: who used it then
static Sample ring[6]; static int held; // lines that wait for the card to be awake
static void push(int d, int v) { if (n == 30) memmove(day, day + 1, 29), firstDay++, n--; if (!n) firstDay = d; day[n++] = (u8)v; }
static void fillTo(int d) { while (n && firstDay + n < d) push(0, day[n - 1]); } // days nobody looked: as the one before
static int dayOf(const char* l) { return len(l) < 10 || !isDigit(*l) ? 0 : daysOf(toInt(l), toInt(l + 5), toInt(l + 8)); }
static void date(Str<900>& o, int d) { const Date t = dateOf(d); o.num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2); }

// ---- what is kept: a name, a sign, numbers with a space between them
static bool unread; // a file is there and did not give all it holds: then it is not written over
static void keep() {
  if (!hal_card() || unread) return; Lent<Str<900>> lent_; auto& o = lent_.t; o.add("since="); date(o, life.since); if (life.made) o.add("\nmade="), date(o, life.made); o.add("\nout=").num((int)life.out).add("\ntops=").num(life.tops).add("\ncharged=").num((int)(life.charged / 100000)).ch(' ').num((int)(life.charged % 100000));
  o.add("\ntook="); for (int v : life.took) o.num(v).ch(' '); o.add("\nseconds="); for (int v : life.secs) o.num(v).ch(' '); for (const auto& u : life.use) if (u.day) o.add("\nday="), date(o, u.day), o.ch(' ').num(u.out).ch(' ').num(u.minutes);
  o.add("\ntest=").num(life.test).ch(' ').num(life.testFrom).ch(' ').num(life.testOut).ch(' ').num(life.testPc).ch(' ').num(life.testDay); for (const auto& r : life.done) if (r.day) o.add("\nmeasured="), date(o, r.day), o.ch(' ').num(r.mah).ch(' ').num(r.whole); o.ch('\n'); hal_mkdir(BASE); if (writeAll(FILE, o.s, o.n)) dirty = false;
}
static void loadLife() {
  blank(life); int u = 0, r = 0; Lines f(FILE); if (!f.ok() && exists(FILE)) unread = true; char l[80]; while (f.ok() && f.next(l, sizeof l)) {
    const int e = find(l, '='); if (e < 1) continue; l[e] = 0; const char* v = l + e + 1; int x[5] = {}, k = 0, use; for (const char* p = v; k < 5 && (isDigit(*p) || *p == '-'); k++) { x[k] = toInt(p, &use); p += use; if (*p == ' ') p++; else if (*p) break; } const char* rest = len(v) > 10 ? v + 11 : ""; int a = toInt(rest, &use), b = rest[use] == ' ' ? toInt(rest + use + 1) : 0;
    if (eq(l, "since")) life.since = dayOf(v); else if (eq(l, "made")) life.made = dayOf(v); else if (eq(l, "out")) life.out = (u32)hi(0, x[0]); else if (eq(l, "tops")) life.tops = hi(0, x[0]); else if (eq(l, "charged")) life.charged = (u32)hi(0, x[0]) * 100000u + (u32)clamp(x[1], 0, 99999); else if (eq(l, "took")) for (int i = 0; i < BY_N; i++) life.took[i] = clamp(x[i], 0, 1000000); else if (eq(l, "seconds")) for (int i = 0; i < BY_N; i++) life.secs[i] = hi(0, x[i]);
    else if (eq(l, "day") && u < USES && dayOf(v)) life.use[u++] = {dayOf(v), clamp(a, 0, 30000), clamp(b, 0, 1500)}; else if (eq(l, "test")) life.test = (u8)clamp(x[0], 0, 2), life.testFrom = clamp(x[1], 0, 100), life.testOut = hi(0, x[2]), life.testPc = clamp(x[3], 0, 100), life.testDay = hi(0, x[4]); else if (eq(l, "measured") && r < COUNT(life.done) && dayOf(v)) life.done[r++] = {dayOf(v), clamp(a, 0, 30000), b == 1};
  } if (f.bad) unread = true;
}
void load() {
  n = 0; firstDay = 0; { Lines f(DAYS); unread = !f.ok() && exists(DAYS); char l[40]; while (f.ok() && f.next(l, sizeof l)) { const int d = dayOf(l); if (len(l) < 12 || !d || (n && d < firstDay + n)) continue; if (n && d - firstDay - n > 30) n = 0; fillTo(d); push(d, clamp(toInt(l + 11), 0, 100)); } if (f.bad) unread = true; } loadLife(); was = -1; left = GA_NONE; held = 0; sampled = -1; dirty = false;
  if (!life.since) life.since = n ? firstDay : now().day, dirty = true; if (life.test == T_RUNS && life.testPc <= 3 && hal_battery() > 3) finish(); // it went dark at the end of the test, as it had to
}
void note(int pc) { // one number a day
  const int d = now().day, last = firstDay + n - 1; if (pc < 0 || unread || (n && d == last) || dateOf(d).y < 2026) return; /* a clock that nobody has set says nothing */ if (n && d < last) { while (n && firstDay + n > d) n--; } /* the clock was ahead and is set right: those days are still to come */ else if (n && d - last > 30) n = 0; fillTo(d); push(d, pc);
  Lent<Str<900>> lent_; auto& o = lent_.t; for (int i = 0; i < n; i++) date(o, firstDay + i), o.ch(' ').num(day[i]).ch('\n'); hal_mkdir(BASE); writeAll(DAYS, o.s, o.n);
}

// ---- how long it lasts
int minutesLeft() { // at the pace of its last days; -1 while that is not known
  const int pc = hal_battery(), mah = hal_gauge(GA_LEFT); if (pc < 0) return -1; int used = 0, time = 0; for (const auto& u : life.use) if (u.day) used += u.out, time += u.minutes;
  if (mah >= 0 && time >= 720 && used >= 5) return (int)lo<i64>((i64)mah * time / used, 365 * 1440); int down = 0, k = 0; for (int i = n - 1; i > 0 && k < 14; i--, k++) { const int d = day[i - 1] - day[i]; if (d < 0) break; down += d; } return k < 2 || down < 1 ? -1 : lo(pc * k * 1440 / down, 365 * 1440); // from one number a day, since it was last charged
}
int daysLeft() { const int m = minutesLeft(); return m < 0 ? -1 : m / 1440; }
int minutesFull() { // until it is charged
  const int ma = hal_milliamps(), t = hal_gauge(GA_CHARGED), a = hal_gauge(GA_LEFT), b = hal_gauge(GA_FULL); if (ma <= 5 || hal_battery() >= 100) return -1; if (t > 0 && t < 1440) return t; return a >= 0 && b > a ? lo((b - a) * 66 / ma + 5, 1440) : -1; // the last part goes slower
}
S48 span(int m) { S48 o; if (m >= 2880) o.num((m + 720) / 1440).add(" days"); else if (m >= 120) o.num((m + 30) / 60).add(" hours"); else o.num(hi(1, m)).add(m <= 1 ? " minute" : " minutes"); return o; }
S48 say() { // the one sentence about it
  const int pc = hal_battery(); S48 o; if (pc < 0) return o.add("The gauge doesn’t answer"); if (hal_charging() > 0) { const int m = minutesFull(); if (m > 0) { const Clock c = clockAt(S.city, hal_utc() + (u32)m * 60); return o.add("Full at ").add(fmtTime(c.h, c.m)); } return o.add(pc >= 98 ? "Full, on the cable" : hal_milliamps() > 5 ? "Charging" : "On the cable"); }
  const int m = minutesLeft(); if (m < 0) return o.add("Still learning"); return o.add("About ").add(span(m)).add(" left");
}
bool empty() { /* as good as */ const int pc = hal_battery(), mv = hal_millivolts(); return pc >= 0 && pc <= 1 && mv > 0 && mv < 3350 && hal_charging() <= 0; }
bool saving() { const int pc = hal_battery(); return S.saver && hal_charging() <= 0 && (S.saver == 2 || (pc >= 0 && pc <= 20)); }

// ---- the table: a file for each month, the last three are kept
Path fileOf(int day) { const Date d = dateOf(day); Path p(DIR); p.ch('/').num(d.y, 4).ch('-').num(d.m, 2).add(".csv"); return p; }
static void flush() {
  if (!held || !hal_card()) return; hal_mkdir(BASE); hal_mkdir(DIR); static const char* const WHO[4] = {"lock", "use", "wifi", "cable"};
  for (int i = 0; i < held;) {
    const int d = (int)(ring[i].minute / 1440); const Path p = fileOf(d); const bool fresh = !exists(p); const int h = hal_open(p, 2); if (h < 0) return; if (fresh) { static const char HEAD[] = "time,percent,mV,mA,mAh,degrees,used by\n"; hal_write(h, HEAD, sizeof HEAD - 1); }
    for (; i < held && fileOf((int)(ring[i].minute / 1440)).n == p.n && eq(fileOf((int)(ring[i].minute / 1440)), p); i++) { const Sample& s = ring[i]; const Date t = dateOf((int)(s.minute / 1440)); const int m = (int)(s.minute % 1440); S96 l; l.num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2).ch(' ').num(m / 60, 2).ch(':').num(m % 60, 2).ch(',').num(s.pc).ch(',').num(s.mv).ch(',').num(s.ma).ch(','); if (s.mah >= 0) l.num(s.mah); l.ch(','); if (s.temp != -999) l.num(s.temp / 10).ch('.').num(iabs(s.temp) % 10); l.ch(',').add(WHO[s.who]).ch('\n'); hal_write(h, l.s, l.n); }
    hal_close(h); if (fresh) { Date t = dateOf(d); t.m -= 3; for (int k = 0; k < 12; k++, t.m--) { if (t.m < 1) t.m += 12, t.y--; hal_remove(fileOf(daysOf(t.y, t.m, 1))); } }
  } held = 0;
}
static void sample(int who, int pc) { if (held == COUNT(ring)) memmove(ring, ring + 1, sizeof ring - sizeof ring[0]), held--; const int t = hal_gauge(GA_TEMP), a = hal_gauge(GA_AVERAGE); ring[held++] = {now().local / 60, (u8)pc, (u8)who, (i16)clamp(a == GA_NONE ? hal_milliamps() : a, -30000, 30000), (i16)hi(0, hal_millivolts()), (i16)clamp(hal_gauge(GA_LEFT), -1, 30000), (i16)(t == GA_NONE ? -999 : t)}; }
int samples(const Sample** s) { *s = ring; return held; }

// ---- how much it holds: from full to empty, as it is used anyway, everything that goes out is added up
void finish() { // as far as it came. Below 20 percent of the way it says nothing
  const int went = life.testFrom - life.testPc, out = life.testOut; life.test = T_OFF; dirty = true; if (went < 20 || out < 10) { keep(); return; } const Life::Done r = {now().day, out * 100 / went, life.testPc <= 3}; for (int i = COUNT(life.done) - 1; i; i--) life.done[i] = life.done[i - 1]; life.done[0] = r; keep();
  S48 t; t.num(r.mah).add(" mAh"); S96 x(r.whole ? "That is what your battery holds." : "About what your battery holds, from a part of the way."); os::alert(IC_BATTERY, t, x, A_SETTINGS, 1);
}
void startTest() { life.test = T_WAITS; life.testOut = 0; life.testFrom = life.testPc = 0; life.testDay = now().day; keep(); }
void stopTest() { if (life.test == T_RUNS) finish(); else life.test = T_OFF, keep(); }
void setMade(int d) { life.made = d; keep(); }

// ---- once a minute, and when somebody else begins to use it
void tick() {
  const int pc = hal_battery(); if (pc < 0) { was = -1; return; } const u32 t = hal_utc(); const int who = hal_charging() > 0 ? BY_CABLE : sync::busy() || update::net() || remote::till ? BY_WIFI : os::locked() ? BY_LOCK : BY_USE; if (who == was && t / 60 == at / 60) return;
  { static u8 low; if (!empty()) low = 0; else if (++low > 1) { low = 0; if (life.test == T_RUNS) finish(); os::off(true); return; } } // two looks in a row: a page that says so, before it goes dark with an old one on the glass
  const int now_ = hal_gauge(GA_LEFT), today = now().day; const u32 gone = t - at; const bool sane = was >= 0 && t >= at && gone < 7200; // the clock was set, or it was switched off in between: that time belongs to nobody
  if (sane && was != BY_CABLE) {
    int d = left != GA_NONE && now_ != GA_NONE ? left - now_ : 0; if (d < 0 || d > 3 + (int)gone / 6) d = 0; /* the gauge thought again: more than 600 mA never flows */ life.took[was] += d; life.secs[was] += (int)gone; life.out += (u32)d; if (life.test == T_RUNS) life.testOut += d;
    if (life.use[0].day != today) { memmove(life.use + 1, life.use, sizeof life.use - sizeof life.use[0]); life.use[0] = {today, 0, 0}; } life.use[0].out += d; static int rest; rest += (int)gone; life.use[0].minutes += rest / 60; rest %= 60; dirty = true;
  } else if (sane && left != GA_NONE && now_ != GA_NONE && now_ > left) in += now_ - left;
  if (who == BY_CABLE) {
    const int ma = hal_milliamps(); if (was != BY_CABLE) { plugged = t; in = 0; full = false; unsaid = true; warned = 101; if (life.test == T_RUNS) finish(); }
    if (pc >= 98 && ma <= 5) full = true; else if (full && ma > 20) full = false, life.tops++, dirty = true; // it was full, ran from itself for a while, and now it is topped up again
    static const u8 LIMIT[4] = {0, 80, 90, 100}; if (S.unplug && unsaid && !S.quiet && pc >= LIMIT[S.unplug & 3] && t > plugged + 60) { unsaid = false; S48 a; a.num(pc).add("% is reached"); os::alert(IC_BATTERY, a, "Take it off the cable. A battery that is seldom quite full lives longest.", A_SETTINGS, 1); }
  } else {
    if (was == BY_CABLE && (in >= 5 || pc >= 98)) { life.charged = t; memset(life.took, 0, sizeof life.took); memset(life.secs, 0, sizeof life.secs); if (life.test == T_WAITS && pc >= 98) life.test = T_RUNS, life.testFrom = pc, life.testOut = 0; keep(); }
    static const u8 AT[3] = {5, 10, 20}; for (int i = 0; i < S.warn && i < 3; i++) if (pc <= AT[i] && warned > AT[i]) { warned = AT[i]; if (S.quiet && i) break; S48 a; a.num(pc).add("% left"); const int m = minutesLeft(); S96 x; if (m > 0) x.add("About ").add(span(m)).add(", as you use it"); else x.add("Put it on the cable soon"); os::alert(IC_BATTERY, a, x, A_SETTINGS, 1); break; }
  }
  if (life.test == T_RUNS && pc != life.testPc) { life.testPc = pc; dirty = true; if (pc <= 1) finish(); }
  const int ten = (int)(t / 600); if (ten != sampled || (was >= 0 && (who == BY_CABLE) != (was == BY_CABLE))) sampled = ten, sample(who, pc);
  if (who != BY_LOCK || held == COUNT(ring)) { if (held) flush(); if (dirty && (t - saidAt >= 3600 || t < saidAt || (life.test == T_RUNS && savedPc != pc))) keep(), saidAt = t, savedPc = pc; } // on the lock the card sleeps: it is woken once an hour
  else if (dirty && life.test == T_RUNS && pc <= 5 && savedPc != pc) keep(), savedPc = pc;
  was = who; at = t; left = now_;
}
void rest() { if (dirty) keep(); flush(); } // before it is switched off
}
