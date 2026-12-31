// What a compiler expects to find and this code brings along itself. On the X3 the toolchain's own are used.
#include "base.h"
#ifndef X3_DEVICE
extern "C" {
void* memcpy(void* d, const void* s, __SIZE_TYPE__ n) { u8* a = (u8*)d; const u8* b = (const u8*)s; while (n--) *a++ = *b++; return d; }
void* memmove(void* d, const void* s, __SIZE_TYPE__ n) { u8* a = (u8*)d; const u8* b = (const u8*)s; if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n]; return d; }
void* memset(void* d, int c, __SIZE_TYPE__ n) { u8* a = (u8*)d; while (n--) *a++ = (u8)c; return d; }
int memcmp(const void* x, const void* y, __SIZE_TYPE__ n) { const u8 *a = (const u8*)x, *b = (const u8*)y; while (n--) { if (*a != *b) return *a - *b; a++, b++; } return 0; }
__SIZE_TYPE__ strlen(const char* s) { const char* p = s; while (*p) p++; return (__SIZE_TYPE__)(p - s); }
}
#endif
