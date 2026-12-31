// The games: one app, seven of them. core/apps/games.cpp lists them, and each one lives in the arena while it is played.
#pragma once
#include "../shell.h"
#include "../gen/puzzles.h"
struct Game { const char *name, *line; u8 icon; void (*open)(); void (*draw)(); bool (*key)(Key k, Press p); void (*close)(); void (*state)(S96& o); }; // line: what it is about, until it was played. key: false for Back, then the list comes. state: how far one has come; nothing before that
struct Scores { int best2048; u16 mines, sudoku[4], sudokus, maze, reversi[3][3]; u8 sokoban[LEVEL_N], pics[(PIC_N + 7) / 8]; int done; }; extern Scores sc; // times in seconds. sudokus: how many were solved. maze: the level one has come to. reversi: by how hard, won, lost, drawn. sokoban: the fewest pushes, 0 not solved. done: games brought to their end, all of them
void saveScores(); int kept(const char* file); void ended();                          // kept: the number at the head of a file, which one it is that was begun; -1 none. ended: a game came to a good end: it counts, and the Companion hears of it
struct Watch { u32 at, ms; void on() { at = hal_ms(); } void key() { const u32 t = hal_ms(); ms += lo(t - at, 120000u); at = t; } int secs() const { return hi(1, (int)(ms / 1000)); } }; // how long one thought about it: two minutes for one key at most, the rest was a pause
void numbers(int n, int sel, void (*cell)(int i, Rect r, bool on)); bool numbersKey(int n, u8& sel, Key k); // a page of squares to choose one from, as many beside each other as fit
void under(int y, const char* s);                         // a line in the middle of what is left under the board
template <class T> void rawLine(Str<1600>& o, const T* v, int n, char zero = '0') { for (int i = 0; i < n; i++) o.ch((char)(zero + v[i])); o.ch('\n'); }
