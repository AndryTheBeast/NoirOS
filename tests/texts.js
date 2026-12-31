// The words themselves, as they stand in the code: one apostrophe, one spelling, messages without a full stop and explanations with one. Nothing is started for it. node tests/texts.js
const L = require('./lib.js'), W = require('../tools/words.js'), t = new L.T('the words'), rows = W.all().filter(r => /[a-z]{2}/i.test(r.s));
const not = (name, bad) => t.is(name, !bad.length, bad.slice(0, 12).map(r => `${r.at} “${r.s.slice(0, 90)}”`)), said = rows.filter(r => / /.test(r.s.trim()) && !/^\/|x3os\/|^#|https?:|<|\{|\\/.test(r.s)); t.is('there are many', rows.length > 1500, rows.length);
not('the apostrophe is a curved one', said.filter(r => /[A-Za-z]'[a-z]/.test(r.s)));
not('quotation marks are curved ones', said.filter(r => /"/.test(r.s)));
not('three dots are one sign', rows.filter(r => /[a-z]\.\.\./i.test(r.s)));
not('no two spaces', said.filter(r => /[a-z,.]  +[a-z]/i.test(r.s)));
not('87% is written without a space', rows.filter(r => /\d %|^ %/.test(r.s)));
not('it is spelled E-Ink', rows.filter(r => /e-?ink\b/i.test(r.s) && !/E-Ink/.test(r.s) && !/\w+eink/i.test(r.s)));
not('one spelling: gray, favorite, color', said.filter(r => !r.at.includes('article.cpp') && /\b(grey|colour|favourite|center|centered)\b/i.test(r.s)));
not('nothing speaks of a store', said.filter(r => /\b(app store|app shop|store|download an app|install (an|the) app|uninstall)\b/i.test(r.s)));
not('nothing that was meant for the one who writes it', rows.filter(r => /\b(todo:|fixme|xxx|lorem|asdf)\b/i.test(r.s)));
not('a message at the foot has no full stop', rows.filter(r => r.kind === 'toast' && /[.!]$/.test(r.s)));
not('a message begins with a capital', rows.filter(r => r.kind === 'toast' && /^[a-z]/.test(r.s)));
not('what explains is a whole sentence', rows.filter(r => ['confirm', 'tell', 'empty', 'middle', 'noCard', 'alert'].includes(r.kind) && r.s.split(' ').length > 6 && !/[.?!:]$|^[a-z ,.]/.test(r.s.trim())));
not('a question ends as one', rows.filter(r => /^(what|who|where|when|how|which) (is|are|do|does|did|has|have|shall|can|often|hard|many|much)\b/i.test(r.s) && !/\?/.test(r.s) && ['confirm', 'ask', 'menu', 'dueMenu', 'pick'].includes(r.kind)));
// a sentence of the system is set in the middle (A_MID) or in even lines (A_EVEN): so it ends in no lonely word
{ const fs = require('fs'), path = require('path'), at = path.join(__dirname, '..', 'core'), bad = []; for (const f of [...fs.readdirSync(at).map(n => n), ...fs.readdirSync(path.join(at, 'apps')).map(n => 'apps/' + n)].filter(n => n.endsWith('.cpp'))) for (const [i, l] of fs.readFileSync(path.join(at, f), 'utf8').split('\n').entries()) for (const c of l.matchAll(/\bpara\((?:[^()"]|"(?:[^"\\]|\\.)*"|\([^()]*\))*\)/g)) if (/"[^"]* [^"]* [^"]*"/.test(c[0]) && !/A_MID|A_EVEN/.test(c[0])) bad.push(`${f}:${i + 1} ${c[0].slice(0, 90)}`); t.eq('the system’s sentences end in no lonely word', bad, []); }
t.end();
