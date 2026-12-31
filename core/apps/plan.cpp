// Today (any day), Calendar, To-Do: three looks at the same two files.
#include "../shell.h"
using namespace gfx; using namespace ui;

// ---------------------------------------------------------------- a new event: words, time, length, how often
constexpr int WORDS = 160; // as many letters as an event or a task takes here; a computer may write more, and nothing of it is lost
static struct { Str<WORDS + 1> what; int day, from, to; } NE;
static void fmtStart(int v, S48& s) { if (v < 0) s.set("All day"); else s = fmtMin(v); }
static void fmtLen(int v, S48& s) { s = fmtSpan(v); }
static void often() { static const char* const R[4] = {"Once", "Every week", "Every year", "Every day"}; menu("How often?", R, 4, 0, [](int r) { toast(cal::add(NE.day, NE.from, NE.to, NE.what, "", r) ? "It is in the calendar" : "The card can’t be written"); }); }
void newEvent(int day) {
  NE.day = day; ask("New event", "", false, [](const char* s) { NE.what.set(s); int start = 540, h = now().h; if (NE.day == now().day) start = lo(h + 1, 23) * 60;
    for (int i = 0; i < NE.what.n; i++) if (NE.what.s[i] == ':' && i && isDigit(NE.what.s[i - 1]) && isDigit(NE.what.s[i + 1]) && isDigit(NE.what.s[i + 2])) { int a = i - 1; if (a && isDigit(NE.what.s[a - 1])) a--; if (a && NE.what.s[a - 1] != ' ') break; int t = few(NE.what.s + a) * 60 + few(NE.what.s + i + 1); if (t < 1440 && toInt(NE.what.s + i + 1) < 60) { start = t; memmove(NE.what.s + a, NE.what.s + i + 3, NE.what.n - i - 2); NE.what.n -= i + 3 - a; NE.what.trim(); if (!NE.what.n) NE.what.set("Event"); } break; } // "Dentist 18:30" says it all
    amount("When does it start?", start, -15, 1425, 15, fmtStart, [](int v) { NE.from = v < 0 ? -1 : v; NE.to = -1; if (v < 0) { often(); return; } amount("How long?", 60, 15, lo(720, 1440 - v), 15, fmtLen, [](int l) { NE.to = NE.from + l; often(); }); }); }, false, WORDS);
}

// ---------------------------------------------------------------- To-Do
struct Todo { List l; int n, all; Task t[120]; }; static Todo& T() { return os::mem<Todo>(); }
static void todoLoad() { T().n = todo::load(T().t, COUNT(T().t), &T().all); }
static void oftenWords(const Task& t, Row& r) { if (t.rep && !t.done) { S48 s(todo::EVERY[t.rep]); s.s[0] -= 32; r.sub.set(s); } }
static void dueWords(const Task& t, Str<40>& o) { if (t.due) { int k = t.due - now().day; if (k < 0 && !t.done) o.add(-k == 1 ? "Yesterday" : "").add(-k > 1 ? "Late by " : ""), (-k > 1 ? o.num(-k).add(" days") : o); else o.add(fmtRel(t.due)); } }
static void moreRow(int n, Row& r) { r.title.num(n).add(" more do not fit here"); r.icon = IC_INFO; r.plain = r.own = true; }
static void todoRow(int i, Row& r) { if (i >= T().n) { moreRow(T().all - T().n, r); return; } const Task& t = T().t[i]; r.title.set(t.what); r.lines = 2; r.check = t.done ? 2 : 1; if (r.done = t.done, r.done) r.lines = 1; else if (t.prio) r.mark = IC_FLAG; dueWords(t, r.val); oftenWords(t, r); }
static void todoSet() { todoLoad(); T().l.set(T().n + (T().all > T().n), todoRow); }
void todoOpen(int) { todoSet(); }
static Task cur; static void dueMenu(const char* title, Pick cb) { static const char* it[9]; static S48 nm[4]; int d = now().day; it[0] = "No date"; it[1] = "Today"; it[2] = "Tomorrow"; for (int i = 0; i < 5; i++) { static S48 w[5]; w[i] = fmtRel(d + 2 + i); it[3 + i] = w[i]; } (void)nm; it[8] = "In two weeks"; menu(title, it, 9, 0, cb); }
static int dueOf(int i) { int d = now().day; return i == 0 ? 0 : i == 8 ? d + 14 : d + i - 1; }
static void put(const Task& t, const char* words = nullptr) { if (const char* no = todo::put(t, cur.what, words)) toast(no); if (os::front() == A_TODO) todoSet(); }
static void tick(Task t) { // one that comes back isn't done, it goes on to its next day
  if (t.rep && !t.done) { todo::next(t); const int was = todo::rev; put(t); if (todo::rev != was) { S48 s("Again "); const int k = t.due - now().day; S48 d = k == 1 ? S48("tomorrow") : fmtRel(t.due); s.add(d); toast(s); } return; } t.done = !t.done; put(t); }
void taskTick(const Task& t) { cur = t; tick(t); }
static void repeatMenu() { static const char* const it[] = {"Once", "Every day", "Every week", "Every 2 weeks", "Every month", "Every year"}; menu("How often?", it, todo::R_ALL, cur.rep, [](int r) { Task t = cur; t.rep = (u8)r; t.on = 0; if (r && !t.due) t.due = now().day; put(t); }); }
static Str<WORDS + 1> newTask; void newTodo() { ask("New task", "", false, [](const char* s) { newTask.set(s); dueMenu("When is it due?", [](int i) { toast(todo::add(newTask, dueOf(i), 0) ? "Added" : "The card can’t be written"); if (os::front() == A_TODO) todoSet(); }); }, false, WORDS); }
static void clearDone() { toast(todo::clearDone() ? "Deleted" : "The card can’t be written"); if (os::front() == A_TODO) todoSet(); }
void taskMenu(const Task& t) {
  cur = t; static const char* it[7]; static const u8 ic[7] = {IC_PLUS, IC_FLAG, IC_CALENDAR, IC_REPEAT, IC_EDIT, IC_TRASH, IC_TRASH}; it[0] = "New task"; it[1] = t.prio == 2 ? "Not so important" : "Important"; it[2] = "Due date"; it[3] = "Repeat"; it[4] = "Change the words"; it[5] = "Delete"; it[6] = "Delete all that are done";
  const char* whole = todo::words(t); menu(whole ? whole : t.what.s, it, 7, 0, [](int i) { Task t = cur; switch (i) { case 0: newTodo(); break; case 1: t.prio = t.prio == 2 ? 0 : 2; put(t); break; case 2: dueMenu("Due", [](int k) { Task t = cur; t.due = dueOf(k); t.on = 0; if (!t.due) t.rep = 0; put(t); }); break; case 3: repeatMenu(); break; case 4: if (const char* w = todo::words(t)) ask("Task", w, false, [](const char* s) { put(cur, s); }, false, WORDS); else tell("Too long to change here", "A computer can: the tasks lie in x3os/todo.txt on the card."); break;
    case 5: if (const char* no = todo::remove(t)) toast(no); if (os::front() == A_TODO) todoSet(); break; default: confirm("Delete what is done?", "Every ticked task goes from the list for good.", "Delete", [](int) { clearDone(); }); } }, ic);
}
void todoDraw() { Todo& m = T(); S48 s; if (todo::open) s.num(todo::open).add(" open"); page("To-Do", s); if (!m.n) empty(IC_TODO, "Nothing to do", "Press OK to write the first task down."); else m.l.draw(); listKeys(!m.n || m.l.sel >= m.n ? "New" : m.t[m.l.sel].done ? "Undo" : "Done", 2, m.n); }
bool todoKey(Key k, Press p) { Todo& m = T(); if (k == K_OK) { if (!m.n || m.l.sel >= m.n) { newTodo(); return true; } Task t = m.t[m.l.sel]; if (p == P_LONG) { taskMenu(t); return true; } cur = t; tick(t); return true; } return k != K_BACK && m.l.key(k); }

// ---------------------------------------------------------------- Today, or any other day
struct Day { List l; int day, now, n, ne, nt, moreE, moreT, rev; struct { u8 kind, i; } it[80]; Event e[24]; Task t[40]; }; static Day& D() { return os::mem<Day>(); } // kind: 0 a section, 1 event, 2 task, 3 how many more there are
static const char* const HEADS[2] = {"Events", "To do"};
static void dayRow(int i, Row& r) {
  Day& m = D(); auto& x = m.it[i]; if (x.kind == 0) { r.head = true; r.title.set(HEADS[x.i]); return; }
  if (x.kind == 1) { const Event& e = m.e[x.i]; r.title.set(e.what); r.lines = 2; if (e.from < 0) r.sub.set(e.yearly ? "All day, every year" : "All day"); else r.sub.add(fmtRange(e.from, e.to)); if (e.where.n) r.sub.add(" · ").add(e.where); Clock c = now(); int now_ = c.h * 60 + c.m; if (m.day == c.day && e.from >= 0) { if (e.from <= now_ && e.to > now_) r.val.set("Now"); else if (e.to <= now_) r.plain = true, r.val.set("Over"); else if (e.from - now_ < 60) r.val.add("In ").num(e.from - now_).add(" min"); } }
  else if (x.kind == 3) moreRow(x.i ? m.moreT : m.moreE, r); else if (x.kind == 2) { const Task& t = m.t[x.i]; r.title.set(t.what); r.lines = 2; r.check = t.done ? 2 : 1; r.done = t.done; if (t.done) r.lines = 1; else if (t.prio) r.mark = IC_FLAG; dueWords(t, r.val); oftenWords(t, r); }
}
static void dayLoad() {
  Day& m = D(); int total; m.ne = cal::on(m.day, m.e, COUNT(m.e)); m.moreE = cal::all - m.ne; m.nt = todo::load(m.t, COUNT(m.t), &total, m.day); m.moreT = total - m.nt; m.n = 0; auto add = [&](int kind, int i) { if (m.n < COUNT(m.it)) m.it[m.n++] = {(u8)kind, (u8)i}; };
  if (m.ne) { add(0, 0); for (int i = 0; i < m.ne; i++) add(1, i); if (m.moreE) add(3, 0); } if (m.nt) { add(0, 1); for (int i = 0; i < m.nt; i++) add(2, i); if (m.moreT) add(3, 1); } m.l.set(m.n, dayRow); todo::refresh(); m.rev = cal::rev + todo::rev;
}
void todayOpen(int day) { Clock c = now(); D().now = c.day; D().day = day > 1 ? day : c.day; dayLoad(); Day& m = D(); if (m.day == c.day) for (int i = 0; i < m.n; i++) if (m.it[i].kind == 1 && m.e[m.it[i].i].to > c.h * 60 + c.m) { m.l.sel = (i16)i; m.l.settle(1); break; } } // at what is on or comes next
void todayDraw() {
  Day& m = D(); if (const int d = now().day; d != m.now) todayOpen(m.day == m.now ? 0 : m.day); /* it stood open past midnight: today goes along */ if (m.rev != cal::rev + todo::rev) dayLoad(); S48 rel = fmtRel(m.day); int k = m.day - now().day; page(rel, k >= -1 && k < 7 ? fmtShort(m.day).s : nullptr); int y = TOP, wd = m.day - wx.day0; const DayW* w = wx.ok && wd >= 0 && wd < wx.nd ? &wx.day[wd] : nullptr; const Font& f = font(T_BODY); S48 r; if (w) r.add(fmtTemp(w->max)).add(" / ").add(fmtTemp(w->min));
  auto list = [&](int y) { if (m.n) { m.l.draw(y + XS); return; } const Font &t = font(T_TITLE), &g = sized("Press OK to plan something.", IN, f); int h = 96 + 28 + t.cap + 18 + g.cap, yy = y + (KEYS - y - h) / 2; icon(IC_LEAF, 96, W, 2 * yy + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, yy, W, 96}, 0, 0, iconInk(IC_LEAF, 96, W, 2 * yy + 96)); yy += 124; putf({G, yy, IN, t.cap}, "A free day", t, 1, A_MID); putf({G, yy + t.cap + 18, IN, g.cap}, "Press OK to plan something.", g, 1, A_MID); };
  if (turn) { // the day on the left, as on a wall calendar
    const int L = split(); { Col c(0, L); Date d = dateOf(m.day); const Font &F = F_b176, &t = font(T_TITLE), &g = font(T_SMALL); S48 n; n.num(d.d); const char* word = w ? weather::word(w->code) : ""; const Font& gw = sized(word, IN, g); int h = t.cap + 30 + F.cap + 30 + f.cap + (w ? 34 + 48 + 20 + gw.cap : 0), yy = TOP + (KEYS - TOP - h) / 2;
      putf({G, yy, IN, t.cap}, DAY[weekday(m.day)], t, 1, A_MID); sides(yy + t.cap / 2, G + 4, W - G - 4); yy += t.cap + 30; putf({G, yy, IN, F.cap}, n, F, 1, A_MID); yy += F.cap + 30; S48 my(MONTH[d.m - 1]); my.ch(' ').num(d.y); putf({G, yy, IN, f.cap}, my, f, 1, A_MID); yy += f.cap + 34;
      if (w) { int ic = weather::icon(w->code, false), tw = ink(r, f).r; Rect k = iconInk(ic, 48, 0, 0); int x = (W - k.w - 14 - tw) / 2; icon(ic, 48, 2 * x + k.w, 2 * yy + 48); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {x, yy, k.w, 48}, 0, 0, iconInk(ic, 48, 2 * x + k.w, 2 * yy + 48)); putf({x + k.w + 14, yy, tw, 48}, r, f); yy += 48 + 20; putf({G, yy, IN, gw.cap}, word, gw, 1, A_MID); } }
    Col c(L, W - L); list(TOP);
  } else { // the days beside it are a step of the side keys away
    S48 nm[3]; const char* it[3]; for (int i = 0; i < 3; i++) { int q = m.day - 1 + i, k = q - now().day; nm[i] = k >= -1 && k <= 1 ? fmtRel(q) : fmtShort(q); it[i] = nm[i]; } y += 16; tabs(y, it, 3, 1); y += (S.big ? 52 : 46) + 8;
    if (w) { int h = S.big ? 72 : 64, ic = weather::icon(w->code, false), rw = ink(r, f).r; icon(ic, 36, 2 * G + 36, 2 * y + h); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {G, y, 36, h}, 0, 0, iconInk(ic, 36, 2 * G + 36, 2 * y + h)); putf({G + 54, y, IN - 54 - rw - 16, h}, weather::word(w->code), sized(weather::word(w->code), IN - 54 - rw - 16, f)); putf({W - G - rw, y, rw, h}, r, f, 1, A_RIGHT); y += h; fill(G, y - 1, IN, 1); }
    list(y);
  }
  int kd = m.n ? m.it[m.l.sel].kind : 0; keys("Back", kd == 2 ? (m.t[m.it[m.l.sel].i].done ? "Undo" : "Done") : kd == 1 ? "Event" : "New", m.n ? Hint(IC_UP) : Hint(), m.n ? Hint(IC_DOWN) : Hint(), 7);
}
static void addMenu() { static const char* const it[3] = {"New event", "New task", "The calendar"}; static const u8 ic[3] = {IC_PLUS, IC_PLUS, IC_CALENDAR}; menu(fmtRel(D().day), it, 3, 0, [](int i) { if (i == 0) newEvent(D().day); else if (i == 1) ask("New task", "", false, [](const char* s) { toast(todo::add(s, D().day, 0) ? "Added" : "The card can’t be written"); }, false, WORDS); else os::open(A_CALENDAR, D().day); }, ic); }
static Event ev; static int evDay; static void changed(const char* words, int from, int to) { const char* no = cal::change(ev, evDay, words, from, to); toast(no ? no : ev.again ? "Changed on all its days" : "Changed"); dayLoad(); }
static void eventMenu(const Event& e) {
  ev = e; evDay = D().day; static const char* const it[5] = {"New event", "Change the words", "Change the time", "The calendar", "Delete"}; static const u8 ic[5] = {IC_PLUS, IC_EDIT, IC_CLOCK, IC_CALENDAR, IC_TRASH}; const char* whole = cal::words(e, evDay);
  menu(whole && *whole ? whole : e.what.s, it, 5, 0, [](int i) { switch (i) { case 0: newEvent(D().day); break; case 3: os::open(A_CALENDAR, D().day); break;
    case 1: if (const char* w = cal::words(ev, evDay)) ask("Event", w, false, [](const char* s) { changed(s, ev.from, ev.to); }, false, WORDS); else tell("Too long to change here", "A computer can: the events lie in x3os/calendar.txt on the card."); break;
    case 2: amount("When does it start?", ev.from < 0 ? -15 : ev.from, -15, 1425, 15, fmtStart, [](int v) { NE.from = v; if (v < 0) { changed(nullptr, -1, -1); return; } const int was = ev.from < 0 ? 60 : ev.to - ev.from, most = hi(was, lo(720, 1440 - v)); amount("How long?", was, 15, most, 15, fmtLen, [](int l) { changed(nullptr, NE.from, lo(NE.from + l, 1440)); }); }); break;
    default: confirm("Delete this event?", "If it repeats, every repetition goes with it.", "Delete", [](int) { const char* no = cal::remove(ev, evDay); toast(no ? no : "Deleted"); dayLoad(); }); } }, ic);
}
bool todayKey(Key k, Press p) {
  Day& m = D(); if (k == K_BACK) return false; if (k == K_LEFT || k == K_RIGHT) { m.day += k == K_LEFT ? -1 : 1; m.l.sel = m.l.top = 0; dayLoad(); return true; }
  if (k == K_OK) { int kd = m.n ? m.it[m.l.sel].kind : 0, i = m.n ? m.it[m.l.sel].i : 0; if (p == P_LONG || !m.n) { addMenu(); return true; } if (kd == 1) eventMenu(m.e[i]); else if (kd == 2) { Task t = m.t[i]; cur = t; tick(t); int s = m.l.sel; dayLoad(); m.l.sel = (i16)s; m.l.settle(1); } return true; }
  return m.l.key(k);
}

// ---------------------------------------------------------------- Calendar
struct Cal { int day; int y, m; u32 dots; int n, more, rev; Event e[24]; }; static Cal& C() { return os::mem<Cal>(); }
static void calLoad() { Cal& c = C(); Date d = dateOf(c.day); if (d.y != c.y || d.m != c.m) { c.y = d.y; c.m = d.m; c.dots = cal::monthDots(d.y, d.m); } c.n = cal::on(c.day, c.e, COUNT(c.e)); c.more = cal::all - c.n; c.rev = cal::rev; }
void calOpen(int day) { C().day = day > 1 ? day : now().day; calLoad(); }
void calDraw() {
  Cal& c = C(); if (c.rev != cal::rev) { c.y = 0; calLoad(); } Date d = dateOf(c.day); S48 t(MONTH[d.m - 1]), y; y.num(d.y); page(t, y); int first = daysOf(d.y, d.m, 1), off = (weekday(first) + (S.sunday ? 1 : 0)) % 7, nd = daysIn(d.y, d.m), rows = (off + nd + 6) / 7, CW_ = turn ? 56 : 68, RH = turn ? 62 : 60, x0 = turn ? G : (W - 7 * CW_) / 2, today = now().day; const Font &cp = font(T_CAPS), &f = font(T_BODY), &b = font(T_BODYB); int y0 = TOP + 20; if (turn) y0 = TOP + (KEYS - TOP - cp.cap - 14 - 6 * RH) / 2; // turned, the month on the left and its day on the right
  for (int i = 0; i < 7; i++) { Str<4> s; s.add(DAY[(i + (S.sunday ? 6 : 0)) % 7], 2); s.s[1] -= 32; putf({x0 + i * CW_, y0, CW_, cp.cap}, s, cp, 1, A_MID); } const int yh = y0; y0 += cp.cap + 14;
  for (int i = 0; i < nd; i++) { int q = off + i, day = first + i; Rect r = {x0 + q % 7 * CW_, y0 + q / 7 * RH, CW_, RH}; bool on = day == c.day; Rect in = {r.x + (turn ? 2 : 4), r.y + 2, CW_ - (turn ? 4 : 8), RH - 4}; if (on) rfill(in.x, in.y, in.w, in.h, R_ROW); else if (day == today) rframe(in.x, in.y, in.w, in.h, R_ROW); S48 s; s.num(i + 1); putf({r.x, r.y + 5, CW_, 40}, s, on || day == today ? b : f, !on, A_MID); if (c.dots >> i & 1) disc(2 * r.x + CW_, 2 * (r.y + 48), 6, !on); }
  if (turn) { // as in Today: what it is, and its hours beneath
    const int L = split(7 * CW_ + 2 * G); Col k(L, W - L); int y1 = yh, end = KEYS - MD, left = c.n + c.more; S48 when = fmtRel(c.day); y1 = section(y1, when) + 24; if (!c.n) putf({G, y1, IN, f.cap}, "Nothing planned", sized("Nothing planned", IN, f));
    const Font& g = font(T_SMALL); for (int i = 0; i < c.n; i++) { const int th = para(G, 0, IN, 2, c.e[i].what, b, 1, A_LEFT, false), need = th + (S.big ? 17 : 15) + g.cap, more = i + 1 < c.n ? 27 + f.cap : 0; if (y1 + need + more > end) { S48 s; s.add(i ? "and " : "").num(left).add(i ? " more" : left == 1 ? " event" : " events"); putf({G, y1, IN, f.cap}, s, f); break; } S48 t; if (c.e[i].from < 0) t.set("All day"); else { t = fmtRange(c.e[i].from, c.e[i].to); if (ink(t, g).r > IN) t = fmtMin(c.e[i].from); } para(G, y1, IN, 2, c.e[i].what, b); putf({G, y1 + need - g.cap, IN, g.cap}, t, g); y1 += need + 27; left--; }
  } else { int yy = y0 + rows * RH + 22, end = KEYS - 14; yy = section(yy, fmtRel(c.day), c.n ? nullptr : "Nothing planned") + 22; int tw = ink(fmtMin(22 * 60 + 38), b).r + 20, step = b.cap + 21; for (int i = 0; i < c.n; i++) { if (yy + b.cap > end) break; if (yy + step + b.cap > end && i + 1 < c.n) { S48 s; s.add("and ").num(c.n + c.more - i).add(" more"); putf({G, yy, IN, b.cap}, s, f); break; } putf({G, yy, tw - 10, b.cap}, c.e[i].from < 0 ? S48("Day") : fmtMin(c.e[i].from), b); putf({G + tw, yy, IN - tw, b.cap}, c.e[i].what, f); yy += step; } }
  keys("Back", "Open", IC_LEFT, IC_RIGHT, 3);
}
bool calKey(Key k, Press p) {
  Cal& c = C(); if (k == K_BACK) return false;
  if (k == K_OK) { if (p == P_LONG) { static const char* const it[4] = {"New event", "Today", "Next month", "Month before"}; static const u8 ic[4] = {IC_PLUS, IC_SUN, IC_RIGHT, IC_LEFT}; menu("Calendar", it, 4, 0, [](int i) { Cal& c = C(); if (i == 0) newEvent(c.day); else if (i == 1) c.day = now().day; else { Date d = dateOf(c.day); d.m += i == 2 ? 1 : -1; if (d.m > 12) d.m = 1, d.y++; if (d.m < 1) d.m = 12, d.y--; c.day = daysOf(d.y, d.m, lo(d.d, daysIn(d.y, d.m))); } calLoad(); }, ic); } else os::open(A_TODAY, c.day); return true; }
  c.day += k == K_LEFT ? -1 : k == K_RIGHT ? 1 : k == K_UP ? -7 : 7; c.day = clamp(c.day, daysOf(1970, 1, 2), daysOf(2099, 12, 31)); calLoad(); return true;
}
