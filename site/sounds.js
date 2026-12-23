// Things to play into the room, made from nothing. Each is four seconds, and loops.
const PI2 = 2 * Math.PI, stereo = a => { let p = 0; for (const x of a) p = Math.max(p, Math.abs(x)); const k = .75 / p, b = Float32Array.from(a, x => x * k); return [b, b.slice()]; };
function noise() { let s = 9; return () => (s = s * 48271 % 2147483647) / 1073741823 - 1; }
function blank(sr) { const a = new Float32Array(Math.round(sr * 4)); return { a, add: (t, secs, f) => { const n = a.length, at = Math.round(t * sr); for (let i = 0; i < secs * sr; i++) a[(at + i) % n] += f(i / sr); } }; }
const clapAt = (add, sr, t, level = 1) => { const r = noise(); let low = 0, band = 0; for (const [d, k, g] of [[0, 420, .8], [.009, 420, .8], [.019, 60, 1]]) add(t + d, .15, x => { low += (r() - low) * .7; band += (low - band) * .2; return (low - band) * g * level * Math.exp(-x * k); }); };
export const sounds = {
  drums(sr) {
    const { a, add } = blank(sr), r = noise(); let hold = 0;
    for (const t of [0, .75, 1.25, 2, 2.75, 3.125]) add(t, .35, x => .95 * Math.exp(-x * 11) * Math.sin(PI2 * (48 * x + 130 / 34 * (1 - Math.exp(-34 * x)))));
    for (const t of [.5, 1.5, 2.5, 3.5]) add(t, .25, x => Math.exp(-x * 20) * (.4 * Math.sin(PI2 * 190 * x) + .5 * r()));
    for (let i = 0; i < 16; i++) add(i / 4, .06, x => { const n = r(), h = n - hold; hold = n; return h * (i % 4 === 2 ? .2 : .11) * Math.exp(-x * (i % 8 === 7 ? 30 : 90)); });
    return stereo(a);
  },
  box(sr) {
    const { a, add } = blank(sr); [[0, 76], [.5, 83], [1, 79], [1.25, 81], [1.5, 88], [2, 74], [2.5, 81], [3, 78], [3.25, 79], [3.5, 86], [0, 52], [2, 50]].forEach(([t, m]) => { const f = 440 * 2 ** ((m - 69) / 12); add(t, 1.4, x => Math.min(1, x * 900) * .3 * (Math.exp(-x * 3.4) * Math.sin(PI2 * f * x) + .4 * Math.exp(-x * 9) * Math.sin(PI2 * f * 2.76 * x) + .18 * Math.exp(-x * 22) * Math.sin(PI2 * f * 5.4 * x))); }); return stereo(a);
  },
  robot(sr) {   // a throat, a mouth and nothing to say
    const { a, add } = blank(sr), r = noise(), V = { a: [730, 1090, 2440], i: [280, 2250, 2900], u: [310, 870, 2240], o: [500, 850, 2410], e: [530, 1840, 2480], m: [250, 1000, 2100] };
    const say = (t, secs, from, to, hz, slide) => { const st = [0, 1, 2].map(() => [0, 0]); let ph = 0, env = 0; add(t, secs, x => {
      const q = Math.min(1, x / secs * 1.4), f0 = hz + slide * x / secs + 3 * Math.sin(PI2 * 5 * x); ph += f0 / sr; ph -= Math.floor(ph); const src = (ph < .4 ? Math.sin(Math.PI * ph / .4) ** 2 : 0) - .2 + r() * .03; let out = 0;
      st.forEach((s, k) => { const f = V[from][k] + (V[to][k] - V[from][k]) * q, w = 90 + 40 * k, R = Math.exp(-Math.PI * w / sr), y = src * (1 - R) + 2 * R * Math.cos(PI2 * f / sr) * s[0] - R * R * s[1]; s[1] = s[0]; s[0] = y; out += y * [1, .7, .4][k]; }); env = Math.min(1, x / .025, (secs - x) / .06); return out * Math.max(0, env); }); };
    const hiss = (t, secs, g) => { let l = 0; add(t, secs, x => { const n = r(), h = n - l; l = n; return h * g * Math.sin(Math.PI * x / secs); }); };
    say(.05, .22, 'a', 'i', 128, 8); say(.32, .16, 'm', 'a', 132, -4); hiss(.52, .11, .012); say(.62, .24, 'i', 'i', 126, -6); say(.92, .16, 'm', 'i', 118, 0); say(1.12, .18, 'e', 'a', 122, 4); say(1.36, .42, 'u', 'u', 124, -26);
    hiss(1.98, .1, .014); say(2.08, .2, 'o', 'a', 138, 6); say(2.32, .18, 'm', 'e', 134, -4); say(2.54, .2, 'a', 'u', 128, -4); hiss(2.76, .08, .012); say(2.86, .22, 'e', 'i', 122, -4); say(3.1, .5, 'a', 'o', 118, -30); return stereo(a);
  },
  claps(sr) { const { a, add } = blank(sr); for (const t of [0, .5, 1]) clapAt(add, sr, t, 1 - t * .2); return stereo(a); } };
