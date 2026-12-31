'use strict';
/* Bakes the typeface and the icons into one-bit pictures: core/gen/fonts.inc, core/gen/icons.inc.
 *   node tools/bake.js [--sheet DIR]
 * One bit means no gray to hide behind, so outlines are fitted to the pixels first:
 *   up and down: baseline, x-height, capitals and ascenders land on whole pixels;
 *   stems and bars: every one gets the same whole width, wherever it stands;
 *   the rest: the letter is moved by less than half a pixel to where its edges are cleanest. */
const fs = require('fs'), path = require('path'), vm = require('vm'), png = require('./png');
const ROOT = path.join(__dirname, '..');

// ---------------------------------------------------------------- the typeface
const TTF = require('./ttf.js');

// spans of ink along one line; ax = 0: along x at height v, ax = 1: along y at column v
function spans(cs, v, ax) {
  const c = []; const o = 1 - ax;
  for (const ct of cs) for (let i = 0, j = ct.length - 1; i < ct.length; j = i++) { const a = ct[j], b = ct[i]; if ((a[o] <= v) !== (b[o] <= v)) c.push([a[ax] + (v - a[o]) * (b[ax] - a[ax]) / (b[o] - a[o]), a[o] <= v ? 1 : -1]); }
  c.sort((p, q) => p[0] - q[0]); const out = []; let w = 0, s = 0;
  for (const [x, d] of c) { if (!w) s = x; w += d; if (!w && x > s) out.push([s, x]); }
  return out;
}
const bbox = cs => { let a = 1e9, b = 1e9, c = -1e9, d = -1e9; for (const ct of cs) for (const [x, y] of ct) { a = Math.min(a, x); b = Math.min(b, y); c = Math.max(c, x); d = Math.max(d, y); } return [a, b, c, d]; };
const warp = (cs, ax, map) => { // map: [[from, to]...] rising
  if (!map.length) return cs;
  const f = v => { if (v <= map[0][0]) return v + map[0][1] - map[0][0]; for (let i = 1; i < map.length; i++) if (v <= map[i][0]) { const [a, p] = map[i - 1], [b, q] = map[i]; return b - a < 1e-9 ? q : p + (v - a) * (q - p) / (b - a); } const l = map[map.length - 1]; return v + l[1] - l[0]; };
  return cs.map(c => c.map(([x, y]) => ax ? [x, f(y)] : [f(x), y]));
};
// finds strokes that run across the scan (stems for ax 0, bars for ax 1) and gives each a whole width
// hold: the lines a letter stands on and reaches up to. They are whole already and stay where they are, whatever happens to the strokes between them
function fit(cs, ax, std, width, need, hold = []) {
  const bb = bbox(cs), o = 1 - ax, lo = bb[o], hi = bb[o + 2], step = 0.25, found = [];
  for (let v = lo + step / 2; v < hi; v += step) for (const [a, b] of spans(cs, v, ax)) {
    if (b - a < std * 0.62 || b - a > std * 1.45) continue;
    let g = found.find(g => Math.abs(g.a / g.n - a) < 0.22 && Math.abs(g.b / g.n - b) < 0.22); if (!g) found.push(g = { a: 0, b: 0, n: 0 }); g.a += a; g.b += b; g.n++;
  }
  let st = found.filter(g => g.n * step >= need).map(g => ({ a: g.a / g.n, b: g.b / g.n, n: g.n })).sort((p, q) => q.n - p.n);
  const keep = []; for (const s of st) if (!keep.some(k => s.a < k.b + 0.6 && s.b > k.a - 0.6)) keep.push(s);
  keep.sort((p, q) => p.a - q.a); const map = hold.map(h => [h, h]), at = v => hold.find(h => Math.abs(h - v) < 0.6); let last = -1e9;
  for (const s of keep) {
    const foot = at(s.a), head = at(s.b), over = Math.min(...hold.filter(h => h > s.b - 0.6)); let a = foot !== undefined ? foot : head !== undefined ? head - width : Math.round((s.a + s.b) / 2 - width / 2);
    if (foot === undefined && a < last + 1) a = last + 1; if (foot === undefined && head === undefined && a + width > over - 1) a = over - 1 - width; if (a < last || head !== undefined && a < last + 1) continue;
    if (foot === undefined) map.push([s.a, a]); if (head === undefined) map.push([s.b, a + width]); last = a + width;
  }
  map.sort((p, q) => p[0] - q[0]); for (let i = 1; i < map.length; i++) if (map[i][0] - map[i - 1][0] < 0.01 || map[i][1] < map[i - 1][1]) map.splice(hold.includes(map[i][0]) && !hold.includes(map[i - 1][0]) ? --i : i--, 1);
  return map;
}
const SS = 16;
function raster(cs, free) { // one-bit picture; free: may be moved sideways by under half a pixel
  const [x0, y0, x1, y1] = bbox(cs), X = Math.floor(x0) - 1, Y = Math.floor(y0 + 1e-6), W = Math.ceil(x1) - X + 2, H = Math.max(1, Math.ceil(y1 - 1e-6) - Y), acc = new Float64Array(W * SS * H);
  for (let r = 0; r < H; r++) for (let k = 0; k < SS; k++) for (const [a, b] of spans(cs, Y + r + (k + 0.5) / SS, 0)) { const s = Math.round((a - X) * SS), e = Math.round((b - X) * SS); for (let q = s; q < e; q++) acc[r * W * SS + q]++; }
  const at = off => { let bad = 0; const cov = new Float64Array(W * H); for (let r = 0; r < H; r++) for (let c = 0; c < W; c++) { let s = 0; for (let k = 0; k < SS; k++) s += acc[r * W * SS + c * SS + k - off] || 0; const v = cov[r * W + c] = s / (SS * SS); bad += Math.min(v, 1 - v) ** 2; } return { bad, cov }; };
  let best = at(0); if (free) for (let o = 1; o <= 7; o++) for (const q of [o, -o]) { const t = at(q); if (t.bad < best.bad - 0.05) best = t; }
  let l = W, r = -1, t = -1, b = H; const on = (c, y) => best.cov[y * W + c] >= 0.5;
  for (let y = 0; y < H; y++) for (let c = 0; c < W; c++) if (on(c, y)) { l = Math.min(l, c); r = Math.max(r, c); b = Math.min(b, y); t = Math.max(t, y); }
  if (r < 0) return { w: 0, h: 0, x: 0, y: 0, rows: [] };
  const rows = []; for (let y = t; y >= b; y--) { const q = []; for (let c = l; c <= r; c++) q.push(on(c, y) ? 1 : 0); rows.push(q); }
  return { w: r - l + 1, h: t - b + 1, x: X + l, y: Y + t + 1, rows }; // y: top edge above the baseline
}
const pack = rows => { const o = []; for (const r of rows) for (let i = 0; i < r.length; i += 8) { let v = 0; for (let k = 0; k < 8; k++) v = v << 1 | (r[i + k] || 0); o.push(v); } return o; };

const range = (a, b) => Array.from({ length: b - a + 1 }, (_, i) => a + i);
const LATIN = [...range(32, 126), ...range(160, 255), ...range(0x100, 0x17f), 0x218, 0x219, 0x21a, 0x21b, 0x2013, 0x2014, 0x2018, 0x2019, 0x201a, 0x201c, 0x201d, 0x201e, 0x2020, 0x2022, 0x2026, 0x2030, 0x2039, 0x203a, 0x20ac, 0x2122, 0x2212].filter(c => c !== 0xad);
const DIGITS = [...'0123456789:-+./, °%AMPamp'].map(c => c.codePointAt(0)).sort((a, b) => a - b);
const FONTS = [ // name, weight, size in px, letters
  ['b18', 'Bold', 18, LATIN], ['r20', 'Regular', 20, LATIN], ['r22', 'Regular', 22, LATIN], ['b22', 'Bold', 22, LATIN], ['r26', 'Regular', 26, LATIN], ['b26', 'Bold', 26, LATIN],
  ['r30', 'Regular', 30, LATIN], ['b30', 'Bold', 30, LATIN], ['r34', 'Regular', 34, LATIN], ['b34', 'Bold', 34, LATIN], ['b40', 'Bold', 40, LATIN], ['l40', 'Light', 40, LATIN],
  ['b56', 'Bold', 56, LATIN], ['l56', 'Light', 56, [79, 83]] /* the OS of the name */, ['l72', 'Light', 72, DIGITS], ['b96', 'Bold', 96, DIGITS], ['l176', 'Light', 176, DIGITS], ['b176', 'Bold', 176, DIGITS], ['b300', 'Bold', 300, [...'0123456789'].map(c => c.charCodeAt(0))], ['b340', 'Bold', 340, [...'0123456789'].map(c => c.charCodeAt(0))]];
const WIDTH = { b18: 3 }; // a bold of 2 px could not be told from a regular of 2
const faces = {}; for (const w of ['Regular', 'Bold', 'Light']) faces[w] = new TTF(path.join(ROOT, 'assets/fonts/Lato-' + w + '.ttf'));

function bakeFont([name, weight, size, letters]) {
  const f = faces[weight], k = size / f.upm, top = c => bbox(faces.Bold.outline(faces.Bold.cmap.get(c.codePointAt(0))))[3] * k; // heights are Bold's in every weight: one line, one height
  const own = c => bbox(f.outline(f.cmap.get(c.codePointAt(0))))[3] * k, small = size <= 56, xh = own('x'), cap = own('H'), asc = own('l'), dig = own('1'), X = Math.round(top('x')), C = Math.round(top('H')), A = Math.round(top('l')), under = bbox(f.outline(f.cmap.get(112)))[1] * k, D = Math.round(under);
  const lspan = spans(f.outline(f.cmap.get(108)), 500, 0)[0], stem = (lspan[1] - lspan[0]) * k, bar = (t => t[t.length - 1][1] - t[t.length - 1][0])(spans(f.outline(f.cmap.get(84)), bbox(f.outline(f.cmap.get(84)))[0] + 150, 1)) * k;
  const sw = WIDTH[name] || Math.max(1, Math.round(stem)), bw = Math.max(1, Math.round(bar)), glyphs = [];
  for (const cp of letters) {
    const g = f.cmap.get(cp); if (!g) continue; let cs = f.outline(g).map(c => c.map(([x, y]) => [x * k, y * k])), adv = f.adv(g) * k, pic = { w: 0, h: 0, x: 0, y: 0, rows: [] };
    if (cp >= 48 && cp <= 57 || cp === 58) adv = Math.round(adv);
    if (cs.length) {
      const bb = bbox(cs), ov = size * 0.018 + 0.05, near = (v, t) => Math.abs(v - t) <= ov, map = [];
      const low = cp >= 97 && cp <= 122 || cp >= 0xdf && cp !== 0xf7 && cp < 0x2000, dot = !small && cp === 58, deep = near(bb[1], under);
      if (deep) map.push([bb[1], D]); if (near(bb[1], 0) || bb[1] < 0) map.push([near(bb[1], 0) ? Math.min(bb[1], 0) : 0, 0]);
      if (low && bb[3] > xh + ov) map.push([xh + ov * 0.5, X]); if (cp >= 0xc0 && cp < 0xdf && bb[3] > cap + ov) map.push([cap, C]);
      if (!dot) { if (near(bb[3], xh)) map.push([bb[3], X]); else if (low && near(bb[3], asc)) map.push([bb[3], A]); else if (near(bb[3], cap) || near(bb[3], dig)) map.push([bb[3], C]); else if (near(bb[3], asc)) map.push([bb[3], A]); }
      map.sort((p, q) => p[0] - q[0]); const own = map.filter((m, i) => !i || m[0] - map[i - 1][0] > 0.01), hold = [...new Set(own.map(m => m[1]))]; cs = warp(cs, 1, own);
      let free = true;
      if (small) { cs = warp(cs, 1, fit(cs, 1, bar, bw, size * 0.1, hold)); const m = fit(cs, 0, stem, sw, size * 0.17); if (m.length) { cs = warp(cs, 0, m); free = false; } }
      else { const m = fit(cs, 0, stem, Math.round(stem), size * 0.17); if (m.length) { cs = warp(cs, 0, m); free = false; } cs = warp(cs, 1, fit(cs, 1, bar, Math.round(bar), size * 0.1, hold)); }
      pic = raster(cs, free);
      if (cp === 58 && (C - pic.h) % 2) { const gap = pic.rows.findIndex(r => !r.includes(1)); pic.rows.splice(gap, 1); pic.h--; pic.y--; } // so that it can stand in the very middle between digits; the dots stay round
    }
    glyphs.push({ cp, adv: Math.round(adv * 16), ...pic });
  }
  return { name, weight, size, cap: C, xh: X, asc: A, desc: Math.round(-bbox(f.outline(f.cmap.get(112)))[1] * k), sw, bw, glyphs };
}

// ---------------------------------------------------------------- the icons
const box = { window: { KOS: {}, localStorage: { getItem: () => null } }, document: {} }; vm.runInNewContext(fs.readFileSync(path.join(ROOT, 'assets/icons.js'), 'utf8'), box);
const OWN = {
  level: '<rect x="2.5" y="7.5" width="19" height="9" rx="4.5"/><path d="M9 7.5v9M15 7.5v9"/><circle cx="12" cy="12" r="1.4" class="f"/>',
  left: '<path d="M15 5l-7 7 7 7"/>', right: '<path d="M9 5l7 7-7 7"/>', keys: '<rect x="2.5" y="6.5" width="19" height="11" rx="2.5"/><path d="M7 12h.01M10.3 12h.01M13.7 12h.01M17 12h.01" stroke-width="2.6"/>',
  card: '<path d="M6 3.5h8.5l4.5 4.5v12.5H6z"/><path d="M9.5 7v3M12.5 7v3"/>', rotate: '<rect x="3.5" y="3.5" width="9" height="13" rx="2"/><path d="M16 10.5h2.5a2 2 0 0 1 2 2v6a2 2 0 0 1-2 2h-8a2 2 0 0 1-2-2V20"/>', quarter: '<path d="M8 3.5l-4 5M4 3.5h4"/>',
  // what the front keys do, one drawing for each meaning
  backspace: '<path d="M8.5 5H20a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H8.5L2 12z"/><path d="M12 9.5l5 5M17 9.5l-5 5"/>', return: '<path d="M10 5.5L3.5 12l6.5 6.5M4 12h16.5"/>', go: '<path d="M14 5.5l6.5 6.5-6.5 6.5M20 12H3.5"/>', select: '<circle cx="12" cy="12" r="8.5"/><circle cx="12" cy="12" r="4" class="f"/>', chosen: '<circle cx="12" cy="12" r="9"/><path d="M8 12.5l3 3 5.5-6"/>',
  read: '<path d="M12 7.5L8 5H2.5v12.5H8l4 2.5 4-2.5h5.5V5H16z"/><path d="M12 7.5V20"/>', undo: '<path d="M8.5 4L4 8.5 8.5 13M4.5 8.5H14a5.5 5.5 0 0 1 5.5 5.5a5.5 5.5 0 0 1-5.5 5.5h-4"/>', trash: '<path d="M4 7h16M9 7V4h6v3M6.5 7v11.5a2 2 0 0 0 2 2h7a2 2 0 0 0 2-2V7M10 11v5M14 11v5"/>', up: '<path d="M5 15.5l7-7 7 7"/>', down: '<path d="M5 8.5l7 7 7-7"/>', show: '<path d="M2.5 12C5 7.5 8.2 5.5 12 5.5s7 2 9.5 6.5c-2.5 4.5-5.7 6.5-9.5 6.5S5 16.5 2.5 12z"/><circle cx="12" cy="12" r="2.6" class="f"/>', swap: '<path d="M3.5 8h17M16.5 4l4 4-4 4M20.5 16h-17M7.5 12l-4 4 4 4"/>',
  link: '<path d="M9 15l6-6M11 7.5L13.5 5a3.9 3.9 0 0 1 5.5 5.5L16.5 13M13 16.5L10.5 19A3.9 3.9 0 0 1 5 13.5L7.5 11"/>', skip: '<path d="M4.5 5v14l11-7zM19.5 5v14"/>', again: '<path d="M20 12a8 8 0 1 1-2.5-5.8"/><path d="M20.5 3v4.5H16"/>', on: '<rect x="2.5" y="6" width="19" height="12" rx="6"/><circle cx="15.5" cy="12" r="3.4" class="f"/>', off: '<rect x="2.5" y="6" width="19" height="12" rx="6"/><circle cx="8.5" cy="12" r="2.4"/>', put: '<path d="M12 3.5V15M7 10l5 5 5-5M4 20h16"/>', menu: '<path d="M4 6.5h16M4 12h16M4 17.5h16"/>',
};
// Drawn on a grid of one stroke's width: every line stands on whole pixels at every size, and a gap is never narrower than a line.
// The middles of the lines have odd numbers (in 24ths); a number with a fraction is a free curve. class c rubs out a rim around what comes next.
const FIRM = {
  'work': '<rect x="2" y="7" width="20" height="14" rx="2"/><path d="M8 7V3h8v4M2 13h20"/>',
  'day': '<rect x="2" y="4" width="20" height="18" rx="3"/><path d="M2 8.6667h20M8 2v2.6667M16 2v2.6667"/>',
  'moon': '<path d="M22 13A10 10 0 1 1 11 2 8 8 0 0 0 22 13z"/>',
  'sun': '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M19.07 4.93l-1.41 1.41M6.34 17.66l-1.41 1.41"/>',
  'cloud': '<path d="M6 18h12a4 4 0 0 0 0-8 6.6 6.6 0 0 0-12.6 1.6A3.2 3.2 0 0 0 6 18z"/>',
  'move': '<path d="M12 2v20M2 12h20M9 5l3-3 3 3M9 19l3 3 3-3M5 9l-3 3 3 3M19 9l3 3-3 3"/>',
  'search': '<circle cx="10" cy="10" r="8"/><path d="M15.7 15.7L22 22"/>',
  'wallet': '<path d="M19 7V5a2 2 0 0 0-2-2H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2V9a2 2 0 0 0-2-2H4a2 2 0 0 1-2-2"/><circle cx="17" cy="14" r="1.6" class="f"/>',
  'leaf': '<path d="M3 21C3 11 9 3 21 3c0 12-8 18-18 18z"/><path d="M3 21c4-5 7-8 11-10"/>',
  'fog': '<path d="M2 5h20M6 11h12M2 17h20"/>',
  'ticket': '<path d="M2 6h20v3a3 3 0 0 0 0 6v3H2v-3a3 3 0 0 0 0-6zM14 10h.01M14 14h.01"/>',
  'user': '<circle cx="12" cy="6" r="4"/><path d="M4 21a8 7 0 0 1 16 0"/>',
  'timer': '<circle cx="12" cy="14" r="8"/><path d="M10 1h4M12 10v4M19.4 6.6l1.4-1.4"/>',
  'bookmark': '<path d="M4 2h16v20l-8-6-8 6z"/>',
  'rotate': '<rect x="2" y="2" width="10" height="14" rx="2"/><path d="M16 8h4a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2h-9a2 2 0 0 1-2-2"/>',
  'copy': '<rect x="8" y="8" width="14" height="14" rx="2"/><path d="M16 8V4a2 2 0 0 0-2-2H4a2 2 0 0 0-2 2v10a2 2 0 0 0 2 2h4"/>',
  'select': '<circle cx="12" cy="12" r="10"/><circle cx="12" cy="12" r="5" class="f"/>',
  'chosen': '<circle cx="12" cy="12" r="10"/><path d="M7.4 12.6l3.2 3.2 6-6.8"/>',
  'power': '<path d="M12 2v9M6 6.3a9 9 0 1 0 12 0"/>',
  'info': '<circle cx="12" cy="12" r="10"/><path d="M12 11v6M12 7h.01"/>',
  'contrast': '<circle cx="12" cy="12" r="10"/><path d="M12 2a10 10 0 0 1 0 20z" class="f"/>',
  'tiles': '<rect x="2" y="2" width="20" height="20" rx="3"/><path d="M12 2v20M2 12h20"/><path d="M5.001 5.001h4v4h-4z" class="f"/>',
  'camera': '<path d="M2 8a2 2 0 0 1 2-2h2l2-3h8l2 3h2a2 2 0 0 1 2 2v11a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2z"/><circle cx="12" cy="13" r="4"/>',
  'focus': '<circle cx="12" cy="12" r="10"/><circle cx="12" cy="12" r="6"/><circle cx="12" cy="12" r="2" class="f"/>',
  'clock': '<circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 3"/>',
  'folder': '<path d="M2 6a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2z"/>',
  'todo': '<rect x="2" y="2" width="20" height="20" rx="3"/><path d="M7.2 12.6l3.4 3.4 6.4-7.2"/>',
  'calendar': '<rect x="2" y="4" width="20" height="18" rx="3"/><path d="M2 9h20M8 2v3M16 2v3"/>',
  'list': '<path d="M3 5h.01M8 5h13M3 11h.01M8 11h13M3 17h.01M8 17h13"/>',
  'repeat': '<path d="M17 1l4 4-4 4M3 11V9a4 4 0 0 1 4-4h14M7 23l-4-4 4-4M21 13v2a4 4 0 0 1-4 4H3"/>',
  'swap': '<path d="M3 7h18M17 3l4 4-4 4M21 17H3M7 13l-4 4 4 4"/>',
  'off': '<rect x="2" y="6" width="20" height="12" rx="6"/><circle cx="8" cy="12" r="3" class="f"/>',
  'on': '<rect x="2" y="6" width="20" height="12" rx="6" class="f"/><rect x="2" y="6" width="20" height="12" rx="6"/><circle cx="16" cy="12" r="3" class="x"/>',
  'place': '<path d="M12 23c-5.5-6-8-9.5-8-13a8 8 0 0 1 16 0c0 3.5-2.5 7-8 13z"/><circle cx="12" cy="10" r="2" class="f"/>',
  'bolt': '<path d="M14 1L4 14h7l-1 9 10-13h-7z" class="f"/>',
  'globe': '<circle cx="12" cy="12" r="10"/><path d="M2 12h20M12 2c-5.6 5.4-5.6 14.6 0 20M12 2c5.6 5.4 5.6 14.6 0 20"/>',
  'journal': '<rect x="3" y="1" width="16" height="20" rx="1"/><path d="M7 7h8M7 11h8"/>',
  'news': '<path d="M1 3h14v16H3a2 2 0 0 1-2-2zM15 7h6v10a2 2 0 0 1-2 2h-4M5 7h6M5 11h6M5 15h6"/>',
  'widgets': '<rect x="1" y="1" width="8" height="8" rx="1"/><circle cx="17" cy="5" r="4"/><rect x="1" y="13" width="8" height="8" rx="1"/><rect x="13" y="13" width="8" height="8" rx="1"/>',
  'grid': '<rect x="1" y="1" width="8" height="8" rx="1"/><rect x="13" y="1" width="8" height="8" rx="1"/><rect x="1" y="13" width="8" height="8" rx="1"/><rect x="13" y="13" width="8" height="8" rx="1"/>',
  'trash': '<path d="M4 5h16M8 5V1h8v4M6 5v14a2 2 0 0 0 2 2h8a2 2 0 0 0 2-2V5M10 10v6M14 10v6"/>',
  'keyboard': '<rect x="1" y="3" width="20" height="16" rx="3"/><path d="M5 7h.01M9 7h.01M13 7h.01M17 7h.01M7 11h.01M11 11h.01M15 11h.01M7 15h8"/>',
  'calculator': '<rect x="3" y="1" width="16" height="20" rx="3"/><path d="M7 5h8M7 9h.01M11 9h.01M15 9h.01M7 13h.01M11 13h.01M15 13h.01M7 17h.01M11 17h.01M15 17h.01"/>',
  'keys': '<rect x="1" y="5" width="20" height="12" rx="3"/><path d="M7 11h.01M11 11h.01M15 11h.01"/>',
  'more': '<path d="M4 12h.01M12 12h.01M20 12h.01" stroke-width="3"/>',
  'dice': '<rect x="2" y="2" width="20" height="20" rx="3"/><path d="M8 8h.01M16 8h.01M12 12h.01M8 16h.01M16 16h.01"/>',
  'bars': '<path d="M2 4v16M6 4v16M18 4v16M22 4v16"/><path d="M9.001 3h2v18h-2zM13.001 3h2v18h-2z" class="f"/>',
  'qr': '<rect x="1" y="1" width="6" height="6" rx="1"/><rect x="15" y="1" width="6" height="6" rx="1"/><rect x="1" y="15" width="6" height="6" rx="1"/><path d="M15 15h.01M19 15h2M15 19v2M19 19h2v2M11 1v2M11 7v4h-2M1 11h4M15 11h.01M19 11h2M11 15v.01M11 19v2"/>',
  'drizzle': '<path d="M6 14h12a4 4 0 0 0 0-8 6.6 6.6 0 0 0-12.6 1.6A3.2 3.2 0 0 0 6 14z"/><path d="M8 18v2M16 18v2M12 20v2"/>',
  'rain': '<path d="M6 14h12a4 4 0 0 0 0-8 6.6 6.6 0 0 0-12.6 1.6A3.2 3.2 0 0 0 6 14z"/><path d="M9 18l-2 4M13 18l-2 4M17 18l-2 4"/>',
  'snow': '<path d="M6 14h12a4 4 0 0 0 0-8 6.6 6.6 0 0 0-12.6 1.6A3.2 3.2 0 0 0 6 14z"/><path d="M8 18h.01M16 18h.01M12 20h.01M8 22h.01M16 22h.01"/>',
  'storm': '<path d="M6 14h12a4 4 0 0 0 0-8 6.6 6.6 0 0 0-12.6 1.6A3.2 3.2 0 0 0 6 14z"/><path d="M13 11l-4 6h5l-3 5" class="c"/><path d="M13 11l-4 6h5l-3 5"/>',
  'cloud-sun': '<circle cx="9" cy="9" r="3"/><path d="M9 1v1M1 9h1M3.3 3.3l.8.8M14.7 3.3l-.8.8"/><path d="M9 21h9a3.5 3.5 0 0 0 0-7 5.2 5.2 0 0 0-9.7 1.1A3 3 0 0 0 9 21z" class="c"/><path d="M9 21h9a3.5 3.5 0 0 0 0-7 5.2 5.2 0 0 0-9.7 1.1A3 3 0 0 0 9 21z"/>',
  'cloud-moon': '<path d="M9.85 1.04A6.5 6.5 0 1 0 16.85 9.04 8 8 0 0 1 9.85 1.04z"/><path d="M9 21h9a3.5 3.5 0 0 0 0-7 5.2 5.2 0 0 0-9.7 1.1A3 3 0 0 0 9 21z" class="c"/><path d="M9 21h9a3.5 3.5 0 0 0 0-7 5.2 5.2 0 0 0-9.7 1.1A3 3 0 0 0 9 21z"/>',
  'thermo': '<path d="M15 13V4a3 3 0 0 0-6 0v9a5 5 0 1 0 6 0z"/><circle cx="12.001" cy="17" r="2" class="f"/>',
  'edit': '<path d="M3 21v-5L14 5l5 5L8 21z"/><path d="M10.5 8.5l5 5"/>',
  'wifi': '<path d="M8.46 15.46a5 5 0 0 1 7.08 0M5.64 12.64a9 9 0 0 1 12.72 0M2.81 9.81a13 13 0 0 1 18.38 0"/><circle cx="12.001" cy="19" r="2" class="f"/>',
  'wifiOff': '<path d="M8.46 15.46a5 5 0 0 1 7.08 0M5.64 12.64a9 9 0 0 1 12.72 0M2.81 9.81a13 13 0 0 1 18.38 0"/><circle cx="12.001" cy="19" r="2" class="f"/><path d="M17 15l6 6M23 15l-6 6" class="c"/><path d="M17 15l6 6M23 15l-6 6"/>',
  'bell': '<path d="M4 17h16M6 17v-6a6 6 0 0 1 12 0v6M12 3v1M10 21h4"/>',
  'quiet': '<path d="M4 17h16M6 17v-6a6 6 0 0 1 12 0v6M10 21h4"/><path d="M3 3l18 18" class="c"/><path d="M3 3l18 18"/>',
  'lock': '<rect x="4" y="10" width="16" height="11" rx="2"/><path d="M8 10V7a4 4 0 0 1 8 0v3"/>',
  'unlock': '<rect x="4" y="10" width="16" height="11" rx="2"/><path d="M8 10V7a4 4 0 0 1 7.7-1.5"/>',
  'notes': '<path d="M5 1h8l6 6v14H5z"/><path d="M13 1v6h6z" class="f"/><path d="M9 13h6M9 17h6"/>',
  'file': '<path d="M5 1h8l6 6v14H5z"/><path d="M13 1v6h6z" class="f"/>',
  'image': '<rect x="2" y="3" width="20" height="18" rx="2"/><circle cx="8" cy="9" r="2" class="f"/><path d="M22 16l-5-5L7 21"/>',
  'battery': '<rect x="1" y="7" width="18" height="10" rx="2"/><path d="M23 11v2"/>',
  'sliders': '<path d="M3 7h10M19 7h2M3 17h2M11 17h10"/><circle cx="16" cy="7" r="3"/><circle cx="8" cy="17" r="3"/>',
  'refresh': '<path d="M22 3v7h-7z" class="f"/><path d="M2 21v-7h7z" class="f"/><path d="M4.4 9a8 8 0 0 1 13.3-3l1.3 1.5M19.6 15a8 8 0 0 1-13.3 3L5 16.5"/>',
  'again': '<path d="M22 2v7h-7z" class="f"/><path d="M20 13a8 8 0 1 1-2.6-7l1.2 1"/>',
  'habit': '<rect x="2" y="3" width="20" height="18" rx="2"/><path d="M2 9h20M8 14.5l3 3 5-5.5"/>',
  'mine': '<circle cx="12" cy="12" r="5" class="f"/><path d="M12 2v20M2 12h20M6 6l12 12M18 6L6 18"/>',
  'level': '<rect x="2" y="7" width="20" height="10" rx="4"/><path d="M8 7v10M16 7v10"/><circle cx="12" cy="12" r="1.6" class="f"/>',
  'card': '<path d="M5 1h8l6 6v14H5z"/><path d="M9 6v3M13 6v3"/>',
  // the games and the Companion
  'sudoku': '<rect x="3" y="3" width="18" height="18" rx="1"/><path d="M9 3v18M15 3v18M3 9h18M3 15h18"/><path d="M3 3h6v6H3zM9 9h6v6H9zM15 15h6v6h-6z" class="f"/>',
  'pixels': '<path d="M4 3h6v3h3V3h6v3h3v6h-3v3h-3v3h-3v3h-3v-3H7v-3H4v-3H1V6h3z" class="f"/>',
  'bubbles': '<circle cx="8" cy="15" r="6"/><circle cx="18" cy="6" r="4"/><circle cx="19" cy="17" r="2" class="f"/>',
  'rock': '<path d="M5 19l-2-6 4-7 8-3 5 5 1 7-4 4z"/><path d="M8 11l4-3"/>',
  'game': '<path d="M7 7h10a5 5 0 0 1 5 5v4a3 3 0 0 1-5.4 1.8L15 16H9l-1.6 1.8A3 3 0 0 1 2 16v-4a5 5 0 0 1 5-5z"/><path d="M8 9.5v3.6M6.2 11.3h3.6"/><circle cx="15" cy="13" r="1" class="f"/><circle cx="18" cy="11" r="1" class="f"/>',
  'pet': '<path d="M12 12c2.8 0 5.5 2.8 5.5 5.6 0 1.9-1.3 3.1-2.9 3.1-1 0-1.6-.4-2.6-.4s-1.6.4-2.6.4c-1.6 0-2.9-1.2-2.9-3.1C6.5 14.8 9.2 12 12 12z"/><ellipse cx="4" cy="11.5" rx="2.1" ry="2.7" class="f"/><ellipse cx="8.8" cy="5.5" rx="2.2" ry="3" class="f"/><ellipse cx="15.2" cy="5.5" rx="2.2" ry="3" class="f"/><ellipse cx="20" cy="11.5" rx="2.1" ry="2.7" class="f"/>',
  'pet-owl': '<path d="M3 3c3 2 6 2 9 2s6 0 9-2v10a9 8 0 0 1-18 0z"/><circle cx="8.5" cy="11" r="2.5" class="f"/><circle cx="15.5" cy="11" r="2.5" class="f"/><path d="M9.9 15.200h4.200L12 18.200z" class="f"/>',
  'pet-fox': '<path d="M4 3.6c2.1.6 4 1.8 5.3 3.4 1.8-.4 3.6-.4 5.4 0 1.3-1.6 3.2-2.8 5.3-3.4.7 2.6.8 4.8.6 7-.1 1.2.5 1.9.5 3.1 0 2.5-4.9 7.3-9.1 7.3s-9.1-4.8-9.1-7.3c0-1.2.6-1.9.5-3.1-.2-2.2-.1-4.4.6-7z"/><circle cx="8.5" cy="12.4" r="1.3" class="f"/><circle cx="15.5" cy="12.4" r="1.3" class="f"/><ellipse cx="12" cy="17" rx="1.9" ry="1.4" class="f"/>',
  'pet-blot': '<path d="M10.9 3.2c.6-.8 1.6-.8 2.2 0 3.6 4.6 6 7.4 6 10.7a7.1 7.1 0 01-14.2 0c0-3.3 2.4-6.1 6-10.7z"/><circle cx="9.3" cy="12.8" r="1.3" class="f"/><circle cx="14.7" cy="12.8" r="1.3" class="f"/><path d="M9.7 16.8c1.3 1 3.3 1 4.6 0"/>',
  'pet-cat': '<path d="M5 3.6c1.7.4 3.2 1.1 4.5 2.1 1.7-.3 3.3-.3 5 0 1.3-1 2.8-1.7 4.5-2.1.4 1.7.5 3.5.3 5.3.4 1.2.6 2.5.6 3.9 0 4.7-3.1 7.8-7.9 7.8s-7.9-3.1-7.9-7.8c0-1.4.2-2.7.6-3.9C4.5 7.1 4.6 5.3 5 3.6z"/><circle cx="8.7" cy="12.6" r="1.3" class="f"/><circle cx="15.3" cy="12.6" r="1.3" class="f"/><ellipse cx="12" cy="16.2" rx="1.5" ry="1.1" class="f"/><path d="M12 6v3"/><path d="M1.3 13.1l2.2.3M1.7 16.9l2.3-.6M22.7 13.1l-2.2.3M22.3 16.9l-2.3-.6"/>',
};
Object.assign(OWN, FIRM);
const EVEN = new Set(['place', 'power', 'globe', 'bookmark', 'camera', 'bell', 'quiet', 'mine', 'user', 'timer', 'info', 'clock', 'contrast', 'focus', 'select', 'chosen', 'tiles', 'todo', 'habit', 'image', 'folder', 'copy', 'rotate']); // their middle is the line at 12, so a free curve moves half a pixel with it where a line has three
const svg = n => OWN[n] || box.window.KOS.icon(n);
function parsePath(d) {
  const t = d.match(/[a-zA-Z]|-?(?:\d+\.\d*|\.\d+|\d+)(?:e-?\d+)?/g), out = []; let raw = d, i = 0, s = raw.replace(/,/g, ' ');
  const num = () => { const m = /^\s*(-?(?:\d+\.\d*|\.\d+|\d+))/.exec(s.slice(i)); if (!m) return null; i += m[0].length; return +m[1]; };
  const flag = () => { const m = /^\s*([01])/.exec(s.slice(i)); i += m[0].length; return +m[1]; };
  let c = '', x = 0, y = 0, sx = 0, sy = 0, lc = null;
  for (;;) {
    const m = /^\s*([a-zA-Z])/.exec(s.slice(i)); if (m) { c = m[1]; i += m[0].length; } else if (i >= s.trimEnd().length) break;
    const r = c === c.toLowerCase(), C = c.toUpperCase(), ax = r ? x : 0, ay = r ? y : 0;
    if (C === 'Z') { out.push({ c: 'Z' }); x = sx; y = sy; lc = null; continue; }
    if (C === 'M') { x = ax + num(); y = ay + num(); sx = x; sy = y; out.push({ c: 'M', x, y }); c = r ? 'l' : 'L'; lc = null; }
    else if (C === 'L') { x = ax + num(); y = ay + num(); out.push({ c: 'L', x, y }); lc = null; } else if (C === 'H') { x = ax + num(); out.push({ c: 'L', x, y }); lc = null; } else if (C === 'V') { y = ay + num(); out.push({ c: 'L', x, y }); lc = null; }
    else if (C === 'C' || C === 'S') { let a, b; if (C === 'C') { a = ax + num(); b = ay + num(); } else { a = lc ? 2 * x - lc[0] : x; b = lc ? 2 * y - lc[1] : y; } const e = ax + num(), f = ay + num(), nx = ax + num(), ny = ay + num(); out.push({ c: 'C', p: [a, b, e, f], x: nx, y: ny }); x = nx; y = ny; lc = [e, f]; }
    else if (C === 'A') { const rx = num(), ry = num(), ro = num(), la = flag(), sw = flag(), nx = ax + num(), ny = ay + num(); out.push({ c: 'A', rx, ry, ro, la, sw, dx: Math.abs(nx - x), dy: Math.abs(ny - y), x: nx, y: ny }); x = nx; y = ny; lc = null; }
    else throw new Error('path ' + c + ' in ' + d);
  }
  return out;
}
function arc(x1, y1, a, x2, y2, rx, ry) { // to points, by the SVG standard's own reckoning
  const dx = (x1 - x2) / 2, dy = (y1 - y2) / 2; let l = dx * dx / (rx * rx) + dy * dy / (ry * ry); if (l > 1) { rx *= Math.sqrt(l); ry *= Math.sqrt(l); l = 1; }
  const q = Math.sqrt(Math.max(0, (rx * rx * ry * ry - rx * rx * dy * dy - ry * ry * dx * dx) / (rx * rx * dy * dy + ry * ry * dx * dx))) * (a.la === a.sw ? -1 : 1), cx1 = q * rx * dy / ry, cy1 = -q * ry * dx / rx, cx = cx1 + (x1 + x2) / 2, cy = cy1 + (y1 + y2) / 2;
  const t1 = Math.atan2((dy - cy1) / ry, (dx - cx1) / rx), t2 = Math.atan2((-dy - cy1) / ry, (-dx - cx1) / rx); let dt = t2 - t1; if (a.sw && dt < 0) dt += 2 * Math.PI; if (!a.sw && dt > 0) dt -= 2 * Math.PI;
  const o = []; for (let i = 1; i <= 40; i++) o.push([cx + rx * Math.cos(t1 + dt * i / 40), cy + ry * Math.sin(t1 + dt * i / 40)]); return o;
}
const odds = []; // the ones that stay odd
function bakeIcon(name, S) { if (FIRM[name]) return drawIcon(name, S, 1); let p; for (const K of S === 36 ? [1] : [1, 0.97, 1.03, 0.94, 1.06, 0.91, 1.09, 0.88]) { const q = drawIcon(name, S, K); p = p || q; if (S === 36 || (q.w % 2 === 0 && q.h % 2 === 0)) return q; } if (['back', 'left', 'right'].includes(name)) for (const X of [0.9, 1.1, 0.85, 1.15, 1.2, 0.8]) { const q = drawIcon(name, S, 1, X); if (q.w % 2 === 0 && q.h % 2 === 0) return q; } odds.push(name + ' ' + S); return p; } // a little larger or smaller, until its ink has a middle
function drawIcon(name, S, K, X = 1) {
  const firm = !!FIRM[name], s0 = firm && S === 28 ? 1 : Math.floor(S / 24 * 2) / 2 === S / 24 ? S / 24 : (S - 1) / 24, s = s0 * K, w = Math.round(2.0 * s0), odd = w % 2, N = firm ? S : odd ? (S % 2 ? S : S + 1) : S, mid = N / 2, off = firm ? (S - 24 * s) / 2 : 0;
  const sn = v => { if (firm) return off + (Number.isInteger(v) ? odd ? Math.floor(v * s + 1e-6) + 0.5 : Math.round(v * s) : v * s + (odd && EVEN.has(name) ? 0.5 : 0)); const d = (v - 12) * s; return mid + Math.sign(d) * Math.round(Math.abs(d) - 1e-6); }, sc = v => firm ? off + v * s + (odd && EVEN.has(name) ? 0.5 : 0) : mid + (v - 12) * s, px = new Uint8Array(N * N), src = svg(name);
  let ink = 1; const stroke = (pts, sw) => { const h = sw / 2 - 0.06; for (let i = 0; i < Math.max(1, pts.length - 1); i++) { const a = pts[i], b = pts[i + 1] || a, dx = b[0] - a[0], dy = b[1] - a[1], L = dx * dx + dy * dy; for (let y = Math.max(0, Math.floor(Math.min(a[1], b[1]) - h)); y < Math.min(N, Math.max(a[1], b[1]) + h); y++) for (let x = Math.max(0, Math.floor(Math.min(a[0], b[0]) - h)); x < Math.min(N, Math.max(a[0], b[0]) + h); x++) { const t = L ? Math.max(0, Math.min(1, ((x + 0.5 - a[0]) * dx + (y + 0.5 - a[1]) * dy) / L)) : 0; if (Math.hypot(x + 0.5 - a[0] - t * dx, y + 0.5 - a[1] - t * dy) <= h) px[y * N + x] = ink; } } };
  const fill = cs => { for (let y = 0; y < N; y++) for (const [a, b] of spans(cs, y + 0.5, 0)) for (let x = Math.ceil(a - 0.5); x + 0.5 < b; x++) if (x >= 0 && x < N) px[y * N + x] = ink; };
  for (const m of src.matchAll(/<(path|circle|ellipse|rect)\b([^>]*)>/g)) {
    const at = k => { const q = new RegExp('(?:^|\\s)' + k + '="([^"]*)"').exec(m[2]); return q ? q[1] : null; }, f = at('class') === 'f' || at('class') === 'x', sw = at('stroke-width') ? Math.round(+at('stroke-width') * s) + (Math.round(+at('stroke-width') * s) % 2 !== odd ? 1 : 0) : w, polys = [];
    if (m[1] === 'ellipse') { const X = sc(+at('cx')), Y = sc(+at('cy')), a = +at('rx') * s + (f ? 0.25 : 0), b = +at('ry') * s + (f ? 0.25 : 0), p = []; for (let i = 0; i <= 96; i++) p.push([X + a * Math.cos(i * Math.PI / 48), Y + b * Math.sin(i * Math.PI / 48)]); polys.push(p); }
    else if (m[1] === 'circle') { const cx = +at('cx'), cy = +at('cy'), r = +at('r'), X = firm ? sn(cx) : (sn(cx - r) + sn(cx + r)) / 2, Y = firm ? sn(cy) : (sn(cy - r) + sn(cy + r)) / 2, R = f ? r * s + 0.25 : firm ? Math.round(r * s) : (sn(cx + r) - sn(cx - r)) / 2, p = []; for (let i = 0; i <= 96; i++) p.push([X + R * Math.cos(i * Math.PI / 48), Y + R * Math.sin(i * Math.PI / 48)]); polys.push(p); }
    else if (firm && m[1] === 'rect') { const x0 = sn(+at('x')), y0 = sn(+at('y')), x1 = sn(+at('x') + +at('width')), y1 = sn(+at('y') + +at('height')), R = Math.round(+(at('rx') || 0) * s), p = []; for (const [cx, cy, a] of [[x1 - R, y0 + R, -90], [x1 - R, y1 - R, 0], [x0 + R, y1 - R, 90], [x0 + R, y0 + R, 180]]) for (let i = 0; i <= 24; i++) { const q = (a + i * 90 / 24) * Math.PI / 180; p.push([cx + R * Math.cos(q), cy + R * Math.sin(q)]); } p.push(p[0]); polys.push(p); }
    else {
      let d = at('d'); if (m[1] === 'rect') { const x = +at('x'), y = +at('y'), W = +at('width'), H = +at('height'), r = +(at('rx') || 0); d = r ? `M${x + r} ${y}H${x + W - r}A${r} ${r} 0 0 1 ${x + W} ${y + r}V${y + H - r}A${r} ${r} 0 0 1 ${x + W - r} ${y + H}H${x + r}A${r} ${r} 0 0 1 ${x} ${y + H - r}V${y + r}A${r} ${r} 0 0 1 ${x + r} ${y}Z` : `M${x} ${y}H${x + W}V${y + H}H${x}Z`; }
      let p = null, x = 0, y = 0;
      for (const c of parsePath(d)) {
        if (c.c === 'Z') { p.push(p[0]); [x, y] = p[0]; continue; } const nx = sn(12 + (c.x - 12) * X), ny = sn(c.y);
        if (c.c === 'M') polys.push(p = [[nx, ny]]); else if (c.c === 'L') p.push([nx, ny]);
        else if (c.c === 'C') { const q = [sc(c.p[0]), sc(c.p[1]), sc(c.p[2]), sc(c.p[3])]; for (let i = 1; i <= 24; i++) { const t = i / 24, u = 1 - t; p.push([u * u * u * x + 3 * u * u * t * q[0] + 3 * u * t * t * q[2] + t * t * t * nx, u * u * u * y + 3 * u * u * t * q[1] + 3 * u * t * t * q[3] + t * t * t * ny]); } }
        else { const quarter = Math.abs(c.dx - c.rx) < 0.02 && Math.abs(c.dy - c.ry) < 0.02; p.push(...arc(x, y, c, nx, ny, quarter ? Math.max(0.5, Math.abs(nx - x)) : c.rx * s, quarter ? Math.max(0.5, Math.abs(ny - y)) : c.ry * s)); }
        x = nx; y = ny;
      }
    }
    const c = at('class') === 'c', was = c && w >= 4 ? px.slice() : null; ink = c || at('class') === 'x' ? 0 : 1; if (f) fill(polys); else for (const p of polys) stroke(p, c ? 3 * w : sw); if (c && /z\s*$/i.test(at('d'))) fill(polys); ink = 1;
    if (was) { // what the cut leaves thinner than two thirds of a line is a hair: it goes
      const r = w * 0.34, D = []; for (let a = -Math.ceil(r); a <= r; a++) for (let b = -Math.ceil(r); b <= r; b++) if (a * a + b * b <= r * r) D.push([a, b]); const on = (x, y) => x >= 0 && y >= 0 && x < N && y < N && px[y * N + x] === 1, core = new Uint8Array(N * N), open = new Uint8Array(N * N), near = new Uint8Array(N * N), q = Math.ceil(w * 1.6);
      for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) { if (was[y * N + x] && !px[y * N + x]) for (let b = -q; b <= q; b++) for (let a = -q; a <= q; a++) if (x + a >= 0 && y + b >= 0 && x + a < N && y + b < N) near[(y + b) * N + x + a] = 1; if (D.every(([a, b]) => on(x + a, y + b))) core[y * N + x] = 1; }
      for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) if (core[y * N + x]) for (const [a, b] of D) open[(y + b) * N + x + a] = 1; for (let i = 0; i < N * N; i++) if (near[i] && !open[i]) px[i] = 0;
    }
  }
  if (firm && src.includes('class="c"')) { // what the rim left over: a crumb smaller than a dot goes
    const seen = new Uint8Array(N * N); for (let i = 0; i < N * N; i++) if (px[i] && !seen[i]) { const q = [i]; seen[i] = 1; for (let k = 0; k < q.length; k++) { const x = q[k] % N, y = q[k] / N | 0; for (let a = -1; a < 2; a++) for (let b = -1; b < 2; b++) { const X = x + a, Y = y + b, o = Y * N + X; if (X >= 0 && Y >= 0 && X < N && Y < N && px[o] && !seen[o]) seen[o] = 1, q.push(o); } } if (q.length < 0.9 * w * w) for (const o of q) px[o] = 0; }
  }
  if (firm) { // white shut in that is smaller than a dot is no shape: it closes
    const seen = new Uint8Array(N * N); for (let i = 0; i < N * N; i++) if (!px[i] && !seen[i]) { const q = [i]; seen[i] = 1; let edge = false; for (let k = 0; k < q.length; k++) { const x = q[k] % N, y = q[k] / N | 0; for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const X = x + a, Y = y + b, o = Y * N + X; if (X < 0 || Y < 0 || X >= N || Y >= N) edge = true; else if (!px[o] && !seen[o]) seen[o] = 1, q.push(o); } } if (!edge && q.length <= w * w) for (const o of q) px[o] = 1; }
  }
  let l = N, r = -1, t = N, b = -1; for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) if (px[y * N + x]) { l = Math.min(l, x); r = Math.max(r, x); t = Math.min(t, y); b = Math.max(b, y); }
  const rows = []; for (let y = t; y <= b; y++) rows.push([...px.subarray(y * N + l, y * N + r + 1)]);
  // An odd drawing can't stand in the middle of an even box. One line more, where two neighbours are the same and carry the least ink, makes it even.
  if (S !== 36) { const even = R => { if (R.length % 2 === 0) return R; let best = -1, cost = 1e9; for (let i = 0; i + 1 < R.length; i++) if (R[i].join() === R[i + 1].join()) { const c = R[i].reduce((p, q) => p + q, 0) * 4 + Math.abs(i - R.length / 2); if (c < cost) cost = c, best = i; } if (best < 0) return R; return [...R.slice(0, best), R[best], ...R.slice(best)]; }, flip = R => R[0].map((_, i) => R.map(q => q[i])); const o = flip(even(flip(even(rows)))); return { w: o[0].length, h: o.length, rows: o, N: N + 2 }; }
  return { w: r - l + 1, h: b - t + 1, rows, N };
}
const ICONS = 'home back left right check chevron down up search more settings sliders clock alarm timer place globe calendar notes todo grid calculator folder file image star battery wifi wifiOff light moon contrast lock unlock power repeat refresh trash edit pin info download text tiles mine sun cloud cloud-sun cloud-moon rain drizzle snow storm fog wind drop stopwatch bookmark play pause stop copy qr news quote habit journal focus shift shift-lock backspace enter bolt level keys card ticket bell camera leaf close plus minus umbrella thermo rss widgets list user link flag dice keyboard rotate quiet undo return go select chosen read show swap skip again on off menu put wallet move day work bars remote game sudoku crate pixels discs maze bowl bubbles ball aid door rock paper scissors pet pet-egg pet-owl pet-fox pet-blot pet-cat heart'.split(' ');
const HERO = new Set('contrast sun moon cloud cloud-sun cloud-moon rain drizzle snow storm fog wind lock battery news todo calendar notes folder ticket habit info search file image power wifiOff wifi check leaf focus bell timer bookmark card keys level place qr rss text flag keyboard widgets remote undo search journal'.split(' '));

const HOME72 = new Set('news sun cloud-sun calendar todo notes folder clock habit focus calculator settings wallet level tiles mine day check moon cloud cloud-moon rain drizzle snow storm fog wind game pet pet-egg pet-owl pet-fox pet-blot pet-cat'.split(' ')); // the apps on Home, and what the sky can do
// ---------------------------------------------------------------- writing it down
const nums = a => { const o = []; for (let i = 0; i < a.length; i += 40) o.push(a.slice(i, i + 40).join(',')); return o.join(',\n'); };
let out = '// Made by tools/bake.js. The letters are drawn from Lato (SIL Open Font License 1.1, assets/fonts/OFL.txt).\n', total = 0;
const baked = FONTS.map(bakeFont);
for (const w of ['Regular', 'Bold', 'Light']) {
  const f = faces[w], kl = [...range(33, 126), ...range(0xc0, 0xff), 0x2013, 0x2018, 0x2019, 0x201c, 0x201d].filter(c => f.cmap.has(c)), ks = [];
  for (const a of kl) for (const b of kl) { const v = Math.round(f.kern(f.cmap.get(a), f.cmap.get(b)) * 1000 / f.upm); if (Math.abs(v) >= 8 && !(a >= 48 && a <= 58 && b >= 48 && b <= 58)) ks.push([a, b, Math.max(-127, Math.min(127, v))]); }
  out += `static const Kern KERN_${w}[] = {\n${ks.map(k => `{${k}}`).join(',').replace(/(.{150,170}?\}),/g, '$1,\n')}};\n`; total += ks.length * 6; console.log(`kern ${w}: ${ks.length} pairs`);
}
for (const f of baked) {
  const bits = [], gl = []; for (const g of f.glyphs) { gl.push(`{${g.cp},${g.adv},${g.x},${g.y},${g.w},${g.h},${bits.length}}`); bits.push(...pack(g.rows)); }
  out += `static const u8 FB_${f.name}[] = {\n${nums(bits)}};\nstatic const Glyph FG_${f.name}[] = {\n${gl.join(',').replace(/(.{120,150}?\}),/g, '$1,\n')}};\nextern const Font F_${f.name} = {${f.size},${f.cap},${f.xh},${f.asc},${f.desc},${f.glyphs.length},FG_${f.name},FB_${f.name},KERN_${f.weight},sizeof(KERN_${f.weight})/sizeof(Kern)};\n`;
  total += bits.length + gl.length * 16; console.log(`${f.name}: capitals ${f.cap}, x ${f.xh}, stems ${f.sw}, bars ${f.bw}, ${f.glyphs.length} letters, ${bits.length} bytes`);
}
fs.mkdirSync(path.join(ROOT, 'core/gen'), { recursive: true }); fs.writeFileSync(path.join(ROOT, 'core/gen/fonts.inc'), out);
let io = '// Made by tools/bake.js from assets/icons.js (KindleOS, MIT) and the few drawn there.\n', en = 'enum Icon : u8 { IC_NONE,\n', ib = []; const SIZES = [24, 28, 36, 48, 72, 96], tab = SIZES.map(() => ['{0,0,0}']), pics = SIZES.map(() => []);
for (const n of ICONS) { en += 'IC_' + n.replace(/-/g, '_').toUpperCase() + ', '; SIZES.forEach((S, i) => { if ((S === 96 && !HERO.has(n)) || (S === 72 && !HOME72.has(n))) { tab[i].push('{0,0,0}'); return; } const p = bakeIcon(n, S); pics[i].push(p); tab[i].push(`{${p.w},${p.h},${ib.length}}`); ib.push(...pack(p.rows)); }); }
io += en + 'IC_COUNT };\n#ifdef X3_ICON_BITS\nstatic const u8 ICON_BITS[] = {\n' + nums(ib) + '};\n' + SIZES.map((S, i) => `static const IconPic ICON_${S}[] = {${tab[i].join(',')}};\n`).join('') + '#endif\n'; total += ib.length;
fs.writeFileSync(path.join(ROOT, 'core/gen/icons.inc'), io); if (odds.length) console.log('stay odd: ' + odds.join(', ')); console.log(`${ICONS.length} icons, ${ib.length} bytes; everything ${Math.round(total / 1024)} KB of flash`);

// ---------------------------------------------------------------- a sheet to look at
const si = process.argv.indexOf('--sheet'); if (si > 0) {
  const dir = process.argv[si + 1]; fs.mkdirSync(dir, { recursive: true }); const W = 1056, H = 1500, px = new Uint8Array(W * H).fill(255); let y = 10;
  for (const f of baked) { if (f.size > 100) continue; const by = new Map(f.glyphs.map(g => [g.cp, g])); y += f.asc + 8; for (const [t, x0] of [[f.size > 60 ? '0123456789:' : 'Hamburgefonstiv 0123 The quick brown fox, São João 13°', 10]]) { let pen = x0 * 16; for (const ch of t) { const g = by.get(ch.codePointAt(0)); if (!g) continue; const X = (pen + 8 >> 4) + g.x; g.rows.forEach((r, j) => r.forEach((v, i) => { const q = (y - g.y + j) * W + X + i; if (v && X + i < W && q < px.length) px[q] = 0; })); pen += g.adv; } } y += f.desc + 6; }
  png.write(path.join(dir, 'type.png'), W, Math.min(H, y + 10), px.subarray(0, W * Math.min(H, y + 10)));
  const iw = 1056, ih = 1300, ip = new Uint8Array(iw * ih).fill(255); let X = 8, Y = 8; pics.forEach((l, i) => { for (const p of l) { if (X + p.N + 8 > iw) { X = 8; Y += p.N + 10; } if (Y + p.N > ih) break; const ox = p.N - p.w >> 1, oy = p.N - p.h >> 1; p.rows.forEach((r, j) => r.forEach((v, k) => { if (v) ip[(Y + oy + j) * iw + X + ox + k] = 0; })); X += p.N + 10; } X = 8; Y += l[0].N + 14; });
  png.write(path.join(dir, 'icons.png'), iw, ih, ip);
}
