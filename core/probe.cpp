// Doors for the tests only (X3_PROBE): single functions, called from Node with strings in one buffer.
#ifdef X3_PROBE
#include "shell.h"
#include "qr.h"
static char buf[4096]; static int out(const char* s) { int n = len(s); memmove(buf, s, n + 1); return n; }
#define OUT(n) extern "C" __attribute__((export_name(#n)))
OUT(t_buf) char* t_buf() { return buf; }
OUT(t_offset) int t_offset(int city, u32 utc) { return offsetOf(city, utc); }
OUT(t_cities) int t_cities() { return CITY_N; }
OUT(t_city) int t_city(int i) { return out(CITIES[i].name); }
OUT(t_days) int t_days(int y, int m, int d) { return daysOf(y, m, d); }
OUT(t_date) int t_date(int z) { Date d = dateOf(z); return d.y * 10000 + d.m * 100 + d.d; }
OUT(t_utcof) u32 t_utcof(int city, int day, int minute) { u8 was = S.city; S.city = (u8)city; u32 v = utcOf(day, minute); S.city = was; return v; }
OUT(t_qr) int t_qr() { int n; return qrMake(buf, &n) ? n : 0; }
OUT(t_qrat) int t_qrat(int x, int y) { return qrAt(x, y); }
OUT(t_bars) int t_bars(int ean) { gfx::clear(); return barsDraw(buf, ean, W / 2, 100, W - 24, 100); }
OUT(t_width) int t_width(int f) { static const Font* const F[] = {&F_b18, &F_r22, &F_b22, &F_r26, &F_b26, &F_r30, &F_b30, &F_r34, &F_b34, &F_b40, &F_b56}; Ink k = gfx::ink(buf, *F[f]); return k.r - k.l; }
OUT(t_print) int t_print(int f, int what) { // a word on an empty page, its baseline at 400; the numbers of its font
  static const Font* const F[] = {&F_b18, &F_r22, &F_b22, &F_r26, &F_b26, &F_r30, &F_b30, &F_r34, &F_b34, &F_b40, &F_l40, &F_b56, &F_l72, &F_b96, &F_l176, &F_b176, &F_b300, &F_b340}; if (f >= COUNT(F)) return -1; const Font& t = *F[f];
  if (!what) { gfx::clear(); gfx::text(buf, 60, 400, t); } return what == 1 ? t.cap : what == 2 ? t.xh : what == 3 ? t.asc : what == 4 ? t.desc : what == 5 ? gfx::glyph(t, (u8)buf[0]) != nullptr : t.size; }
OUT(t_fit) int t_fit(int f, int max) { static const Font* const F[] = {&F_b18, &F_r22, &F_b22, &F_r26, &F_b26}; return gfx::fit(buf, *F[f], max); }
OUT(t_name) int t_name() { static char c[400]; memcpy(c, buf, lo(len(buf) + 1, 399)); return out(fileName(c)); }
OUT(t_size) int t_size(u32 b) { return out(fmtSize(b)); }
OUT(t_temp) int t_temp(int t) { return out(fmtTemp(t)); }
OUT(t_arena) u8* t_arena() { return os::arena; }
OUT(t_heap) int t_heap() { return (int)__builtin_wasm_memory_size(0); }
OUT(t_trim) int t_trim() { static Str<12> s; s.clear(); s.add(buf); return out(s); }
#include "hid.h"
#include "shell.h"
static int dumpH; static void dumpRow(int, int, const u8* p, int n, bool) { hal_write(dumpH, p, n); }
OUT(t_decode) int t_decode(int most, int x0, int x1, int y0, int y1) { hal_mkdir("/x3os"); dumpH = hal_open("/x3os/dump.raw", 1); static Str<200> path; path.set(buf); img::Info i; img::Why w = img::look(path, i); if (!w) w = img::read(path, {x0, x1, y0, y1, most}, dumpRow); hal_close(dumpH); return w; }
OUT(t_dims) int t_dims(int k) { static img::Info i; if (k == 0) return img::look(buf, i); return k == 1 ? i.w : k == 2 ? i.h : k == 3 ? i.turned : k == 4 ? img::less : k == 5 ? img::toX - img::fromX : img::toY - img::fromY; }
OUT(t_letters) int t_letters(int usage, int mods, int layout) { if (usage < 0) { hid::clear(); return 0; } hid::Got g = hid::letters(usage, mods, layout); return (int)(g.n ? g.c[0] : 0) | (int)(g.n > 1 ? g.c[1] : 0) << 16; }
#endif
