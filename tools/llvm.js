// Where the compiler lies: on Windows where LLVM's installer puts it, on Linux in the newest /usr/lib/llvm-N that has its linker too, on a Mac in Homebrew, else wherever PATH says. LLVM=FOLDER before a command: there and nowhere else
const fs = require('fs'), path = require('path');
const ls = d => { try { return fs.readdirSync(d); } catch { return []; } };
function find(name, o = {}) {
  const env = o.env || process.env, win = (o.platform || process.platform) === 'win32', has = o.has || fs.existsSync, list = o.list || ls, file = (d, n) => `${d}/${n}${win ? '.exe' : ''}`; if (env.LLVM) return file(env.LLVM, name); if (win) return file('C:/Program Files/LLVM/bin', name);
  const numbered = list('/usr/lib').map(d => /^llvm-(\d+)$/.exec(d)).filter(Boolean).map(m => +m[1]).sort((a, b) => b - a).map(n => `/usr/lib/llvm-${n}/bin`), brew = ['/opt/homebrew', '/usr/local'].flatMap(d => [`${d}/opt/llvm/bin`, `${d}/opt/lld/bin`]), dirs = [...numbered, ...brew, ...(env.PATH || '').split(':').filter(Boolean)];
  const whole = dirs.filter(d => has(file(d, 'clang++')) && has(file(d, 'wasm-ld'))), at = [...whole, ...dirs].find(d => has(file(d, name))); if (!at) throw Error(`${name} is missing: install LLVM (clang and lld), or say where it lies with LLVM=FOLDER`); return file(at, name);
}
module.exports = { find };
