// The ground everything stands on. No heap, no exceptions, no library: the same code runs in the
// simulator (WebAssembly) and on the X3 (ESP32-C3).
#pragma once
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef signed char i8; typedef short i16; typedef int i32; typedef long long i64;
#define OS_NAME "NoirOS"
#define OS_VERSION "1.0.1"
extern const char VERSION[]; // the same, as one thing in one place: core/sys.cpp
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
extern "C" { void* memcpy(void*, const void*, __SIZE_TYPE__); void* memmove(void*, const void*, __SIZE_TYPE__); void* memset(void*, int, __SIZE_TYPE__); int memcmp(const void*, const void*, __SIZE_TYPE__); __SIZE_TYPE__ strlen(const char*); }

template <class T> constexpr T lo(T a, T b) { return a < b ? a : b; }
template <class T> constexpr T hi(T a, T b) { return a > b ? a : b; }
template <class T> constexpr T clamp(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
template <class T> T& blank(T& t) { memset((void*)&t, 0, sizeof t); return t; } // as new, where it lies. “t = T()” may build the new one on the stack first, and the X3 has 8 KB of that
template <class T> void swap(T& a, T& b) { T c = a; a = b; b = c; }
inline int iabs(int v) { return v < 0 ? -v : v; }
inline int len(const char* s) { return s ? (int)strlen(s) : 0; }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
inline char low(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
inline bool eq(const char* a, const char* b) { while (*a && *a == *b) a++, b++; return *a == *b; }
inline bool eqi(const char* a, const char* b) { while (*a && low(*a) == low(*b)) a++, b++; return low(*a) == low(*b); }
inline bool starts(const char* s, const char* p) { while (*p) if (*s++ != *p++) return false; return true; }
inline bool startsi(const char* s, const char* p) { while (*p) if (low(*s++) != low(*p++)) return false; return true; }
inline bool endsi(const char* s, const char* e) { const int a = len(s), b = len(e); if (b > a) return false; for (int i = 0; i < b; i++) if (low(s[a - b + i]) != low(e[i])) return false; return true; }
inline int find(const char* s, char c) { for (int i = 0; s[i]; i++) if (s[i] == c) return i; return -1; }
inline bool hasi(const char* s, const char* p) { for (; *s; s++) if (startsi(s, p)) return true; return !*p; }
inline int toInt(const char* s, int* used = nullptr) { int i = 0, v = 0, sg = 1; if (s[i] == '-') sg = -1, i++; for (; isDigit(s[i]); i++) v = v > 99999998 ? 999999999 : v * 10 + (s[i] - '0'); if (used) *used = i; return v * sg; } // what is on a card may be anything: more than nine digits are the largest number there is
inline int few(const char* s) { const int v = toInt(s); return v < -9999 ? -9999 : v > 9999 ? 9999 : v; } // an hour, a minute, a year: something that is multiplied afterwards
inline u32 hashOf(const char* s, u32 h = 2166136261u) { while (*s) h = (h ^ (u8)*s++) * 16777619u; return h; }
// one letter of UTF-8; what is not UTF-8 is taken as Latin-1, so an old file still reads
inline u32 utf8(const char*& s) {
  u8 c = (u8)*s++; if (c < 0x80) return c;
  int n = c >= 0xf0 && c < 0xf5 ? 3 : c >= 0xe0 ? 2 : c >= 0xc2 && c < 0xe0 ? 1 : 0; if (c >= 0xf5) n = 0; if (!n) return c;
  for (int i = 0; i < n; i++) if (((u8)s[i] & 0xc0) != 0x80) return c;
  u32 v = c & (0x3f >> n); while (n--) v = v << 6 | ((u8)*s++ & 0x3f); return v;
}
// Letters that come in byte by byte. What is no UTF-8 is taken as Windows-1252, which old pages and feeds are written in
struct Letters {
  char p[5]; int n = 0, need = 0; static u32 old(u8 c) { static const u16 T[32] = {0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0x8d, 0x17d, 0x8f, 0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0x9d, 0x17e, 0x178}; return c >= 0x80 && c < 0xa0 ? T[c - 0x80] : c; }
  template <class F> void flush(F f) { const int k = n; n = 0; for (int i = 0; i < k; i++) f(old((u8)p[i])); }
  template <class F> void put(char ch, F f) { const u8 c = (u8)ch; if (n) { if ((c & 0xc0) == 0x80) { p[n++] = ch; if (n == need) { p[n] = 0; n = 0; const char* s = p; f(utf8(s)); } return; } flush(f); } if (c < 0x80) f((u32)c); else if (c >= 0xc2 && c < 0xf5) p[0] = ch, n = 1, need = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : 2; else f(old(c)); }
};
inline int putUtf8(char* o, u32 c) {
  if (c < 0x80) { o[0] = (char)c; return 1; } if (c < 0x800) { o[0] = (char)(0xc0 | c >> 6); o[1] = (char)(0x80 | (c & 63)); return 2; }
  if (c < 0x10000) { o[0] = (char)(0xe0 | c >> 12); o[1] = (char)(0x80 | (c >> 6 & 63)); o[2] = (char)(0x80 | (c & 63)); return 3; }
  o[0] = (char)(0xf0 | c >> 18); o[1] = (char)(0x80 | (c >> 12 & 63)); o[2] = (char)(0x80 | (c >> 6 & 63)); o[3] = (char)(0x80 | (c & 63)); return 4;
}
// A string in a place of its own. What doesn't fit is left out, never written past the end, and never half a letter.
template <int N> struct Str {
  char s[N]; int n;
  Str() { s[0] = 0; n = 0; } Str(const char* p) { s[0] = 0; n = 0; add(p); }
  Str& clear() { s[n = 0] = 0; return *this; }
  Str& add(const char* p, int m = 1 << 30) { while (m-- > 0 && *p) { if (n >= N - 1) { trimHalf(); break; } s[n++] = *p++; } s[n] = 0; return *this; }
  Str& ch(char c) { if (n < N - 1) s[n++] = c, s[n] = 0; return *this; }
  Str& uni(u32 c) { char b[4]; int k = putUtf8(b, c); if (n + k < N) { memcpy(s + n, b, k); s[n += k] = 0; } return *this; }
  Str& num(int v, int digits = 1) { char b[12]; int k = 0; u32 u = v < 0 ? 0u - (u32)v : (u32)v; do b[k++] = (char)('0' + u % 10), u /= 10; while (u); while (k < digits && k < 11) b[k++] = '0'; if (v < 0) ch('-'); while (k) ch(b[--k]); return *this; }
  Str& set(const char* p) { return clear().add(p); }
  Str& fit(const char* p) { if (len(p) < N) return set(p); clear().add(p, N - 4); trimHalf(); while (n && (u8)s[n - 1] <= ' ') n--; return add("…"); } // for a list: what is longer says so
  void trimHalf() { int k = n; while (k > 0 && ((u8)s[k - 1] & 0xc0) == 0x80) k--; if (k > 0 && (u8)s[k - 1] >= 0xc0) { u8 c = (u8)s[k - 1]; int w = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : 2; if (n - k + 1 < w) n = k - 1; } s[n] = 0; }
  void chop() { while (n && ((u8)s[n - 1] & 0xc0) == 0x80) n--; if (n) n--; s[n] = 0; } // the last letter, whole
  void trim() { while (n && (u8)s[n - 1] <= ' ') s[--n] = 0; int k = 0; while (s[k] && (u8)s[k] <= ' ') k++; if (k) { memmove(s, s + k, n - k + 1); n -= k; } }
  operator const char*() const { return s; }
};
