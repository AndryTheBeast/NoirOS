// A briefing in one file: letters and pictures go into the page itself, so it can be opened anywhere. node tools/briefing.js docs/briefings/DATE.src.html [FOLDER with the single pages of tools/pictures.js]
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), [src, pages] = process.argv.slice(2); if (!src) { console.log('which one?'); process.exit(2); }
const b64 = f => fs.readFileSync(f).toString('base64'), missing = []; let s = fs.readFileSync(src, 'utf8');
s = s.replace(/\{\{font:([\w-]+)\}\}/g, (_, n) => `data:font/ttf;base64,${b64(path.join(root, 'assets/fonts', n + '.ttf'))}`);
s = s.replace(/\{\{img:([\w-]+)\}\}/g, (_, n) => { const f = [pages && path.join(pages, n + '.png'), path.join(root, 'docs/pictures', n + '.png')].find(f => f && fs.existsSync(f)); if (!f) { missing.push(n); return ''; } return `data:image/png;base64,${b64(f)}`; });
if (missing.length || s.includes('{{')) { console.log('missing:', missing.join(' '), (s.match(/\{\{[^}]*/g) || []).join(' ')); process.exit(1); }
const out = src.replace('.src.html', '.html'); fs.writeFileSync(out, s); console.log(path.relative(root, out), Math.round(s.length / 1024) + ' KB');
