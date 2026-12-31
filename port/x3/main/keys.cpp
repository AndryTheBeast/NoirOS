#include "keys.h"
void Keys::one(Finger& g, u32 ms, int now, bool idle) {
  if (now != g.seen) { g.seen = now; g.at = ms; return; }
  if (now != g.k) { if (!sure(g, ms, now)) return; // the same for a while: on its way down a key passes the voltages of the others
    const bool dir = g.k >= K_LEFT && g.k <= K_DOWN; if (g.k >= 0 && !dir && !g.done) key(g.k, P_SHORT); // let go early
    g.k = now; g.since = ms; g.done = false; g.next = ms + AGAIN_AT; if (now >= K_LEFT && now <= K_DOWN) key(now, P_SHORT); return; }
  if (now < 0 || g.done) return;
  if (now >= K_LEFT && now <= K_DOWN) { if ((i32)(ms - g.next) >= 0 && idle) key(now, P_REPEAT), g.next = ms + AGAIN; }
  else if (ms - g.since >= LONG_AT) g.done = true, key(now, P_LONG);
}
void Keys::feed(u32 ms, int front, int side, bool power, bool idle) {
  Finger &s = f[1], &p = f[2]; const int sk = sideKey(side);
  if (power && p.k == K_POWER && !p.done && sk == K_DOWN && sure(s, ms, sk) && s.k != K_DOWN) { p.done = s.done = true; s.k = K_DOWN; shot(); } // Power held, then the lower side key: a picture of the page, and neither key does its own thing
  if (s.k == K_DOWN && !s.done && power && sure(p, ms, K_POWER) && p.k < 0) { p.k = K_POWER; p.since = ms; p.done = s.done = true; shot(); } // or the other way round
  one(f[0], ms, frontKey(front), idle); one(s, ms, sk, idle); one(p, ms, power ? (int)K_POWER : -1, idle);
}
