// Another version of this system in the chip. The flash has two places for one; this one runs from one of them and never writes over itself. The first page of
// the other place is written last, after all the rest: half a version is no version, neither for the bootloader nor for us. What this one remembers
// (store.cpp) lies at the end of its own place and is taken along when the other one starts, so nothing of the maker's settings is ever touched
#include "board.h"
#include <stdlib.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/ecp.h"
#include "mbedtls/sha256.h"
#ifdef X3_EMULATOR
static const char KEY[] = "23fe81ac67e462e7ca4d8164aa36caeb9143edbe404cbdfa8abd46bbbd1540f9e3a652c81fcd377e7885cad7260c6d2fef9b5afe94b3ddadd5c2c40d6415a793"; // the one for the tests, tools/seal.js. No X3 knows it
#else
#include "gen/key.h"
static const char* const KEY = UPDATE_KEY;
#endif
constexpr u32 PAGE = 4096, PIECE = 64 * 1024, KEEP = 64 * 1024; // KEEP: what store.cpp has at the end
static int nibble(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
static bool bytes(const char* s, u8* out, int n) { for (int i = 0; i < n; i++) { const int a = nibble(s[2 * i]), b = a < 0 ? -1 : nibble(s[2 * i + 1]); if (b < 0) return false; out[i] = (u8)(a << 4 | b); } return true; }
static bool sumOf(int h, u8* out) { // from where the file stands to its end
  u8* b = (u8*)malloc(PAGE); if (!b) return false; mbedtls_sha256_context c; mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0); int n; while ((n = hal_read(h, b, PAGE)) > 0) mbedtls_sha256_update(&c, b, (size_t)n); mbedtls_sha256_finish(&c, out); mbedtls_sha256_free(&c); free(b); return n == 0;
}
int hal_sum(const char* path, u8* sum) { const int h = hal_open(path, 0); if (h < 0) return -1; const bool ok = sumOf(h, sum); hal_close(h); return ok ? 0 : -1; }
int hal_signed(const char* path) {
  static const char HEAD[] = "NoirOS versions 1 "; constexpr int L = sizeof HEAD - 1; char l[L + 129]; u8 k[64], s[64], sum[32]; if (strlen(KEY) != 128 || !bytes(KEY, k, 64)) return 0; const int h = hal_open(path, 0); if (h < 0) return 0;
  const bool ok = hal_read(h, l, sizeof l) == (int)sizeof l && !memcmp(l, HEAD, L) && l[L + 128] == '\n' && bytes(l + L, s, 64) && sumOf(h, sum); hal_close(h); if (!ok) return 0;
  mbedtls_ecp_group g; mbedtls_ecp_point q; mbedtls_mpi r, t; mbedtls_ecp_group_init(&g); mbedtls_ecp_point_init(&q); mbedtls_mpi_init(&r); mbedtls_mpi_init(&t); u8 p[65]; p[0] = 4; memcpy(p + 1, k, 64);
  const bool good = !mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_SECP256R1) && !mbedtls_ecp_point_read_binary(&g, &q, p, 65) && !mbedtls_ecp_check_pubkey(&g, &q) && !mbedtls_mpi_read_binary(&r, s, 32) && !mbedtls_mpi_read_binary(&t, s + 32, 32) && !mbedtls_ecdsa_verify(&g, sum, 32, &q, &r, &t);
  mbedtls_mpi_free(&t); mbedtls_mpi_free(&r); mbedtls_ecp_point_free(&q); mbedtls_ecp_group_free(&g); return good;
}
static const esp_partition_t* other() { const esp_partition_t *o = esp_ota_get_next_update_partition(nullptr), *me = esp_ota_get_running_partition(); return o && me && o->address != me->address && o->size > KEEP ? o : nullptr; }
int hal_place(const char* path, u32 at, u32 size, const u8* sum) {
  const esp_partition_t* o = other(); if (!o || at % PIECE || at >= size || size > o->size - KEEP) return -1; const int h = hal_open(path, 0); if (h < 0) return -1; u8* b = (u8*)malloc(PAGE); const u32 to = lo(size, at + PIECE); bool ok = b && hal_size(h) == size && esp_partition_erase_range(o, at, (to - at + PAGE - 1) / PAGE * PAGE) == ESP_OK; card::alive(); if (ok) hal_seek(h, at);
  for (u32 p = at; ok && p < to; p += PAGE) { const int n = (int)lo(PAGE, to - p); ok = hal_read(h, b, n) == n && (!p || esp_partition_write(o, p, b, (size_t)n) == ESP_OK); }
  if (ok && to == size) { // the first page, and then all of it once more, as the chip has it now
    hal_seek(h, 0); const int n = (int)lo(PAGE, size); ok = hal_read(h, b, n) == n && esp_partition_write(o, 0, b, (size_t)n) == ESP_OK; u8 is[32]; mbedtls_sha256_context c; mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0); for (u32 p = 0; ok && p < size; p += PAGE) { const u32 k = lo(PAGE, size - p); if (p % PIECE == 0) card::alive(); ok = esp_partition_read(o, p, b, k) == ESP_OK; mbedtls_sha256_update(&c, b, k); } mbedtls_sha256_finish(&c, is); mbedtls_sha256_free(&c);
    ok = ok && !memcmp(is, sum, 32); if (!ok) esp_partition_erase_range(o, 0, PAGE); }
  free(b); hal_close(h); return ok ? (int)to : -1;
}
int hal_other(char* v, int max) {
  if (max > 0) *v = 0; const esp_partition_t* o = other(); u8 first = 0; esp_app_desc_t d; if (!o || esp_partition_read(o, 0, &first, 1) != ESP_OK || first != 0xe9) return 0; if (esp_ota_get_partition_description(o, &d) != ESP_OK || strncmp(d.project_name, "x3", sizeof d.project_name)) return 2; int i = 0; for (; i < max - 1 && i < (int)sizeof d.version && d.version[i]; i++) v[i] = d.version[i]; if (max > 0) v[i] = 0; return 1;
}
int hal_go() {
  const esp_partition_t *o = other(), *me = esp_ota_get_running_partition(); if (!o) return -1; u8* b = (u8*)malloc(PAGE); bool ok = b && esp_partition_erase_range(o, o->size - KEEP, KEEP) == ESP_OK; for (u32 p = 0; ok && p < KEEP; p += PAGE) ok = esp_partition_read(me, me->size - KEEP + p, b, PAGE) == ESP_OK && esp_partition_write(o, o->size - KEEP + p, b, PAGE) == ESP_OK; free(b);
  if (!ok || esp_ota_set_boot_partition(o) != ESP_OK) return -1; printf("starts from %s\n", o->label); fflush(stdout); esp_restart(); return 0;
}
