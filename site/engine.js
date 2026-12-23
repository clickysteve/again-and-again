// The plugin's room and tape, in JavaScript: a port of Source/RoomResponse.cpp and the take-making half of Source/TapeEngine.cpp.
// tools/manual/parity.sh checks that the two agree.
import { places, speakers, microphones, machines, chords } from './data.js';

export const kSpeed = 343, kMaxTakes = 32;
const PI = Math.PI, clamp = (lo, hi, v) => v < lo ? lo : v > hi ? hi : v;

// ---- std::minstd_rand
export class Rand {
  constructor(seed) { this.s = seed % 2147483647 || 1; }
  next() { return this.s = (this.s * 48271) % 2147483647; }
  unit() { return this.next() / 2147483646; }
}

// ---- real FFTs of any power of two, by way of a complex one half the size
const plans = new Map();
function plan(M) {
  let p = plans.get(M); if (p) return p;
  const cos = new Float64Array(M), sin = new Float64Array(M), rev = new Uint32Array(M), bits = Math.log2(M);
  for (let i = 0; i < M; i++) { cos[i] = Math.cos(PI * i / M); sin[i] = Math.sin(PI * i / M); }   // e^(i pi k / M): half steps, which the split needs
  for (let i = 1; i < M; i++) rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (bits - 1));
  plans.set(M, p = { cos, sin, rev }); return p;
}
function complex(re, im, sign) {
  const M = re.length, { rev } = plan(M);
  for (let i = 0; i < M; i++) { const j = rev[i]; if (j > i) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  // Two layers at a time, block by block, so that most of the work stays in the processor's cache
  let half = 1;
  if (Math.log2(M) % 2) { for (let i = 0; i < M; i += 2) { const xr = re[i + 1], xi = im[i + 1]; re[i + 1] = re[i] - xr; im[i + 1] = im[i] - xi; re[i] += xr; im[i] += xi; } half = 2; }
  const small = Math.min(M, half === 2 ? 2048 : 4096);
  for (let block = 0; block < M; block += small) layers(re, im, block, block + small, half, small, turns(M), sign);
  while (half < small) half *= 4;
  layers(re, im, 0, M, half, M, turns(M), sign);
}
const packed = new Map();
function turns(M) {   // for each pair of layers, its turning factors in a row
  let t = packed.get(M); if (t) return t; t = new Map();
  for (let h = Math.log2(M) % 2 ? 2 : 1; h < M; h *= 4) { const w = new Float64Array(h * 4); for (let k = 0; k < h; k++) { w[4 * k] = Math.cos(PI * k / h); w[4 * k + 1] = Math.sin(PI * k / h); w[4 * k + 2] = Math.cos(PI * k / (2 * h)); w[4 * k + 3] = Math.sin(PI * k / (2 * h)); } t.set(h, w); }
  packed.set(M, t); return t;
}
function layers(re, im, from, to, half, limit, all, sign) {
  for (; half < limit; half *= 4) {
    const w = all.get(half), h2 = half * 2, h3 = half * 3;
    for (let b = from; b < to; b += half * 4) for (let k = 0, i = b; k < half; k++, i++) {
      const ar = w[4 * k], ai = sign * w[4 * k + 1], br = w[4 * k + 2], bi = sign * w[4 * k + 3], i1 = i + half, i2 = i + h2, i3 = i + h3;
      const t1r = re[i1] * ar - im[i1] * ai, t1i = re[i1] * ai + im[i1] * ar, t3r = re[i3] * ar - im[i3] * ai, t3i = re[i3] * ai + im[i3] * ar;
      const p0r = re[i] + t1r, p0i = im[i] + t1i, p1r = re[i] - t1r, p1i = im[i] - t1i, q0r = re[i2] + t3r, q0i = im[i2] + t3i, q1r = re[i2] - t3r, q1i = im[i2] - t3i;
      const u0r = q0r * br - q0i * bi, u0i = q0r * bi + q0i * br, vr = q1r * br - q1i * bi, vi = q1r * bi + q1i * br, u1r = -sign * vi, u1i = sign * vr;
      re[i] = p0r + u0r; im[i] = p0i + u0i; re[i2] = p0r - u0r; im[i2] = p0i - u0i; re[i1] = p1r + u1r; im[i1] = p1i + u1i; re[i3] = p1r - u1r; im[i3] = p1i - u1i;
    }
  }
}
export function forward(x, order, n = x.length) {
  const N = 1 << order, M = N / 2, re = new Float64Array(M), im = new Float64Array(M); n = Math.min(n, N);
  for (let i = 0, k = 0; i < n; i += 2, k++) { re[k] = x[i]; im[k] = i + 1 < n ? x[i + 1] : 0; }
  complex(re, im, -1);
  const { cos, sin } = plan(M), R = new Float64Array(M + 1), I = new Float64Array(M + 1);
  for (let k = 0; k <= M; k++) {
    const a = k % M, b = (M - k) % M, er = (re[a] + re[b]) / 2, ei = (im[a] - im[b]) / 2, or = (im[a] + im[b]) / 2, oi = (re[b] - re[a]) / 2;
    const c = k === M ? -1 : cos[k], s = k === M ? 0 : -sin[k];
    R[k] = er + or * c - oi * s; I[k] = ei + or * s + oi * c;
  }
  return { re: R, im: I };
}
export function inverse(X, order) {
  const N = 1 << order, M = N / 2, { cos, sin } = plan(M), re = new Float64Array(M), im = new Float64Array(M), R = X.re, I = X.im;
  for (let k = 0; k < M; k++) {
    const b = M - k, er = (R[k] + R[b]) / 2, ei = (I[k] - I[b]) / 2, dr = (R[k] - R[b]) / 2, di = (I[k] + I[b]) / 2;
    const or = dr * cos[k] - di * sin[k], oi = dr * sin[k] + di * cos[k];
    re[k] = er - oi; im[k] = ei + or;
  }
  complex(re, im, 1);
  const x = new Float64Array(N); for (let k = 0; k < M; k++) { x[2 * k] = re[k] / M; x[2 * k + 1] = im[k] / M; }
  return x;
}
export const orderFor = n => { let o = 1; while ((1 << o) < n) ++o; return o; };

// ---- notes
export const hzToMidi = hz => 69 + 12 * Math.log2(Math.max(1, hz) / 440), midiToHz = m => 440 * 2 ** ((m - 69) / 12);
const names = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
export const noteName = hz => { const m = Math.round(hzToMidi(hz)); return names[((m % 12) + 12) % 12] + (Math.floor(m / 12) - 1); };
export function nearestChordNote(midi, key, chord) {
  let best = 1e9;
  for (const s of chords[chord].steps) { const t = key - 1 + s, n = t + 12 * Math.round((midi - t) / 12); if (Math.abs(n - midi) < Math.abs(best - midi)) best = n; }
  return best;
}
export const wallHz = m => kSpeed / (2 * Math.max(0.05, m));
export const tunedWall = (m, key, chord) => key <= 0 ? m : kSpeed / (2 * midiToHz(nearestChordNote(hzToMidi(wallHz(m)), key, chord)));
export const tuned = (r, s) => ({ ...r, w: tunedWall(r.w, s.key, s.chord), d: tunedWall(r.d, s.key, s.chord), h: tunedWall(r.h, s.key, s.chord) });

// Routes: 0 stay, 1 drift, 2 halfway, 3 alternate, 4 both open
export function roomTwoShare(route, take, takes) {
  switch (route) {
    case 1: return takes <= 1 ? 0.5 : clamp(0, 1, (take - 1) / Math.max(1, Math.ceil(takes) - 1));
    case 2: return take > Math.ceil(takes) * 0.5 ? 1 : 0;
    case 3: return take % 2 === 0 ? 1 : 0;
    case 4: return 0.5;
  }
  return 0;
}

// ---- tables read between their points
function onOctaves(t, hz, first) { const at = clamp(0, t.length - 1.001, Math.log2(Math.max(1, hz) / first)), i = Math.floor(at); return t[i] + (t[i + 1] - t[i]) * (at - i); }
export const gearDb = (t, hz) => onOctaves(t, hz, 31.25) + (hz < 31.25 ? -12 * Math.log2(31.25 / Math.max(1, hz)) : 0);
export function ringTime(r, hz) {
  const p = places[r.place], shape = (w, d, h) => w * d * h / (2 * (w * d + w * h + d * h));
  return clamp(0.035, 4.5, onOctaves(p.ring, hz, 62.5) * shape(r.w, r.d, r.h) / shape(p.w, p.d, p.h) * 5 ** (0.3 - r.furniture));
}

const sameRoom = (a, b) => a.place === b.place && a.w === b.w && a.d === b.d && a.h === b.h && a.furniture === b.furniture && a.sx === b.sx && a.sy === b.sy && a.mx === b.mx && a.my === b.my;

export class Responses {
  constructor(sr) { this.sr = sr; this.order = orderFor(sr * 5); this.n = 1 << this.order; this.cached = [null, null]; this.made = new Map(); this.last = ''; }

  // A bare shoebox room: every standing wave low down, first reflections and dying noise above.
  build(r, spread) {
    const { sr, order, n } = this, c = kSpeed, V = r.w * r.d * r.h, S = 2 * (r.w * r.d + r.w * r.h + r.d * r.h), half = n / 2, df = sr / n;
    const inside = v => clamp(0.03, 0.97, v), dim = [r.w, r.d, r.h], src = [inside(r.sx) * r.w, inside(r.sy) * r.d, 0.37 * r.h], gap = Math.min(0.45 * r.w, 0.8) * spread;
    const ear = [-1, 1].map(s => [clamp(0.02 * r.w, 0.98 * r.w, inside(r.mx) * r.w + s * gap * 0.5), inside(r.my) * r.d, 0.62 * r.h]);
    const direct = ear.map(e => Math.max(0.05, Math.hypot(e[0] - src[0], e[1] - src[1], e[2] - src[2])));
    const count = f => { const k = f / c; return 4 * PI / 3 * V * k ** 3 + PI / 4 * S * k * k + (r.w + r.d + r.h) / 2 * k; };
    let cross = 60; while (cross < 1800 && count(cross) < 600) cross *= 1.03;
    const lowShare = f => Math.cos(clamp(0, 1, (Math.log2(f / cross) + 0.25) * 2) * PI * 0.5);
    const lowBins = Math.min(half, Math.floor(cross * 1.2 / df) + 1), w = new Float64Array(lowBins); for (let i = 0; i < lowBins; i++) w[i] = 2 * PI * df * i;
    const re = [0, 1].map(() => new Float64Array(lowBins)), im = [0, 1].map(() => new Float64Array(lowBins)), top = cross * 1.35, scale = 4 * PI * c * c / V;
    const [rl, rr] = re, [il, ir] = im;
    for (let a = 0; a * c / (2 * r.w) < top; ++a) for (let b = 0; b * c / (2 * r.d) < top; ++b) for (let d = 0; d * c / (2 * r.h) < top; ++d) {
      const f = Math.hypot(a * c / (2 * r.w), b * c / (2 * r.d), d * c / (2 * r.h)); if (f <= 0 || f >= top) continue;
      const walls = (a > 0) + (b > 0) + (d > 0), damp = 6.91 / ringTime(r, f) * (walls === 1 ? 0.72 : walls === 2 ? 1 : 1.2);
      const shape = p => Math.cos(a * PI * p[0] / dim[0]) * Math.cos(b * PI * p[1] / dim[1]) * Math.cos(d * PI * p[2] / dim[2]);
      const g = scale * (1 << walls) * shape(src), gl = g * shape(ear[0]), gr = g * shape(ear[1]), w0 = (2 * PI * f) ** 2 + damp * damp, dd = 2 * damp;
      for (let i = 0; i < lowBins; ++i) { const x = w0 - w[i] * w[i], y = dd * w[i], q = 1 / (x * x + y * y); rl[i] += gl * q * x; il[i] -= gl * q * y; rr[i] += gr * q * x; ir[i] -= gr * q * y; }
    }
    const soak = clamp(0.01, 0.9, 0.161 * V / (S * ringTime(r, 1000))), bounce = Math.sqrt(1 - soak), early = clamp(0.004, 0.12, 4 * V / S / c * 5);
    const t1 = 9 * (r.sx + 0.7 * r.my) + 3 * Math.log2(r.w * r.h), t2 = 9 * (r.sy - 0.6 * r.mx) + 3 * Math.log2(r.d);
    const blend = [Math.cos(t1) * Math.cos(t2), Math.cos(t1) * Math.sin(t2), Math.sin(t1) * Math.cos(t2), Math.sin(t1) * Math.sin(t2)];
    return [0, 1].map(e => {
      const burst = new Float64Array(n), rng = new Rand(101 + r.place * 7 + e * 1000), used = Math.min(n, Math.floor(sr * 4.9));
      for (let i = 0; i < used; ++i) { let v = 0; for (let k = 0; k < 4; k++) v += blend[k] * (rng.unit() + rng.unit() - 1) * 2.449; burst[i] = v; }
      const noise = forward(burst, order), sum = new Float64Array(n);
      for (let b = 0; b < 8; ++b) {
        const centre = 62.5 * (1 << b); if (centre * 2 < cross) continue;
        const band = { re: new Float64Array(half + 1), im: new Float64Array(half + 1) }, from = b === 0 ? 1 : Math.floor(centre / 2 / df), to = b === 7 ? half : Math.min(half, Math.floor(centre * 2 / df));
        for (let i = from; i <= to; ++i) { const o = Math.log2(i * df / centre), g = (b === 0 && o < 0) || (b === 7 && o > 0) ? 1 : Math.cos(clamp(-1, 1, o) * PI * 0.5); band.re[i] = noise.re[i] * g; band.im[i] = noise.im[i] * g; }
        const x = inverse(band, order), ring = ringTime(r, centre), step = Math.exp(-6.91 / (ring * sr)); let g = Math.sqrt(16 * PI * ring / (0.161 * V) * 13.8 / (ring * sr));
        const end = Math.min(used, Math.floor(ring * 1.25 * sr) + 64), grow = Math.floor(early * sr);
        for (let i = 0; i < end; ++i, g *= step) sum[i] += x[i] * g * (i < grow ? i / grow : 1);
      }
      const far = (early + 0.004) * c + direct[e], most = size => clamp(1, 7, Math.ceil(far / (2 * size))), A = most(r.w), B = most(r.d), D = most(r.h);
      for (let a = -A; a <= A; ++a) for (let b = -B; b <= B; ++b) for (let d = -D; d <= D; ++d) for (let m = 0; m < 8; ++m) {
        const mx = m & 1, my = (m >> 1) & 1, mz = m >> 2;
        const dist = Math.max(0.05, Math.hypot(2 * a * r.w + (mx ? -src[0] : src[0]) - ear[e][0], 2 * b * r.d + (my ? -src[1] : src[1]) - ear[e][1], 2 * d * r.h + (mz ? -src[2] : src[2]) - ear[e][2])); if (dist > far) continue;
        const hits = Math.abs(2 * a - mx) + Math.abs(2 * b - my) + Math.abs(2 * d - mz), at = Math.max(0, (dist - direct[e]) / c * sr), fade = clamp(0, 1, (far - dist) / (0.6 * far));
        const i = Math.floor(at), frac = at - i, g = bounce ** hits / dist * (hits === 0 ? 1 : Math.sqrt(fade));
        if (i + 1 < n) { sum[i] += g * (1 - frac); sum[i + 1] += g * frac; }
      }
      const high = forward(sum, order), lead = direct[e] / c;
      for (let i = 0; i <= half; ++i) {
        const lo = i < lowBins ? lowShare(Math.max(df, i * df)) : 0, k = Math.sqrt(Math.max(0, 1 - lo * lo)); high.re[i] *= k; high.im[i] *= k;
        if (i < lowBins) { const pr = Math.cos(w[i] * lead), pi = Math.sin(w[i] * lead); high.re[i] += lo * (re[e][i] * pr - im[e][i] * pi); high.im[i] += lo * (re[e][i] * pi + im[e][i] * pr); }
      }
      high.re[0] = high.im[0] = 0;
      return inverse(high, order);
    });
  }
  room(which, s) {
    const spec = tuned(s.room[which], s), k = this.cached[which];
    if (k && k.spread === s.spread && sameRoom(k.spec, spec)) return k.ir;
    return (this.cached[which] = { spec, spread: s.spread, ir: this.build(spec, s.spread) }).ir;
  }
  minimumPhase(logMag) {
    const { n, order } = this, half = n / 2; let top = -1e9; for (const v of logMag) if (v > top) top = v;
    const X = { re: new Float64Array(half + 1), im: new Float64Array(half + 1) }; for (let i = 0; i <= half; i++) X.re[i] = Math.max(logMag[i], top - 13);
    const cep = inverse(X, order); for (let i = 1; i < half; i++) cep[i] *= 2; cep.fill(0, half + 1);
    const out = forward(cep, order); for (let i = 0; i <= half; i++) { const m = Math.exp(out.re[i]), a = out.im[i]; out.re[i] = m * Math.cos(a); out.im[i] = m * Math.sin(a); }
    return out;
  }
  // The impulse response of take number `take` (from 1).
  forTake(s, take) {
    const { sr, n, order } = this, id = JSON.stringify(s); if (id !== this.last) { this.made.clear(); this.last = id; }
    const share = roomTwoShare(s.route, take, s.routeTakes), key = s.creep === 0 && s.wander === 0 ? 'share' + Math.round(share * 10000) : take;
    if (this.made.has(key)) return this.made.get(key);
    const half = n / 2, df = sr / n, steps = 48, size = steps * 11, base = 11, noteAt = f => clamp(0, size - 1.01, Math.log2(Math.max(base, f) / base) * steps), ripple = new Float64Array(size);
    if (s.wander > 0) {
      const rng = new Rand(7919 + take * 104729); for (let i = 0; i < 4; i++) rng.next();
      for (let i = 0; i < size; i += 4) { const v = (rng.unit() * 2 - 1) * 9 * s.wander; for (let j = i; j < Math.min(i + 4, size); ++j) ripple[j] = v; }
      for (let p = 0; p < 2; ++p) for (let i = 1; i < size; ++i) ripple[i] = 0.5 * (ripple[i] + ripple[i - 1]);
    }
    const spk = speakers[s.speaker].tone, mic = microphones[s.mic].tone, mac = machines[s.machine].tone;
    const result = [0, 1].map(e => {
      const h = new Float64Array(n);
      for (let which = 0; which < 2; ++which) {
        const g = which === 0 ? 1 - share : share; if (g <= 0) continue;
        const r = this.room(which, s); let energy = 0; for (const ch of r) for (let i = 0; i < n; i++) energy += ch[i] * ch[i];
        const gg = g / Math.sqrt(Math.max(1e-12, energy * 0.5)), speed = (1 - 0.01 * s.creep) ** -(take - 1), x = r[e];
        if (s.creep === 0) for (let i = 0; i < n; ++i) h[i] += gg * x[i];
        else for (let i = 0; i < n; ++i) { const at = i * speed, j = Math.floor(at); if (j + 2 >= n) break; h[i] += gg * Math.sqrt(speed) * (x[j] + (at - j) * (x[j + 1] - x[j])); }
      }
      let H = forward(h, order); const power = new Float64Array(half + 2); for (let i = 0; i <= half; ++i) power[i + 1] = power[i] + H.re[i] ** 2 + H.im[i] ** 2;
      const tone = new Float64Array(size);
      for (let i = 0; i < size; ++i) {
        const f = base * 2 ** (i / steps), gear = gearDb(spk, f) + gearDb(mic, f) + gearDb(mac, f), lo = clamp(1, half, Math.floor(f * 0.64 / df)), hi = clamp(lo + 1, half + 1, Math.floor(f * 1.56 / df) + 1);
        const roomDb = 10 * Math.log10(Math.max(1e-12, (power[hi] - power[lo]) / (hi - lo)));
        let db = gear + clamp(-24, 18, -(gear + roomDb) * 0.92 * s.balance) + ripple[i];   // the engineer will only turn a knob so far
        if (f < 30) db -= 18 * Math.log2(30 / f); if (f > 15000) db -= 12 * Math.log2(f / 15000);
        tone[i] = db;
      }
      const logMag = new Float64Array(half + 1);
      for (let i = 0; i <= half; ++i) {
        const f = Math.max(1, i * df), at = noteAt(f), j = Math.floor(at); let db = tone[j] + (tone[j + 1] - tone[j]) * (at - j);
        if (s.key > 0) { const m = hzToMidi(f), off = f < 38 ? 1 : Math.abs(nearestChordNote(m, s.key, s.chord) - m); db -= 5 * (1 - Math.exp(-((off / 0.33) ** 2))); }
        logMag[i] = db * 0.1151293 + (s.keepTime ? 0.5 * Math.log(H.re[i] ** 2 + H.im[i] ** 2 + 1e-14) : 0);
      }
      const M = this.minimumPhase(logMag);
      if (s.keepTime) H = M; else for (let i = 0; i <= half; ++i) { const a = H.re[i], b = H.im[i]; H.re[i] = a * M.re[i] - b * M.im[i]; H.im[i] = a * M.im[i] + b * M.re[i]; }
      H.re[0] = H.im[0] = H.re[half] = H.im[half] = 0;
      return inverse(H, order);
    });
    let total = 0; for (const ch of result) for (let i = 0; i < n; i++) total += ch[i] * ch[i];
    let end = n, tail = 0; while (end > 64) { const v = result[0][end - 1] ** 2 + result[1][end - 1] ** 2; if (tail + v > total * 1e-7) break; tail += v; --end; }
    const fade = Math.min(Math.floor(end / 10), 4800), norm = 1 / Math.sqrt(Math.max(1e-20, total * 0.5));
    const out = result.map(ch => { const o = ch.slice(0, end); for (let i = 0; i < end; i++) o[i] *= norm * (i + fade > end ? (end - i) / fade : 1); return o; });
    if (this.made.size > 40) this.made.clear(); this.made.set(key, out); return out;
  }
}

// ---- the tape
const lowpassed = sr => 1 - Math.exp(-2 * PI * 160 / sr);
function loudness(a, sr) { let low = 0, sum = 0; const k = lowpassed(sr); for (let i = 0; i < a.length; i++) { low += (a[i] - low) * k; sum += (a[i] - low) ** 2; } return Math.sqrt(sum / a.length); }
export const referenceOf = (audio, sr) => audio.map(a => Math.max(0.004, loudness(a, sr)));

export function peaksOf(audio) {
  const L = audio[0].length, out = new Float32Array(600);
  for (let i = 0; i < 600; ++i) { let p = 0; for (let j = Math.floor(i * L / 600), e = Math.floor((i + 1) * L / 600); j < e; ++j) p = Math.max(p, Math.abs(audio[0][j]) + Math.abs(audio[1][j])); out[i] = p * 0.5; }
  return out;
}

// Plays one take into the room and records it. The passage is a loop, so what rings past its end lands on its beginning.
export class Tape {
  constructor(sr) { this.sr = sr; this.responses = new Responses(sr); }
  next(before, reference, s, number) {
    const { sr } = this, h = this.responses.forTake(s, number), m = machines[s.machine], L = before[0].length, order = orderFor(L + h[0].length);
    if (this.hFor !== h || this.hOrder !== order) { this.H = h.map(c => forward(c, order)); this.hFor = h; this.hOrder = order; }
    const rng = new Rand(number * 7919 + 13), random = () => rng.unit(), secs = L / sr, slow = Math.max(1, Math.round(secs * (0.45 + 0.5 * random()))), quick = Math.max(1, Math.round(secs * (5 + 3 * random())));
    const p1 = random() * 2 * PI, p2 = random() * 2 * PI, spectra = [], audio = [];
    for (let c = 0; c < 2; ++c) {
      const Y = forward(s.turnOver ? before[c].slice().reverse() : before[c], order), H = this.H[c];
      for (let i = 0; i < Y.re.length; ++i) { const a = Y.re[i], b = Y.im[i]; Y.re[i] = a * H.re[i] - b * H.im[i]; Y.im[i] = a * H.im[i] + b * H.re[i]; }
      spectra.push(Y); const y = inverse(Y, order); let a = new Float64Array(L);
      for (let i = 0, end = Math.min(y.length, L + h[c].length), at = 0; i < end; ++i) { a[at] += y[i]; if (++at === L) at = 0; }
      let loud = 0;
      const settle = cap => { const now = loudness(a, sr); let g = now > 1e-9 ? reference[c] / now : 0, peak = 0; for (let i = 0; i < L; i++) peak = Math.max(peak, Math.abs(a[i])); if (cap && peak * g > 0.97) g = 0.97 / peak; for (let i = 0; i < L; i++) a[i] *= g; loud = peak * g; };
      settle(false);
      if (s.wear > 0 && m.drive > 0) { const d = m.drive * s.wear * 0.55 / Math.max(0.02, loud); for (let i = 0; i < L; i++) a[i] = Math.tanh(a[i] * d) / d; }
      if (s.wear > 0 && m.wowMs + m.flutterMs > 0) {
        const x = a, w = m.wowMs * s.wear * 0.001 * sr, f = m.flutterMs * s.wear * 0.001 * sr, at = k => x[k < 0 ? k + L : k >= L ? k - L : k]; a = new Float64Array(L);
        for (let i = 0; i < L; ++i) {
          const ph = 2 * PI * i / L, d = w * Math.sin(slow * ph + p1) + f * Math.sin(quick * ph + p2), fl = Math.floor(d), q = d - fl, j = (((i + fl) % L) + L) % L, y0 = at(j - 1), y1 = at(j), y2 = at(j + 1), y3 = at(j + 2);
          a[i] = y1 + 0.5 * q * (y2 - y0 + q * (2 * y0 - 5 * y1 + 4 * y2 - y3 + q * (3 * (y1 - y2) + y3 - y0)));
        }
      }
      if (m.bits > 0) { const q = 1 << (m.bits - 1), top = Math.max(0.05, loud); for (let i = 0; i < L; i++) a[i] = Math.round(a[i] / top * q) / q * top; }
      if (s.wear > 0 && m.hissDb > -150) { const g = 10 ** (m.hissDb / 20) * s.wear * 1.6; let low = 0; for (let i = 0; i < L; i++) { low += (random() * 2 - 1 - low) * 0.35; a[i] += low * g; } }
      settle(true); audio.push(a);
    }
    return { number, audio, peaks: peaksOf(audio), notes: loudest(spectra, sr / (1 << order)) };
  }
}
function loudest([l, r], df) {
  const lo = Math.floor(45 / df) + 1, hi = Math.min(l.re.length, Math.floor(3500 / df)), notes = [];
  for (let k = 0; k < 3; ++k) {
    let best = 0, at = 0;
    for (let i = lo; i < hi; ++i) { const p = l.re[i] ** 2 + l.im[i] ** 2 + r.re[i] ** 2 + r.im[i] ** 2; if (p <= best) continue; const f = i * df; if (!notes.some(n => Math.abs(Math.log2(f / n)) < 0.09)) { best = p; at = f; } }
    notes.push(at);
  }
  return notes;
}

// Passes of the tape so far, to takes heard: [[take, power], ...]. end: 0 stay, 1 start again, 2 walk back
export function walk(passes, takes, first, pace, end, splice) {
  const out = [], put = (t, p) => { if (p <= 1e-5) return; const had = out.find(x => x[0] === t); if (had) had[1] += p; else out.push([t, p]); }, add = (at, p) => { const lo = Math.floor(at), f = at - lo; put(lo, p * (1 - f)); put(lo + 1, p * f); };
  if (pace <= 0 || takes <= first) { add(takes, 1); return out; }
  const q = Math.max(0, passes) / pace, step = Math.floor(q), top = Math.ceil(takes) - first;
  const at = i => { let k = i; if (end === 0) k = Math.min(i, top); else if (end === 1) k = i % (top + 1); else { k = i % (2 * top); if (k > top) k = 2 * top - k; } return Math.min(first + k, takes); };
  const x = splice <= 0 ? 0 : clamp(0, 1, (q - step - (1 - splice)) / splice), p = 0.5 - 0.5 * Math.cos(x * PI);
  add(at(step), 1 - p); add(at(step + 1), p); return out;
}
