// What the X3 does with a new version, for the simulator: a SHA-256, and whether a list bears the project's seal (ECDSA over the curve P-256, 64 bytes as 128 signs)
(function (root) {
const K = new Uint32Array([1116352408, 1899447441, 3049323471, 3921009573, 961987163, 1508970993, 2453635748, 2870763221, 3624381080, 310598401, 607225278, 1426881987, 1925078388, 2162078206, 2614888103, 3248222580, 3835390401, 4022224774, 264347078, 604807628, 770255983, 1249150122, 1555081692, 1996064986, 2554220882, 2821834349, 2952996808, 3210313671, 3336571891, 3584528711, 113926993, 338241895, 666307205, 773529912, 1294757372, 1396182291, 1695183700, 1986661051, 2177026350, 2456956037, 2730485921, 2820302411, 3259730800, 3345764771, 3516065817, 3600352804, 4094571909, 275423344, 430227734, 506948616, 659060556, 883997877, 958139571, 1322822218, 1537002063, 1747873779, 1955562222, 2024104815, 2227730452, 2361852424, 2428436474, 2756734187, 3204031479, 3329325298]);
function sha256(d) {
  const h = new Uint32Array([1779033703, 3144134277, 1013904242, 2773480762, 1359893119, 2600822924, 528734635, 1541459225]), n = d.length, b = new Uint8Array((n + 9 + 63) >> 6 << 6), w = new Uint32Array(64), r = (x, k) => x >>> k | x << 32 - k; b.set(d); b[n] = 128; const v = new DataView(b.buffer); v.setUint32(b.length - 8, Math.floor(n / 536870912)); v.setUint32(b.length - 4, n * 8 >>> 0);
  for (let p = 0; p < b.length; p += 64) { for (let i = 0; i < 16; i++) w[i] = v.getUint32(p + 4 * i); for (let i = 16; i < 64; i++) { const x = w[i - 15], y = w[i - 2]; w[i] = w[i - 16] + (r(x, 7) ^ r(x, 18) ^ x >>> 3) + w[i - 7] + (r(y, 17) ^ r(y, 19) ^ y >>> 10); }
    let [A, B, C, D, E, F, G, H] = h; for (let i = 0; i < 64; i++) { const t = H + (r(E, 6) ^ r(E, 11) ^ r(E, 25)) + (E & F ^ ~E & G) + K[i] + w[i] | 0, u = (r(A, 2) ^ r(A, 13) ^ r(A, 22)) + (A & B ^ A & C ^ B & C) | 0; H = G; G = F; F = E; E = D + t | 0; D = C; C = B; B = A; A = t + u | 0; } [A, B, C, D, E, F, G, H].forEach((x, i) => { h[i] += x; }); }
  const o = new Uint8Array(32), q = new DataView(o.buffer); h.forEach((x, i) => q.setUint32(4 * i, x)); return o;
}
const P = 0xffffffff00000001000000000000000000000000ffffffffffffffffffffffffn, N = 0xffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551n, G = [0x6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296n, 0x4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5n], B_ = 0x5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604bn;
const mod = (a, m) => (a %= m) < 0n ? a + m : a, inv = (a, m) => { let [r, s, x, y] = [mod(a, m), m, 1n, 0n]; while (s) { const q = r / s; [r, s] = [s, r % s]; [x, y] = [y, x - q * y]; } return r === 1n ? mod(x, m) : 0n; };
const add = (a, b) => { if (!a) return b; if (!b) return a; let k; if (a[0] === b[0]) { if (a[1] !== b[1] || !a[1]) return null; k = mod(3n * a[0] * a[0] - 3n, P) * inv(2n * a[1], P); } else k = (b[1] - a[1]) * inv(b[0] - a[0], P); k = mod(k, P); const x = mod(k * k - a[0] - b[0], P); return [x, mod(k * (a[0] - x) - a[1], P)]; }, mul = (k, p) => { let r = null; for (; k > 0n; k >>= 1n, p = add(p, p)) if (k & 1n) r = add(r, p); return r; };
const big = h => BigInt('0x' + (h || '0')), hex = b => [...b].map(x => x.toString(16).padStart(2, '0')).join('');
function verify(key, data, seal) { // key: 128 signs, the point's two halves; seal: 128 signs, r and s
  if (!/^[0-9a-f]{128}$/.test(key || '') || !/^[0-9a-f]{128}$/.test(seal || '')) return false; const q = [big(key.slice(0, 64)), big(key.slice(64))], r = big(seal.slice(0, 64)), s = big(seal.slice(64)); if (mod(q[1] * q[1] - q[0] ** 3n + 3n * q[0] - B_, P) || r <= 0n || r >= N || s <= 0n || s >= N) return false;
  const z = big(hex(sha256(data))), w = inv(s, N), x = add(mul(mod(z * w, N), G), mul(mod(r * w, N), q)); return !!x && mod(x[0], N) === r;
}
function listed(key, bytes) { // a whole list: its first line, and what follows
  const e = bytes.indexOf(10); if (e < 0) return false; const m = /^NoirOS versions 1 ([0-9a-f]{128})$/.exec(new TextDecoder().decode(bytes.subarray(0, e))); return !!m && verify(key, bytes.subarray(e + 1), m[1]);
}
const api = { sha256, verify, listed, hex }; if (typeof module !== 'undefined') module.exports = api; else root.X3Seal = api;
})(typeof self !== 'undefined' ? self : globalThis);
