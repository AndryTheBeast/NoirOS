// Remote testing: the owner's own computer asks over Wi-Fi what it may also ask over the cable (main.cpp), and nothing else: device/air.py is the
// other end. The X3 listens only while the owner has it turned on, and it answers only a computer that knows the key, which went over the cable once.
//   A call: the X3 sends "Noir1" and 16 dice bytes S, the computer 16 of its own, C. From the key and both come four keys, two for each direction.
//   A message: its length (2), the text made unreadable, a seal (16) over its number, length and text. A wrong seal ends the call.
//   Where is it: "X3?", 16 dice bytes and a seal by broadcast; the X3 answers "X3!" and a seal over the same bytes.
// All of it is HMAC-SHA256, which both ends have built in. It runs in the task that runs the OS, between two pages, and never waits for a caller
#include "board.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include "esp_heap_caps.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "mbedtls/md.h"
namespace {
constexpr int PORT = 3113, MOST_IN = 96, MOST_OUT = 1024, SEAL = 16, ALONE = 3000, SILENT = 60000; // ALONE: so long a caller has to show that it knows the key. SILENT: a call in which nobody says anything
u32 ms() { return (u32)(esp_timer_get_time() / 1000); }
struct Mac { // one key, used many times
  mbedtls_md_context_t c; bool up;
  bool set(const u8* k) { mbedtls_md_init(&c); up = true; return !mbedtls_md_setup(&c, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1) && !mbedtls_md_hmac_starts(&c, k, 32); }
  void of(const void* a, u32 n, const void* b, u32 m, u8* out) { mbedtls_md_hmac_reset(&c); mbedtls_md_hmac_update(&c, (const u8*)a, n); if (m) mbedtls_md_hmac_update(&c, (const u8*)b, m); mbedtls_md_hmac_finish(&c, out); }
  void end() { if (up) mbedtls_md_free(&c); up = false; }
};
bool same(const u8* a, const u8* b, int n) { u8 d = 0; for (int i = 0; i < n; i++) d |= a[i] ^ b[i]; return !d; } // takes as long for a near miss as for a wild one
struct Way { // one direction of a call
  Mac code, seal; u32 n;
  void turn(u8* d, int len) { u8 q[8], k[32]; for (int i = 0; i < 4; i++) q[i] = (u8)(n >> (8 * i)); for (int at = 0, b = 0; at < len; at += 32, b++) { for (int i = 0; i < 4; i++) q[4 + i] = (u8)(b >> (8 * i)); code.of(q, 8, nullptr, 0, k); for (int i = 0; i < 32 && at + i < len; i++) d[at + i] ^= k[i]; } }
  void close(const u8* d, int len, u8* out) { u8 q[6]; for (int i = 0; i < 4; i++) q[i] = (u8)(n >> (8 * i)); q[4] = (u8)(len >> 8); q[5] = (u8)len; seal.of(q, 6, d, (u32)len, out); }
};
struct Call { int s; u32 since, heard; Way in, out; FILE* say; int got, size; bool greeted, trusted, dead; u8 dice[16], from[2 + MOST_IN + SEAL + 1], to[2 + MOST_OUT + SEAL]; char buf[MOST_OUT]; } *call;
u8 key[32]; i8 have = -1; bool on; u32 restTill; int door = -1, finder = -1; u32 callers, wrong; bool pressed;
bool keyed() { if (have < 0) have = store::get("remote", key, 32) == 32; return have; }
u32 address() { esp_netif_ip_info_t ip = {}; esp_netif_t* f = hal_net() == 2 ? esp_netif_get_default_netif() : nullptr; return f && !esp_netif_get_ip_info(f, &ip) ? ip.ip.addr : 0; }
void hold() { net::held = on && keyed() && !restTill; }
bool send(const u8* d, int n) { while (n > 0) { const int k = ::send(call->s, d, (size_t)n, 0); if (k <= 0) return false; d += k; n -= k; } return true; }
int says(void*, const char* d, int n) { // what a command prints goes out in messages
  for (int at = 0; at < n && !call->dead;) { const int k = lo(n - at, MOST_OUT); u8* t = call->to; u8 s[32]; t[0] = (u8)(k >> 8); t[1] = (u8)k; memcpy(t + 2, d + at, (u32)k); call->out.turn(t + 2, k); call->out.close(t + 2, k, s); memcpy(t + 2 + k, s, SEAL); call->out.n++; if (!send(t, 2 + k + SEAL)) call->dead = true; at += k; } return n;
}
void leave(const char* why) { if (!call) return; if (why && (call->trusted || wrong < 20)) printf("remote: %s\n", why); if (call->say) call->dead = true, fclose(call->say); call->in.code.end(); call->in.seal.end(); call->out.code.end(); call->out.seal.end(); ::close(call->s); free(call); call = nullptr; }
void shut() { leave(nullptr); if (door >= 0) ::close(door); if (finder >= 0) ::close(finder); door = finder = -1; }
int listens(int kind) { // -1 when there is no room for it; then the next look tries again
  const int s = socket(AF_INET, kind, 0); if (s < 0) return -1; const int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(PORT); if (bind(s, (sockaddr*)&a, sizeof a) || (kind == SOCK_STREAM && listen(s, 1))) { ::close(s); return -1; } fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); return s;
}
void sealOf(const char* what, const u8* dice, u8* out) { Mac m = {}; if (m.set(key)) m.of(what, (u32)len(what), dice, 16, out); else memset(out, 0, 32); m.end(); }
void whereAsked() { u8 b[40], s[32]; sockaddr_in a; for (int i = 0; i < 4; i++) { socklen_t n = sizeof a; const int k = recvfrom(finder, b, sizeof b, MSG_DONTWAIT, (sockaddr*)&a, &n); if (k < 0) return; if (k != 35 || memcmp(b, "X3?", 3)) continue; sealOf("Noir where", b + 3, s); if (!same(s, b + 19, SEAL)) continue; sealOf("Noir here", b + 3, s); memcpy(b, "X3!", 3); memcpy(b + 3, s, SEAL); sendto(finder, b, 3 + SEAL, 0, (sockaddr*)&a, n); } }
void answer() { // somebody calls
  const int s = accept(door, nullptr, nullptr); if (s < 0) return; if (call) leave(nullptr); call = (Call*)calloc(1, sizeof *call); if (!call) { ::close(s); return; } callers++; call->s = s; call->since = call->heard = ms(); const int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); timeval w = {}; w.tv_sec = 3; setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &w, sizeof w);
  u8 h[21]; memcpy(h, "Noir1", 5); esp_fill_random(call->dice, 16); memcpy(h + 5, call->dice, 16); if (!send(h, 21)) leave(nullptr);
}
bool greet() { // both have thrown their dice
  Mac m = {}; bool ok = m.set(key); u8 k[4][32]; for (int i = 0; ok && i < 4; i++) { u8 q[14 + 16]; memcpy(q, "Noir remote 1", 13); q[13] = (u8)i; memcpy(q + 14, call->dice, 16); m.of(q, sizeof q, call->from, 16, k[i]); } m.end();
  ok = ok && call->in.code.set(k[0]) && call->in.seal.set(k[1]) && call->out.code.set(k[2]) && call->out.seal.set(k[3]); memset(k, 0, sizeof k); call->say = ok ? funopen(nullptr, nullptr, says, nullptr, nullptr) : nullptr; if (!call->say) return false; setvbuf(call->say, call->buf, _IOFBF, sizeof call->buf); return call->greeted = true;
}
void hear() { // what has come so far; a message counts only whole and with its seal
  for (int i = 0; i < 8 && call;) {
    Call& c = *call; const int need = !c.greeted ? 16 : c.got < 2 ? 2 : 2 + c.size + SEAL, k = recv(c.s, c.from + c.got, (size_t)(need - c.got), MSG_DONTWAIT);
    if (k == 0) { leave(c.trusted ? "the computer hung up" : nullptr); return; } if (k < 0) { if (errno != EAGAIN && errno != EWOULDBLOCK) { leave("the line broke"); return; } if (ms() - (c.trusted ? c.heard : c.since) > (c.trusted ? SILENT : ALONE)) wrong += !c.trusted, leave(c.trusted ? "nobody said anything for a minute" : "a caller without the key"); return; }
    c.got += k; if (c.got < need) continue; if (!c.greeted) { if (!greet()) { leave("no room for a call"); return; } c.got = 0; continue; }
    if (c.got == 2) { c.size = c.from[0] << 8 | c.from[1]; if (c.size < 1 || c.size > MOST_IN) { wrong++; leave("a caller with a wrong length"); return; } continue; }
    u8 s[32]; c.in.close(c.from + 2, c.size, s); if (!same(s, c.from + 2 + c.size, SEAL)) { wrong++; leave("a caller with a wrong seal"); return; }
    c.in.turn(c.from + 2, c.size); c.in.n++; c.from[2 + c.size] = 0; c.got = 0; c.heard = ms(); if (!c.trusted) c.trusted = true, printf("remote: the computer is here\n"); i++;
    char l[MOST_IN + 1]; memcpy(l, c.from + 2, (u32)c.size + 1); for (int k = c.size; k > 0 && l[k - 1] <= ' '; k--) l[k - 1] = 0; FILE* was = stdout; stdout = c.say; pressed = false; air::command(l, false); fflush(c.say); stdout = was; if (c.dead) { leave("the computer went away in the middle"); return; } if (pressed) return; // the page after that key is drawn before the next question is answered
  }
}
}
void air::tick() {
  if (restTill && (i32)(ms() - restTill) >= 0) { restTill = 0; hold(); }
  if (!on || !keyed() || restTill || !address()) { if (door >= 0 || finder >= 0 || call) shut(); return; }
  static u32 tried; if ((door < 0 || finder < 0) && (!tried || ms() - tried > 1000)) { tried = ms(); if (door < 0) door = listens(SOCK_STREAM); if (finder < 0) finder = listens(SOCK_DGRAM); }
  if (finder >= 0) whereAsked(); if (door >= 0 && (!call || (!call->trusted && ms() - call->since > 500))) answer(); /* one who says nothing keeps nobody else out */ if (call) hear();
}
bool air::isOn() { return on; }
void air::pressedKey() { pressed = true; }
void air::rest(int seconds) { restTill = hi<u32>(1, ms() + (u32)clamp(seconds, 1, 300) * 1000); hold(); } // Wi-Fi goes, so that Bluetooth has the memory; then it comes back by itself
bool air::pair(const char* hex) { // 64 signs of key and 8 that show it came over whole
  u8 k[36]; for (int i = 0; i < 72; i++) { const char c = hex[i]; const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (v < 0) return false; k[i / 2] = (u8)(i & 1 ? k[i / 2] | v : v << 4); } if (hex[72]) return false;
  u8 s[32]; Mac m = {}; const bool ok = m.set(k); if (ok) m.of("Noir key", 8, nullptr, 0, s); m.end(); if (!ok || !same(s, k + 32, 4)) return false; leave("another key"); memcpy(key, k, 32); store::put("remote", key, 32); u8 back[32]; have = store::get("remote", back, 32) == 32 && same(back, key, 32); hold(); return have;
}
void air::page() { // as it stands, dot by dot
  fputs("<page\n", stdout); for (int y = 0; y < 792; y++) { const u8* p = x3_row(y); char h[134]; for (int j = 0; j < 66; j++) h[2 * j] = "0123456789abcdef"[p[j] >> 4], h[2 * j + 1] = "0123456789abcdef"[p[j] & 15]; h[132] = '\n'; h[133] = 0; fputs(h, stdout); } printf("page>\n");
}
// ---- the last things anybody printed, for "l"
static char kept[1500]; static u32 nKept; static FILE* cable; // tasks take turns: the C library locks a file while one prints
static int both(void*, const char* d, int n) { for (int i = 0; i < n; i++) kept[nKept++ % sizeof kept] = d[i]; fwrite(d, 1, (size_t)n, cable); fflush(cable); return n; }
void air::keepLog() { cable = stdout; FILE* f = funopen(nullptr, nullptr, both, nullptr, nullptr); if (!f) return; setvbuf(f, nullptr, _IOLBF, 160); stdout = f; _GLOBAL_REENT->_stdout = f; } // tasks begun after this one print there too
void air::log() { const u32 n = nKept, k = lo<u32>(n, sizeof kept); printf("<log %u\n", (unsigned)n); for (u32 i = n - k; i != n; i++) putchar(kept[i % sizeof kept]); printf("\nlog>\n"); }
void air::note(const char* l) { for (const char* p = "> "; *p; p++) kept[nKept++ % sizeof kept] = *p; for (; *l; l++) kept[nKept++ % sizeof kept] = *l; kept[nKept++ % sizeof kept] = '\n'; } // which keys the computer pressed stands there too
bool air::known(const char* l, bool cable) { // the questions the X3 and the emulator answer alike
  if (!cable && (*l == 'k' || *l == 'x' || *l == 'p')) note(*l == 'p' ? "p, which goes over the cable only" : l); if (*l == 's') page(); else if (*l == 'l') log(); else if (*l == 'p' && cable) printf("%s\n", pair(l + 1) ? "paired" : "not paired"); else if (*l == 'x') { const int n = toInt(l + 1); printf("back in %d s\n", clamp(n, 1, 300)); rest(n); } else return false; return true;
}
FILE* air::wire() { return cable ? cable : stdout; }
int hal_remote() { return !keyed() ? -1 : !on ? 0 : !address() ? 1 : call && call->trusted ? 3 : 2; }
void hal_remote_set(u32 until) { on = until != 0; if (!on) restTill = 0; hold(); if (until != hal_remote_till()) store::put("remotetill", &until, 4); } // a call that still goes on is ended by the next tick, not in the middle of a command
u32 hal_remote_till() { u32 v = 0; return store::get("remotetill", &v, 4) == 4 ? v : 0; }
int hal_remote_at(char* o, int max) { const u32 a = address(); Str<20> s; if (a && !restTill) for (int i = 0; i < 4; i++) { if (i) s.ch('.'); s.num((int)(a >> (8 * i) & 255)); } int n = 0; while (n < max - 1 && n < s.n) o[n] = s.s[n], n++; o[n] = 0; return n; }
