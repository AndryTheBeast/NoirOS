// A whole article out of a web page. Most of a page is not the article: menus, adverts, lists of links. What is written in sentences
// stays, the rest goes. The page is read twice from the card: first to see where on it the article stands, then to write it down.
// So a page of any size needs a few hundred bytes, and a buffer that is borrowed.
#include "data.h"
namespace news {
namespace {
enum { K_LOOSE, K_PARA, K_HEAD, K_ITEM }; enum { S_ALL, S_MAIN, S_ART, S_BODY, S_JSON, SCOPES };
struct Span { Str<12> tag; int depth; void clear() { tag.clear(); depth = 0; } bool open(const char* t, bool begin) { if (depth) { if (eq(tag, t)) depth++; } else if (begin) { tag.set(t); depth = 1; } return depth; } bool shut(const char* t) { return depth && eq(tag, t) && !--depth; } };
bool among(const char* list, const char* w) { for (const char* p = list; *p;) { int n = 0; while (p[n] && p[n] != ' ') n++; bool same = true; for (int i = 0; same && i < n; i++) same = w[i] == p[i]; if (same && !w[n]) return true; p += n; while (*p == ' ') p++; } return false; }
// parts that never belong to the article, and the words in a part's name that say so
const char *const HARD = "nav footer aside svg iframe noscript template figure figcaption button select dialog audio video object canvas h1", *const BLOCK = "div section article main ul ol table tbody tr td th header dl dt dd hr pre address body center form details summary picture";
const char* const SOFT = "related newsletter newsletters cookie cookies consent comment comments share sharing sharebar social promo promos promotion advert adverts advertisement ad ads recommended recommendations recommendation recirc recirculation sidebar breadcrumb breadcrumbs byline bylines caption credit credits trending disclaimer popup modal banner toolbar subscribe signup tags teaser teasers toc copyright skip correction";
const char* const UNSEEN[] = {"visually-hidden", "visuallyhidden", "sr-only", "screen-reader", "screenreader", "a11y-hidden"}; // said to those who listen, never seen: "he wrote, external, on Monday"
const char* const EMPTY = "img br hr input meta link source wbr area base col embed param track";
struct Web {
  // reading its letters
  bool in, open, close, attrs, slash, note, raw, ent; char q, c1, c2; Str<14> tag, attr, rawTag; Str<160> val; Str<10> e; Letters u; int rawAt, key; u8 js; u32 hex; int hexN; bool isSoft, isBody, isUnseen;
  // where it stands
  Span hard, soft, body, unseen; int mainD, artD, quoteD, linkD, art; bool bold, item;
  // the piece of text being gathered
  char* b; int max, n, letters, linked, br; u8 kind; bool space, boldOut;
  // what the first reading found: with and without the parts whose name says they don't belong
  u32 L[2][SCOPES], artL[2]; int best[2];
  // the second reading
  bool second, useSoft; u8 scope; int out; u32 wrote; bool ok; Str<200> wait[2]; u32 seen[8]; int nSeen, items; bool lone; // items: how many in a row; lone: a short first one waits for a second, or it was no list
  const char* title; // wait: headings and short lines that count only when something follows them
  void begin(bool two) { in = open = close = attrs = slash = note = raw = ent = bold = item = space = boldOut = isSoft = isBody = isUnseen = false; q = 0; tag.clear(); attr.clear(); val.clear(); u.n = 0; rawAt = key = 0; js = 0; hard.clear(); soft.clear(); body.clear(); unseen.clear(); mainD = artD = quoteD = linkD = art = n = letters = linked = br = 0; kind = K_LOOSE; artL[0] = artL[1] = 0; second = two; wait[0].clear(); wait[1].clear(); nSeen = items = 0; lone = false; }
  bool ended() const { int k = n; while (k > 0 && (b[k - 1] <= 3 || b[k - 1] == '"' || b[k - 1] == ')' || b[k - 1] == '\'')) { if ((u8)b[k - 1] >= 0x80) break; k--; } if (k >= 3 && (u8)b[k - 3] == 0xe2 && (u8)b[k - 2] == 0x80 && ((u8)b[k - 1] == 0x9d || (u8)b[k - 1] == 0x99)) k -= 3; else if (k >= 2 && (u8)b[k - 2] == 0xc2 && (u8)b[k - 1] == 0xbb) k -= 2; while (k > 0 && b[k - 1] == ' ') k--; if (k < 1) return false; const char c = b[k - 1]; return c == '.' || c == '!' || c == '?' || c == ':' || (k >= 3 && (u8)c == 0xa6 && (u8)b[k - 2] == 0x80); }
  void write(const char* s, int k) { ok = ok && hal_write(out, s, k) == k; }
  bool here() const { return !(useSoft && soft.depth) && (scope == S_ALL || (scope == S_MAIN && mainD) || (scope == S_ART && artD && art == best[useSoft]) || (scope == S_BODY && body.depth)); }
  bool code(int k) const { int odd = 0; for (int i = 0; i < k; i++) if (find("{}[]=;<>|_\\", b[i]) >= 0) odd++; return odd * 14 > k; } // what a script says is no sentence
  void hold(int k, bool head) { if (wait[1].n) wait[0] = wait[1]; Str<200>& w = wait[wait[0].n ? 1 : 0]; w.clear(); if (head) w.ch(1); if (item) w.add("\xe2\x80\xa2 "), item = false; w.add(b, k); if (eq(w.s + head, title)) w.clear(); }
  void endPiece(bool json = false) { // the piece is whole: is it part of an article?
    if (boldOut) { b[n++] = 3; boldOut = false; } space = false; br = 0; const int k = n, l = letters, a = linked; b[k] = 0; letters = linked = 0; const bool end = l && ended(); n = 0; if (!l) return;
    if (kind == K_HEAD) { if (l <= 180 && 2 * a <= l && second && scope != S_JSON && here()) hold(k, true); return; } const bool para = kind == K_PARA || json || quoteD;
    if (kind == K_ITEM ? 2 * a > l : 10 * a > 7 * l) { wait[0].clear(); wait[1].clear(); return; } // only links: a heading over them goes with them
    const bool strong = k > 4 && b[0] == 2 && find(b, 3) == k - 1; if (kind == K_ITEM ? l < 3 : para ? l < (strong ? 4 : 25) && !end : l < 80 || 3 * a > l || !end) return; if (code(k)) return;
    if (!second) { if (json) { L[0][S_JSON] += (u32)l; L[1][S_JSON] += (u32)l; return; } for (int s = 0; s < (soft.depth ? 1 : 2); s++) { L[s][S_ALL] += (u32)l; if (mainD) L[s][S_MAIN] += (u32)l; if (artD) artL[s] += (u32)l; if (body.depth) L[s][S_BODY] += (u32)l; } return; }
    if (json ? scope != S_JSON : scope == S_JSON || !here()) return; if (wrote > 60000) return; const u32 h = hashOf(b); for (u32 x : seen) if (x == h) return; seen[nSeen++ & 7] = h;
    if (lone && kind != K_ITEM) wait[wait[1].n ? 1 : 0].clear(); lone = false; if (kind != K_ITEM) items = 0; else if (!items++ && l < 25 && !end) { hold(k, false); lone = true; return; }
    if (kind != K_ITEM && !item && !quoteD && l < 110 && !end) { if (wrote || strong) hold(k, false); return; }
    for (auto& w : wait) if (w.n) { if (wrote) write("\n\n", 2); write(w, w.n); wrote += (u32)w.n; w.clear(); } if (wrote) write("\n\n", 2); if (quoteD) write("\x04", 1); if (item) write("\xe2\x80\xa2 ", 4), item = false; write(b, k); wrote += (u32)k;
  }
  void letter(u32 c) {
    if (hard.depth || unseen.depth) return; if (c == 0xad || (c >= 0x200b && c <= 0x200f) || c == 0x2060 || c == 0xfeff) return; if (c <= ' ' || c == 160 || c == 0x2028 || c == 0x2029) { space = n > 0; return; }
    if (n > max - 16) { const u8 k = kind; endPiece(); kind = k; } const bool turn = bold != boldOut && kind != K_HEAD; if (turn && !bold) b[n++] = 3; if (space) b[n++] = ' ', space = false; if (turn && bold) b[n++] = 2; if (turn) boldOut = bold; br = 0; n += putUtf8(b + n, c); letters++; if (linkD > 0) linked++;
  }
  void named() { // an attribute is read: what does it say about this part?
    if (eq(attr, "itemprop")) { if (hasi(val, "articleBody")) isBody = true; } else if (eq(attr, "hidden") || (eq(attr, "aria-hidden") && eq(val, "true"))) isSoft = true;
    else if (eq(attr, "class") || eq(attr, "id") || eq(attr, "data-component") || eq(attr, "data-testid")) { Str<18> w; bool has = false; for (int i = 0; i <= val.n; i++) { const char c = val.s[i]; const bool up = c >= 'A' && c <= 'Z', let = up || (c >= 'a' && c <= 'z'); if ((!let || (up && i && val.s[i - 1] >= 'a' && val.s[i - 1] <= 'z')) && w.n) { if (!has && among(SOFT, w)) isSoft = true; has = among("has with without no", w); w.clear(); } if (let) w.ch(low(c)); } if (eq(attr, "class")) for (const char* u_ : UNSEEN) if (hasi(val, u_)) isUnseen = true; }
    attr.clear(); val.clear();
  }
  void tagDone() {
    const char* t = tag; const char h = t[0]; if (!h || h == '!' || h == '?') return; const bool none = among(EMPTY, t);
    if (!close && (eq(t, "script") || eq(t, "style") || eq(t, "textarea") || eq(t, "title"))) { raw = true; rawTag.set(t); rawAt = key = 0; js = 0; return; }
    if (eq(t, "br")) { if (++br > 1) { const u8 k = kind; endPiece(); kind = k; } else space = n > 0; return; }
    if (eq(t, "a")) { linkD = close ? 0 : 1; return; } if (eq(t, "b") || eq(t, "strong")) { bold = !close; return; }
    const auto isBlock = [](const char* t) { return (t[0] == 'h' && t[1] >= '2' && t[1] <= '6' && !t[2]) || eq(t, "p") || eq(t, "li") || eq(t, "blockquote") || among(HARD, t) || among(BLOCK, t); }; const bool head = h == 'h' && t[1] >= '2' && t[1] <= '6' && !t[2], block = isBlock(t); if (block && unseen.depth && !isBlock(unseen.tag)) unseen.clear(); /* never shut: it ends with its line */
    if (block) { endPiece(); bold = false; if (eq(t, "li") || eq(t, "article")) linkD = 0; kind = K_LOOSE; }
    if (!none && !slash) { // the parts that never belong, and those whose name says so
      if (close) { hard.shut(t); soft.shut(t); body.shut(t); unseen.shut(t); } else { unseen.open(t, isUnseen && !eq(t, "body") && !eq(t, "html") && !eq(t, "main") && !eq(t, "article")); hard.open(t, among(HARD, t)); soft.open(t, isSoft && !head && !eq(t, "body") && !eq(t, "html") && !eq(t, "main") && !eq(t, "article")); body.open(t, isBody); } }
    if (!block) return; if (eq(t, "main")) mainD = close ? 0 : 1; else if (eq(t, "article")) { if (!close) { if (!artD++) art++, artL[0] = artL[1] = 0; } else if (artD && !--artD) artEnd(); } else if (eq(t, "blockquote")) quoteD = close ? 0 : 1; else if (eq(t, "li")) item = !close;
    if (!close) kind = head ? K_HEAD : item ? K_ITEM : eq(t, "p") || eq(t, "pre") ? K_PARA : K_LOOSE;
  }
  void artEnd() { if (!second) for (int s = 0; s < 2; s++) if (artL[s] > L[s][S_ART]) L[s][S_ART] = artL[s], best[s] = art; }
  void script(char c) { // some pages carry the whole article a second time, for search engines: "articleBody": "..."
    static const char K[] = "\"articleBody\""; if (js == 0) { key = c == K[key] ? key + 1 : c == '"' ? 1 : 0; if (!K[key]) js = 1, key = 0; return; } if (js == 1) { if (c == '"') { js = 2; n = letters = linked = 0; kind = K_PARA; } else if (c != ':' && (u8)c > ' ') js = 0; return; }
    auto let = [&](u32 v) { if (v == '\n' || v == '\r') endPiece(true), kind = K_PARA; else letter(v); }; if (hexN) { const char d = low(c); hex = hex * 16 + (u32)(isDigit(d) ? d - '0' : d - 'a' + 10); if (!--hexN && (hex < 0xd800 || hex > 0xdfff)) let(hex); return; }
    if (js == 3) { js = 2; if (c == 'u') hexN = 4, hex = 0; else let(c == 'n' ? '\n' : c == 'r' ? '\r' : c == 't' ? ' ' : (u32)(u8)c); return; } if (c == '\\') { u.flush(let); js = 3; return; } if (c == '"') { u.flush(let); endPiece(true); js = 0; kind = K_LOOSE; return; } u.put(c, let);
  }
  void put(char c) {
    auto let = [&](u32 v) { letter(v); };
    if (raw) { const char w = low(c); const int k = rawAt; if (k == 0) rawAt = c == '<'; else if (k == 1) rawAt = c == '/' ? 2 : c == '<'; else if (k - 2 < rawTag.n) rawAt = w == rawTag.s[k - 2] ? k + 1 : c == '<'; else { if (c == '>') { raw = false; n = letters = linked = 0; } return; } if (eq(rawTag, "script")) script(c); return; }
    if (note) { if (c == '>' && c1 == '-' && c2 == '-') note = false; c2 = c1; c1 = c; return; }
    if (in) {
      if (q) { if (c == q) { q = 0; named(); } else val.ch(c); return; }
      if (open) { open = false; const char l = low(c); if (!((l >= 'a' && l <= 'z') || c == '/' || c == '!' || c == '?')) { in = false; letter('<'); put(c); return; } }
      if (c == '>') { if (attr.n) { if (attr.s[attr.n - 1] == '=') attr.s[--attr.n] = 0; named(); } in = false; tagDone(); return; }
      if (attrs) { if (c == '"' || c == '\'') { if (attr.n && attr.s[attr.n - 1] == '=') attr.s[--attr.n] = 0; q = c; val.clear(); return; } if ((u8)c <= ' ') { if (attr.n && attr.s[attr.n - 1] != '=') named(); return; } slash = c == '/'; if (c == '/') return; const int at = find(attr, '='); if (at >= 0) { val.clear(); val.ch(c); attr.s[attr.n = at] = 0; valBare = true; return; } if (valBare) { val.ch(c); return; } attr.ch(low(c)); return; }
      if ((u8)c <= ' ') { attrs = true; attr.clear(); val.clear(); valBare = false; return; } if (c == '/') { if (!tag.n) close = true; else slash = true; return; } tag.ch(low(c)); if (eq(tag, "!--")) in = false, note = true, c1 = c2 = 0; return; }
    if (ent) { if (c == ';') { ent = false; const u32 v = entity(e); if (v) letter(v); else { letter('&'); for (const char* p = e; *p;) letter(utf8(p)); letter(';'); } return; } if (e.n < 9 && (u8)c > ' ' && c != '<' && c != '&') { e.ch(c); return; } ent = false; letter('&'); for (const char* p = e; *p;) letter(utf8(p)); }
    if (c == '<') { u.flush(let); in = open = true; close = attrs = slash = isSoft = isBody = isUnseen = valBare = false; q = 0; tag.clear(); attr.clear(); val.clear(); return; } if (c == '&') { u.flush(let); ent = true; e.clear(); return; } u.put(c, let);
  }
  bool valBare;
};
bool readAll(Web& w, const char* page) { int h = hal_open(page, 0); if (h < 0) return false; char b[512]; int n; while ((n = hal_read(h, b, sizeof b)) > 0) for (int i = 0; i < n; i++) w.put(b[i]); hal_close(h); w.endPiece(); if (w.artD) w.artD = 0, w.artEnd(); return n == 0; }
}
// gives how many letters it wrote; 0 when the page holds no article
int article(const char* page, const char* to, const char* title, char* room, int size) {
  Lent<Web> lent_; Web& w = lent_.t; w.b = room; w.max = size; w.title = title; memset(w.L, 0, sizeof w.L); w.best[0] = w.best[1] = 0; w.scope = S_ALL; w.useSoft = false; w.wrote = 0; w.ok = true; memset(w.seen, 0, sizeof w.seen); w.begin(false); if (!readAll(w, page)) return 0;
  const int s = w.L[1][S_ALL] * 2 >= w.L[0][S_ALL] || w.L[0][S_ALL] < 600; /* nearly all of it in parts that say they don't belong: then the names mean something else here */ const u32* L = w.L[s]; w.useSoft = s; u32 is = L[S_ALL]; if (!is && !L[S_JSON]) return 0; if (L[S_MAIN] * 5 >= is * 2) w.scope = S_MAIN, is = L[S_MAIN]; if (L[S_ART] * 2 >= is && L[S_ART]) w.scope = S_ART, is = L[S_ART]; if (L[S_BODY] * 2 >= is && L[S_BODY]) w.scope = S_BODY, is = L[S_BODY]; if (L[S_JSON] > is * 3) w.scope = S_JSON, is = L[S_JSON];
  Str<100> t(to); t.add(".new"); w.out = hal_open(t, 1); if (w.out < 0) return 0; w.begin(true); w.ok = readAll(w, page) && w.ok; w.ok = hal_close(w.out) >= 0 && w.ok; if (!w.ok || !w.wrote) { hal_remove(t); return 0; } hal_remove(to); return hal_rename(t, to) >= 0 ? (int)is : 0;
}
}
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_article"))) int t_article() { static char room[12000]; return news::article("/page.html", "/article.txt", "", room, sizeof room); }
#endif
