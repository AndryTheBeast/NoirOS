#include "hidmap.h"
void HidMap::read(const u8* d, int len) {
  n = 0; ids = false; struct { u32 page, size, count; int low; u8 id; } g = {0, 0, 0, 0, 0}, kept = g; struct { u8 id; u16 bit; } at[10] = {}; int nAt = 1; u32 use[8], lowest = 0; int nUse = 0; bool range = false;
  for (int i = 0; i < len;) {
    const u8 h = d[i++]; if (h == 0xfe) { if (i >= len) return; i += 2 + d[i]; continue; } const int s = (h & 3) == 3 ? 4 : h & 3; if (i + s > len) return; u32 v = 0; for (int k = 0; k < s; k++) v |= (u32)d[i + k] << (8 * k); const int sv = s == 1 ? (i8)v : s == 2 ? (i16)v : (int)v; i += s;
    switch (h & 0xfc) {
      case 0x04: g.page = v; break; case 0x14: g.low = sv; break; case 0x74: g.size = v; break; case 0x94: g.count = v; break; case 0xa4: kept = g; break; case 0xb4: g = kept; break;
      case 0x84: g.id = (u8)v; ids = true; break; case 0x08: if (nUse < COUNT(use)) use[nUse++] = v; break; case 0x18: lowest = v; range = true; break;
      case 0x80: { if (g.size > 32 || g.count > 4096) return; /* no keyboard's: it would be counted for ever */ int k = 0; while (k < nAt && at[k].id != g.id) k++; if (k == nAt) { if (nAt == COUNT(at)) return; at[nAt++] = {g.id, 0}; } const u16 from = at[k].bit; at[k].bit = (u16)(from + g.size * g.count);
        const auto add = [&](u32 usage, u32 bit, u32 count) { if ((usage >> 16 ? usage >> 16 : g.page) == 7 && n < COUNT(part) && g.size && g.size <= 16) part[n++] = {g.id, (u8)g.size, !(v & 2), (u16)bit, (u16)count, (u16)usage, (i16)g.low}; };
        if (!(v & 1)) { if (range || !(v & 2)) add(range ? lowest : nUse ? use[0] : 0, from, g.count); else for (u32 j = 0; j < g.count && nUse; j++) add(use[lo<int>((int)j, nUse - 1)], from + j * g.size, 1); } } [[fallthrough]];
      case 0x90: case 0xa0: case 0xb0: case 0xc0: nUse = 0; range = false; lowest = 0; break;
    }
  }
}
int HidMap::keys(int report, const u8* d, int len, u8* out, int max, u8* mods) const {
  int k = 0; bool mine = false; *mods = 0; if (!n) { if (len != 8) return -1; *mods = d[0]; for (int i = 2; i < 8 && k < max; i++) if (d[i] > 3) out[k++] = d[i]; return k; } // it said nothing we understood: the plain form every keyboard can speak
  for (int i = 0; i < n; i++) { const Part& p = part[i]; if (ids && p.report != (report ? report : part[0].report)) continue; if (p.bit + p.size * p.count > len * 8) continue; mine = true;
    for (int j = 0; j < p.count; j++) { u32 v = 0; const int b = p.bit + j * p.size; for (int q = 0; q < p.size; q++) v |= (u32)(d[(b + q) >> 3] >> ((b + q) & 7) & 1) << q; int u; if (p.list) { u = (int)v - p.low + p.usage; if (!v) continue; } else { if (!v) continue; u = p.usage + j; }
      if (u >= 0xe0 && u <= 0xe7) *mods |= (u8)(1 << (u - 0xe0)); else if (u > 3 && u < 0xe0 && k < max) out[k++] = (u8)u; else if (u == 1) return 0; } } // 1: too many keys at once, it can't tell which
  return mine ? k : -1;
}
void KeysDown::feed(u32 ms, const u8* now, int count, u8 m) {
  mods = m; count = lo(count, COUNT(was)); bool still = false; for (int i = 0; i < count; i++) { bool had = false; for (int k = 0; k < n; k++) had = had || was[k] == now[i]; if (!had) { held = now[i]; at = ms + 500; typed(held, m, 0); } }
  for (int i = 0; i < count; i++) still = still || now[i] == held; if (!still) held = 0; memcpy(was, now, (u32)count); n = count;
}
void KeysDown::tick(u32 ms, bool idle) { if (held && idle && (i32)(ms - at) >= 0) at = ms + 60, typed(held, mods, 1); }
