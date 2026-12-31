// Parts of the X3's own code as WebAssembly, so that a test can play the hardware around them. build([sources], shim) gives a module
const fs = require('fs'), path = require('path'), { spawnSync } = require('child_process'), root = path.join(__dirname, '..'), LLVM = process.env.LLVM || 'C:/Program Files/LLVM/bin';
module.exports = (files, shim) => {
  fs.mkdirSync(path.join(root, 'build'), { recursive: true }); const dir = fs.mkdtempSync(path.join(root, 'build', 'native-')), run = (t, a) => { const r = spawnSync(`${LLVM}/${t}.exe`, a, { cwd: root, encoding: 'utf8' }); if (r.stderr) console.log(r.stderr.slice(0, 2000)); if (r.status !== 0) throw new Error(t + ' failed'); };
  try {
    fs.writeFileSync(dir + '/shim.cpp', '#define OUT(n) extern "C" __attribute__((export_name(#n)))\n' + shim); const objs = [...files, 'core/platform.cpp', dir + '/shim.cpp'].map((f, i) => { run('clang++', ['--target=wasm32', '-std=c++20', '-Os', '-ffreestanding', '-fno-exceptions', '-fno-rtti', '-Wall', '-Wextra', '-Icore', '-Iport/x3/main', '-c', f, '-o', `${dir}/${i}.o`]); return `${dir}/${i}.o`; });
    run('wasm-ld', ['--no-entry', '--allow-undefined', '--export=__wasm_call_ctors', '-o', dir + '/o.wasm', ...objs]); return new WebAssembly.Module(fs.readFileSync(dir + '/o.wasm')); // __wasm_call_ctors by name, or the linker lets every single call begin with the constructors
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
};
