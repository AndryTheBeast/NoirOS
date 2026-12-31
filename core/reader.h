// Text on pages: a story, a note, any text file. Only the page that is seen is read from the card.
#pragma once
#include "shell.h"
struct Reader {
  Str<250> path; u32 from, len; bool marks; Str<30> name; Str<150> title; Str<90> meta;
  u32 mark[128], seen; u8 state[128], seenSt; int stride, known, pages, page; i16 wide; u8 size, big; bool failed; // mark: where every stride-th page starts; pages: -1 until the end was seen. seen: where the page on the glass starts
  void open(const char* path, u32 from, u32 len, bool marks, const char* name, const char* title, const char* meta);
  void draw(); bool turn(int d); bool key(Key k);      // key: the directions turn pages
  bool lastPage() const { return pages >= 0 && page >= pages - 1; } bool top() const { return !page && mark[0] == from; }
private:
  void lay(); u32 flow(u32 at, u8& st, bool draw); void here(u32 at, u8 st); void before(); u32 find_(int p, u8& st); void note(int p, u32 at, u8 st);
};
