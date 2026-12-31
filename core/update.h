// Another version of this system (core/update.cpp): looked for once a day, fetched to the card, checked, and written into the place this one doesn't run from
#pragma once
#include "sys.h"
namespace update {
enum State : u8 { IDLE, LOOKS, FETCHES, CHECKS, WRITES };
enum Why : u8 { FINE, NO_CARD, NO_WIFI, SILENT, NOT_OURS, BATTERY, ROOM, BROKEN, CARD_GONE, NOT_WRITTEN, STOPPED }; // why it came to nothing
constexpr int MOST = 16, ENOUGH = 20, DATA = 1; constexpr u32 PIECE = 256 * 1024; // ENOUGH: percent of battery it has to be above. DATA: what this version keeps on the card can be read by every version that says the same number or more
struct Version { Str<12> v; Str<40> file; int day; u32 size; u8 sum[32]; i16 data; };
extern State state; extern Why why; extern Version goal; extern Str<12> came, fell; // came: this version is here since the last start. fell: that one was here and is not any more
extern Str<96> from; /* where the page is */ extern u32 looked; extern int since; extern bool stands; // stands: its page is open, and then it goes on by itself once everything is there
constexpr const char *DIR = "/x3os/update", *LIST = "/x3os/update/versions.txt";
u32 number(const char* v); int versions(Version* out, int most); bool find(const char* v, Version& out); const char* newer(); // versions: the latest first. newer: the name of the latest when this one is older, or null
bool look(bool byHand); bool due(); bool start(const Version& v); void stop(); bool goBack(); bool back(Str<12>& v); // back: the version in the other place, when it is one of ours
Why missing(const Version& v); bool isIn(const Version& v); u32 done(); // missing: what it can't begin without. isIn: all of it lies on the card. done: how many bytes are there, or written
void begin(); void tick(); bool event(int got); bool busy(); bool net(); bool calls(); const char* say(Why w); // calls: there is a newer one, and it is worth a sign
}
