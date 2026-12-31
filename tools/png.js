'use strict';
// A PNG writer (8-bit gray) that needs nothing but Node.
const zlib = require('zlib'), fs = require('fs');
const T = new Int32Array(256);
for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; T[n] = c; }
const crc = b => { let c = -1; for (const x of b) c = T[(c ^ x) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
const chunk = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length, 0); o.write(t, 4, 'latin1'); d.copy(o, 8); o.writeUInt32BE(crc(o.subarray(4, 8 + d.length)), 8 + d.length); return o; };
exports.pack = (w, h, kind, raw) => { const ih = Buffer.alloc(13); ih.writeUInt32BE(w, 0); ih.writeUInt32BE(h, 4); ih[8] = 8; ih[9] = kind; return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ih), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]); }; // kind 4: gray, and how much of it
exports.encode = (w, h, gray) => {
  const raw = Buffer.alloc((w + 1) * h);
  for (let y = 0; y < h; y++) Buffer.from(gray.buffer, gray.byteOffset + y * w, w).copy(raw, y * (w + 1) + 1);
  const ih = Buffer.alloc(13); ih.writeUInt32BE(w, 0); ih.writeUInt32BE(h, 4); ih[8] = 8;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ih), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
};
exports.write = (f, w, h, gray) => fs.writeFileSync(f, exports.encode(w, h, gray));
// Puts pictures {w,h,px,label?} side by side on one gray sheet.
exports.sheet = (list, cols, gap = 16, bg = 150) => {
  const cw = Math.max(...list.map(p => p.w)), ch = Math.max(...list.map(p => p.h)), rows = Math.ceil(list.length / cols);
  const w = cols * (cw + gap) + gap, h = rows * (ch + gap) + gap, px = new Uint8Array(w * h).fill(bg);
  list.forEach((p, i) => { const x0 = gap + (i % cols) * (cw + gap), y0 = gap + Math.floor(i / cols) * (ch + gap); for (let y = 0; y < p.h; y++) px.set(p.px.subarray(y * p.w, (y + 1) * p.w), (y0 + y) * w + x0); });
  return { w, h, px };
};
exports.half = p => { const w = p.w >> 1, h = p.h >> 1, px = new Uint8Array(w * h); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = 2 * y * p.w + 2 * x; px[y * w + x] = (p.px[i] + p.px[i + 1] + p.px[i + p.w] + p.px[i + p.w + 1]) >> 2; } return { w, h, px }; };
