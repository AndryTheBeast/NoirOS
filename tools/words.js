// Every text in the system's own code, with the place it stands in: {at: 'core/apps/plan.cpp:41', fn: 'taskMenu', kind: 'menu', s: 'Due date'}. Used by tools/audit.js and tests/lib.js
const fs = require('fs'), path = require('path'), ROOT = path.join(__dirname, '..');
const files = () => ['core', 'core/apps'].flatMap(d => fs.readdirSync(path.join(ROOT, d)).filter(f => f.endsWith('.cpp') && f !== 'probe.cpp').map(f => `${d}/${f}`)).sort();
// what is written to files or read from them, asked for on the web, or compared, is not said to anybody
const QUIET = /^(eq|eqi|starts|has|hal_\w+|Lines|Path|S|readAll|writeAll|put_|join|exists|ext|key|find|field|attr|tag|str|num|memcmp|include|extern|export_name|__attribute__|static_assert|log|say_)$/;
function texts(file) {
  const src = fs.readFileSync(path.join(ROOT, file), 'utf8'), out = []; let i = 0, line = 1, fn = '', depth = 0, col0 = true; const calls = []; let word = '', last = null;
  const push = s => { const c = calls.slice().reverse().find(x => x.w && !/^(if|while|for|return|switch|S\d+|Str)$/.test(x.w)); last = { at: `${file}:${line}`, fn, kind: c ? c.w : '', s, end: i }; out.push(last); };
  while (i < src.length) { const c = src[i], two = src.substr(i, 2);
    if (c === '\n') { line++; i++; word = ''; continue; }
    if (two === '//') { while (i < src.length && src[i] !== '\n') i++; continue; } if (two === '/*') { const e = src.indexOf('*/', i); for (const q of src.slice(i, e)) if (q === '\n') line++; i = e + 2; continue; }
    if (c === "'" && !/[0-9a-fA-F]/.test(src[i - 1] || '')) { i++; while (src[i] !== "'") i += src[i] === '\\' ? 2 : 1; i++; word = ''; continue; }
    if (c === '"') { let s = ''; const from = i++; while (src[i] !== '"') { if (src[i] === '\\') { const n = src[i + 1]; s += n === 'n' ? '\n' : n === 'x' ? String.fromCharCode(parseInt(src.substr(i + 2, 2), 16)) : n === 'u' ? String.fromCharCode(parseInt(src.substr(i + 2, 4), 16)) : n; i += n === 'x' ? 4 : n === 'u' ? 6 : 2; } else s += src[i++]; } i++; if (last && !src.slice(last.end, from).trim()) last.s += s, last.end = i; else push(s); word = ''; continue; }
    if (/\w/.test(c)) { let w = ''; while (/\w/.test(src[i] || '')) w += src[i++]; word = w; continue; }
    if (c === '(' || c === '{' || c === '[') { if (c === '(' && !calls.length && word) fn = word; calls.push({ c, w: c === '(' ? word : '' }); word = ''; } else if (c === ')' || c === '}' || c === ']') { calls.pop(); word = ''; } else if (c !== ' ') word = '';
    if (c === '#') { while (i < src.length && src[i] !== '\n') i += src[i] === '\\' ? 2 : 1; continue; } i++; }
  return out;
}
const all = () => files().flatMap(texts).filter(t => { const s = t.s.trim(); return /\p{L}/u.test(s) && !QUIET.test(t.kind) && !/^[a-z0-9]+(_[a-z0-9]+)+=?$/.test(s) && !/^(\/|https?:|\.)/.test(s); });
module.exports = { all, texts, files };
if (require.main === module) { const a = all(); console.log(a.length); const k = {}; for (const t of a) (k[t.kind] = k[t.kind] || []).push(t.s); for (const [n, l] of Object.entries(k).sort((a, b) => b[1].length - a[1].length)) console.log(n, l.length, JSON.stringify(l.slice(0, 5)).slice(0, 170)); }
