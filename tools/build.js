// Builds the core. node tools/build.js          the simulator's and the tests' x3.wasm
//                  X3_WASM=build/b.wasm node tools/build.js   a second one beside it, while long tests still read the first
//                  node tools/build.js --strict  build/strict.wasm, which stops at once where C++ leaves open what happens: an index past an array, a number that overflows, a bad shift. X3_WASM=build/strict.wasm node tests/run.js
//                  node tools/build.js --riscv   also for the X3's own chip family: is it small enough? (code, memory, stack)
const { spawn, spawnSync } = require('child_process'), os = require('os'), fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..'), LLVM = process.env.LLVM || 'C:/Program Files/LLVM/bin', out = path.join(root, 'build');
const files = [...fs.readdirSync(path.join(root, 'core')).filter(f => f.endsWith('.cpp')).map(f => 'core/' + f), ...fs.readdirSync(path.join(root, 'core/apps')).filter(f => f.endsWith('.cpp')).map(f => 'core/apps/' + f)];
const common = ['-std=c++20', '-Os', '-ffreestanding', '-fno-exceptions', '-fno-rtti', '-fno-threadsafe-statics', '-fno-builtin-memset', '-Wall', '-fno-caret-diagnostics', '-ferror-limit=12', '-Wextra', '-Wno-missing-field-initializers', '-Wno-unused-parameter', '-Icore', '-ffunction-sections', '-fdata-sections'];
async function build(kind, target, extra) { // a few files at a time: half of the computer stays free
  const dir = path.join(out, kind); fs.mkdirSync(dir, { recursive: true }); let bad = false; const objs = [], todo = [];
  const newest = Math.max(...['core', 'core/apps', 'core/gen'].flatMap(d => fs.readdirSync(path.join(root, d)).filter(f => /\.(h|inc)$/.test(f)).map(f => fs.statSync(path.join(root, d, f)).mtimeMs)), fs.statSync(__filename).mtimeMs);
  for (const f of files) { const o = path.join(dir, f.replace(/[\\/]/g, '_') + '.o'); objs.push(o); if (!(fs.existsSync(o) && fs.statSync(o).mtimeMs > Math.max(newest, fs.statSync(path.join(root, f)).mtimeMs))) todo.push([f, o]); }
  const one = ([f, o]) => new Promise(done => { const r = spawn(LLVM + '/clang++.exe', [...common, ...target, ...extra, '-c', f, '-o', o], { cwd: root }); let e = ''; r.stderr.on('data', d => e += d); r.on('close', c => { if (e) process.stderr.write(e); if (c !== 0) { bad = true; try { fs.unlinkSync(o); } catch {} } done(); }); });
  await Promise.all(Array.from({ length: Math.max(2, Math.min(8, os.cpus().length >> 1)) }, async () => { while (todo.length) await one(todo.shift()); }));
  if (bad) { console.error('not built'); process.exit(1); } return objs;
}
const run = (exe, args) => { const r = spawnSync(LLVM + '/' + exe, args, { cwd: root, encoding: 'utf8' }); if (r.stderr) process.stderr.write(r.stderr); if (r.status !== 0) { console.error(exe + ' failed'); process.exit(1); } return r.stdout; };
const EXPORTS = ['x3_init', 'x3_key', 'x3_tick', 'x3_next', 'x3_event', 'x3_fb', 'x3_row', 'x3_cols', 'x3_gray', 'x3_where'];
(async () => {
const strict = process.argv.includes('--strict'), wasm = process.env.X3_WASM || (strict ? 'build/strict.wasm' : 'build/x3.wasm'); try { fs.unlinkSync(path.join(root, wasm)); } catch {}
const w = await build(strict ? 'strict' : 'wasm', ['--target=wasm32'], ['-DX3_PROBE', '-mbulk-memory', ...(strict ? ['-fsanitize=undefined,local-bounds,float-cast-overflow', '-fsanitize-trap=all'] : [])]);
if (strict) { w.push('build/strict/multi3.o'); run('clang++.exe', ['--target=wasm32', '-std=c++20', '-Os', '-ffreestanding', '-c', 'tools/strict.cpp', '-o', 'build/strict/multi3.o']); }
run('wasm-ld.exe', ['--no-entry', '--allow-undefined', '--gc-sections', '-z', 'stack-size=65536', '--stack-first', '-o', wasm, ...w]);
console.log(wasm, fs.statSync(path.join(root, wasm)).size, 'bytes');
if (process.argv.includes('--riscv')) {
  const r = await build('riscv', ['--target=riscv32-unknown-elf', '-march=rv32imc', '-mabi=ilp32'], ['-fstack-usage']);
  const keep = EXPORTS.flatMap(e => ['-u', e]); run('ld.lld.exe', ['--gc-sections', '--unresolved-symbols=ignore-all', '-e', 'x3_init', ...keep, '-o', 'build/x3.elf', ...r]);
  const t = run('llvm-size.exe', ['-A', 'build/x3.elf']), sz = {}; for (const l of t.split('\n')) { const m = l.match(/^(\.\S+)\s+(\d+)/); if (m) { const k = /^\.(text|init)/.test(m[1]) ? 'code' : /^\.rodata|^\.srodata|^\.eh/.test(m[1]) ? 'constants' : /^\.s?data/.test(m[1]) ? 'data' : /^\.s?bss/.test(m[1]) ? 'zeroed' : ''; if (k) sz[k] = (sz[k] || 0) + +m[2]; } }
  const su = fs.readdirSync(path.join(out, 'riscv')).filter(f => f.endsWith('.su')).flatMap(f => fs.readFileSync(path.join(out, 'riscv', f), 'utf8').trim().split('\n').filter(Boolean).map(l => { const p = l.split('\t'); return [+p[1], p[0].replace(/^.*?:\d+:\d+:/, '')]; })).sort((a, b) => b[0] - a[0]);
  const fb = 66 * 792, ram = (sz.data || 0) + (sz.zeroed || 0); console.log(`X3's chip: flash ${((sz.code + sz.constants + (sz.data || 0)) / 1024).toFixed(1)} KB (code ${(sz.code / 1024).toFixed(1)}, fonts and icons and words ${(sz.constants / 1024).toFixed(1)}), memory ${(ram / 1024).toFixed(1)} KB, of it ${(fb / 1024).toFixed(1)} KB the picture`);
  console.log('largest stack frames:', su.slice(0, 6).map(x => x[0] + ' ' + x[1]).join(', '));
  const MOST = 148; if (ram > MOST * 1024) { console.error(`too much memory: the core may keep ${MOST} KB for itself. With more, a secure page from the net finds no room any more, and the news stay away (31 December 2026)`); process.exit(1); }
  fs.writeFileSync(path.join(out, 'size.json'), JSON.stringify({ code: sz.code, constants: sz.constants, ram, fb, stack: su.slice(0, 20) }));
}
})();
