// Only for the strict build (node tools/build.js --strict): the long product with which the compiler asks whether a 64-bit one overflows.
using u64 = unsigned long long; struct Wide { u64 lo, hi; };
extern "C" void __multi3(Wide* o, u64 a, u64 ah, u64 b, u64 bh) {
  const u64 M = 0xffffffffu, a0 = a & M, a1 = a >> 32, b0 = b & M, b1 = b >> 32, t = a0 * b0, k = a1 * b0 + (t >> 32), w = a0 * b1 + (k & M); o->lo = (w << 32) | (t & M); o->hi = a1 * b1 + (k >> 32) + (w >> 32) + a * bh + ah * b;
}
