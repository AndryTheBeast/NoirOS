#include "hid.h"
namespace hid {
const char* const LAYOUT[LAYOUTS] = {"US", "US with accents", "UK", "Portuguese", "Spanish", "German", "French"};
// In the order of the USB numbers: a to z, 1 to 0, - = [ ] \ # ; ' ` , . / and the key beside the left Shift.
// \1 to \5 are marks that wait for their letter: acute, grave, circumflex, tilde, two dots.
static const char* const KEYS[LAYOUTS][2] = {
  {"abcdefghijklmnopqrstuvwxyz1234567890-=[]\\\\;'`,./\\", "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()_+{}||:\"~<>?|"},
  {"abcdefghijklmnopqrstuvwxyz1234567890-=[]\\\\;\1\2,./\\", "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%\3&*()_+{}||:\5\4<>?|"},
  {"abcdefghijklmnopqrstuvwxyz1234567890-=[]##;'`,./\\", "ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"£$%^&*()_+{}~~:@¬<>?|"},
  {"abcdefghijklmnopqrstuvwxyz1234567890'«+\1\4\4çº\\,.-<", "ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#$%&/()=?»*\2\3\3Çª|;:_>"},
  {"abcdefghijklmnopqrstuvwxyz1234567890'¡\2+ççñ\1º,.-<", "ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"·$%&/()=?¿\3*ÇÇÑ\5ª;:_>"},
  {"abcdefghijklmnopqrstuvwxzy1234567890ß\1ü+##öä\3,.-<", "ABCDEFGHIJKLMNOPQRSTUVWXZY!\"§$%&/()=?\2Ü*''ÖÄ°;:_>"},
  {"qbcdefghijkl,noparstuvzxyw&é\"'(-è_çà)=\3$**mù²;:!<", "QBCDEFGHIJKL?NOPARSTUVZXYW1234567890°+\5£µµM%\7./§>"}};
// with the right Alt: pairs of the US key and what it gives
static const char* const ALTGR_[LAYOUTS] = {"", "aác©dðeéiílømµnñoópöqär®sßtþuúwåyüzæ1¡2²3³4¤5€6¼7½8¾9‘0’-¥=×[«]»\\¬;¶'´,ç/¿", "aáeéiíoóuú4€\\\\`¦", "e€2@3£4§5€7{8[9]0}[\005]]", "e€1|2@3#4\0045€6¬[[]]\\}'{`\\", "e€mµq@2²3³7{8[9]0}-\\]~\001|", "e€2\0043#4{5[6|7\0028\\9^0@-]=}]¤"};
static u32 at(const char* s, int i) { u32 c = 0; while (i-- >= 0 && *s) c = utf8(s); return i < -1 || c ? c : 0; }
static int slot(int u) { return u >= 0x04 && u <= 0x27 ? u - 4 : u >= 0x2d && u <= 0x38 ? u - 0x2d + 36 : u == 0x64 ? 48 : -1; }
static u32 wait; static bool lock;
bool caps() { return lock; } void clear() { wait = 0; }
static u32 join(u32 mark, u32 c) { // the mark over its letter, 0 when there is no such letter
  static const char* const BASE[5] = {"aeiouycAEIOUYC", "aeiouAEIOU", "aeiouAEIOU", "aonAON", "aeiouyAEIOU"}; static const char* const OVER[5] = {"áéíóúýçÁÉÍÓÚÝÇ", "àèìòùÀÈÌÒÙ", "âêîôûÂÊÎÔÛ", "ãõñÃÕÑ", "äëïöüÿÄËÏÖÜ"};
  const char* b = BASE[mark - 1]; for (int i = 0; b[i]; i++) if ((u32)(u8)b[i] == c) return at(OVER[mark - 1], i); return 0;
}
static u32 alone(u32 mark) { static const u32 M[5] = {0xb4, '`', '^', '~', 0xa8}; return M[mark - 1]; }
Got letters(int u, int mods, int layout) {
  Got g = {{0, 0}, 0}; if (u == 0x39) { lock = !lock; return g; } if (layout < 0 || layout >= LAYOUTS) layout = 0; bool sh = mods & SHIFT, alt = layout && ((mods & ALTGR) || ((mods & CTRL) && (mods & ALT))); u32 c = 0; if (!alt && (mods & (CTRL | GUI | ALT | ALTGR))) return g;
  if (u >= 0x54 && u <= 0x63) { static const char PAD[] = "/*-+\n1234567890."; c = (u8)PAD[u - 0x54]; if (c == '\n') return g; } else if (u == 0x2c) c = ' ';
  else { int i = slot(u); if (i < 0) return g; if (alt) { u32 us = i == 48 ? 1 : at(KEYS[0][0], i); for (const char* p = ALTGR_[layout]; *p;) { u32 k = utf8(p), v = utf8(p); if (k == us) c = v; } if (!c) return g; if (sh) { if (c >= 0xe0 && c <= 0xfe) c -= 32; else if (c == 0xdf && layout == 1) c = 0xa7; else return g; } } else { u32 low_ = at(KEYS[layout][0], i), up = at(KEYS[layout][1], i); bool letter = (low_ >= 'a' && low_ <= 'z') || (low_ >= 0xe0 && low_ <= 0xfe && up + 32 == low_); c = sh != (lock && letter) ? up : low_; } }
  if (!c || c == 7) return g; if (c <= 5) { if (wait) { g.c[g.n++] = alone(wait); if (wait == c) { wait = 0; return g; } } wait = c; return g; }
  if (wait) { u32 m = wait, j = join(m, c); wait = 0; if (j) { g.c[g.n++] = j; return g; } if (layout == 1 && (m == 1 || m == 5)) g.c[g.n++] = m == 1 ? '\'' : '"'; else g.c[g.n++] = alone(m); if (c == ' ') return g; } // on the US keys ' and " stay what they are when no letter follows
  g.c[g.n++] = c; return g;
}
}
