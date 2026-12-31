// The X3 without the X3: everything core/hal.h asks for, answered in JavaScript. The tests in Node and the
// simulator's page both use this file, with the same x3.wasm.
(function (root) {
const Seal = typeof require === 'function' ? require('./seal.js') : root.X3Seal, TESTKEY = '23fe81ac67e462e7ca4d8164aa36caeb9143edbe404cbdfa8abd46bbbd1540f9e3a652c81fcd377e7885cad7260c6d2fef9b5afe94b3ddadd5c2c40d6415a793'; // the open half of the key in tools/seal.js
const MS0 = typeof process === 'object' && process.env && +process.env.X3_MS0 || 0; // what the chip's clock of milliseconds begins at: it comes round to 0 after 49.7 days
const W = 528, H = 792, STRIDE = 66, KEY = { back: 0, ok: 1, left: 2, right: 3, up: 4, down: 5, power: 6 }, SHORT = 0, LONG = 1, REPEAT = 2;
const EV = { FETCHED: 0, CARD: 1, POWER: 2, NET: 3, SHOT: 4, TYPED: 5, BLE: 6 }, enc = new TextEncoder(), dec = new TextDecoder();

class Card { // what lies on the memory card
  constructor() { this.f = new Map([['/', { dir: true, time: 0 }]]); this.total = 30436; this.used = 412; this.broken = false; this.writes = 0; }
  norm(p) { p = p.replace(/\/+/g, '/'); return p.length > 1 && p.endsWith('/') ? p.slice(0, -1) : p; }
  parent(p) { const i = p.lastIndexOf('/'); return i <= 0 ? '/' : p.slice(0, i); }
  put(p, data, time = 0) { p = this.norm(p); const up = this.parent(p); if (up !== p && !this.f.has(up)) this.mkdir(up, time); this.f.set(p, { data: typeof data === 'string' ? enc.encode(data) : data, time }); }
  mkdir(p, time = 0) { p = this.norm(p); const up = this.parent(p); if (up !== p && !this.f.has(up)) this.mkdir(up, time); if (!this.f.has(p)) this.f.set(p, { dir: true, time }); }
  text(p) { const e = this.f.get(p); return e && e.data ? dec.decode(e.data) : null; }
  list(p) { p = this.norm(p); const pre = p === '/' ? '/' : p + '/'; return [...this.f.keys()].filter(k => k !== '/' && k.startsWith(pre) && !k.slice(pre.length).includes('/')); }
  bytes() { let n = 0; for (const e of this.f.values()) if (e.data) n += e.data.length; return n; }
}

class Machine {
  constructor(bytes, o = {}) {
    this.o = o; this.card = o.card || new Card(); this.cardIn = true; this.cardOdd = false; /* in, but not as FAT32 */ this.ms = 0; this.utc0 = o.utc || 1798650000; this.skew = 0; this.due = 0; this.battery = 87; this.charging = 0; this.tilt = [0, 880, 480]; this.netUp = 0; this.netOk = true; this.off = false;
    this.handles = []; this.queue = []; this.log = []; this.open = 0; this.maxOpen = 0; this.count = { fast: 0, clean: 0, full: 0, gray: 0, area: 0, fetch: 0 }; this.tones = o.tones || [0, .27, .69, 1]; this.white = this.tones.length - 1; this.glass = new Uint8Array(W * H).fill(this.white); this.was = new Uint8Array(STRIDE * H); /* what each dot counts as for a quick refresh */ this.saved = new Map(); this.seed = 12345; this.failWrites = false; this.missing = new Set();
    this.found = o.networks || [{ name: 'Home', bars: 3, locked: true, pass: 'reading123' }, { name: 'Home guests', bars: 2, locked: false }, { name: 'Vizinho 5G', bars: 1, locked: true, pass: 'x' }]; this.joined = '';
    this.ble = { on: 0, near: true, code: -1, typed: '', pairing: -1, list: o.keyboards || [{ name: 'Rii 518BT', code: true, known: false, live: false }] }; this.remote = { known: 1, on: 0, till: 0, calls: 0, hand: 1, at: '192.168.1.23' }; this.more = 0; // near: switched on and blinking
    const env = this.env(), mod = o.module || new WebAssembly.Module(bytes); const imp = {}; for (const i of WebAssembly.Module.imports(mod)) { if (!env[i.name]) { this.missing.add(i.name); env[i.name] = () => 0; } imp[i.name] = env[i.name]; }
    this.x = new WebAssembly.Instance(mod, { env: imp }).exports; this.mem = this.x.memory;
  }
  u8() { return new Uint8Array(this.mem.buffer); } str(p) { const m = this.u8(); let e = p; while (m[e]) e++; return dec.decode(m.slice(p, e)); }
  clock(ms) { this.frac = (this.frac || 0) + ms; const k = Math.floor(this.frac); this.ms += k; this.frac -= k; } // what a card needs for it
  utc() { return this.utc0 + this.skew + Math.floor(this.ms / 1000); }
  setUtc(t) { this.skew += t - this.utc(); }
  hOpen(h) { this.handles.push(h); this.open++; this.maxOpen = Math.max(this.maxOpen, this.open); let i = this.handles.indexOf(null); if (i >= 0) { this.handles[i] = h; this.handles.pop(); return i; } return this.handles.length - 1; }
  env() {
    const C = this.card, ok = () => this.cardIn && !this.cardOdd;
    return {
      hal_utc: () => this.utc() >>> 0, hal_set_utc: t => this.setUtc(t >>> 0), hal_ms: () => (this.ms + MS0) >>> 0, hal_battery: () => this.battery, hal_charging: () => this.charging, hal_millivolts: () => this.battery < 0 ? -1 : 3300 + this.battery * 9, hal_milliamps: () => this.ma ?? (this.charging ? 310 : -3),
      hal_gauge: w => { const v = this.gauge && this.gauge[w], cap = 646, left = Math.round(cap * this.battery / 100); return v ?? (this.battery < 0 || w < 0 || w > 8 ? -99999 : [231, left, cap, this.charging ? 310 : -3, -99999, this.charging && this.battery < 100 ? Math.round((cap - left) * .22) : -99999, 14, 99, 650][w]); },
      hal_present: (x, y, w, h, mode) => this.present(x, y, w, h, mode), hal_gray: n => this.gray(n), hal_tones: p => { const v = new Uint16Array(this.mem.buffer, p, this.tones.length); this.tones.forEach((t, i) => { v[i] = Math.round(t * 65535); }); return this.tones.length; }, hal_waiting: () => this.more > 0 ? 1 : 0, ...this.bleEnv(), ...this.remoteEnv(),
      hal_card: () => ok() ? 1 : 0, hal_card_odd: () => this.cardIn && this.cardOdd ? 1 : 0, hal_card_fact: w => !this.cardIn ? -1 : (this.cardFacts || [3, 2024, 5, 31914, 0x7a3c91e4, 32, 32768, 20000])[w] ?? -1, hal_card_name: (b, max) => { if (!this.cardIn) return -1; const n = enc.encode(this.cardName ?? 'SC32G').subarray(0, max - 1); this.u8().set(n, b); this.u8()[b + n.length] = 0; return n.length; },
      hal_card_format: () => { this.formats = (this.formats || 0) + 1; if (!this.cardIn || this.failWrites) return -1; C.f.clear(); C.f.set('/', { dir: true, time: this.utc() }); C.used = 0; this.cardOdd = false; this.ms += 9000; return 0; },
      hal_space: total => !ok() ? 0 : total ? C.total : Math.max(0, C.total - C.used - Math.ceil(C.bytes() / 1e6)),
      hal_open: (p, mode) => { if (!ok()) return -1; p = C.norm(this.str(p)); const e = C.f.get(p); if (mode === 0) { if (!e || e.dir) return -1; return this.hOpen({ p, e, at: 0, mode }); } if ((e && e.dir) || !C.f.has(C.parent(p)) || this.failWrites) return -1; if (mode === 1 || !e) C.f.set(p, { data: new Uint8Array(0), time: this.utc() }); const n = C.f.get(p); return this.hOpen({ p, e: n, at: n.data.length, mode, buf: n.data.slice(), n: n.data.length }); },
      hal_read: (h, b, n) => { const f = this.handles[h]; if (!f || !ok() || f.mode || (this.badRead && this.badRead.test(f.p))) return -1; if (n <= 0) return 0; const d = f.e.data.subarray(f.at, f.at + n); if (f.p === '/x3os/speed.tmp') this.clock(n < 4096 ? 1.3 : n / 1840); this.u8().set(d, b); f.at += d.length; return d.length; },
      hal_write: (h, b, n) => { const f = this.handles[h]; if (!f || !ok() || !f.mode || this.failWrites || (this.badWrite && this.badWrite.test(f.p))) return -1; if (f.p === '/x3os/speed.tmp') this.clock(n / 1310); if (f.n + n > f.buf.length) { const g = new Uint8Array(Math.max(1024, 2 * (f.n + n))); g.set(f.buf.subarray(0, f.n)); f.buf = g; } f.buf.set(this.u8().subarray(b, b + n), f.n); f.n += n; C.writes += n; return n; },
      hal_seek: (h, at) => { const f = this.handles[h]; if (!f) return -1; f.at = at >>> 0; return 0; }, hal_size: h => { const f = this.handles[h]; return f ? f.e.data.length : 0; },
      hal_close: h => { const f = this.handles[h]; if (!f) { this.log.push('closed twice: ' + h); return -1; } this.handles[h] = null; this.open--; if (f.mode) { if (!ok()) return -1; f.e.data = f.buf.slice(0, f.n); f.e.time = this.utc(); } return 0; },
      hal_stat: p => { if (!ok()) return -1; const e = C.f.get(C.norm(this.str(p))); return !e ? -1 : e.dir ? 1 : 0; },
      hal_remove: p => { p = C.norm(this.str(p)); const e = C.f.get(p); if (!ok() || !e || p === '/' || (e.dir && C.list(p).length)) return -1; C.f.delete(p); return 0; },
      hal_rename: (a, b) => { a = C.norm(this.str(a)); b = C.norm(this.str(b)); if (!ok() || !C.f.has(a) || C.f.has(b) || !C.f.has(C.parent(b)) || (b + '/').startsWith(a + '/')) return -1; for (const k of [...C.f.keys()]) if (k === a || k.startsWith(a + '/')) { C.f.set(b + k.slice(a.length), C.f.get(k)); C.f.delete(k); } return 0; },
      hal_mkdir: p => { p = C.norm(this.str(p)); if (!ok() || C.f.has(p) || !C.f.has(C.parent(p)) || this.failWrites) return -1; C.f.set(p, { dir: true, time: this.utc() }); return 0; },
      hal_dir: p => { p = C.norm(this.str(p)); const e = C.f.get(p); if (!ok() || !e || !e.dir) return -1; return this.hOpen({ dir: C.list(p), at: 0 }); },
      hal_next: (h, b) => { const f = this.handles[h]; if (!f || !f.dir || !ok()) return -1; if (f.at >= f.dir.length) return 0; const p = f.dir[f.at++], e = C.f.get(p); if (!e) return -1; const m = this.u8(), n = enc.encode(p.slice(p.lastIndexOf('/') + 1)).subarray(0, 255); m.set(n, b); m[b + n.length] = 0; const v = new DataView(this.mem.buffer); v.setUint32(b + 256, e.dir ? 0 : e.data.length, true); v.setUint32(b + 260, e.time, true); m[b + 264] = e.dir ? 1 : 0; return 1; },
      hal_net: () => this.netUp, hal_net_set: on => { this.netUp = on ? (this.netOk ? 2 : 3) : 0; }, hal_scan: () => this.found.length, hal_joined: (b, max) => { const n = enc.encode(this.joined).subarray(0, max - 1); this.u8().set(n, b); this.u8()[b + n.length] = 0; return n.length; },
      hal_network: (i, b, max) => { const k = this.found[i]; if (!k) return -1; const n = enc.encode(k.name).subarray(0, max - 1); this.u8().set(n, b); this.u8()[b + n.length] = 0; return k.bars | (k.locked ? 4 : 0) | (this.saved.has(k.name) ? 8 : 0); },
      hal_join: (n, p) => { n = this.str(n); p = this.str(p); const k = this.found.find(q => q.name === n); if (!k) return -1; if (k.locked && k.pass !== (p || this.saved.get(n))) return -1; if (p) this.saved.set(n, p); else if (!this.saved.has(n)) this.saved.set(n, ''); this.joined = n; return 0; }, hal_forget: n => { n = this.str(n); this.saved.delete(n); if (this.joined === n) this.joined = ''; },
      hal_fetch: (u, p) => { u = this.str(u); p = C.norm(this.str(p)); this.count.fetch++; const done = d => this.queue.push({ at: this.ms + (this.o.latency ?? 600), go: () => { let n = -1; if (d && this.netUp === 2 && ok()) { C.put(p, d, this.utc()); n = d.length; } this.x.x3_event(EV.FETCHED, n); } }); if (!this.o.fetch || !this.netOk) { done(null); return 0; } const r = this.o.fetch(u, this); if (r && r.then) r.then(done, () => done(null)); else done(typeof r === 'string' ? enc.encode(r) : r); return 0; },
      ...this.updateEnv(),
      hal_tilt: a => this.tilt ? this.tilt[a] : -9999, hal_dice: () => { this.seed = (Math.imul(this.seed, 1664525) + 1013904223) >>> 0; return (this.seed ^ this.seed >>> 13) >>> 0; }, hal_off: () => { this.off = true; if (this.o.onOff) this.o.onOff(); },
    };
  }
  updateEnv() { // the flash has two places for a system. other: what lies in the one this does not run from; went: the version it started from there
    const C = this.card, ok = () => this.cardIn && !this.cardOdd, file = p => { const e = ok() && C.f.get(C.norm(this.str(p))); return e && e.data ? e.data : null; }; this.other = this.o.other ?? { ours: false }; const name = b => { const t = dec.decode(b.subarray(0, 40)), m = /^NOIR (\d+\.\d+\.\d+) /.exec(t); return m ? { ours: true, v: m[1] } : b[0] === 0xe9 ? { ours: true, v: dec.decode(b.subarray(48, 80)).replace(/\0.*/s, '') } : null; };
    return {
      hal_fetch_on: (u, p, at, most) => { u = this.str(u); p = C.norm(this.str(p)); this.count.fetch++; const done = d => { const part = d && d.part ? d.part : d; this.queue.push({ at: this.ms + (this.o.latency ?? 600), go: () => { let n = -1; if (part && this.netUp === 2 && ok() && !this.failWrites) { const was = at ? (C.f.get(p) || { data: new Uint8Array(0) }).data : new Uint8Array(0), all = new Uint8Array(was.length + part.length); all.set(was); all.set(part, was.length); C.put(p, all, this.utc()); n = d.broke ? -1 : part.length; } this.x.x3_event(EV.FETCHED, n); } }); }; if (!this.o.fetch || !this.netOk) { done(null); return 0; } const r = this.o.fetch(u, this, { at, most }); if (r && r.then) r.then(done, () => done(null)); else done(r); return 0; },
      hal_signed: p => { const b = file(p); return b && Seal.listed(this.o.key ?? TESTKEY, b) ? 1 : 0; }, hal_sum: (p, o) => { const b = file(p); if (!b) return -1; this.u8().set(Seal.sha256(b), o); return 0; },
      hal_place: (p, at, size, sum) => { const b = file(p); if (!b || b.length !== size || this.failFlash) return -1; if (!at) this.half = new Uint8Array(size), this.other = null; if (!this.half || this.half.length !== size) return -1; const n = Math.min(size, at + 65536); this.half.set(b.subarray(at, n), at); this.clock(620); if (n < size) return n; const s = this.u8().subarray(sum, sum + 32), is = Seal.sha256(this.half); if (!is.every((x, i) => x === s[i])) return -1; this.other = name(this.half); return this.other ? n : -1; },
      hal_other: (b, max) => { const o = this.other, n = enc.encode(o && o.v || '').subarray(0, max - 1); this.u8().set(n, b); this.u8()[b + n.length] = 0; return !o ? 0 : o.ours ? 1 : 2; }, hal_go: () => { if (!this.other || this.failGo) return -1; this.went = this.other.v || 'stock'; this.off = true; if (this.o.onGo) this.o.onGo(); return 0; },
    };
  }
  remoteEnv() { // the owner's computer, for Remote testing. known: it was on the cable once; calls: it is there now; hand: the last key was pressed on the X3
    const R = this.remote; return { hal_remote_set: until => { R.till = until >>> 0; R.on = until ? 1 : 0; }, hal_remote_till: () => R.till, hal_remote: () => !R.known ? -1 : !R.on ? 0 : !this.netOk ? 1 : R.calls ? 3 : 2, hal_remote_at: (b, max) => { const n = R.on && this.netOk ? enc.encode(R.at).subarray(0, max - 1) : new Uint8Array(0); this.u8().set(n, b); this.u8()[b + n.length] = 0; return n.length; }, hal_by_hand: () => R.hand };
  }
  bleEnv() { // a small keyboard lies on the desk. Pairing gives a number to type on it, as most keyboards want
    const B = this.ble, seen = () => B.on ? B.list.filter(k => k.live || k.known || B.near) : [], later = go => this.queue.push({ at: this.ms + 400, go });
    return {
      hal_ble: () => !B.on ? 0 : B.list.some(k => k.live) ? 2 : 1, hal_ble_set: on => { B.on = on ? 1 : 0; B.code = B.pairing = -1; for (const k of B.list) k.live = !!on && k.known && B.near; }, hal_ble_scan: () => seen().length, hal_ble_code: () => B.code,
      hal_ble_found: (i, b, max) => { const k = seen()[i]; if (!k) return -1; const n = enc.encode(k.name).subarray(0, max - 1); this.u8().set(n, b); this.u8()[b + n.length] = 0; return (k.known ? 1 : 0) | (k.live ? 2 : 0); },
      hal_ble_pair: i => { B.code = B.pairing = -1; const k = seen()[i]; if (!k || !B.near) return -1; if (k.known || !k.code) { later(() => { for (const q of B.list) q.live = false; k.known = k.live = true; this.x.x3_event(EV.BLE, 1); }); return 0; } B.pairing = B.list.indexOf(k); B.typed = ''; B.code = 100000 + (this.utc() * 7919 + 4242) % 900000; return 0; },
      hal_ble_forget: i => { const k = seen()[i]; if (k) k.known = k.live = false; },
    };
  }
  typed(usage, mods = 0, again = 0) { // a key on that keyboard, by its USB number
    if (this.off) return; this.due = 0; const B = this.ble; if (B.pairing >= 0) { if (again) return; if (usage >= 0x1e && usage <= 0x27) B.typed += (usage - 0x1d) % 10; else if (usage === 0x28) { const k = B.list[B.pairing], ok = B.typed === String(B.code).padStart(6, '0'); B.code = B.pairing = -1; if (ok) { for (const q of B.list) q.live = false; k.known = k.live = true; } this.x.x3_event(EV.BLE, ok ? 1 : -1); } return; }
    if (B.on && B.list.some(k => k.live)) this.x.x3_event(EV.TYPED, usage | mods << 8 | (again ? 1 : 0) << 16);
  }
  keyboard(there) { this.due = 0; const B = this.ble; B.near = there; if (!there) for (const k of B.list) k.live = false; else if (B.on) for (const k of B.list) k.live = k.known; this.x.x3_event(EV.BLE, 0); } // switched on or off, or carried away
  turned(t) { this.tilt = t === 1 ? [880, 0, 480] : t === 3 ? [-880, 0, 480] : [0, 880, 480]; } // how it is held: 0 upright, 1 its top to the left, 3 its top to the right
  get turn() { return this.x.x3_where(5); }
  present(x, y, w, h, mode) {
    if (x < 0 || y < 0 || x + w > W || y + h > H || w <= 0 || h <= 0 || x % 8 || w % 8) this.log.push(`window off the glass: ${x},${y} ${w}x${h}`); this.count[['fast', 'clean', 'full', 'gray', 'full'][mode]]++; this.count.area += w * h;
    // quick: only a dot that changes gets a push, whatever gray it has now; the others drive every dot
    const g = this.glass, W_ = this.white, a = x >> 3, b = (x + w + 7) >> 3; for (let j = y; j < y + h; j++) { const p = this.x.x3_row(j), m = this.u8(); for (let i = a; i < b; i++) { const v = m[p + i], d = mode ? 255 : v ^ this.was[j * STRIDE + i]; if (!d) continue; this.was[j * STRIDE + i] = v; const o = j * W + i * 8; for (let k = 0; k < 8; k++) if (d >> (7 - k) & 1) g[o + k] = v >> (7 - k) & 1 ? 0 : W_; } }
    this.last = { x, y, w, h, mode, ms: this.ms }; if (this.o.onPresent) this.o.onPresent(this.last);
  }
  gray(planes) { // every dot to its own gray, from wherever it was; afterwards each counts as what the page's row says
    if (1 << planes !== this.tones.length) return -1; this.count.gray++; const g = this.glass, top = this.white; g.fill(0); for (let n = planes - 1; n >= 0; n--) for (let j = 0; j < H; j++) { const p = this.x.x3_gray(n, j), m = this.u8(), o = j * W; for (let i = 0; i < W; i++) g[o + i] |= (m[p + (i >> 3)] >> (7 - (i & 7)) & 1) << n; } for (let i = 0; i < g.length; i++) g[i] = top - g[i];
    for (let j = 0; j < H; j++) { const p = this.x.x3_row(j); this.was.set(this.u8().subarray(p, p + STRIDE), j * STRIDE); } this.last = { x: 0, y: 0, w: W, h: H, mode: 3, ms: this.ms }; if (this.o.onPresent) this.o.onPresent(this.last); return 0;
  }
  start() { this.x.x3_init(); return this; }
  key(k, press = SHORT) { // asSeen: "down" is whichever key goes down now, by what the bar draws and how the X3 is held; otherwise "down" is the key itself
    if (this.off) return; if (this.asSeen) { const p = this.x.x3_where(6); if (p === 1) k = { up: 'left', down: 'right', left: 'up', right: 'down' }[k] || k; if (p === 2) k = { up: 'right', down: 'left', left: 'up', right: 'down' }[k] || k; if (this.turn === 1) k = { left: 'right', right: 'left', up: 'down', down: 'up' }[k] || k; }
    this.due = 0; this.x.x3_key(typeof k === 'string' ? KEY[k] : k, press);
  }
  hold(k) { this.key(k, LONG); }
  event(t, a = 0) { this.due = 0; this.x.x3_event(t, a); }
  // time goes on: what the X3 does by itself in these milliseconds. due: when it said it would wake; it sleeps until then, however small the steps are in which time is given
  run(ms) { const end = this.ms + ms; let guard = 0; for (;;) { if (this.off) { this.ms = end; return; } if (!(this.due > this.ms)) { const n = this.x.x3_next(); if (!(n > 0)) this.log.push('x3_next gave ' + n); this.due = this.ms + Math.max(1, n); } let at = this.due, q = null; for (const e of this.queue) if (e.at <= at && (!q || e.at < q.at)) q = e; if (q) at = Math.max(this.ms, q.at); if (at > end) { this.ms = end; return; } this.ms = at; this.due = 0; if (q) { this.queue.splice(this.queue.indexOf(q), 1); q.go(); } else this.x.x3_tick(); if (++guard > 2e6) { this.log.push('never at rest'); return; } } }
  pixels() { const g = new Uint8Array(W * H), t = this.tones.map(v => Math.round(255 * (v <= .0031308 ? v * 12.92 : 1.055 * v ** (1 / 2.4) - .055))); for (let i = 0; i < g.length; i++) g[i] = t[this.glass[i]]; return g; } // as bright on a screen as on the glass
  get size() { return this.turn ? [H, W] : [W, H]; } // the picture as it is looked at
  seen(px = this.pixels()) { const t = this.turn, [w, h] = this.size; if (!t) return { w, h, px }; const g = new Uint8Array(w * h); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) g[y * w + x] = t === 1 ? px[x * W + W - 1 - y] : px[(H - 1 - x) * W + y]; return { w, h, px: g }; }
  fb() { const m = this.u8(), p = this.x.x3_fb(), [w, h] = this.size, g = new Uint8Array(w * h); for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) g[j * w + i] = m[p + j * w / 8 + (i >> 3)] >> (7 - (i & 7)) & 1; return g; }
  probes() { const n = this.x.t_probe_count(), p = this.x.t_probes(), v = new DataView(this.mem.buffer), a = []; for (let i = 0; i < n; i++) { const o = p + i * 22, s = k => v.getInt16(o + 2 + 2 * k, true); a.push({ kind: v.getUint8(o), flags: v.getUint8(o + 1), x: s(0), y: s(1), w: s(2), h: s(3), base: s(4), cap: s(5), il: s(6), it: s(7), ir: s(8), ib: s(9) }); } return a; }
  where() { return { view: ['home', 'app', 'lock', 'code', 'welcome', 'start', 'change'][this.x.x3_where(0)], app: this.x.x3_where(1), modal: !!this.x.x3_where(2), alert: !!this.x.x3_where(3), quick: !!this.x.x3_where(4), turn: this.x.x3_where(5) }; }
}
const X = { Machine, Card, W, H, STRIDE, KEY, SHORT, LONG, REPEAT, EV }; if (typeof module !== 'undefined') module.exports = X; else root.X3 = X;
})(typeof window !== 'undefined' ? window : globalThis);
