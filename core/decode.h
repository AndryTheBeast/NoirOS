// Pictures as people have them: JPG, PNG, GIF and BMP, and Xteink's own XTH and XTG, opened by what is in them and not by their name. They come out row by row, from the
// top, as brightness only. No second picture in memory: while one is read, the page's own 52 KB are the workshop, so the page is drawn again after.
#pragma once
#include "base.h"
namespace img {
enum Why { FINE, UNKNOWN, WEBP, HEIC, BROKEN, WIDE, STRANGE, CARD, LOCKED }; // why it can't be shown: no picture; other kinds; damaged or cut short; its rows don't fit the memory; a way of saving hardly anyone uses; the card; Xteink's XTGE, encrypted for one device
struct Info { int w, h; u8 kind, turned; bool ready; };     // as it lies in the file; turned: 1 to 8, how to hold it (the camera's note, EXIF); ready: only grays the glass has, spread already by whoever made it
struct Need { int x0, x1, y0, y1, most; };                  // the part that is wanted, in dots of the file, and how much smaller (1, 2, 4, 8 times) it may come
typedef void (*Row)(int y, int x, const u8* p, int n, bool end); // a piece of a row, from left to right; end: the row is complete
extern int less;                                            // how much smaller it comes: known before the first row
extern int fromX, toX, fromY, toY;                          // the dots that come, made smaller already
constexpr int XHEAD = 22;                                   // an XTH's own words, before its dots
enum { K_NONE, K_BMP, K_PNG, K_GIF, K_JPG, K_XTH, K_XTG };
Why look(const char* path, Info& i);
Why read(const char* path, const Need& n, Row row);
}
