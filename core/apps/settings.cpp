// Settings: four headings with three groups each, and beside a group what it is set to. Holding OK chooses how they stand there:
// a list under its headings, twelve tiles, or the four chapters first. Upright a group opens on a page of its own; turned, the
// groups stay on the left and what is in the chosen one stands beside them; tiles take the whole page both ways.
#include "../shell.h"
#include "../hid.h"
using namespace gfx; using namespace ui;
extern void cityMenu(const char*, int, Pick); extern void newsSources(); extern void cleanGlass(); extern void bleSwitch(int); extern void battOpen(), battDraw(), battBrief(int y); extern bool battKey(Key, Press); extern void cardOpen(), cardDraw(), cardBrief(int y), cardClose(); extern bool cardKey(Key, Press); extern void updOpen(int), updDraw(), updClose(); extern bool updKey(Key, Press);
enum { P_LIST, P_FACE, P_CODE, P_NETS, P_KEYB, P_KEYS, P_CATS, P_CAT, P_OWN, P_REMOTE, P_BATT, P_CARD, P_UPDATE, P_LAST, P_ABOUT }; struct Set { List groups, l, cl, al; bool only, hand, chap; u8 g, cat, from, first; u8 page_, face, one[5], got, twice, found; bool in; int nets; List nl; }; static Set& Q() { static_assert(sizeof(Set) <= 4096); return os::mem<Set>(); } // the battery's pages keep theirs behind it
enum Kind { CHOICE, SWITCH, OPEN, TELL, HEAD }; enum What { O_FACE, O_CODE, O_CITY, O_CLOCK, O_NETS, O_FEEDS, O_HOME, O_KEYB, O_SHORT, O_CATS, O_OWN, O_REMOTE, O_LAST, O_NAME, O_AGAIN, O_FORMAT, O_UPDATE, O_ABOUT }; struct Item { u8 kind; const char* name; u8* v; u8 n; const char* w[7]; };
static const Item NETW[] = {{SWITCH, "Wi-Fi", &S.wifi, 2, {}}, {OPEN, "Networks", 0, O_NETS, {}}};
static const Item KEYB[] = {{SWITCH, "Bluetooth", &S.ble, 2, {}}, {OPEN, "Keyboards", 0, O_KEYB, {}}, {CHOICE, "Layout", &S.layout, 7, {"US", "US with accents", "UK", "Portuguese", "Spanish", "German", "French"}}, {OPEN, "Shortcuts", 0, O_SHORT, {}}};
static const Item DISP[] = {{CHOICE, "Theme", &S.dark, 2, {"Paper", "Ink"}}, {CHOICE, "Text", &S.big, 2, {"Normal", "Large"}}, {CHOICE, "Text when reading", &S.readSize, 4, {"Small", "Normal", "Large", "Largest"}}, {SWITCH, "Rotate", &S.rotate, 2, {}}, {CHOICE, "Clean the glass", &S.clean, 3, {"Often", "Normal", "Seldom"}}};
static const Item HOME_[] = {{OPEN, "Categories", 0, O_CATS, {}}, {OPEN, "Home as at first", 0, O_HOME, {}}};
static const Item LOCK_[] = {{HEAD, "What it shows", 0, 0, {}}, {OPEN, "Face", 0, O_FACE, {}}, {OPEN, "Your own face", 0, O_OWN, {}}, {SWITCH, "Tasks", &S.lockTasks, 2, {}}, {SWITCH, "News", &S.lockNews, 2, {}}, {SWITCH, "A thought", &S.lockQuote, 2, {}}, {HEAD, "Locking", 0, 0, {}}, {CHOICE, "Lock by itself", &S.autoLock, 5, {"Never", "After 1 min", "After 3 min", "After 5 min", "After 10 min"}}, {OPEN, "Unlock keys", 0, O_CODE, {}}, {HEAD, "Switched off", 0, 0, {}}, {OPEN, "When it is off", 0, O_LAST, {}}, {OPEN, "Your name", 0, O_NAME, {}}};
static const Item NEWS_[] = {{OPEN, "Sources", 0, O_FEEDS, {}}, {CHOICE, "Fetch by itself", &S.syncEvery, 4, {"Never", "Every hour", "Every 3 hours", "Every 6 hours"}}, {CHOICE, "Whole articles", &S.whole, 3, {"When you ask", "The newest 10", "All new ones"}}};
static const Item TIME[] = {{OPEN, "City", 0, O_CITY, {}}, {CHOICE, "Clock", &S.h12, 2, {"24 hours", "12 hours"}}, {CHOICE, "Week starts on", &S.sunday, 2, {"Monday", "Sunday"}}, {CHOICE, "Temperature", &S.fahr, 2, {"Celsius", "Fahrenheit"}}, {OPEN, "Set the clock", 0, O_CLOCK, {}}};
static const Item REMI[] = {{CHOICE, "Remind me", &S.remind, 4, {"Never", "At the time", "10 min before", "30 min before"}}, {SWITCH, "Quiet", &S.quiet, 2, {}}};
static const Item KEYS_[] = {{TELL, "Power", 0, 0, {"Lock"}}, {TELL, "Hold Power", 0, 0, {"Quick settings"}}, {TELL, "Hold Back", 0, 0, {"Home"}}, {TELL, "Hold Back on Home", 0, 0, {"Categories"}}, {TELL, "Hold OK", 0, 0, {"More to do"}}, {TELL, "The two sides", 0, 0, {"Tabs, days, pages"}}, {TELL, "Power + right side", 0, 0, {"Screenshot"}}};
static const Item SYS_[] = {{OPEN, "Update", 0, O_UPDATE, {}}, {CHOICE, "Start", &S.atOnce, 2, {"With the logo", "At once"}}, {OPEN, "First setup", 0, O_AGAIN, {}}, {OPEN, "Remote testing", 0, O_REMOTE, {}}, {OPEN, "About", 0, O_ABOUT, {}}}; static const Item FORMAT = {OPEN, "Make it usable", 0, O_FORMAT, {}};
struct Group { const char* name; u8 icon; const Item* it; u8 n; }; enum { G_NET, G_KEYB, G_CARD, G_DISP, G_HOME, G_LOCK, G_NEWS, G_TIME, G_REMIND, G_KEYS, G_BATT, G_SYS, GROUPS, EACH = 3 }; // three under each heading
static const Group GR[GROUPS] = {{"Network", IC_WIFI, NETW, COUNT(NETW)}, {"Keyboard", IC_KEYBOARD, KEYB, COUNT(KEYB)}, {"Memory card", IC_CARD, nullptr, 0}, {"Display", IC_CONTRAST, DISP, COUNT(DISP)}, {"Home screen", IC_HOME, HOME_, COUNT(HOME_)}, {"Lock screen", IC_LOCK, LOCK_, COUNT(LOCK_)}, {"News", IC_NEWS, NEWS_, COUNT(NEWS_)}, {"City and time", IC_CLOCK, TIME, COUNT(TIME)}, {"Reminders", IC_BELL, REMI, COUNT(REMI)}, {"Keys", IC_KEYS, KEYS_, COUNT(KEYS_)}, {"Battery", IC_BATTERY, nullptr, 0}, {"System", IC_INFO, SYS_, COUNT(SYS_)}};
static const struct { const char *name, *what; u8 icon; } HEADS[GROUPS / EACH] = {{"Connections", "Network, keyboard, memory card", IC_LINK}, {"Look", "Display, Home, lock screen", IC_IMAGE}, {"Your day", "News, city, time, reminders", IC_SUN}, {"The X3", "Keys, battery, system", IC_SETTINGS}}; enum { AS_LIST, AS_TILES, AS_CHAPTERS }; // how they stand there: S.setLook
static const Group& here() { return GR[Q().g]; }
// Three lines of the lock screen are there only for the faces that show such a thing
static const u8 HAS[FACES] = {7, 4, 0, 1}; // tasks 1, news 2, a thought 4
static bool stands_(int g, const Item& t) { if (g != G_LOCK || t.kind != SWITCH) return true; return HAS[S.face] >> (t.v == &S.lockTasks ? 0 : t.v == &S.lockNews ? 1 : 2) & 1; }
// The first setup: a page for each question, made of the same lines, and under them the one that goes on
static const struct Step { const char *name, *say; u8 icon; const Item* it[3]; } STEP[] = {
  {"The look", "Dark on light, or light on dark. Large text is for tired eyes.", IC_CONTRAST, {&DISP[0], &DISP[1]}}, {"The card", "", IC_CARD, {&FORMAT}},
  {"Your place", "For the clock, the summer time and the weather.", IC_PLACE, {&TIME[0], &TIME[1], &TIME[3]}}, {"Wi-Fi", "For the time, the weather and the news. A keyboard over Bluetooth writes the password faster.", IC_WIFI, {&NETW[1], &KEYB[1]}},
  {"News", "What you like to read, and how often it is fetched.", IC_NEWS, {&NEWS_[0], &NEWS_[1]}}, {"The lock", "What stands there while you do something else, and what stays when it is off.", IC_LOCK, {&LOCK_[1], &LOCK_[8], &LOCK_[10]}}};
static const Step& asked() { return STEP[Q().first - W_LOOK]; }
static int askedN() { if (Q().first == W_CARD && !hal_card_odd()) return 0; int n = 0; while (n < 3 && asked().it[n]) n++; return n; }
static int lines() { if (Q().first) return askedN() + 1; int n = 0; for (int i = 0; i < here().n; i++) n += stands_(Q().g, here().it[i]); return n; }
static const Item& line(int i) { static const Item GO_ON = {OPEN, "Go on", 0, 255, {}}; if (Q().first) return i < askedN() ? *asked().it[i] : GO_ON; int k = 0; while (k < here().n - 1 && (!stands_(Q().g, here().it[k]) || i-- > 0)) k++; return here().it[k]; }
static int percentFree() { u32 t = hal_card() ? hal_space(1) : 0; return t ? (int)((u64)hal_space(0) * 100 / t) : -1; }
static bool slim; // in the narrow column there is room for the name alone
static S48 updateIs() { return S48(update::busy() ? "On its way" : update::newer() ? update::newer() : update::looked ? "Newest" : VERSION); }
static void groupRow(int i, Row& r) {
  const Group& g = GR[i]; r.title.set(g.name); r.icon = g.icon; r.own = r.plain = true; if (slim) return; r.end = E_GO; char n[34]; switch (i) { // what it stands at, so that most questions end here
    case G_NET: hal_joined(n, sizeof n); r.val.set(!S.wifi ? "Off" : *n ? n : "No network"); break; case G_KEYB: r.val.set(!S.ble ? "Off" : hal_ble() == 2 ? "Connected" : "On"); break; case G_DISP: r.val.set(S.dark ? "Ink" : "Paper"); break; case G_HOME: r.val.set(homeIsDefault() && catIsDefault() ? "As at first" : "Your own"); break; case G_LOCK: r.val.set(FACE[S.face]); break; case G_REMIND: r.val.set(S.quiet ? "Quiet" : REMI[0].w[S.remind & 3]); break; case G_TIME: r.val.set(CITIES[S.city].name); break;
    case G_NEWS: r.val.num(news::nFeeds).add(news::nFeeds == 1 ? " source" : " sources"); break; case G_KEYS: r.val.set("What they do"); break; case G_BATT: { int p = hal_battery(); if (p < 0) r.val.set("?"); else r.val.num(p).ch('%'); break; } case G_CARD: { int p = percentFree(); if (p < 0) r.val.set("None"); else r.val.num(p).add("% free"); break; } case G_SYS: if (update::busy() || update::newer()) r.val.set(updateIs()); else r.val.set(OS_VERSION); break; }
}
static S48 till() { const Clock c = clockAt(S.city, remote::till); return fmtTime(c.h, c.m); } // when Remote testing ends
// ---- the three ways the groups can stand there
static void headRow(int i, Row& r) { if (i % (EACH + 1)) groupRow(i / (EACH + 1) * EACH + i % (EACH + 1) - 1, r); else r.head = true, r.title.set(HEADS[i / (EACH + 1)].name); }
static void inChap(int i, Row& r) { groupRow(Q().g / EACH * EACH + i, r); }
static void chapRow(int i, Row& r) { r.title.set(HEADS[i].name); r.icon = HEADS[i].icon; r.own = true; if (slim) return; r.end = E_GO; r.sub.set(HEADS[i].what); }
static bool chapters() { return S.setLook == AS_CHAPTERS && !Q().chap; } // the four stand there, none is open
static void standUp() { Set& q = Q(); List& l = q.groups; l.top = 0; if (chapters()) l.sel = (i16)(q.g / EACH), l.set(COUNT(HEADS), chapRow); else if (S.setLook == AS_CHAPTERS) l.sel = (i16)(q.g % EACH), l.set(EACH, inChap); else l.sel = (i16)(q.g / EACH * (EACH + 1) + q.g % EACH + 1), l.set(GROUPS + COUNT(HEADS), headRow); l.settle(1); }
static void row(int i, Row& r) {
  const Item& t = line(i); r.title.set(t.name); if (t.kind == HEAD) { r.head = true; return; } r.own = r.plain = true; if (t.kind == TELL) { r.val.set(t.w[0]); return; } if (t.kind == CHOICE) { r.val.set(t.w[lo<int>(*t.v, t.n - 1)]); return; } if (t.kind == SWITCH) { r.end = *t.v ? E_ON : E_OFF; return; } r.end = E_GO;
  switch (t.n) { case 255: r.plain = false; break; case O_LAST: r.val.set(LAST[S.last]); break; case O_UPDATE: r.val.set(updateIs()); break;  case O_NAME: if (S.name.n) r.val.fit(S.name); break; case O_FACE: r.val.set(FACE[S.face]); break; case O_CODE: r.val.set(S.codeN ? "On" : "Off"); break; case O_CITY: r.val.set(CITIES[S.city].name); break; case O_NETS: { char n[34]; hal_joined(n, sizeof n); r.val.set(n); break; } case O_FEEDS: r.val.num(news::nFeeds); break; case O_KEYB: if (hal_ble() == 2) r.val.set("Connected"); break; case O_REMOTE: if (remote::till) r.val.set("Until ").add(till()); else r.val.set("Off"); break; case O_CATS: r.val.num(S.catN); break; case O_OWN: r.val.num(S.ownN).add(S.ownN == 1 ? " widget" : " widgets"); break; case O_HOME: { if (!homeIsDefault()) r.val.set("Your own"); break; } }
}
static void items() { Set& q = Q(); q.l.sel = q.l.top = 0; q.l.set(lines(), row); }
static void toGroup(int g) { Q().g = (u8)g; Q().chap = true; standUp(); items(); }
static void toBattery() { battOpen(); Q().page_ = P_BATT; } static void toUpdate(int how) { Q().page_ = P_UPDATE; updOpen(how); }
static void openAt(int at) { // what setFind gave: the line lies under the black bar, and Back leads to where one came from
  Set& q = Q(); toGroup(at >> 6); q.only = q.in = true; switch (at >> 6) { case G_BATT: toBattery(); return; case G_CARD: q.page_ = P_CARD; cardOpen(); return; } if ((at & 63) < 63) for (int i = 0; i < lines(); i++) if (&line(i) == here().it + (at & 63)) q.l.sel = (i16)i, q.l.settle(1);
}
int setFind(int from, bool (*has)(const char*, const char*), const char** name, const char** group) { // a number for each line of each group; 63 is the group itself
  for (int g = from >> 6; g < GROUPS; g++, from = g << 6) for (int i = from & 63; i < 64; i++) { if (i < GR[g].n ? (GR[g].it[i].kind == TELL || GR[g].it[i].kind == HEAD || !stands_(g, GR[g].it[i]) || !has(GR[g].it[i].name, nullptr)) : i < 63 || !has(GR[g].name, nullptr)) continue; *name = i < 63 ? GR[g].it[i].name : GR[g].name; *group = i < 63 ? GR[g].name : "Settings"; return g << 6 | i; } return -1;
}
void setOpen(int how) { news::loadFeeds(); if (how >= 1000) { openAt(how - 1000); return; } if (how >= 100) Q().first = (u8)(how - 100); if (how == 1) toGroup(G_BATT), Q().only = true, toBattery(); else if (how == 2 || how == 3) toGroup(G_SYS), Q().only = true, toUpdate(how); else standUp(), items(); if (Q().first) Q().l.sel = (i16)(Q().first == W_WIFI || Q().first == W_CARD ? 0 : lines() - 1); } // 1: from the battery on Home, or what it had to say. 2: this version is new here. 3: it is here again
static void set(const Item& t, int v) { *t.v = (u8)v; if (t.v == &S.wifi && !S.wifi) remote::stop(false), hal_net_set(0); saveSettings(); if (t.v == &S.dark) cleanGlass(); }
static const Item* item; static void change(const Item& t) { // two choices change places, more of them are shown to choose from
  if (t.v == &S.ble) bleSwitch(!S.ble); else if (t.n == 2) set(t, !*t.v); else { item = &t; menu(t.name, t.w, t.n, lo<int>(*t.v, t.n - 1), [](int i) { set(*item, i); }); }
}
static void netRow(int i, Row& r) { char n[34]; int b = hal_network(i, n, sizeof n); if (b < 0) return; r.title.set(n); r.icon = IC_WIFI; char j[34]; hal_joined(j, sizeof j); static const char* const BARS[4] = {"Very weak", "Weak", "Good", "Strong"}; r.sub.set(BARS[b & 3]); if (b & 4) r.sub.add(" · password"); if (eq(n, j)) r.val.set("Connected"); else if (b & 8) r.val.set("Known"); r.plain = !(b & 8); }
static Str<34> net; static void join(const char* pw) { int ok = hal_join(net, pw); toast(ok == 0 ? "Connected" : "The network said no"); if (ok == 0 && !S.wifi) S.wifi = 1, saveSettings(); if (ok == 0 && Q().first) Q().page_ = P_LIST, Q().l.sel = (i16)(lines() - 1); }
static void bleRow(int i, Row& r) { char n[34]; int b = hal_ble_found(i, n, sizeof n); if (b < 0) return; r.title.set(n); r.icon = IC_KEYBOARD; r.plain = !(b & 1); if (b & 2) r.val.set("Connected"); else if (b & 1) r.val.set("Known"); }
static void lookNets() { Set& q = Q(); q.nets = S.wifi ? hal_scan() : 0; q.nl.sel = q.nl.top = 0; q.nl.set(q.nets, netRow); } static void lookKeyb() { Set& q = Q(); q.nets = S.ble ? hal_ble_scan() : 0; q.nl.sel = lo<i16>(q.nl.sel, (i16)hi(0, q.nets - 1)); q.nl.set(q.nets, bleRow); }
// ---- the categories of Home: their order, their names, and what lies in each
static int catEnd() { return S.catN + (S.catN < CAT_MAX) + !catIsDefault(); }
static void catRow(int i, Row& r) { if (i < S.catN) { int n = catSize(i); r.title.set(S.cats[i]); r.icon = (u8)catIcon(S.cats[i]); r.end = E_GO; if (n) r.val.num(n).add(n == 1 ? " app" : " apps"); else r.val.set("Empty"); return; } r.own = r.plain = true; if (i == S.catN && S.catN < CAT_MAX) r.title.set("New category"), r.icon = IC_PLUS; else r.title.set("As at first"), r.icon = IC_UNDO; }
static void inRow(int i, Row& r) { const int a = homeApp(i), c = S.catOf[a]; r.title.set(APPS[a].name); r.icon = APPS[a].icon; r.own = true; r.plain = c != Q().cat; r.end = c == Q().cat ? E_ON : E_OFF; if (c != Q().cat && c != CAT_NONE) r.val.set(S.cats[c]); }
static void lookCats() { Q().cl.set(catEnd(), catRow); } static void toCat(int c) { Set& q = Q(); q.cat = (u8)c; q.page_ = P_CAT; q.al.sel = q.al.top = 0; q.al.set(APP_N, inRow); }
void editCategories() { os::open(A_SETTINGS); Set& q = Q(); toGroup(G_HOME); q.in = q.only = true; q.page_ = P_CATS; lookCats(); }
void setClose() { ownClose(); Set& q = Q(); if (q.page_ == P_CARD) cardClose(); if (q.page_ == P_UPDATE) updClose(); if (q.page_ == P_CATS && q.hand) q.hand = false, catMove(q.cl.sel, q.from); } // left with one in the hand: it goes back
static void keyCats(Key k, Press p) {
  Set& q = Q(); const int at = q.cl.sel; if (q.hand) { if (k == K_OK) q.hand = false, saveSettings(); else if (k == K_BACK) q.hand = false, catMove(at, q.from), q.cl.sel = q.from; else if (k == K_UP || k == K_DOWN) { const int to = clamp(at + (k == K_UP ? -1 : 1), 0, S.catN - 1); catMove(at, to); q.cl.sel = (i16)to; } lookCats(); return; }
  if (k == K_BACK) { if (q.only) os::home(); else q.page_ = P_LIST; return; } if (k != K_OK) { q.cl.key(k); return; }
  if (at == S.catN && S.catN < CAT_MAX) { catAsk("", -1, [](const char* s) { const int c = catNew(s); saveSettings(); Q().cl.sel = (i16)c; lookCats(); toCat(c); }); return; } if (at >= S.catN) { confirm("Categories as at first?", "Those you made go, and every app goes back to where it was.", "Yes", [](int) { catDefault(); saveSettings(); Q().cl.sel = 0; lookCats(); }); return; }
  if (p != P_LONG) { toCat(at); return; } static const char* const it[3] = {"Move", "Rename", "Delete"}; static const u8 ic[3] = {IC_MOVE, IC_TEXT, IC_TRASH};
  menu(S.cats[at], it, 3, 0, [](int i) { Set& q = Q(); const int c = q.cl.sel; if (!i) { q.hand = true; q.from = (u8)c; toast("Move it with the arrows"); return; } if (i == 1) { catAsk(S.cats[c], c, [](const char* s) { S.cats[Q().cl.sel].set(s); saveSettings(); lookCats(); }); return; }
    if (!catSize(c)) { catDrop(c); saveSettings(); lookCats(); return; } S96 t("Delete "); t.add(S.cats[c]).ch('?'); confirm(t, "Its apps stay on Home. Those that had another place go back to it.", "Delete", [](int) { catDrop(Q().cl.sel); saveSettings(); lookCats(); }); }, ic);
}
static void keyIn(Key k) { Set& q = Q(); if (k == K_BACK) { q.page_ = P_CATS; lookCats(); return; } if (k != K_OK) { q.al.key(k); return; } const int a = homeApp(q.al.sel), u = catUsual(a); catPut(a, S.catOf[a] != q.cat ? q.cat : u != q.cat ? u : CAT_NONE); saveSettings(); } // out of it: back to where it belongs by itself
// ---- pages that only tell something; each stands in the middle of the room it gets, a page or the right half of one
static const char* const SHORT[][2] = {{"Ctrl + N", "New note"}, {"Ctrl + T", "New task"}, {"Ctrl + E", "New event"}, {"Ctrl + F", "Search"}, {"Ctrl + Enter", "Done"}, {"Ctrl + 1 to 9", "Open an app"}, {"Ctrl + H", "Home"}, {"Ctrl + L", "Lock"}, {"Shift + Enter", "Hold OK"}, {"F5", "Fetch"}};
static void shortRow(int i, Row& r) { r.title.set(SHORT[i][0]); r.val.set(SHORT[i][1]); r.own = r.plain = true; }
static void about_() {
  const Font &b = font(T_BODY), &g = font(T_SMALL); int y = TOP + (turn ? 24 : 36); y += brand(y, turn ? 64 : S.big ? 72 : 96, turn) + 24; S48 v("Version "); v.add(OS_VERSION); putf({G, y, IN, b.cap}, v, b, 1, A_MID); y += b.cap + (turn ? 24 : 36);
  if (!turn) y += para(G, y, IN, 6, "Made for the Xteink X3 alone. What you write lies on the card, as plain text that any computer opens.", b, 1, A_EVEN) + 36;
  y = section(y, "With thanks") + 24; static const char* const L[4] = {"Letters: Lato by Łukasz Dziedzic (SIL Open Font License 1.1)", "Weather: Open-Meteo.com (CC BY 4.0)", "Icons: KindleOS (MIT)", "The X3’s hardware: FreeInk SDK and CrossPoint Reader (MIT)"}; for (auto l : L) y += para(G, y, IN, 4, l, g, 1, A_EVEN) + (turn ? 20 : 24);
}
static void body() { const int g = Q().g; if (g == G_BATT) battBrief(TOP + MD); else if (g == G_CARD) cardBrief(TOP + MD); else Q().l.draw(); }
static void tiles() { // every row of them is what stands under one heading elsewhere; turned, every column
  page("Settings"); const int cols = turn ? 4 : 3, rows = GROUPS / cols, gap = SM, top = TOP + MD, w = (IN - (cols - 1) * gap) / cols, h = ((turn ? H : KEYS) - MD - top - (rows - 1) * gap) / rows; static Row r;
  for (int i = 0; i < GROUPS; i++) { r.val.clear(); groupRow(i, r); if (ink(r.val, F_r22).r > w - 8) r.val.set(i == G_NET ? "Connected" : ""); /* somebody's long name for a network */ const int c = turn ? i / rows : i % cols, q = turn ? i % rows : i / cols; tile({(i16)(G + c * (w + gap)), (i16)(top + q * (h + gap)), (i16)w, (i16)h}, GR[i].icon, GR[i].name, r.val, i == Q().g); }
  keys("Back", "Open", turn ? IC_UP : IC_LEFT, turn ? IC_DOWN : IC_RIGHT, 2);
}
static void firstPage() { // one question of the first setup: its drawing and what it is for, then the lines; turned, beside each other
  Set& q = Q(); const Step& s = asked(); const bool odd = q.first == W_CARD && hal_card_odd(); const char* say = odd ? "This card was made for a camera or a computer. Formatted, the X3 reads it; that empties it." : q.first == W_CARD ? "There is none in it. What you write is kept on one: put it in now or later." : s.say; if (q.l.n != lines()) q.l.sel = 0, q.l.set(lines(), row); const int skip = hal_card() ? 1 : 0; S48 at; at.num(q.first - (q.first > W_CARD ? skip : 0)).add(" of ").num(W_STEPS - 1 - skip); page(s.name, at, false); const Font& b = font(T_BODY);
  const auto top = [&](int y0, int y1) { const int th = para(G, 0, IN, 8, say, b, 1, A_MID, false), h = 96 + 32 + th, y = y1 ? y0 + (y1 - y0 - h) / 2 : y0; icon(s.icon, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, W, 96}, 0, 0, iconInk(s.icon, 96, W, 2 * y + 96)); para(G, y + 96 + 32, IN, 8, say, b, 1, A_MID); return y + h; };
  if (turn) { const int L = split(300); { Col c(0, L); top(TOP, KEYS); } Col c(L, W - L); const int h = lines() * rowHigh(1); q.l.draw(TOP + (KEYS - TOP - h) / 2); } else { const int h = lines() * rowHigh(1), y1 = KEYS - 24 - h; top(TOP, y1); q.l.draw(y1); }
  const Item& t = line(q.l.sel); keys("Back", t.n == 255 && t.kind == OPEN ? "Next" : t.kind == OPEN ? "Open" : "Change", IC_UP, IC_DOWN, S.seen ? 5 : 4);
}
static void listPage() {
  if (Q().first) { firstPage(); return; } Set& q = Q(); const Group& g = here(); if (q.l.n != lines()) q.l.set(lines(), row); const Item* t = g.it && lines() ? &line(q.l.sel) : nullptr; bool in = q.in;
  if (S.setLook == AS_TILES && !in) { tiles(); return; }
  if (turn && S.setLook != AS_TILES) { page(S.setLook == AS_CHAPTERS && q.chap ? HEADS[q.g / EACH].name : "Settings"); const int L = split(300); { Col c(0, L); faint = in ? 1 : 0; edge = slim = true; q.groups.draw(); edge = slim = false; } { Col c(L, W - L); faint = in ? 0 : 2; if (chapters()) q.al.sel = q.al.top = 0, q.al.set(EACH, inChap), q.al.draw(); else body(); } faint = 0; }
  else if (in) { page(g.name); body(); } else { page(S.setLook == AS_CHAPTERS && q.chap ? HEADS[q.g / EACH].name : "Settings"); q.groups.draw(); }
  if (!in) listKeys("Open", 2); else if (!t) keys("Back", Hint(), Hint(), Hint(), 1); else if (t->kind == TELL) listKeys(Hint()); else listKeys(t->kind == OPEN ? "Open" : t->kind == SWITCH ? (*t->v ? "Turn off" : "Turn on") : "Change");
}
static void chooser(const char* name, int i, int n, bool on, bool mine, bool say = true) { // a page out of several, looked at whole: its name and what OK does, over whatever is there
  const Font& f = F_b26; S96 s(name); s.add("  ").num(i + 1).add(" of ").num(n); if (turn) s.add(mine ? "  ·  OK changes it" : on ? "  ·  this one is on" : "  ·  OK takes it"); const int w = ink(s, f).r + 40, y = (turn ? H : KEYS) - 58;
  if (say) { rfill((W - w) / 2 - 6, y - 6, w + 12, 58, 20, 0); probeCover({(i16)((W - w) / 2 - 6), (i16)(y - 6), (i16)(w + 12), 58}); rfill((W - w) / 2, y, w, 46, R_CARD); putf({(i16)((W - w) / 2), (i16)y, (i16)w, 46}, s, f, 0, A_MID); } if (turn) return; probeCover(Rect(0, KEYS, W, H - KEYS)); keys("Back", mine ? "Change" : on ? "This one" : "Take it", IC_LEFT, IC_RIGHT);
}
void setDraw() {
  Set& q = Q(); switch (q.page_) {
    case P_LIST: listPage(); break;
    case P_LAST: { // what stays when it is off, as it will stand
      stand(turn, false); drawLast(q.face, true); const bool mine = q.face == S.last && (q.face == L_WORDS || q.face == L_FOUND); chooser(LAST[q.face], q.face, LASTS, q.face == S.last, mine); break; }
    case P_FACE: { // the face as it will stand; upright the keys stand over its foot, turned it is shown whole and the label says what OK does
      if (turn) stand(turn, false); drawLock(q.face, 0); chooser(FACE[q.face], q.face, FACES, S.face == q.face, q.face == F_OWN && S.face == F_OWN, q.face != F_PICTURE); break; }
    case P_OWN: ownDraw(); break; case P_BATT: battDraw(); break; case P_CARD: cardDraw(); break; case P_UPDATE: updDraw(); break; case P_ABOUT: page("About"); about_(); keys("Back", Hint(), Hint(), Hint(), 1); break;
    case P_CODE: { // it listens to every key, so none has a name here
      if (turn) stand(turn, false); page("Unlock keys"); const Font& b = font(T_BODY); const char *say = "Any of the six, in any order. It keeps curious people out, not thieves: the card can be taken out and read.", *head = q.twice ? "Once more" : "Press five keys"; const int foot = 58, bot = H - foot; int th = para(LG, 0, W - 2 * LG, 4, say, b, 1, A_MID, false), y = TOP + (bot - TOP - (96 + 36 + F_b40.cap + 36 + 28 + 36 + th)) / 2; icon(IC_KEYS, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, y, W, 96}, 0, 0, iconInk(IC_KEYS, 96, W, 2 * y + 96)); y += 96 + 36; putf({G, y, IN, F_b40.cap}, head, F_b40, 1, A_MID); y += F_b40.cap + 36;
      for (int i = 0; i < 5; i++) { int cx = W + (i - 2) * 96; if (i < q.got) disc(cx, 2 * y + 28, 28); else ring(cx, 2 * y + 28, 28, 2); } y += 28 + 36; para(LG, y, W - 2 * LG, 4, say, b, 1, A_MID); fill(0, bot, W, 2); putf({0, bot + 2, W, 56}, "Hold Back to leave it", F_b22, 1, A_MID); break; }
    case P_KEYS: page("Shortcuts"); q.al.draw(); listKeys(Hint()); break;
    case P_CATS: page("Categories"); q.cl.draw(); if (q.hand) keys("Cancel", "Drop", IC_UP, IC_DOWN, 4); else listKeys(q.cl.sel < S.catN ? "Open" : q.cl.sel == S.catN && S.catN < CAT_MAX ? "New" : "Undo", q.cl.sel < S.catN ? 2 : 0); break;
    case P_CAT: page(S.cats[q.cat]); q.al.draw(); listKeys(S.catOf[homeApp(q.al.sel)] == q.cat ? "Turn off" : "Turn on"); break;
    case P_NETS: { page("Networks"); if (!S.wifi) empty(IC_WIFIOFF, "Wi-Fi is off", "Press OK to switch it on."); else if (!q.nets) empty(IC_WIFI, "No network in reach", "Press OK to look again."); else q.nl.draw(); listKeys(!S.wifi ? "Turn on" : !q.nets ? "Look" : "Connect", q.nets ? 2 : 0, S.wifi && q.nets); break; }
    case P_REMOTE: { // the owner's computer presses the keys and sees the pages. Only a hand on the X3 turns it on
      page("Remote testing"); const int is = hal_remote(); os::wakeIn(2000); if (is < 0) { empty(IC_REMOTE, "No computer yet", "Connect it over the cable once. That gives the two a key that never goes through the air."); listKeys(Hint(), 0, false); break; }
      if (!remote::till) { empty(IC_REMOTE, "It is off", "Your computer can press the keys and see the pages. A Bluetooth keyboard rests meanwhile."); listKeys("Turn on", 0, false); break; }
      S48 t("On until "); t.add(till()); char at[20]; S96 l; if (is == 3) l.set("The computer is connected."); else if (is == 2 && hal_remote_at(at, sizeof at)) l.set("It waits for the computer, at ").add(at).ch('.'); else l.set("It looks for your network."); empty(IC_REMOTE, t, l); listKeys("Turn off", 0, false); break; }
    case P_KEYB: { // a keyboard that wants a number to be sure gets it here, large
      page("Keyboards"); os::reading(); /* waiting for a keyboard takes a while: it does not lock so soon */ int code = S.ble ? hal_ble_code() : -1; if (code >= 0) { const Font &F = F_b96, &t = font(T_TITLE), &b = font(T_BODY); S48 s; s.num(code, 6); int h = 96 + 36 + t.cap + 40 + F.cap + 40 + b.cap, y = TOP + (KEYS - TOP - h) / 2; icon(IC_KEYBOARD, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, y, W, 96}, 0, 0, iconInk(IC_KEYBOARD, 96, W, 2 * y + 96)); y += 96 + 36; putf({G, y, IN, t.cap}, "Type this on the keyboard", sized("Type this on the keyboard", IN, t), 1, A_MID); y += t.cap + 40; putf({G, y, IN, F.cap}, s, F, 1, A_MID); y += F.cap + 40; putf({G, y, IN, b.cap}, "and then its Enter key", b, 1, A_MID); os::wakeIn(1000); keys("Cancel", Hint(), Hint(), Hint()); break; }
      if (!S.ble) empty(IC_KEYBOARD, "Bluetooth is off", "Press OK to switch it on."); else { if (hal_ble_scan() != q.nets) lookKeyb(); if (!q.nets) empty(IC_KEYBOARD, "No keyboard in reach", "Switch it on, and hold its pairing key until its light blinks."); else q.nl.draw(); os::wakeIn(2000); } char n[34]; int b = q.nets ? hal_ble_found(q.nl.sel, n, sizeof n) : -1; listKeys(!S.ble ? "Turn on" : !q.nets ? "Look" : b >= 0 && b & 2 ? Hint() : "Connect", b >= 0 && b & 1 ? 2 : 0, S.ble && q.nets); break; }
  }
}
static void askWords(int what) { // what stands under the logo, or how to reach the owner
  if (what == L_WORDS) ask("Your words", S.words, false, [](const char* s) { S.words.set(s); S.last = L_WORDS; saveSettings(); }, false, 118); else ask("How to reach you", S.found, false, [](const char* s) { S.found.set(s); S.last = L_FOUND; saveSettings(); }, false, 118);
}
static void openItem(int what) {
  Set& q = Q(); switch (what) {
    case 255: welcomeGo(1); break; case O_FORMAT: q.page_ = P_CARD; cardOpen(); break; case O_LAST: q.face = S.last; q.page_ = P_LAST; break; case O_NAME: ask("Your name", S.name, false, [](const char* s) { S.name.set(s); saveSettings(); }, false, 30); break; case O_AGAIN: os::welcome(); break; case O_UPDATE: toUpdate(0); break; case O_ABOUT: q.page_ = P_ABOUT; break;
    case O_FACE: q.face = S.face; q.page_ = P_FACE; break; case O_OWN: q.page_ = P_OWN; ownOpen(); break; case O_CODE: if (S.codeN) confirm("Take the keys away?", "Power alone unlocks it then.", "Yes", [](int) { S.codeN = 0; saveSettings(); }); else { q.got = q.twice = 0; q.page_ = P_CODE; } break; case O_CITY: cityMenu("Your city", S.city, [](int i) { S.city = (u8)i; const u8 r = CITIES[i].rule; if (Q().first) S.h12 = S.sunday = r == 2, S.fahr = (r == 2 && !eq(CITIES[i].name, "Toronto")) || eq(CITIES[i].name, "Honolulu"); /* as people there have it */ saveSettings(); weather::load(); cal::refresh(); if (!Q().first) toast("Fetch now for its weather"); }); break;
    case O_CLOCK: { Clock c = now(); Date d = dateOf(c.day); S48 s; s.num(d.y, 4).ch('-').num(d.m, 2).ch('-').num(d.d, 2).ch(' ').num(c.h, 2).ch(':').num(c.m, 2); ask("Date and time", s, false, [](const char* s) { int y = toInt(s), m = len(s) > 6 ? toInt(s + 5) : 0, d = len(s) > 9 ? toInt(s + 8) : 0, h = len(s) > 12 ? toInt(s + 11) : -1, i = len(s) > 15 ? toInt(s + 14) : -1; if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > daysIn(y, m) || h < 0 || h > 23 || i < 0 || i > 59) { toast("Like this: 2026-12-30 18:05"); return; } timer::clock(); hal_set_utc(utcOf(daysOf(y, m, d), h * 60 + i)); timer::clock(); cal::refresh(); todo::refresh(); toast("The clock is set"); }); break; }
    case O_NETS: q.page_ = P_NETS; lookNets(); break; case O_FEEDS: newsSources(); break; case O_KEYB: q.page_ = P_KEYB; lookKeyb(); break; case O_REMOTE: q.page_ = P_REMOTE; break; case O_SHORT: q.page_ = P_KEYS; q.al.sel = q.al.top = 0; q.al.set(COUNT(SHORT), shortRow); break; case O_CATS: q.page_ = P_CATS; q.cl.sel = q.cl.top = 0; lookCats(); break; case O_HOME: confirm("Home as it was at first?", "Every app goes back to its place, and your widgets and icons too.", "Yes", [](int) { homeDefault(); memset(S.look, 0, sizeof S.look); saveSettings(); }); break; }
}
static bool keyFirst(Key k, Press p) {
  Set& q = Q(); if (k == K_BACK || k == K_LEFT) return p == P_REPEAT; if (k == K_RIGHT) { if (p != P_REPEAT) welcomeGo(1); return true; } if (k != K_OK) { q.l.key(k); return true; } if (p != P_SHORT) return true; const Item& t = line(q.l.sel); if (t.kind == OPEN) openItem(t.n); else change(t); return true;
}
static bool keyList(Key k, Press p) {
  if (Q().first) return keyFirst(k, p);
  Set& q = Q(); const Group& g = here(); const bool all = S.setLook == AS_TILES, aside = turn && !all; // turned, the side keys go from one half to the other
  if (!q.in) {
    if (k == K_OK && p == P_LONG) { static const char* const T[] = {"A list", "Tiles", "Chapters"}; static const u8 I[] = {IC_LIST, IC_GRID, IC_READ}; menu("Show settings as", T, 3, S.setLook, [](int i) { S.setLook = (u8)i; saveSettings(); Q().chap = false; standUp(); }, I); return true; }
    if (k == K_BACK || (aside && k == K_LEFT)) { if (S.setLook != AS_CHAPTERS || !q.chap) return k == K_LEFT; q.chap = false; standUp(); return true; }
    if (k == K_OK || (aside && k == K_RIGHT)) { if (chapters()) toGroup(q.g / EACH * EACH); else if (q.g == G_BATT) toBattery(); else if (q.g == G_CARD) q.page_ = P_CARD, cardOpen(); else q.in = true; return true; }
    const int was = q.g; if (all) { const bool one = turn ? k == K_UP || k == K_DOWN : k == K_LEFT || k == K_RIGHT; q.g = (u8)((q.g + GROUPS + (k == K_LEFT || k == K_UP ? -1 : 1) * (one ? 1 : EACH)) % GROUPS); } else { q.groups.key(k); const int s = q.groups.sel; q.g = (u8)(chapters() ? s * EACH : S.setLook == AS_CHAPTERS ? q.g / EACH * EACH + s : s / (EACH + 1) * EACH + s % (EACH + 1) - 1); } if (q.g != was) items(); return true;
  }
  if (k == K_BACK && q.only) return false; if (k == K_BACK || (aside && k == K_LEFT)) { q.in = q.only = false; standUp(); return true; } if (!g.it) return true; if (k != K_OK) { if (!aside || k != K_RIGHT) q.l.key(k); return true; } if (p == P_LONG) return true; const Item& t = line(q.l.sel); if (t.kind == OPEN) openItem(t.n); else if (t.kind != TELL) change(t); return true;
}
static bool byHand() { if (hal_by_hand()) return true; toast("Only by hand, on the X3"); return false; }
static void keyRemote() { // off at any time, on only by hand
  if (hal_remote() < 0) return; if (remote::till) { remote::stop(true); return; } if (!byHand()) return; static const char* const H[3] = {"4 hours", "8 hours", "12 hours"};
  menu("Turn it on for", H, 3, 0, [](int i) { if (byHand()) remote::start(4 * (i + 1)); });
}
bool setKey(Key k, Press p) {
  Set& q = Q(); if (q.page_ == P_LIST) return keyList(k, p);
  if (q.page_ == P_CODE) { if (p == P_REPEAT) return true; if (k == K_BACK && p == P_LONG) { q.page_ = P_LIST; return true; } static u8 now_[5]; now_[q.got++] = (u8)os::plain(k); if (q.got == 5) { q.got = 0; if (!q.twice) { memcpy(q.one, now_, 5); q.twice = 1; } else { q.page_ = P_LIST; if (!memcmp(q.one, now_, 5)) { memcpy(S.code, now_, 5); S.codeN = 5; saveSettings(); toast("From now on it asks for them"); } else toast("They were not the same"); } } return true; }
  if (q.page_ == P_BATT) { if (battKey(k, p)) return true; q.page_ = P_LIST; return !q.only; } if (q.page_ == P_CARD) { if (cardKey(k, p)) return true; q.page_ = P_LIST; return !q.only; } if (q.page_ == P_UPDATE) { if (updKey(k, p)) return true; q.page_ = P_LIST; return !q.only; }
  if (q.page_ == P_CATS) { keyCats(k, p); return true; } if (q.page_ == P_CAT) { keyIn(k); return true; }
  if (q.page_ == P_OWN) { if (ownKey(k, p)) return true; ownClose(); q.page_ = P_LIST; if (S.face != F_OWN) confirm("Use it?", "Your own face stands on the lock screen from now on.", "Yes", [](int) { S.face = F_OWN; saveSettings(); }); return true; }
  if (q.page_ == P_KEYS && k != K_BACK) { if (k != K_OK) q.al.key(k); return true; }
  if (k == K_BACK) { if (q.page_ == P_KEYB && hal_ble_code() >= 0) { hal_ble_pair(-1); return true; } q.page_ = P_LIST; return true; }
  if (q.page_ == P_FACE) { if (k == K_OK) { const bool on = S.face == q.face; S.face = (u8)q.face; saveSettings(); q.page_ = P_LIST; if (on && q.face == F_OWN) q.page_ = P_OWN, ownOpen(); } else q.face = (q.face + (k == K_LEFT || k == K_UP ? FACES - 1 : 1)) % FACES; return true; }
  if (q.page_ == P_LAST) { if (k != K_OK) q.face = (u8)((q.face + (k == K_LEFT || k == K_UP ? LASTS - 1 : 1)) % LASTS); else if ((q.face == L_WORDS && (S.last == L_WORDS || !S.words.n)) || (q.face == L_FOUND && (S.last == L_FOUND || !S.found.n))) askWords(q.face); else S.last = q.face, saveSettings(), q.page_ = P_LIST; return true; }
  if (q.page_ == P_REMOTE) { if (k == K_OK && p == P_SHORT) keyRemote(); return true; }
  if (q.page_ == P_NETS) { if (k != K_OK) { if (q.nets) q.nl.key(k); return true; } if (!S.wifi) { S.wifi = 1; saveSettings(); lookNets(); return true; } if (!q.nets) { lookNets(); return true; } char n[34]; int b = hal_network(q.nl.sel, n, sizeof n); if (b < 0) return true; net.set(n); if (p == P_LONG) { static const char* const it[2] = {"Look again", "Forget it"}; static const u8 ic[2] = {IC_REFRESH, IC_TRASH}; menu(n, it, 2, 0, [](int i) { if (i) hal_forget(net), toast("Forgotten"); lookNets(); }, ic); return true; } if ((b & 4) && !(b & 8)) ask("Password", "", false, [](const char* s) { join(s); }, true); else join(""); return true; }
  if (q.page_ == P_KEYB) { if (k != K_OK) { if (q.nets) q.nl.key(k); return true; } if (!S.ble) { bleSwitch(1); lookKeyb(); return true; } if (!q.nets) { lookKeyb(); return true; } char n[34]; int b = hal_ble_found(q.nl.sel, n, sizeof n); if (b < 0) return true; if (p == P_LONG) { if (b & 1) { static const char* const it[2] = {"Look again", "Forget it"}; static const u8 ic[2] = {IC_REFRESH, IC_TRASH}; menu(n, it, 2, 0, [](int i) { if (i) hal_ble_forget(Q().nl.sel), toast("Forgotten"); lookKeyb(); }, ic); } return true; } if (!(b & 2) && hal_ble_pair(q.nl.sel) < 0) toast("It doesn’t answer"); return true; }
  return true;
}
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_set"))) int t_set(int i) { static S96 n; if (!i) { Row r; const int s = Q().groups.sel; if (Q().in && here().it) r.title.set(line(Q().l.sel).name); else if (S.setLook == AS_TILES) r.title.set(here().name); else if (chapters()) chapRow(s, r); else if (S.setLook == AS_CHAPTERS) inChap(s, r); else headRow(s, r); n.set(r.title); } return i <= n.n ? (u8)n.s[i] : 0; } // the line that is chosen, by its name
#endif
