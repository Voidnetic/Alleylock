// Small sound-synthesis toolbox for make_sounds.js. Plain Node, no packages.
// A sound is a Float64Array at SR samples per second; times are seconds, frequencies Hz.
const fs = require('fs');
const SR = 44100, TAU = Math.PI * 2;
let seed = 1;
const reseed = s => { seed = s >>> 0 || 1; };
const rnd = () => { seed ^= seed << 13; seed ^= seed >>> 17; seed ^= seed << 5; seed >>>= 0; return seed / 4294967296; };
const rr = (a, b) => a + (b - a) * rnd();
const val = (v, t) => typeof v === 'function' ? v(t) : v;
const make = (dur, f) => { const x = new Float64Array(Math.round(dur * SR)); for (let i = 0; i < x.length; i++) x[i] = f(i / SR, i); return x; };
const noise = dur => make(dur, () => rnd() * 2 - 1);
const pink = dur => { let a = 0, b = 0, c = 0; return make(dur, () => { const w = rnd() * 2 - 1; a = .997 * a + .03 * w; b = .963 * b + .08 * w; c = .57 * c + .3 * w; return (a * 2.2 + b * 1.6 + c + w * .15) * .6; }); };
/** Oscillator with a changing pitch. */
const osc = (dur, f, type = 'sin', phase = 0) => { let p = phase; return make(dur, t => { const fr = val(f, t); p += fr / SR; const q = p - Math.floor(p);
	if (type === 'sin') return Math.sin(TAU * p);
	if (type === 'tri') return 4 * Math.abs(q - .5) - 1;
	const d = fr / SR; let s = 2 * q - 1; if (q < d) { const z = q / d; s -= z + z - z * z - 1; } else if (q > 1 - d) { const z = (q - 1) / d; s -= z * z + z + z + 1; } return s; }); };
/** Filter whose cutoff can move: lp, bp or hp. */
const filt = (x, type, fc, q = .7) => { let a = 0, b = 0; const y = new Float64Array(x.length); let g = 0, k = 1 / q, h = 0;
	for (let i = 0; i < x.length; i++) { if (i % 16 === 0) { g = Math.tan(Math.PI * Math.min(val(fc, i / SR), SR * .45) / SR); h = 1 / (1 + g * (g + k)); }
		const v3 = x[i] - b, v1 = h * a + g * h * v3, v2 = b + g * h * a + g * g * h * v3; a = 2 * v1 - a; b = 2 * v2 - b;
		y[i] = type === 'lp' ? v2 : type === 'bp' ? v1 * k : x[i] - k * v1 - v2; } return y; };
const mul = (x, f) => x.map((v, i) => v * val(f, i / SR));
const drive = (x, d) => x.map(v => Math.tanh(v * d) / Math.tanh(d));
/** Rises in a, then dies away with time constant d. */
const ad = (a, d) => t => t < a ? t / a : Math.exp(-(t - a) / d);
/** Hump that peaks at p. */
const hump = (p, rise, fall) => t => Math.exp(-(((t - p) / (t < p ? rise : fall)) ** 2));
/** Grows until end, then drops at once. */
const swell = (end, power = 2, rel = .03) => t => t < end ? (t / end) ** power : Math.exp(-(t - end) / rel);
const sweep = (a, b, dur) => t => a * (b / a) ** Math.min(t / dur, 1);
/** Layers: [sound, gain, start]. */
const mix = (...parts) => { let n = 0; for (const [x, , at = 0] of parts) n = Math.max(n, x.length + Math.round(at * SR)); const y = new Float64Array(n);
	for (const [x, g = 1, at = 0] of parts) { const o = Math.round(at * SR); for (let i = 0; i < x.length; i++) y[i + o] += x[i] * g; } return y; };
/** A struck object: partials [ratio, gain, decay]. */
const struck = (f, modes, dur, a = .001) => { const y = new Float64Array(Math.round(dur * SR)); for (const [r, g, d] of modes) { const w = TAU * f * r / SR, p = rnd() * TAU; if (f * r > SR * .45) continue;
	for (let i = 0; i < y.length; i++) { const t = i / SR; y[i] += g * Math.sin(w * i + p) * Math.exp(-t / d) * Math.min(t / a, 1); } } return y; };
const METAL = (d = 1) => [[1, .5, .16 * d], [1.47, .8, .13 * d], [2.09, 1, .11 * d], [2.56, .7, .1 * d], [3.39, .8, .07 * d], [4.08, .5, .06 * d], [5.4, .4, .04 * d], [6.7, .3, .03 * d]];
const BELL = (d = 1) => [[1, 1, .5 * d], [2, .55, .32 * d], [3.01, .25, .2 * d], [4.23, .16, .12 * d], [6.1, .07, .06 * d]];
const GLASS = (d = 1) => [[1, 1, .12 * d], [1.71, .7, .1 * d], [2.63, .6, .07 * d], [3.77, .4, .05 * d]];
const STONE = [[1, 1, .045], [1.38, .8, .035], [1.93, .7, .028], [2.7, .5, .02], [3.6, .35, .014]];
/** Deep thump whose pitch falls. Driven, so its overtones are heard on small speakers that cannot play the deep part. */
const thump = (f0, f1, d, dur = d * 5) => mul(mix([drive(osc(dur, t => f1 + (f0 - f1) * Math.exp(-t / .028)), 2.6), .85], [osc(dur, t => 2 * f1 + (f0 - f1) * Math.exp(-t / .02), 'tri'), .22]), ad(.002, d));
/** The weight behind a hit: a sub drop, a knock in the low mids and a dull burst of air. d = how long it hangs. */
const boom = (f, d) => mix([thump(f * 3.2, f, d), .75], [thump(f * 6, f * 2.8, d * .35), .7], [mul(filt(noise(d * 4), 'lp', sweep(2600, 220, d * 1.2), .8), ad(.001, d * .5)), 1.5], [crack(Math.min(.016, d * .08), 1200), .55]);
/** A heavy lump being knocked, for menus. Made of noise on purpose: anything that rings at a clear pitch sounds like a piano key when you run over the buttons. */
const clunk = (f, d = .04) => drive(mix([mul(filt(noise(d * 5), 'lp', sweep(f * 9, f * 2, d * 2), .6), ad(.0008, d * .6)), 1], [mul(filt(noise(d * 4), 'bp', f * 3, .8), ad(.0005, d * .3)), .8], [thump(f * 1.6, f * .35, d * .6), .5]), 1.8);
/** Steel without a note: narrow bands of noise, so it hisses like an edge instead of ringing like a bell. */
const steel = (dur, d, k = 1) => mix(...[[2900, .8], [4300, 1], [6100, .8], [8300, .5]].map(([f, g]) => [mul(filt(noise(dur), 'bp', f * k, 14), ad(.002, d)), g * 2.2]));
/** A blade cutting: air tearing from f0 to f1, a hissing edge and a short rip. p = when it is loudest. */
const slash = (dur, p, f0, f1, k = 1) => mix([mul(filt(noise(dur), 'bp', sweep(f0, f1, p * 2.5), 1.5), hump(p, p * .45, dur * .2)), 1.3], [mul(filt(noise(dur), 'hp', 5500), hump(p, p * .25, dur * .08)), .5], [mul(drive(filt(noise(dur), 'bp', 1900 * k, 1), 3), hump(p, .004, .014)), .7], [steel(dur, dur * .2, k), .5, p * .8]);
/** Air rushing past, loudest at p. */
const whoosh = (dur, p, f0, f1, q = 1.1) => mul(filt(pink(dur), 'bp', t => t < p ? sweep(f0, f1, p)(t) : sweep(f1, f0 * .8, dur - p)(t - p), q), hump(p, p * .5, (dur - p) * .38));
/** Many tiny pieces of a sound, thinning out over the time. */
const grains = (dur, n, piece, fade = 1.5) => { const parts = [[new Float64Array(Math.round(dur * SR)), 1]]; for (let i = 0; i < n; i++) { const u = rnd() ** fade; parts.push([piece(u), (1 - u) * rr(.3, 1), u * dur * .85]); } return mix(...parts); };
const rubble = (dur, n, lo = 250, hi = 1500) => grains(dur, n, () => struck(rr(lo, hi), STONE, .16));
const shards = (dur, n, lo = 2200, hi = 6000, d = 1) => grains(dur, n, () => struck(rr(lo, hi) * .36, STONE.map(([r, g, t]) => [r, g, t * d]), .2 * d));
/** Electricity: a buzz that keeps jumping in pitch and loudness. */
const zap = (dur, lo = 60, hi = 240, fc = 3200) => lowzap(dur, lo * .6, hi * .5, fc * .5);
const lowzap = (dur, lo, hi, fc) => { let f = 100, g = 1, n = 0; const x = make(dur, t => 0); let p = 0; for (let i = 0; i < x.length; i++) { if (--n <= 0) { n = SR * rr(.003, .018); f = rr(lo, hi); g = rnd() < .3 ? .1 : rr(.4, 1); } p += f / SR; p -= Math.floor(p); x[i] = g * ((2 * p - 1) + (rnd() - .5) * .9); } return drive(filt(filt(x, 'bp', fc, .6), 'hp', 110), 2.8); };
const crack = (d, lo = 700) => drive(filt(filt(mul(noise(d * 7), ad(.0008, d * 1.2)), 'hp', lo * .4), 'lp', 8000, .6), 3);
const rumble = (dur, fc = 130, wob = 9) => { const w = filt(noise(dur), 'lp', wob); let m = 0; for (const v of w) m = Math.max(m, Math.abs(v)); return mul(drive(filt(noise(dur), 'lp', fc, .8), 6), t => .45 + .55 * Math.abs(w[Math.min(w.length - 1, Math.floor(t * SR))]) / m); };
const fire = dur => { const w = filt(noise(dur), 'lp', 7); let m = 0; for (const v of w) m = Math.max(m, Math.abs(v)); const fl = t => .6 + .4 * w[Math.min(w.length - 1, Math.floor(t * SR))] / m;
	return mix([mul(filt(pink(dur), 'bp', t => 420 * fl(t) + 120, .6), fl), 1.6], [mul(filt(pink(dur), 'hp', 1800), t => fl(t) ** 2), .3], [grains(dur, Math.round(dur * 38), () => mul(filt(noise(.02), 'bp', rr(1500, 5000), 3), ad(.0005, .004)), 1), 1.1]); };
/** Dark synth note, an octave below the note asked for: two growling saws under a closing filter over a sine sub. */
const neon = (n, d, bright = 5, a = .003, dur = d * 5) => { const f = n / 2; return drive(mul(mix([filt(mix([osc(dur, f * 1.006, 'saw'), .5], [osc(dur, f * .994, 'saw', .4), .5]), 'lp', t => f * (1.5 + bright * Math.exp(-t / (d * .5))), 1.1), .9], [osc(dur, f), .5], [osc(dur, f / 2), f > 110 ? .45 : 0]), ad(a, d)), 1.6); };
const pad = (fs_, dur, a, rel, fc) => mul(filt(mix(...fs_.flatMap(f => [[osc(dur, f * 1.005, 'saw', rnd()), .3], [osc(dur, f * .995, 'saw', rnd()), .3], [osc(dur, f), .3]])), 'lp', fc, .8), t => Math.min(1, t / a) * Math.min(1, Math.max(0, dur - t) / rel));
/** Reverb (8 delay lines). Returns { l, r }; wet 0..1. The same little hall on everything makes the sounds one set. */
const hall = (x, time = .7, wet = .2, damp = 2400) => { const ds = [1031, 1327, 1523, 1801, 1999, 2239, 2521, 2707], n = x.length + Math.round(time * SR * .9), l = new Float64Array(n), r = new Float64Array(n);
	const b = ds.map(d => new Float64Array(d)), g = ds.map(d => 10 ** (-3 * d / SR / time)), lp = new Float64Array(8), c = 1 - Math.exp(-TAU * damp / SR), o = new Float64Array(8);
	for (let i = 0; i < n; i++) { let s = 0; for (let k = 0; k < 8; k++) { lp[k] += c * (b[k][i % ds[k]] - lp[k]); o[k] = lp[k] * g[k]; s += o[k]; } const d = i < x.length ? x[i] : 0; let wl = 0, wr = 0;
		for (let k = 0; k < 8; k++) { b[k][i % ds[k]] = d * .5 + o[k] - s * .25; if (k & 1) wr += o[k]; else wl += o[k]; } l[i] = d + wl * wet * 1.6; r[i] = d + wr * wet * 1.6; } return { l, r }; };
const mono = s => s.l ? s.l.map((v, i) => (v + s.r[i]) * .5) : s;

// ---- Levels
const kweight = x => { let y = filt(x, 'hp', 60, .5); const h = filt(y, 'hp', 1700, .7); return y.map((v, i) => v + h[i] * .58); };
/** Loudest 125 ms, weighted like hearing (dB). */
const loudness = chans => { const w = Math.round(.125 * SR); let best = 0; const k = chans.map(kweight); const n = k[0].length; let e = 0; for (let i = 0; i < n; i++) { for (const c of k) { e += c[i] * c[i]; if (i >= w) e -= c[i - w] * c[i - w]; } best = Math.max(best, e); } return -.691 + 10 * Math.log10(best / w * (chans.length === 1 ? 2 : 1) + 1e-12); };
const peak = chans => { let m = 0; for (const c of chans) for (const v of c) m = Math.max(m, Math.abs(v)); return m; };
/** Look-ahead limiter: nothing passes ceil. */
const limit = (chans, ceil) => { const n = chans[0].length, la = 64, g = new Float64Array(n); for (let i = 0; i < n; i++) { let m = 0; for (const c of chans) m = Math.max(m, Math.abs(c[i])); g[i] = m > ceil ? ceil / m : 1; }
	const q = new Float64Array(n); let cur = 1; const rel = 1 - Math.exp(-1 / (.05 * SR)); for (let i = 0; i < n; i++) { let m = 1; for (let k = i; k < Math.min(n, i + la); k++) if (g[k] < m) m = g[k]; cur = m < cur ? m : cur + (m - cur) * rel; q[i] = cur; }
	return chans.map(c => c.map((v, i) => { const s = v * q[i]; return Math.max(-ceil, Math.min(ceil, s)); })); };
/** Makes a sound heavier: more below low Hz, more knock around 700 Hz (so it is not just mud), less fizz above top Hz, then saturation, which thickens it and evens it out. */
const beef = (s, { low = 150, gain = .2, knock = .9, top = 7500, sat = 2 } = {}) => { const ch = s.l ? [s.l, s.r] : [s]; const y = ch.map(c => { const b = filt(c, 'lp', low, .7), k = filt(c, 'bp', 700, .6); return filt(c.map((v, i) => v + b[i] * gain + k[i] * knock), 'lp', top, .6); });
	const pk = peak(y), z = y.map(c => drive(c.map(v => v / pk), sat)); return s.l ? { l: z[0], r: z[1] } : z[0]; };
/** Trims silence, removes rumble below hearing, brings to a loudness, fades the end. */
const finish = (s, { stereo = false, target = -12, keepStart = false } = {}) => { let ch = stereo && s.l ? [s.l, s.r] : [mono(s)]; ch = ch.map(c => filt(c, 'hp', 32, .7));
	const pk = peak(ch); let a = 0, b = ch[0].length - 1; const at = (i, t) => ch.some(c => Math.abs(c[i]) > pk * t); if (!keepStart) while (a < b && !at(a, .012)) a++; while (b > a && !at(b, .003)) b--;
	ch = ch.map(c => c.slice(Math.max(0, a - 12), b + 1)); let g = 10 ** ((target - loudness(ch)) / 20); ch = ch.map(c => c.map(v => v * g)); ch = limit(ch, .89);
	const again = Math.min(10 ** ((target - loudness(ch)) / 20), 1.6); ch = limit(ch.map(c => c.map(v => v * again)), .89);
	const n = ch[0].length, f = Math.min(Math.round(.03 * SR), n >> 2); for (const c of ch) { for (let i = 0; i < f; i++) c[n - 1 - i] *= i / f; for (let i = 0; i < 12; i++) c[i] *= i / 12; } return ch; };
const writeWav = (file, ch) => { const n = ch[0].length, c = ch.length, b = Buffer.alloc(44 + n * c * 2); b.write('RIFF', 0); b.writeUInt32LE(36 + n * c * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(c, 22); b.writeUInt32LE(SR, 24); b.writeUInt32LE(SR * c * 2, 28); b.writeUInt16LE(c * 2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * c * 2, 40);
	let o = 44; for (let i = 0; i < n; i++) for (const x of ch) { b.writeInt16LE(Math.round(Math.max(-1, Math.min(1, x[i])) * 32767), o); o += 2; } fs.writeFileSync(file, b); };
module.exports = { SR, reseed, rnd, rr, make, noise, pink, osc, filt, mul, drive, ad, hump, swell, sweep, mix, struck, METAL, BELL, GLASS, STONE, thump, boom, clunk, steel, slash, beef, whoosh, grains, rubble, shards, zap, crack, rumble, fire, neon, pad, hall, mono, loudness, peak, finish, writeWav };
