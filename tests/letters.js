// Every letter and digit in every size, drawn and measured in its dots: all stand on one line and reach up to one line, and the colon of a time
// stands in the middle of its digits. The owner saw it first, on the real glass: "Isn't the 3 a bit up compared to the 2". node tests/letters.js
const L = require('./lib.js'), t = new L.T('the heights of letters and digits'), m = L.boot(), x = m.x, enc = new TextEncoder();
function drawn(f, s) { // the rows and columns with ink, counted from the baseline up
  const b = enc.encode(s), u = m.u8(); u.set(b, x.t_buf()); u[x.t_buf() + b.length] = 0; x.t_print(f, 0); const v = m.u8(), o = x.x3_fb(), rows = [], cols = []; let paper = v[o];
  for (let y = 0; y < 792; y++) for (let k = 0; k < 66; k++) { const d = v[o + y * 66 + k] ^ paper; if (d) { rows[y] = 1; for (let i = 0; i < 8; i++) if (d >> (7 - i) & 1) { cols[k * 8 + i] = cols[k * 8 + i] || [y, y]; const c = cols[k * 8 + i]; c[0] = Math.min(c[0], y); c[1] = Math.max(c[1], y); } } }
  const y = Object.keys(rows).map(Number); return y.length ? { top: 400 - y[0], foot: 400 - y[y.length - 1] - 1, rows: y, cols } : null;
}
const has = (f, c) => { m.u8()[x.t_buf()] = c.charCodeAt(0); return x.t_print(f, 5); }; let fonts = 0, letters = 0;
for (let f = 0; x.t_print(f, 1) > 0; f++) {
  const [cap, xh, asc, desc, size] = [1, 2, 3, 4, 6].map(k => x.t_print(f, k)), at = `font ${f} (${size})`; fonts++;
  const line = (set, top, foot) => { for (const c of set) { if (!has(f, c)) continue; const d = drawn(f, c); letters++; if (!t.is(`${at}: ${c} is drawn`, !!d)) continue; if (top !== null) t.eq(`${at}: ${c} reaches its line`, d.top, top); if (foot !== null) t.eq(`${at}: ${c} stands on its line`, d.foot, foot); } };
  line('0123456789', cap, 0); line('ABCDEFGHIKLMNOPRSTUVWXYZ', cap, 0); line('J', cap, null); line('acemnorsuvwxz', xh, 0); line('bdhkl', asc, 0); line('pq', xh, -desc); line('gy', xh, null); line('ft', null, 0);
  if (has(f, 'i')) { const d = drawn(f, 'i'); let y = d.rows.length - 1; while (y && d.rows[y - 1] === d.rows[y] - 1) y--; t.eq(`${at}: i under its dot`, [400 - d.rows[y], d.foot], [xh, 0]); }
  if (has(f, ':') && size < 300) for (const s of ['0:0', '12:34', '07:58']) { const d = drawn(f, s); let on = null; const parts = []; for (let i = 0; i < 528; i++) { const c = d.cols[i]; if (!c) { on = null; continue; } if (!on) parts.push(on = [c[0], c[1]]); on[0] = Math.min(on[0], c[0]); on[1] = Math.max(on[1], c[1]); }
    const c = parts.filter(p => p[1] - p[0] + 1 < cap - 1); if (parts.length < s.length) continue; t.eq(`${at}: one colon in ${s}`, c.length, 1); if (c.length) t.eq(`${at}: as much above the colon as under it in ${s}`, c[0][0] - (400 - cap), 399 - c[0][1]); }
}
t.is('all fonts were looked at', fonts === 18 && letters > 700, [fonts, letters]); t.end();
