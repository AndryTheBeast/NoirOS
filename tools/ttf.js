'use strict';
// A typeface file, read: its letters as closed lines, their widths, what is moved together. For tools/bake.js and tools/brand.js
const fs = require('fs');
class TTF {
  constructor(file) {
    const b = this.b = fs.readFileSync(file); this.t = {};
    for (let i = 0; i < b.readUInt16BE(4); i++) { const o = 12 + 16 * i; this.t[b.toString('latin1', o, o + 4)] = b.readUInt32BE(o + 8); }
    this.upm = b.readUInt16BE(this.t.head + 18); this.long = b.readInt16BE(this.t.head + 50);
    this.nh = b.readUInt16BE(this.t.hhea + 34); this.cmap = this.readCmap(); this.kern = this.readKern();
  }
  readCmap() {
    const b = this.b, c = this.t.cmap, m = new Map();
    for (let i = 0; i < b.readUInt16BE(c + 2); i++) {
      const s = c + b.readUInt32BE(c + 4 + 8 * i + 4); if (b.readUInt16BE(s) !== 4) continue;
      const n = b.readUInt16BE(s + 6) / 2;
      for (let k = 0; k < n; k++) {
        const end = b.readUInt16BE(s + 14 + 2 * k), st = b.readUInt16BE(s + 16 + 2 * n + 2 * k), d = b.readUInt16BE(s + 16 + 4 * n + 2 * k), rp = s + 16 + 6 * n + 2 * k, r = b.readUInt16BE(rp);
        for (let u = st; u <= end && u < 0xffff; u++) { let g = r ? b.readUInt16BE(rp + r + 2 * (u - st)) : u; if (g) g = (g + d) & 0xffff; if (g) m.set(u, g); }
      }
    }
    return m;
  }
  adv(g) { return this.b.readUInt16BE(this.t.hmtx + 4 * Math.min(g, this.nh - 1)); }
  loca(g) { return this.long ? this.b.readUInt32BE(this.t.loca + 4 * g) : 2 * this.b.readUInt16BE(this.t.loca + 2 * g); }
  // contours as closed lists of points, curves already cut into short lines
  outline(g, depth = 0) {
    const b = this.b, o = this.loca(g); if (o === this.loca(g + 1) || depth > 5) return [];
    let p = this.t.glyf + o; const nc = b.readInt16BE(p); p += 10; const out = [];
    if (nc < 0) {
      for (;;) {
        const f = b.readUInt16BE(p), gi = b.readUInt16BE(p + 2); p += 4; let dx, dy, a = 1, bb = 0, c = 0, d = 1;
        if (f & 1) { dx = b.readInt16BE(p); dy = b.readInt16BE(p + 2); p += 4; } else { dx = b.readInt8(p); dy = b.readInt8(p + 1); p += 2; }
        const f2 = () => { const v = b.readInt16BE(p) / 16384; p += 2; return v; };
        if (f & 8) a = d = f2(); else if (f & 64) { a = f2(); d = f2(); } else if (f & 128) { a = f2(); bb = f2(); c = f2(); d = f2(); }
        for (const ct of this.outline(gi, depth + 1)) out.push(ct.map(([x, y]) => [a * x + c * y + dx, bb * x + d * y + dy]));
        if (!(f & 32)) break;
      }
      return out;
    }
    const ends = []; for (let i = 0; i < nc; i++) { ends.push(b.readUInt16BE(p)); p += 2; }
    p += 2 + b.readUInt16BE(p); const n = ends[nc - 1] + 1, fl = [];
    while (fl.length < n) { const f = b[p++]; fl.push(f); if (f & 8) { let r = b[p++]; while (r--) fl.push(f); } }
    const rd = (s, same) => { let v = 0; return fl.map(f => { if (f & s) { const d = b[p++]; v += f & same ? d : -d; } else if (!(f & same)) { v += b.readInt16BE(p); p += 2; } return v; }); };
    const xs = rd(2, 16), ys = rd(4, 32); let s = 0;
    for (const e of ends) {
      const q = []; for (let i = s; i <= e; i++) q.push([xs[i], ys[i], fl[i] & 1]); s = e + 1; if (q.length < 2) continue;
      const full = []; q.forEach((a, i) => { const c = q[(i + 1) % q.length]; full.push(a); if (!a[2] && !c[2]) full.push([(a[0] + c[0]) / 2, (a[1] + c[1]) / 2, 1]); });
      while (!full[0][2]) full.push(full.shift());
      const c = []; for (let i = 0; i < full.length; i++) {
        const a = full[i]; if (!a[2]) continue; const m = full[(i + 1) % full.length]; c.push([a[0], a[1]]);
        const z = m[2] ? m : full[(i + 2) % full.length], N = 14;
        for (let k = 1; k < N; k++) { const t = k / N; c.push(m[2] ? [a[0] + (z[0] - a[0]) * t, a[1] + (z[1] - a[1]) * t] : [(1 - t) * (1 - t) * a[0] + 2 * t * (1 - t) * m[0] + t * t * z[0], (1 - t) * (1 - t) * a[1] + 2 * t * (1 - t) * m[1] + t * t * z[1]]); }
      }
      out.push(c);
    }
    return out;
  }
  readKern() { // GPOS, feature "kern", pair adjustment
    const b = this.b, G = this.t.GPOS, u = o => b.readUInt16BE(o), subs = [];
    if (!G) return () => 0;
    const FL = G + u(G + 6), LL = G + u(G + 8), want = new Set();
    for (let i = 0; i < u(FL); i++) if (b.toString('latin1', FL + 2 + 6 * i, FL + 6 + 6 * i) === 'kern') { const f = FL + u(FL + 6 + 6 * i); for (let k = 0; k < u(f + 2); k++) want.add(u(f + 4 + 2 * k)); }
    for (const li of want) { const L = LL + u(LL + 2 + 2 * li); for (let k = 0; k < u(L + 4); k++) { let s = L + u(L + 6 + 2 * k), ty = u(L); if (ty === 9) { ty = u(s + 2); s += b.readUInt32BE(s + 4); } if (ty === 2) subs.push(s); } }
    const cov = (c, g) => { if (u(c) === 1) { for (let i = 0; i < u(c + 2); i++) if (u(c + 4 + 2 * i) === g) return i; } else for (let i = 0; i < u(c + 2); i++) { const r = c + 4 + 6 * i; if (g >= u(r) && g <= u(r + 2)) return u(r + 4) + g - u(r); } return -1; };
    const cls = (c, g) => { if (u(c) === 1) { const s = u(c + 2); return g >= s && g < s + u(c + 4) ? u(c + 6 + 2 * (g - s)) : 0; } for (let i = 0; i < u(c + 2); i++) { const r = c + 4 + 6 * i; if (g >= u(r) && g <= u(r + 2)) return u(r + 4); } return 0; };
    const bits = v => { let n = 0; while (v) { n += v & 1; v >>= 1; } return n; };
    const memo = new Map(), c2 = (c, g) => { const k = c * 65536 + g; if (!memo.has(k)) memo.set(k, cls(c, g)); return memo.get(k); }, m3 = new Map(), cv = (c, g) => { const k = c * 65536 + g; if (!m3.has(k)) m3.set(k, cov(c, g)); return m3.get(k); };
    return (l, r) => {
      for (const s of subs) {
        const i = cv(s + u(s + 2), l); if (i < 0) continue; const v1 = u(s + 4), v2 = u(s + 6), z = 2 * (bits(v1) + bits(v2)); if (!(v1 & 4)) continue; const at = 2 * bits(v1 & 3);
        if (u(s) === 1) { const ps = s + u(s + 10 + 2 * i); for (let k = 0; k < u(ps); k++) { const q = ps + 2 + k * (2 + z); if (u(q) === r) return b.readInt16BE(q + 2 + at); } }
        else { const a = c2(s + u(s + 8), l), d = c2(s + u(s + 10), r); return b.readInt16BE(s + 16 + (a * u(s + 14) + d) * z + at); }
      }
      return 0;
    };
  }
}
module.exports = TTF;
