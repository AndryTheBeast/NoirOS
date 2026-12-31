// Every icon of the OS, enlarged, to be looked at pixel by pixel. node tools/iconsheet.js OUT.png SIZE ZOOM [PER ROW] [name...]
const fs = require('fs'), path = require('path'), png = require('./png.js'), src = fs.readFileSync(path.join(__dirname, '../core/gen/icons.inc'), 'utf8');
const names = /enum Icon[^{]*\{([^}]*)/.exec(src)[1].split(',').map(s => s.trim().replace('IC_', '').toLowerCase()).filter(Boolean), bits = /ICON_BITS\[\] = \{([^}]*)/.exec(src)[1].split(',').map(Number);
const table = S => [...new RegExp('ICON_' + S + '\\[\\] = \\{(.*?)\\};').exec(src)[1].matchAll(/\{(\d+),(\d+),(\d+)\}/g)].map(m => m.slice(1).map(Number)), at = (o, w, x, y) => bits[o + y * ((w + 7) >> 3) + (x >> 3)] >> (7 - (x & 7)) & 1;
if (require.main === module) {
  const [out, size = '28', zoom = '4', per = '14', ...want] = process.argv.slice(2), Z = +zoom, T = table(+size), S = +size + 4, list = (want.length ? want : names.filter(n => n !== 'none' && (T[names.indexOf(n)] || [0])[0])).map(n => { const [w, h, o] = T[names.indexOf(n)], N = S * Z, px = new Uint8Array(N * N).fill(255), x0 = (S - w) >> 1, y0 = (S - h) >> 1; for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (at(o, w, x, y)) for (let j = 0; j < Z; j++) for (let i = 0; i < Z; i++) px[((y + y0) * Z + j) * N + (x + x0) * Z + i] = Z > 3 && (i === 0 || j === 0) ? 70 : 0; return { n, w: N, h: N, px }; });
  const s = png.sheet(list, +per, 4, 210); png.write(out, s.w, s.h, s.px); list.forEach((l, i) => process.stdout.write(l.n + (i % +per === +per - 1 ? '\n' : ' '))); console.log();
}
module.exports = { names, table, at };
