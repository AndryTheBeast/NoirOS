// Codes for other people's cameras and scanners.
#pragma once
#include "gfx.h"
int qrQuiet(const char* s, int max); // how large one of its squares will be: four of them stay white all around
int qrSize(const char* s, int max); // how large qrDraw will make it, 0 when it can't
int qrDraw(const char* s, int cx, int y, int max);        // in the middle of cx, at most max wide; gives its side, 0 when it doesn't fit
int barsDraw(const char* s, bool ean, int cx, int y, int max, int h); // Code 128, or EAN-13; gives its width, 0 when it can't
bool qrMake(const char* s, int* side); bool qrAt(int x, int y); // for the tests
