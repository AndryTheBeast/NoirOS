# Everything there is to check before a new version is offered for the X3: sh tools/all.sh (what each part said lies in build/all).
# It works on a copy of the source (build/snap) and builds in folders of its own, so work here can go on. What was checked is what is written: device/install.py takes the
# firmware from the same folder (X3_WORK=x3-check2). Parts that don't need each other run side by side; never more than five emulators at once, with twelve they miss their times
cd "$(dirname "$0")/.." && mkdir -p build/all build/snap && R="$PWD" && O="$R/build/all" && rm -f "$O"/*.txt && rm -rf build/snap/* && mkdir -p build/snap/build build/snap/device && export X3_WORK=x3-check
for d in core sim tools tests assets port docs site .github; do cp -r $d build/snap/; done; cp README.md CHANGES.md LICENSE build/snap/; cp device/*.py build/snap/device/; cd build/snap
node tools/build.js --riscv > "$O/core.txt" 2>&1 || { tail -5 "$O/core.txt"; exit 1; }; cp build/size.json "$O/"
(node tools/port.js emulator > "$O/bemu.txt" 2>&1) & (X3_WORK=x3-check2 node tools/port.js > "$O/breal.txt" 2>&1) & (node tests/run.js full > "$O/full.txt" 2>&1) & wait
grep -q "x3.bin: " "$O/bemu.txt" && grep -q "x3.bin: " "$O/breal.txt" || { tail -5 "$O/bemu.txt" "$O/breal.txt"; exit 1; }
(node tests/emulator.js > "$O/emu.txt" 2>&1) & (node tests/mutants.js build/mut > "$O/mut.txt" 2>&1) & wait
(node tools/build.js --strict && X3_WASM=build/strict.wasm node tests/run.js quick) > "$O/strict.txt" 2>&1 # once more with a build that stops at whatever C++ leaves undefined
(node tests/remote.js good > "$O/r-good.txt" 2>&1) & (node tests/remote.js bad > "$O/r-bad.txt" 2>&1) & (node tests/remote.js slow > "$O/r-slow.txt" 2>&1) & (cd "$R" && X3_WORK=x3-check2 python device/rehearse-screen.py > "$O/screen.txt" 2>&1) & wait
node tests/network.js > "$O/net.txt" 2>&1; node tests/flash.js > "$O/flash.txt" 2>&1; node tests/installer.js chip > "$O/inst.txt" 2>&1; node tests/format.js > "$O/format.txt" 2>&1
cd "$R"; (python device/install.py rehearse > "$O/rehearse.txt" 2>&1) & (X3_WORK=x3-check2 python device/install.py rehearse-write > "$O/write.txt" 2>&1) & wait
tail -1 $O/emu.txt; tail -1 "$O/breal.txt" | cut -c1-200; tail -1 "$O/mut.txt"; grep -v "^found" "$O/mut.txt" | head -5; grep -h "FAULT\|✗\|BROKEN\|runs, " "$O/full.txt" "$O/strict.txt" | cut -c1-250
tail -q -n 1 "$O"/r-*.txt; grep "of 7: \|✗" "$O/net.txt"; grep "part\|✗" "$O/flash.txt" | cut -c1-250; tail -1 "$O/format.txt"; tail -1 "$O/inst.txt"; tail -2 "$O/screen.txt"; tail -1 "$O/rehearse.txt"; tail -1 "$O/write.txt"; echo "all of it, $(date +%T)"
