// The X3's wires, and what hangs on them. Everything the port's parts tell each other stands here
#pragma once
#include "hal.h"
#include <stdio.h>
struct Msg { enum Type : u8 { KEY, EVENT, FETCHED } type; u8 k, p; int a; u32 seq; };
bool post(const Msg& m);                              // from any task to the one that runs the OS
bool waiting(Msg::Type t, int event);                 // is one of these still to come
namespace board {
void stayOn();                                        // first of all: this wire feeds the card and keeps the battery on. Low means off, for the whole X3; only hal_off does that
void begin(); int panelKind();                        // panelKind before begin: the panel is asked over the bare wires, before the bus owns them
void look(bool idle);                                 // at the keys, once
bool touched();                                       // is a key down, or being let go
int rawFront(); int rawSide(); bool rawPower();
void sayGauge(); void sayWires();                      // over the cable: everything the battery's gauge says, and who answers on the two wires. Both only read
bool outside();                                       // is there power from outside, or a computer: then it never sleeps
enum Woke { TIME, KEYS_, PANEL };
Woke nap(u32 ms, bool deep);                          // light sleep: all memory stays. deep: for a while, on the lock; then the sensor rests too
void clock();                                         // compares our seconds with the clock chip's
void setClock(u32 utc);                               // exactly now is the beginning of that second
bool clockWasLost();                                  // its battery was empty: the time is a guess until somebody sets it
void rawTilt(int* xyz); void sayMotion(); extern volatile bool dozing;  // on the lock and nothing is busy: the wait for the panel may sleep
extern unsigned movedAt, moved;                        // the last time the glass moved: when it began, and how long, in ms
extern const char* volatile at;                         // what the loop waits for just now: said over the cable when that takes long (main.cpp)
extern int i2cFaults;
}
namespace card { extern volatile bool stale; /* a file could not be closed: the card is mounted anew once nothing is open */ void pretend(u32 mb); void pretendSick(bool on); /* the emulator only: a card of that size, 0 the one in its flash; and one that takes nothing any more */ void begin(); bool there(); bool need(); void park(); bool poll(); int open(); void alive(); } // alive: a long piece of work is no hang. need: mounted. park: let go of until the next need; its power stays, see board::stayOn. poll: true when it came or went
namespace store { void begin(); int get(const char* key, void* b, int n); void put(const char* key, const void* b, int n); }
namespace net { bool busy(); bool fetching(); /* a page is on its way, onto the card */ bool quiet(u32 ms); void loud(); /* nobody writes to the card between the two */ extern volatile u32 seq; extern volatile bool cramped, held; } // cramped: it needs the memory Bluetooth has. held: Remote testing wants Wi-Fi to stay
namespace fetch { constexpr const char* PART = "/x3os/fetch.new"; int page(const char* url, u32 seq); int piece(const char* url, const char* path, u32 at, u32 most, u32 seq); void time(); void cut(); } // cut: what is on its way just now ends at once. page: into PART; its size, or -1 for everything but the whole of it. piece: so many bytes from at, added to the file; -1 when it broke off, and what came stays
namespace air { // Remote testing over Wi-Fi (air.cpp). tick: between two pages; whatever came is answered then. command: one question, its answer goes to stdout (main.cpp, and the emulator's own). known: those both answer alike
void tick(); bool isOn(); void pressedKey(); void rest(int seconds); bool pair(const char* hex); void page(); void keepLog(); void log(); void note(const char* l); FILE* wire(); bool known(const char* l, bool cable); void command(const char* l, bool cable);
}
namespace ble { bool busy(); void tick(); void rest(bool on); void say(); } // rest: on the lock the keyboard is let go, and looked for again afterwards
