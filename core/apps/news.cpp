// News: what is new, everything, what was kept, and the page to read it on.
#include "../reader.h"
#include "../pet.h"
#include "../qr.h"
using namespace ui;
struct News { List l; int tab, n, m; bool read, link, only; i8 whole; u32 at; u8 map[news::MAX]; Story s[news::MAX]; Reader r; int cur; Str<240> url; };
static News& N() { return os::mem<News>(); }
static const char* const TABS[3] = {"New", "All", "Kept"};
static void row(int i, Row& r) { const Story& s = N().s[N().map[i]]; r.title.set(s.title); r.lines = 6; /* a headline always stands there whole */ r.plain = s.flags & ST_READ && N().tab != 2; r.sub.add(s.src).add(" · ").add(fmtAgo(s.time)); if (N().tab != 2 && s.flags & ST_KEPT) r.val.set("Kept"); }
static void sift() { News& m = N(); m.m = 0; for (int i = 0; i < m.n; i++) if (m.tab || !(m.s[i].flags & ST_READ)) m.map[m.m++] = (u8)i; m.l.set(m.m, row); }
static void load() { News& m = N(); news::refresh(); m.n = news::load(m.s, news::MAX, m.tab == 2); m.at = news::at; news::pinned = news::slot; sift(); }
static void show(int i);
void newsOpen(int hash) { news::loadFeeds(); if (hash) for (int t = 1; t < 3; t++) { N().tab = t; load(); for (int i = 0; i < N().m; i++) if (N().s[N().map[i]].hash == (u32)hash) { N().l.sel = (i16)i; N().l.settle(1); N().only = true; show(i); return; } } N().tab = 0; load(); if (!N().m && N().n) { N().tab = 1; sift(); } }
void newsClose() { news::pinned = -1; news::held = 0; }
static void show(int i) {
  News& m = N(); m.cur = i; m.read = true; m.link = false; pet::earn(pet::B_READ); Story& s = m.s[m.map[i]]; S96 me(fmtRel(clockAt(S.city, s.time).day)); Clock c = clockAt(S.city, s.time); me.add(", ").add(fmtMin(c.h * 60 + c.m)); bool k = m.tab == 2; m.whole = (i8)(s.linkN ? news::hasWhole(s.hash) : -1); if (m.whole > 0) m.r.open(news::wholeFile(s.hash), 0, 1u << 30, true, s.src, s.title, me); else m.r.open(k ? news::keptFile(s.hash) : news::bodyFile(news::pinned < 0 ? news::slot : news::pinned) /* the one this list came from: a newer one may have come in meanwhile */, s.off, s.len, true, s.src, s.title, me); if (!(s.flags & ST_READ) && !k) { s.flags |= ST_READ; news::flag(s, ST_READ); }
}
static void sources();
static void feedRow(int i, Row& r) { if (i < news::nFeeds) { r.title.set(news::feeds[i].name); const int no = news::trouble(news::feeds[i]); r.sub.set(no == news::SILENT ? "Did not answer the last time" : no ? "Sent no stories the last time" : news::feeds[i].url.s); r.icon = IC_RSS; } else { r.title.set("Add a source"); r.icon = IC_PLUS; r.plain = true; } }
// addresses that anyone may read; each is a plain RSS or Atom feed
static const struct { const char *n, *u, *what; } KNOWN[] = {
  {"BBC News", "https://feeds.bbci.co.uk/news/rss.xml", "English, news"}, {"BBC World", "https://feeds.bbci.co.uk/news/world/rss.xml", "English, news"}, {"The Guardian", "https://www.theguardian.com/world/rss", "English, long articles"}, {"NPR", "https://feeds.npr.org/1001/rss.xml", "English, United States"}, {"Al Jazeera", "https://www.aljazeera.com/xml/rss/all.xml", "English, news"},
  {"Ars Technica", "https://feeds.arstechnica.com/arstechnica/index", "English, technology"}, {"The Verge", "https://www.theverge.com/rss/index.xml", "English, technology"}, {"Hacker News", "https://hnrss.org/frontpage", "English, links"}, {"Quanta Magazine", "https://www.quantamagazine.org/feed/", "English, science"}, {"NASA", "https://www.nasa.gov/feed/", "English, space"},
  {"Observador", "https://observador.pt/feed/", "Portuguese, news"}, {"RTP Notícias", "https://www.rtp.pt/noticias/rss", "Portuguese, news"}, {"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/portada", "Spanish, news"}, {"Le Monde", "https://www.lemonde.fr/rss/une.xml", "French, news"}, {"Tagesschau", "https://www.tagesschau.de/index~rss2.xml", "German, news"}};
static void knownRow(int i, Row& r) { if (i < COUNT(KNOWN)) { r.title.set(KNOWN[i].n); r.sub.set(KNOWN[i].what); for (int k = 0; k < news::nFeeds; k++) if (eq(news::feeds[k].url, KNOWN[i].u)) r.val.set("Added"); } else { r.title.set("Write an address"); r.icon = 0; r.plain = true; } }
static Str<200> newUrl;
static bool wait() { if (sync::busy()) toast("The news is still on its way"); return sync::busy(); } // it goes through the sources one by one: none may come or go under it
static void addFeed(const char* n, const char* u) { if (wait()) return; if (news::nFeeds >= news::FEEDS) { toast("Twelve sources is all it holds"); return; } for (int k = 0; k < news::nFeeds; k++) if (eq(news::feeds[k].url, u)) { toast("It is there already"); return; } toast(news::addFeed(n, u) ? "Added. Fetch to see it" : "The card can’t be written"); }
static void feedPick(int i) {
  if (i < news::nFeeds) { static int at; at = i; Str<120> t("Remove "); t.add(news::feeds[i].name).ch('?'); confirm(t, "Its stories go with the next fetch. What you kept stays.", "Remove", [](int) { if (wait()) return; const bool ok = news::dropFeed(at); sources(); if (!ok) toast("The list has changed, look again"); }); return; }
  pick("Add a source", COUNT(KNOWN) + 1, 0, knownRow, [](int k) { if (k < COUNT(KNOWN)) { addFeed(KNOWN[k].n, KNOWN[k].u); return; } ask("Address of the feed", "https://", false, [](const char* s) { newUrl.set(s); newUrl.trim(); if (!startsi(newUrl, "http") || newUrl.n < 12) { toast("That is no address"); return; } ask("What is it called?", "", false, [](const char* n) { addFeed(n, newUrl); }, false, 29); }, true, 199); });
}
static void sources() { news::loadFeeds(); pick("Sources", news::nFeeds + 1, 0, feedRow, feedPick); }
void newsSources() { sources(); }
static bool part() { News& m = N(); return !m.whole && m.s[m.map[m.cur]].len < 1500; } // only a summary, and nobody has asked its page yet
static void more() {
  News& m = N(); static const char* it[7]; static u8 ic[7]; static u8 act[7]; int n = 0; auto put = [&](const char* t, int i, int a) { it[n] = t; ic[n] = (u8)i; act[n++] = (u8)a; };
  if (m.read && m.whole < 1 && m.s[m.map[m.cur]].linkN) put("The whole article", IC_DOWNLOAD, 6); if (m.m) { bool k = m.s[m.map[m.read ? m.cur : m.l.sel]].flags & ST_KEPT; put(k ? "Don’t keep it any more" : "Keep it", IC_BOOKMARK, 0); if (m.read) { put("Text size", IC_TEXT, 1); put("Open on a phone", IC_QR, 2); } } if (!m.read) { put("Fetch now", IC_REFRESH, 3); if (m.tab == 0 && m.m) put("Mark all as read", IC_CHECK, 4); put("Sources", IC_RSS, 5); }
  menu(m.read ? "This story" : "News", it, n, 0, [](int i) { News& q = N(); switch (act[i]) {
    case 0: { Story& s = q.s[q.map[q.read ? q.cur : q.l.sel]]; bool on = !(s.flags & ST_KEPT); if (on && news::kept() >= news::MAX) { toast("60 are kept. Let one go first"); break; } if (!news::keep(s, on, news::pinned)) { toast("The card is full"); break; } s.flags ^= ST_KEPT; toast(on ? "Kept, also without Wi-Fi" : "Not kept any more"); if (q.tab == 2 && !on) { q.read = false; load(); } break; }
    case 1: { static const char* const SZ[4] = {"Small", "Normal", "Large", "Largest"}; menu("Text size", SZ, 4, S.readSize, [](int k) { S.readSize = (u8)k; saveSettings(); }); break; }
    case 2: q.url = news::linkOf(q.s[q.map[q.cur]], q.tab == 2, news::pinned); if (q.url.n) q.link = true; else toast("This story has no address"); break;
    case 3: sync::start(true); break; case 6: sync::article(q.s[q.map[q.cur]].hash); break; case 4: { Story none = {}; news::flag(none, ST_READ, true); load(); break; } default: sources(); } }, ic);
}
void newsDraw() {
  News& m = N(); if (!m.read && m.at != news::at && !ui::modal()) load(); /* never under a menu: it speaks of the story it was opened on */
  if (m.read && m.link) { page("On a phone"); extern void codePage(const char*, const char*, const char*); codePage(m.url, "Point the phone’s camera at it, and the story opens there.", "This address is too long for a code."); keys("Back", Hint(), Hint(), Hint()); return; }
  if (m.read && news::got && m.whole < 1 && news::got == m.s[m.map[m.cur]].hash) { news::got = 0; show(m.cur); } news::held = m.read && m.whole > 0 ? m.s[m.map[m.cur]].hash : 0; // it came in while its summary was being read
  if (m.read) { m.r.draw(); bool last = m.r.lastPage() && m.cur + 1 < m.m; keys("Back", part() ? "Whole" : "More", m.r.top() ? Hint() : Hint(IC_LEFT), last ? Hint("Next") : m.r.lastPage() ? Hint() : Hint(IC_RIGHT), part() ? 3 : 1); return; }
  S48 s; if (sync::busy()) s.set("fetching"); else if (news::at) s.set(fmtAgo(news::at)); page("News", s); int y = TOP + 16; tabs(y, TABS, 3, m.tab); y += (S.big ? 52 : 46) + 8;
  if (!m.m) { if (m.tab == 2) empty(IC_BOOKMARK, "Nothing kept", "Hold OK on a story to keep it here."); else if (!news::nFeeds) empty(IC_RSS, "No sources yet", "Hold OK and choose Sources to say where the news comes from."); else if (m.tab == 0 && news::at) empty(IC_NEWS, "Everything is read", "The next stories come by themselves."); else { int no = 0; for (int i = 0; i < news::nFeeds; i++) no += news::trouble(news::feeds[i]) != news::SPOKE; const bool all = no == news::nFeeds && !sync::busy(); empty(IC_NEWS, all ? "Nothing came" : "No stories yet", sync::busy() ? "They are on their way." : all ? news::nFeeds == 1 ? "Press OK to ask your source again." : "Press OK to ask your sources again." : "Press OK to fetch the first ones."); } }
  else m.l.draw(y); keys("Back", m.m ? "Read" : m.tab == 2 ? Hint() : !news::nFeeds ? Hint("Sources") : Hint("Fetch"), m.m ? Hint(IC_UP) : Hint(), m.m ? Hint(IC_DOWN) : Hint(), 7);
}
bool newsKey(Key k, Press p) {
  News& m = N(); if (m.read) {
    if (m.link) { m.link = false; return true; } if (k == K_BACK && m.only) return false; if (k == K_BACK) { m.read = false; int id = m.map[m.cur], was = m.m; if (m.tab == 0) { sift(); if (m.m < was && m.l.sel >= m.m) m.l.sel = (i16)hi(0, m.m - 1); m.l.settle(1); } else m.l.sel = (i16)m.cur; (void)id; return true; } if (k == K_OK) { if (part() && p != P_LONG) sync::article(m.s[m.map[m.cur]].hash); else more(); return true; }
    if ((k == K_RIGHT || k == K_DOWN) && m.r.lastPage()) { if (m.cur + 1 < m.m && p != P_REPEAT) { m.l.sel = (i16)(m.cur + 1); show(m.cur + 1); } return true; } return m.r.key(k);
  }
  if (k == K_LEFT || k == K_RIGHT) { m.tab = (m.tab + (k == K_LEFT ? 2 : 1)) % 3; m.l.sel = m.l.top = 0; load(); return true; } if (k == K_OK) { if (p == P_LONG) more(); else if (m.m) show(m.l.sel); else if (m.tab != 2) { if (news::nFeeds) sync::start(true); else sources(); } return true; }
  return m.l.key(k);
}
