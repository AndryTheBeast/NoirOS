// A picture made ready for the glass: read by core/decode.cpp, brought to its size in true light, given a little sharpness, and then
// spread over the grays the glass really has. What makes it smooth is that last step: every dot takes one of the two grays nearest to its
// own tone, and what it is wrong by goes on to its neighbours in shares that depend on the tone, so that no pattern shows.
// It needs about 15 KB beside the page's own memory. On the way the picture lies on the card, one byte for each dot.
#include "shell.h"
#include "gen/tones.inc"
namespace pic {
struct Job { // one size of the picture, while its rows come in
  int dw, dh, h; i64 sx, sy, sw, sh; i32 x0, dx, lx, y0, dy, ly; // the part of the file, in 65536ths of a dot; then where the first dot begins, how far it is to the next, and how much each takes in
  int i, j; u32 acc; u16 last; u32 hist[256]; u16 line[PH], prev[PH]; u32 sum[PH];
};
struct Mix { u8 row[3][PH]; i16 err[2][PH + 2]; u16 light[256]; u8 low[256], share[256], level[256]; };
union Both { Job job[2]; Mix mix; }; static_assert(sizeof(Both) <= BIGROOM); static Both& B_ = *(Both*)bigRoom; static int jobs; static bool begun, full;
static const char* const DOTS[2] = {"/x3os/dots0.tmp", "/x3os/dots1.tmp"};
static u8 toByte(u32 v) { int a = 0, b = 255; while (a < b) { const int m = (a + b) >> 1; if (LIN[m] < v) a = m + 1; else b = m; } return (u8)(a && v - LIN[a - 1] < LIN[a] - v ? a - 1 : a); }
static void rowOut(Job& J, u32 w) { static u8 o[PH]; for (int x = 0; x < J.dw; x++) J.hist[o[x] = toByte(J.sum[x] / w)]++; if (hal_write(J.h, o, J.dw) != J.dw) full = true; }
static void begin() { // now it is known how much smaller the rows come
  begun = true; for (int k = 0; k < jobs; k++) { Job& J = B_.job[k]; const int s = img::less; J.dx = (i32)(J.sw / J.dw / s); J.dy = (i32)(J.sh / J.dh / s); J.lx = hi(J.dx, 65536); J.ly = hi(J.dy, 65536); J.x0 = (i32)(J.sx / s) + J.dx / 2 - J.lx / 2; J.y0 = (i32)(J.sy / s) + J.dy / 2 - J.ly / 2; }
}
static constexpr i32 FAR = 2147483647;
static void piece(int y, int x, const u8* p, int n, bool end) {
  if (!begun) begin(); for (int k = 0; k < jobs; k++) { Job& J = B_.job[k]; if (J.j >= J.dh) continue;
    for (int q = 0; q < n && J.i < J.dw; q++) { // across. Each dot of the glass takes in what lies under it; the first and the last that come reach out as far as is asked
      const int at = x + q; const i32 a = at == img::fromX ? -FAR : at * 65536, b = at == img::toX - 1 ? FAR : (at + 1) * 65536; const u32 v = LIN[p[q]];
      while (J.i < J.dw) { const i32 l = J.x0 + J.i * J.dx, r = l + J.lx; if (l >= b) break; J.acc += (u32)((lo(b, r) >> 8) - (hi(a, l) >> 8)) * v; if (r > b) break; J.line[J.i++] = (u16)(J.acc / (u32)((r >> 8) - (l >> 8))); const i32 l2 = l + J.dx; J.acc = l2 < a ? (u32)((a >> 8) - (l2 >> 8)) * J.last : 0; }
      J.last = (u16)v; }
    if (!end) continue; J.i = 0; J.acc = 0; const i32 a = y == img::fromY ? -FAR : y * 65536, b = y == img::toY - 1 ? FAR : (y + 1) * 65536; // and down, the same
    while (J.j < J.dh) { const i32 l = J.y0 + J.j * J.dy, r = l + J.ly; if (l >= b) break; const u32 w = (u32)((lo(b, r) >> 8) - (hi(a, l) >> 8)); for (int c = 0; c < J.dw; c++) J.sum[c] += w * J.line[c]; if (r > b) break; rowOut(J, (u32)((r >> 8) - (l >> 8))); J.j++; const i32 l2 = l + J.dy; const u32 w2 = l2 < a ? (u32)((a >> 8) - (l2 >> 8)) : 0; for (int c = 0; c < J.dw; c++) J.sum[c] = w2 * J.prev[c]; }
    if (J.dy < 65536) memcpy(J.prev, J.line, (__SIZE_TYPE__)(2 * J.dw)); }
}
// ---- from bytes to the glass's own grays
struct Cut { int dw, dh, lo_, hi_; Point at, across, down; bool plain; int w, h; }; // where its first dot stands on the glass, and which way it goes from there. w, h: a widget's, in black and white alone, else 0. plain: every dot is one of the glass's grays already and stays what it is
static bool spread(const char* from, const Cut& c, int out) {
  Mix& M = B_.mix; u16 T[16]; int n = hal_tones(T); if (c.w) T[1] = T[n - 1], n = 2; int planes = 0; while (1 << planes < n) planes++; const u8 head[4] = {'X', '3', 'G', (u8)planes}; if (hal_write(out, head, 4) != 4) return false;
  // a tone that is as good as one of the grays becomes that gray: one lonely dot among thousands is dirt, not a tone
  auto calm = [](int f) { return f < 200 ? 0 : f < 600 ? (f - 200) * 3 / 2 : f; };
  for (int v = 0; v < 256; v++) { int w = LIN[v], k = 0; while (k < n - 2 && w >= T[k + 1]) k++; const int gap = T[k + 1] - T[k]; int f = clamp((int)((i64)(w - T[k]) * 16384 / gap), 0, 16384); f = f < 8192 ? calm(f) : 16384 - calm(16384 - f); w = T[k] + (int)((i64)f * gap / 16384); f = f * 255 / 16384; M.light[v] = (u16)(w >> 2); M.low[v] = (u8)k; M.share[v] = (u8)(f > 127 ? 255 - f : f); M.level[v] = (u8)clamp((v - c.lo_) * 255 / (c.hi_ - c.lo_), 0, 255); }
  for (int bit = 0; bit < planes; bit++) { memset(gfx::fb, gfx::dark ? 0xff : 0, PBYTES); memset(M.err, 0, sizeof M.err); const int h = hal_open(from, 0); if (h < 0) return false; bool ok = true;
    auto read = [&](int y) { u8* r = M.row[y % 3]; ok = ok && hal_read(h, r, c.dw) == c.dw; for (int x = 0; x < c.dw; x++) r[x] = M.level[r[x]]; }; read(0); if (c.dh > 1) read(1);
    for (int y = 0; y < c.dh && ok; y++) {
      const u8 *u = M.row[hi(0, y - 1) % 3], *r = M.row[y % 3], *d = M.row[lo(c.dh - 1, y + 1) % 3]; i16 *e = M.err[y & 1] + 1, *f = M.err[~y & 1] + 1; memset(f - 1, 0, sizeof M.err[0]); const int dir = y & 1 ? -1 : 1;
      const auto dot = [&](int x, int dark) { const int gx = c.at.x + x * c.across.x + y * c.down.x, gy = c.at.y + x * c.across.y + y * c.down.y; u8& o = gfx::fb[gy * PSTRIDE + (gx >> 3)]; const u8 m = (u8)(0x80 >> (gx & 7)); if (dark >> bit & 1) o |= m; else o &= (u8)~m; };
      if (c.plain) for (int x = 0; x < c.dw; x++) dot(x, n - 1 - (r[x] * (n - 1) + 127) / 255); else
      for (int k = 0; k < c.dw; k++) { const int x = dir > 0 ? k : c.dw - 1 - k, l = hi(0, x - 1), g = lo(c.dw - 1, x + 1), soft = u[l] + 2 * u[x] + u[g] + 2 * (r[l] + 2 * r[x] + r[g]) + d[l] + 2 * d[x] + d[g];
        const int v = clamp(r[x] + (((16 * r[x] - soft) * 154 + 2048) >> 12), 0, 255), q = M.low[v], a = T[q] >> 2, b = T[q + 1] >> 2, w = M.light[v] + e[x], top = 2 * (w - a) > b - a, er = clamp(w - (top ? b : a), -16383, 16383), s = M.share[v], e0 = (er * DIFF[0][s]) >> 8, e1 = (er * DIFF[1][s]) >> 8;
        e[x + dir] = (i16)(e[x + dir] + e0); f[x - dir] = (i16)(f[x - dir] + e1); f[x] = (i16)(f[x] + er - e0 - e1);
        dot(x, n - 1 - q - top); }
      if (y + 2 < c.dh) read(y + 2);
    }
    hal_close(h); if (c.w) for (int y = 0, b = (c.w + 7) / 8; y < c.h && ok; y++) ok = hal_write(out, gfx::fb + y * PSTRIDE, b) == b; else ok = ok && hal_write(out, gfx::fb, PBYTES) == PBYTES; if (!ok) return false; }
  return true;
}
// Xteink's own pictures in four grays lie in the same two layers as ours, only standing on their side. One as large as the glass goes over as it is, in a moment
static bool straight(const char* from, const char* to) {
  static u8 col[PH / 8]; const u8 head[4] = {'X', '3', 'G', 2}; const int a = hal_open(from, 0), b = hal_open(to, 1); bool ok = a >= 0 && b >= 0 && hal_write(b, head, 4) == 4; if (ok) hal_seek(a, img::XHEAD);
  for (int p = 0; p < 2 && ok; p++) { memset(gfx::fb, 0, PBYTES);
    for (int x = PW - 1; x >= 0 && ok; x--) { ok = hal_read(a, col, sizeof col) == (int)sizeof col; const u8 m = (u8)(0x80 >> (x & 7)); u8* o = gfx::fb + (x >> 3); for (const u8 c : col) for (int i = 7; i >= 0; i--, o += PSTRIDE) if (c >> i & 1) *o |= m; }
    ok = ok && hal_write(b, gfx::fb, PBYTES) == PBYTES; }
  if (a >= 0) hal_close(a); if (b >= 0) ok = hal_close(b) >= 0 && ok; if (!ok) hal_remove(to); return ok;
}
struct Goal { const char* to; bool wide; int high; bool cover; int across; }; // high: of the part of the page that holds it. across: how wide a widget is, else 0: the whole page
static img::Why make_(const char* from, const Goal* g, int n) {
  img::Info I; { const img::Why w = img::look(from, I); if (w) return w; } hal_mkdir(BASE); if (u16 T[16]; n > 0 && !g[n - 1].wide && g[n - 1].high == PH && I.kind == img::K_XTH && I.w == PW && I.h == PH && hal_tones(T) == 4) { if (!straight(from, g[n - 1].to)) return img::CARD; if (!--n) return img::FINE; } const bool lies = I.turned >= 5; const int vw = lies ? I.h : I.w, vh = lies ? I.w : I.h; jobs = 0; begun = full = false; int most = 8; img::Need N = {I.w, 0, I.h, 0, 1}; Cut cut[2];
  for (int k = 0; k < n; k++) { Job& J = B_.job[k]; memset(&J, 0, sizeof J); J.h = -1; const int W = g[k].across ? g[k].across : g[k].wide ? PH : PW, H = g[k].high; cut[k].w = g[k].across; cut[k].h = H; const bool broad = (i64)vw * H > (i64)vh * W; int dw = W, dh = H; i64 sw = (i64)vw << 16, sh = (i64)vh << 16;
    if (g[k].cover) { if (broad) sw = sh * W / H; else sh = sw * H / W; } else { if (broad) dh = hi(1, (int)((i64)vh * W / vw)); else dw = hi(1, (int)((i64)vw * H / vh)); if (dw > 2 * vw) dw = 2 * vw, dh = 2 * vh; }
    J.sw = lies ? sh : sw; J.sh = lies ? sw : sh; J.sx = (((i64)I.w << 16) - J.sw) / 2; J.sy = (((i64)I.h << 16) - J.sh) / 2; J.dw = lies ? dh : dw; J.dh = lies ? dw : dh; while (most > 1 && (J.sw < ((i64)J.dw << 16) * most || J.sh < ((i64)J.dh << 16) * most)) most >>= 1;
    N.x0 = lo(N.x0, (int)(J.sx >> 16)); N.y0 = lo(N.y0, (int)(J.sy >> 16)); N.x1 = hi(N.x1, (int)((J.sx + J.sw + 65535) >> 16)); N.y1 = hi(N.y1, (int)((J.sy + J.sh + 65535) >> 16));
    const int ox = (W - dw) / 2, oy = (H - dh) / 2, t = I.turned; auto spot = [&](int x, int y) { const int a = t == 2 || t == 3 ? dw - 1 - x : t == 5 || t == 8 ? y : t == 6 || t == 7 ? dw - 1 - y : x, b = t == 3 || t == 4 ? dh - 1 - y : t == 5 || t == 6 ? x : t == 7 || t == 8 ? dh - 1 - x : y; return g[k].wide ? Point{PW - 1 - oy - b, ox + a} : Point{ox + a, oy + b}; }; // as the camera was held, and as the page stands
    cut[k].at = spot(0, 0); const Point r = spot(1, 0), d = spot(0, 1); cut[k].plain = I.ready && J.sw == (i64)J.dw << 16 && J.sh == (i64)J.dh << 16 && !((J.sx | J.sy) & 65535); cut[k].across = {r.x - cut[k].at.x, r.y - cut[k].at.y}; cut[k].down = {d.x - cut[k].at.x, d.y - cut[k].at.y}; }
  N.most = most; img::Why w = img::FINE; for (int k = 0; k < n && !w; k++) { B_.job[k].h = hal_open(DOTS[k], 1); if (B_.job[k].h < 0) w = img::CARD; } jobs = n; if (!w) w = img::read(from, N, piece); jobs = 0; if (full) w = img::CARD;
  for (int k = 0; k < n; k++) { Job& J = B_.job[k]; if (J.h >= 0 && hal_close(J.h) < 0 && !w) w = img::CARD; if (!w && J.j < J.dh) w = img::BROKEN;
    cut[k].dw = J.dw; cut[k].dh = J.dh; int a = 0, b = 255; const u32 few = (u32)(J.dw * J.dh / 200); for (u32 s = 0; a < 255 && (s += J.hist[a]) < few;) a++; for (u32 s = 0; b > 0 && (s += J.hist[b]) < few;) b--; cut[k].lo_ = cut[k].plain ? 0 : lo(a, 64); cut[k].hi_ = cut[k].plain ? 255 : hi(b, 178); } // the darkest and the lightest of it become black and white, but never much more than they were
  for (int k = 0; k < n; k++) { if (!w) { const int out = hal_open(g[k].to, 1); bool ok = out >= 0 && spread(DOTS[k], cut[k], out); if (out >= 0) ok = hal_close(out) >= 0 && ok; if (!ok) w = img::CARD, hal_remove(g[k].to); } if (hal_stat(DOTS[k]) == 0) hal_remove(DOTS[k]); }
  return w;
}
static img::Why make(const char* from, const Goal* g, int n) { if (!news::aside()) return img::CARD; const img::Why w = make_(from, g, n); news::back(); return w; }
img::Why toView(const char* from) { const Goal g = {VIEW, gfx::turn != 0, gfx::turn ? PW : PH, false}; return make(from, &g, 1); }
img::Why toLock(const char* from) { static const Goal g[2] = {{LOCK, false, LOCKH, true}, {LOCKW, true, LOCKHW, true}}; return make(from, g, 2); }
img::Why toOwn(const char* from) { static const Goal g[2] = {{OWNW, true, PW, true}, {OWN, false, PH, true}}; /* the upright one last: it may go over straight */ return make(from, g, 2); }
img::Why toLast(const char* from) { static const Goal g[2] = {{OFFW, true, PW, true}, {OFF, false, PH, true}}; return make(from, g, 2); }
img::Why toWidget(const char* from) { static const Goal g[2] = {{WID, false, WIDH, true, WIDW}, {WIDL, false, WIDH, true, WIDLW}}; return make(from, g, 2); }
const char* why(img::Why w) {
  switch (w) { case img::WEBP: return "It is a WebP picture. The X3 opens JPG, PNG, GIF and BMP."; case img::HEIC: return "It is a HEIC picture, as an iPhone takes them. The X3 opens JPG, PNG, GIF and BMP."; case img::BROKEN: return "The file is damaged, or only a part of it was copied."; case img::WIDE: return "It has more dots side by side than the X3’s memory holds. Saved smaller, it opens."; case img::STRANGE: return "It is saved in a way that hardly any program uses. Saved once more as an ordinary JPG, it opens."; case img::CARD: return "The card is full, or it doesn’t answer."; case img::LOCKED: return "Xteink has locked this wallpaper, so that only their own system opens it. The same picture as a JPG or PNG opens here."; default: return "This is no picture the X3 knows. It opens JPG, PNG, GIF, BMP and Xteink’s XTH."; }
}
}
