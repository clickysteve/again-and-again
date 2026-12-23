// The house cut open at night, on a canvas: a port of Source/RoomScene.cpp.
import { tuned, wallHz, noteName, roomTwoShare } from './engine.js';
const PI = Math.PI, sin = Math.sin, clamp = (lo, hi, v) => v < lo ? lo : v > hi ? hi : v;

// ---- colours, with JUCE's idea of brighter and darker
const hex = h => [h >> 16 & 255, h >> 8 & 255, h & 255];
export const ink = hex(0x24172b), cream = hex(0xf8ebce), paper = hex(0xefd7a6), night = hex(0x3b2350), nightDeep = hex(0x2e1a40), tomato = hex(0xe0503a), mustard = hex(0xf0b53c), teal = hex(0x2f9490), tealDark = hex(0x1f6a6b), pink = hex(0xee9a92), brown = hex(0x7a4630), brownDark = hex(0x4c2a20), blue = hex(0x5d86b8), grey = hex(0xaaa3b0), white = [255, 255, 255];
export const css = (c, a = 1) => `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${a})`;
const darker = (c, a) => c.map(v => v / (1 + a)), brighter = (c, a) => c.map(v => 255 - (255 - v) / (1 + a));
export const between = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
const paints = [[0xf2b950, 0xd69a3a, 0xa85f3c, 0xe0a03f], [0xa9dcd3, 0x83bdb7, 0x5f9ea0, 0x8cc8c1], [0x9c5b3a, 0x7d452d, 0x6a3a28, 0x8b4f33], [0xc9bcae, 0xa99b90, 0x8a7d78, 0xb5a79b], [0xbfe4ea, 0x97c7d3, 0x3b9fc0, 0x9fd2dc], [0xb9a5c9, 0x9582ab, 0x7b6a90, 0xa591b8], [0xc98a5c, 0xa66d47, 0x8a583a, 0xb87b50], [0x486a94, 0xb5443a, 0x6d3036, 0x3a5577], [0xa8ae98, 0x88907c, 0x6c7364, 0x989f89], [0xeef6f7, 0xcfe0e4, 0xb7cfd6, 0xdbe9ec]]
  .map(p => { const [wall, side, floor, trim] = p.map(hex); return { wall, side, floor, trim }; });

// ---- paths made of short straight lines, so that anything can be bent
class Path {
  subs = [];
  m(x, y) { this.subs.push(this.s = [x, y]); return this; }
  l(x, y) { this.s.push(x, y); return this; }
  z() { this.s.shut = true; return this; }
  q(a, b, x, y) { const [u, v] = this.s.slice(-2); for (let i = 1; i <= 10; i++) { const t = i / 10, o = 1 - t; this.l(o * o * u + 2 * o * t * a + t * t * x, o * o * v + 2 * o * t * b + t * t * y); } return this; }
  c(a, b, c, d, x, y) { const [u, v] = this.s.slice(-2); for (let i = 1; i <= 14; i++) { const t = i / 14, o = 1 - t; this.l(o ** 3 * u + 3 * o * o * t * a + 3 * o * t * t * c + t ** 3 * x, o ** 3 * v + 3 * o * o * t * b + 3 * o * t * t * d + t ** 3 * y); } return this; }
  arc(x, y, rx, ry, a, b, go = true) { const n = Math.max(6, Math.ceil(Math.abs(b - a) * 5)); for (let i = 0; i <= n; i++) { const t = a + (b - a) * i / n; this[go && i === 0 ? 'm' : 'l'](x + rx * sin(t), y - ry * Math.cos(t)); } return this; }   // clockwise from the top, like JUCE
  oval(x, y, w, h) { return this.arc(x + w / 2, y + h / 2, w / 2, h / 2, 0, 2 * PI).z(); }
  box(x, y, w, h, r = 0) { r = Math.min(r, w / 2, h / 2); if (r <= 0) return this.m(x, y).l(x + w, y).l(x + w, y + h).l(x, y + h).z(); return this.arc(x + w - r, y + r, r, r, 0, PI / 2).arc(x + w - r, y + h - r, r, r, PI / 2, PI, false).arc(x + r, y + h - r, r, r, PI, 1.5 * PI, false).arc(x + r, y + r, r, r, 1.5 * PI, 2 * PI, false).z(); }
  map(f) { const p = new Path(); for (const s of this.subs) { const t = []; for (let i = 0; i < s.length; i += 2) t.push(...f(s[i], s[i + 1])); t.shut = s.shut; p.subs.push(t); } return p; }
  fine(step) { const p = new Path(); for (const s of this.subs) { const t = [s[0], s[1]]; const go = (x, y, X, Y) => { const n = Math.max(1, Math.floor(Math.hypot(X - x, Y - y) / step)); for (let i = 1; i <= n; i++) t.push(x + (X - x) * i / n, y + (Y - y) * i / n); }; for (let i = 2; i < s.length; i += 2) go(s[i - 2], s[i - 1], s[i], s[i + 1]); if (s.shut) go(...s.slice(-2), s[0], s[1]); t.shut = s.shut; p.subs.push(t); } return p; }
}
const path = () => new Path();

export class Scene {
  // view: which part of the picture this canvas shows, in the plugin's own units
  constructor(canvas, view) { this.canvas = canvas; this.g = canvas.getContext('2d'); this.view = view; this.time = 0; this.reels = 0; Object.assign(this, { in: 0, out: 0, heard: 0, dissolve: 0, moved: 0, blink: 0, startled: 0, nextBlink: 2, notes: [0, 0, 0], selected: 0, hot: {}, held: {}, state: 'empty', position: 0, rolling: false, peaks: null }); }
  live(id) { return this.values[id]; }

  tick(dt, now) {   // now: what is being heard, measured by the player
    this.time += dt; this.reels += dt * now.speed * 2.4; this.in += (now.in - this.in) * .45; this.out += (now.out - this.out) * .45; this.heard += (now.heard - this.heard) * .25;
    Object.assign(this, { state: now.state, position: now.position, peaks: now.peaks, rolling: now.speed > 0 }); const any = now.state === 'playing';
    this.dissolve += ((any ? 1 - Math.exp(-this.heard / 7) : 0) - this.dissolve) * .12;
    if (this.time > this.nextBlink) { this.blink = 1; this.nextBlink = this.time + 1.7 + (this.time * 7.31) % 3.2; } this.blink = Math.max(0, this.blink - dt * 7); this.startled = Math.max(0, this.startled - dt * .8);
    this.moved += ((any ? roomTwoShare(this.live('route'), Math.max(1, Math.round(this.heard)), this.live('takes')) : 0) - this.moved) * .14; this.notes = any ? now.notes : [0, 0, 0];
  }
  spec(r) { const v = this.values; return tuned({ w: v['width' + r], d: v['depth' + r], h: v['height' + r] }, v); }

  // ---- where things are
  shape(room) {
    const r = this.spec(room + 1), creep = (1 - .01 * this.live('creep')) ** Math.max(0, this.heard - 1), scale = (m, lo, hi) => clamp(lo * .8, hi, lo + (hi - lo) * Math.max(0, Math.log(Math.max(.4, m) / .4) / Math.log(150)) ** .8);
    const w = scale(r.w * creep, 170, 478), h = scale(r.h * creep, 124, 262), cx = room === 0 ? 268 : 852, front = { x: cx - w / 2, y: 372 - h, w, h, r: cx + w / 2, b: 372 }, deep = clamp(.34, .86, .86 - .52 * Math.log(Math.max(.4, r.d * creep) / .4) / Math.log(150)), vy = front.y + h * .42;
    const back = { x: cx - w * deep / 2, y: vy - h * .42 * deep, w: w * deep, h: h * deep }; back.r = back.x + back.w; back.b = back.y + back.h;
    const size = y => 1 / (1 + y * (1 / deep - 1));
    return { front, back, vx: cx, vy, size, things: clamp(.72, 1.15, h / Math.max(.5, r.h * creep) / 72), floor: (x, y) => { const s = size(y); return [cx + (x - .5) * w * s, vy + (372 - vy) * s]; } };
  }
  gearAt(room, what) { return this.shape(room).floor(this.live(what + 'X' + (room + 1)) * .01, this.live(what + 'Y' + (room + 1)) * .01); }
  personAt() { const a = this.shape(0).floor(.86, .12), b = this.shape(1).floor(.14, .12), t = this.moved ** 2 * (3 - 2 * this.moved); return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]; }
  at(x, y, slack = 0) {
    if (y > 378) return { part: 'tape' };
    const p = this.personAt(); if (Math.hypot(x - p[0], y - p[1] + 34) < 32) return { part: 'person' };
    if (Math.hypot(x - 560, y - 338) < 34) return { part: 'door' };
    const near = 9 + slack;
    for (const room of [0, 1]) {
      const s = this.shape(room), { front: f, back: b } = s;
      for (const what of ['mic', 'spk']) { const z = s.things * s.size(this.live(what + 'Y' + (room + 1)) * .01), [gx, gy] = this.gearAt(room, what); if (Math.abs(x - gx) < 27 * z + 4 + slack && Math.abs(y - gy + 28 * z) < 32 * z + 5 + slack) return { part: what, room }; }
      if (x < f.x - near || x > f.r + near || y < f.y - near || y > f.b + near) continue;
      if (Math.abs(x - f.x) < near || Math.abs(x - f.r) < near) return { part: 'side', room };
      if (Math.abs(y - f.y) < near) return { part: 'ceiling', room };
      if (Math.abs(y - b.b) < 7 + slack && x > b.x && x < b.r) return { part: 'back', room };
      return { part: 'room', room };
    }
    return {};
  }

  // ---- drawing
  trace(p) { const g = this.g; g.beginPath(); for (const s of p.subs) { g.moveTo(s[0], s[1]); for (let i = 2; i < s.length; i += 2) g.lineTo(s[i], s[i + 1]); if (s.shut) g.closePath(); } }
  fill(p, c, a = 1) { this.trace(p); this.g.fillStyle = css(c, a); this.g.fill(); }
  stroke(p, c, w, a = 1) { this.trace(p); this.g.strokeStyle = css(c, a); this.g.lineWidth = w; this.g.stroke(); }
  blob(p, c, w = 2.2) { this.fill(p, c); this.g.strokeStyle = css(ink); this.g.lineWidth = w; this.g.stroke(); }
  box(x, y, w, h, c, r = 3, line = 2.2) { this.blob(path().box(x, y, w, h, r), c, line); }
  mid(x, y, w, h, c, r = 3, line = 2.2) { this.box(x - w / 2, y - h / 2, w, h, c, r, line); }
  rect(x, y, w, h, c, a = 1) { this.g.fillStyle = css(c, a); this.g.fillRect(x, y, w, h); }
  dot(x, y, r, c, a = 1) { const g = this.g; g.beginPath(); g.arc(x, y, Math.max(0, r), 0, 2 * PI); g.fillStyle = css(c, a); g.fill(); }
  disc(x, y, r, c, w = 2.2) { this.dot(x, y, r, c); this.g.strokeStyle = css(ink); this.g.lineWidth = w; this.g.stroke(); }
  shade(x, y, w, h) { const g = this.g; g.beginPath(); g.ellipse(x, y, w / 2, h / 2, 0, 0, 2 * PI); g.fillStyle = css(ink, .3); g.fill(); }
  line(c, w, ...pts) { const g = this.g; g.beginPath(); pts.forEach((p, i) => g[i ? 'lineTo' : 'moveTo'](p[0], p[1])); g.strokeStyle = css(c); g.lineWidth = w; g.stroke(); }
  text(t, x, y, size, c, align = 'center', bold = true) { const g = this.g; g.font = `${bold ? 700 : 400} ${size}px Jost, Futura, sans-serif`; g.textAlign = align; g.textBaseline = 'middle'; g.fillStyle = css(c); g.fillText(t, x, y + size * .04); }

  begin() {
    const c = this.canvas, dpr = Math.min(3, window.devicePixelRatio || 1), box = c.clientWidth || c.width; const W = Math.round(box * dpr), H = Math.round(W * this.view.h / this.view.w); if (c.width !== W || c.height !== H) { c.width = W; c.height = H; }
    const k = W / this.view.w; this.g.setTransform(k, 0, 0, k, -this.view.x * k, -this.view.y * k); this.g.lineJoin = this.g.lineCap = 'round';
  }
  paint() {
    this.begin(); const v = this.view, g = this.g; this.rect(v.x, v.y, v.w, v.h, night);
    for (let i = 0; i < 46; i++) this.dot((i * 197.3) % 1120, 100 + (i * 71.7) % 270, 1 + (i % 3) * .5, cream, .25 + .2 * sin(this.time * 1.3 + i));
    this.disc(560, 178, 34, brighter(mustard, .55), 2.6); for (const [x, y, w, h] of [[548, 160, 13, 11], [568, 180, 17, 15], [545, 188, 8, 7]]) this.fill(path().oval(x, y, w, h), mustard, .55);
    this.rect(v.x, 372, v.w, 400, nightDeep);
    const route = this.live('route'); this.room(0, true); this.room(1, route !== 0);
    const open = route === 0 ? 0 : route === 4 ? 1 : .55, over = this.hot.part === 'door'; this.box(533, 295, 54, 77, over ? mustard : brown, 2); this.rect(538, 300, 44, 72, open > 0 ? brighter(mustard, .4) : ink);
    const w = 44 * (1 - .72 * open), slant = 9 * open; this.blob(path().m(538, 300).l(538 + w, 300 + slant).l(538 + w, 372 - slant * .3).l(538, 372).z(), tomato); this.dot(538 + w - 7, 340, 3, mustard);
    const [px, py] = this.personAt(); this.person(px, py, clamp(.72, 1.1, this.shape(this.moved > .5 ? 1 : 0).things));
    if (this.tape !== false) this.drawTape();
  }
  quad(a, b, c, d, col) { this.blob(path().m(...a).l(...b).l(...c).l(...d).z(), col, 2); }

  room(room, lit, bare = false) {
    const g = this.g, n = room + 1, s = this.shape(room), place = this.live('place' + n), c = paints[place], { front: f, back: b } = s, here = room === 0 ? 1 - this.moved : this.moved;
    if (!bare) this.fill(path().box(f.x - 12, f.y - 12, f.w + 24, f.h + 24, 14), c.wall, lit ? .16 + .25 * Math.min(1, this.out) * here : .05);
    this.quad([f.x, f.y], [f.r, f.y], [b.r, b.y], [b.x, b.y], darker(c.side, .2)); this.quad([f.x, f.y], [b.x, b.y], [b.x, b.b], [f.x, f.b], c.side); this.quad([f.r, f.y], [b.r, b.y], [b.r, b.b], [f.r, f.b], c.side); this.quad([f.x, f.b], [b.x, b.b], [b.r, b.b], [f.r, f.b], c.floor);
    this.rect(b.x, b.y, b.w, b.h, c.wall); g.save(); g.beginPath(); g.rect(f.x, f.y, f.w, f.h); g.clip(); this.decor(s, place, c); g.restore(); this.stroke(path().box(b.x, b.y, b.w, b.h), ink, 2);
    if (lit && this.notes[0] > 0) {   // the notes the room is keeping, drawn between its walls
      const wall = wallHz(this.spec(n).w);
      [tomato, tealDark, night].forEach((col, i) => { const humps = clamp(1, 13, Math.round(this.notes[i] / wall)), a = b.h * .17 * Math.min(1, this.out * 1.8) * this.dissolve * here * sin(this.time * (5 + i * 1.7)), y = b.y + b.h * (.3 + .2 * i), w = path(); for (let k = 0; k <= 80; k++) w[k ? 'l' : 'm'](b.x + k / 80 * b.w, y + a * Math.cos(k / 80 * humps * PI)); this.stroke(w, col, 3, Math.min(.9, this.dissolve * here * 1.3)); });
    }
    const soft = this.live('sofas' + n) * .01, fx = [.5, .16, .84, .34], fy = [.9, .82, .82, .68];
    for (let i = 0; i < 4 && soft >= .12 + .24 * i; i++) { const [x, y] = s.floor(fx[i], fy[i]), z = s.things * s.size(fy[i]) * 1.25, col = i % 2 ? pink : teal; this.box(x - 26 * z, y - 32 * z, 52 * z, 24 * z, col, 5 * z); this.box(x - 32 * z, y - 20 * z, 12 * z, 19 * z, brighter(col, .15), 4 * z); this.box(x + 20 * z, y - 20 * z, 12 * z, 19 * z, brighter(col, .15), 4 * z); this.box(x - 21 * z, y - 14 * z, 42 * z, 11 * z, darker(col, .12), 3 * z); }
    if (room === 0) this.cat(...s.floor(.5, .12), s.things);
    const sy = this.live('spkY' + n) * .01, my = this.live('micY' + n) * .01, is = p => (this.held.part || this.hot.part) === p && (this.held.part ? this.held : this.hot).room === room;
    const speaker = () => this.speaker(...this.gearAt(room, 'spk'), s.things * s.size(sy), this.live('speaker'), is('spk')), mic = () => this.mic(...this.gearAt(room, 'mic'), s.things * s.size(my), this.live('mic'), is('mic')); if (sy > my) { speaker(); mic(); } else { mic(); speaker(); }
    if (!lit) { this.rect(f.x - 1, f.y - 1, f.w + 2, f.h + 2, nightDeep, .66); const x = s.vx, y = f.y + f.h * .36; this.line(cream, 2, [x - 43, y - 17], [x, y - 33], [x + 43, y - 17]); this.mid(x, y, 126, 34, cream); this.text('ROOM TO LET', x, y, 17, darker(tomato, .2)); }
    if (bare) { this.stroke(path().box(f.x, f.y, f.w, f.h, 3), ink, 3); return; }
    this.stroke(path().box(f.x - 2, f.y - 2, f.w + 4, f.h + 4, 3), room === this.selected ? cream : ink, room === this.selected ? 3.5 : 3);
    const glow = (p, ...q) => { if (is(p)) this.line(mustard, 6, ...q); }; glow('side', [f.x, f.y], [f.x, f.b]); glow('side', [f.r, f.y], [f.r, f.b]); glow('ceiling', [f.x, f.y], [f.r, f.y]); glow('back', [b.x, b.b], [b.r, b.b]);
    const r = this.spec(n), metres = m => m.toFixed(m < 10 ? 2 : 1) + ' m', sing = m => wallHz(m) < 16 ? '' : noteName(wallHz(m)); this.text(metres(r.w) + '  ' + sing(r.w), s.vx, f.y - 11, 14, cream);
    const hx = room === 0 ? f.x - 12 : f.r + 12, wide = room === 0 ? hx - 60 < this.view.x : hx + 60 > this.view.x + this.view.w; if (wide) this.text(metres(r.h) + ' ' + sing(r.h), room === 0 ? f.x + 8 : f.r - 8, f.y + 16, 14, cream, room === 0 ? 'left' : 'right'); else { this.text(metres(r.h), hx, f.y + f.h * .45 - 10, 14, cream, room === 0 ? 'right' : 'left'); this.text(sing(r.h), hx, f.y + f.h * .45 + 10, 14, cream, room === 0 ? 'right' : 'left'); }
  }

  decor({ front: f, back: b, floor }, place, c) {
    const u = b.h / 100, X = x => b.x + x * b.w, Y = y => b.y + y * b.h, t = this.time, out = this.out;
    const tiles = (a, d, col, al = 1) => { for (let i = 1; i < a; i++) this.rect(X(i / a), b.y, 1.3, b.h, col, al); for (let i = 1; i < d; i++) this.rect(b.x, Y(i / d), b.w, 1.3, col, al); }, boards = (n, col) => { for (let i = 1; i < n; i++) this.line(col, 1.4, floor(i / n, 0), floor(i / n, 1)); };
    switch (place) {
      case 0: {
        for (let i = 0; i < 12; i += 2) this.rect(X(i / 12), b.y, b.w / 12, b.h, c.trim); boards(9, darker(c.floor, .25)); const [x, y] = floor(.5, .45); this.blob(path().oval(x - f.w * .27, y - 13, f.w * .54, 26), tomato); this.stroke(path().oval(x - f.w * .27 + 12, y - 8, f.w * .54 - 24, 16), mustard, 2);
        this.mid(X(.24), Y(.32), 34 * u, 26 * u, cream); this.rect(X(.24) - 13 * u, Y(.37) - 4.5 * u, 26 * u, 9 * u, teal); this.dot(X(.24), Y(.29), 4 * u, tomato); this.mid(X(.76), Y(.34), 30 * u, 34 * u, nightDeep); this.dot(X(.79), Y(.28), 5 * u, cream); this.line(cream, 2, [X(.76), Y(.34) - 17 * u], [X(.76), Y(.34) + 17 * u]); break; }
      case 1: {
        tiles(12, 7, hex(0xcff0ea)); this.mid(X(.25), Y(.33), 26 * u, 30 * u, hex(0xe6f7f7), 12 * u); this.line(white, 3, [X(.25) - 6 * u, Y(.33) + 5 * u], [X(.25) + 4 * u, Y(.33) - 7 * u]); const x = X(.68), y = Y(.84); this.disc(x + 3 * u, y - 16 * u, 5.5 * u, mustard, 1.8); this.disc(x + 8 * u, y - 23 * u, 3.6 * u, mustard, 1.8);
        this.blob(path().m(x - 34 * u, y - 12 * u).l(x + 34 * u, y - 12 * u).q(x + 33 * u, y + 14 * u, x + 20 * u, y + 14 * u).l(x - 20 * u, y + 14 * u).q(x - 33 * u, y + 14 * u, x - 34 * u, y - 12 * u), cream); break; }
      case 2: this.line(grey, 4, [X(0), Y(.12)], [X(1), Y(.12)]); [teal, tomato, blue, pink, mustard, tealDark, cream].forEach((col, i) => { const x = X(.08 + .14 * i), y = Y(.12), sway = sin(t * 1.4 + i) * out * 5, w = b.w * .062, h = b.h * (.5 + .08 * (i % 3)); this.blob(path().m(x, y + 4 * u).l(x + w, y + 14 * u).l(x + w * 1.1 + sway, y + h).l(x - w * 1.1 + sway, y + h).l(x - w, y + 14 * u).z(), col, 1.8); }); break;
      case 3: { const p = path(); let last = 0; for (let fl = 0; fl < 3; fl++) for (let i = 0; i <= 7; i++) { const a = .12 + .76 * i / 7, x = X(fl % 2 ? 1 - a : a), h = b.h * .32, y = b.b - h * fl - h * i / 7; if (!fl && !i) p.m(x, y); else p.l(x, last).l(x, y); last = y; } this.stroke(p, tealDark, 6 * Math.max(.5, u)); break; }
      case 4: tiles(18, 8, white, .7); for (let i = 1; i < 4; i++) this.line(i === 2 ? tomato : cream, 3, floor(i / 4, 0), floor(i / 4, 1)); for (let i = 0; i < 6; i++) { const w = path(); for (let k = 0; k <= 30; k++) { const [x, y] = floor(.06 + .88 * k / 30, .1 + .15 * i); w[k ? 'l' : 'm'](x, y + (1 + 4 * out) * sin(k * 1.1 + t * 2 + i)); } this.stroke(w, white, 2, .45); } this.mid(X(.5), Y(.24), 56 * u, 17 * u, cream); this.text('NO DIVING', X(.5), Y(.24), Math.max(8, 9.5 * u), ink); break;
      case 5: [teal, tomato, mustard, blue, pink].forEach((col, i) => { const x = X(.14 + .18 * i), y = Y(i === 2 ? .46 : .52), w = b.w * .055, h = b.h * (i === 2 ? .36 : .27); this.blob(path().m(x - w, y + h).l(x - w, y - h * .4).q(x - w, y - h * .9, x, y - h * 1.15).q(x + w, y - h * .9, x + w, y - h * .4).l(x + w, y + h).z(), col, 2); this.line(ink, 1.5, [x, y - h * 1.1], [x, y + h]); this.line(ink, 1.5, [x - w, y], [x + w, y]); }); boards(7, darker(c.floor, .25)); break;
      case 6: tiles(5, 3, darker(c.wall, .4)); for (let i = 0; i <= 15; i++) for (let j = 0; j <= 3; j++) this.dot(X(i / 15), Y(.04 + .305 * j), 1.5, darker(c.wall, .5)); for (const d of [-6, 6]) this.line(ink, 2.4, [X(.82) + d * u, Y(0)], [X(.82) + d * u, Y(1)]); for (let i = 1; i < 10; i++) this.line(ink, 2, [X(.82) - 6 * u, Y(.1 * i)], [X(.82) + 6 * u, Y(.1 * i)]); break;
      case 7: {
        this.mid(X(.5), Y(.32), b.w * .86, b.h * .42, nightDeep, 10 * u); this.fill(path().m(X(.47), Y(.3)).l(X(.53), Y(.3)).l(X(.72), Y(.52)).l(X(.28), Y(.52)).z(), grey); for (let i = 0; i < 3; i++) { const q = (i / 3 + t * .5) % 1, w = 2 + 3 * q, h = 3 + 6 * q; this.rect(X(.5) - w / 2, Y(.31 + .2 * q * q) - h / 2, w, h, cream); }
        this.rect(b.x, Y(.56), b.w, b.h * .44, brownDark); this.stroke(path().oval(X(.27) - 15 * u, Y(.74) - 15 * u, 30 * u, 30 * u), ink, 5 * u); this.dot(X(.27), Y(.74), 5 * u, ink); this.mid(X(.5), Y(.13), 26 * u, 8 * u, grey); const x = X(.5) + sin(t * 2) * 5 * u; this.line(cream, 1.4, [X(.5), Y(.17)], [x, Y(.3)]); this.mid(x, Y(.3), 8 * u, 8 * u, tomato, 1, 1.4); break; }
      case 8: tiles(6, 4, darker(c.wall, .2)); this.text('LEVEL 4', X(.3), Y(.24) + 15 * u, Math.max(10, 21 * u), darker(tomato, .1)); this.line(grey, 7 * u, [X(0), Y(.13)], [X(.72), Y(.13)], [X(.72), Y(1)]); this.line(ink, 2, [X(.5), Y(0)], [X(.5), Y(.2)]); this.disc(X(.5), Y(.25), 6 * u, brighter(mustard, .4), 1.8); break;
      default: {
        for (const y of [.42, .78]) this.line(grey, 3, [X(0), Y(y)], [X(1), Y(y)]); this.box(X(.1), Y(.42) - 28 * u, 14 * u, 28 * u, white, 2); this.rect(X(.1) + 2, Y(.42) - 15 * u, 14 * u - 4, 7 * u, blue); const x = X(.5), y = Y(.42); this.blob(path().m(x, y).l(x + 34 * u, y).l(x + 34 * u, y - 15 * u).z(), mustard, 1.8); for (const [a, d] of [[24, -4], [30, -9], [16, -3]]) this.dot(x + a * u, y + d * u, 1.8 * u, darker(mustard, .4));
        for (let i = 0; i < 4; i++) this.blob(path().oval(X(.2) + i * 9 * u - 4 * u, Y(.78) - 11 * u, 8 * u, 11 * u), i === 2 ? hex(0xd9a67a) : cream, 1.6); this.disc(X(.8), Y(.78) - 8 * u, 8 * u, tomato, 1.8); this.rect(f.x, f.y, f.w, 4, white, .5); }
    }
  }

  speaker(px, py, z, type, over = false) {
    const push = 1 + .16 * Math.min(1, this.out * 1.6) * (.6 + .4 * sin(this.time * 31)), at = (x, y) => [px + x * z, py + y * z], B = (x, y, w, h, c, r, e) => this.box(px + x * z, py + y * z, w * z, h * z, c, r, e), edge = over ? 3.4 : 2.2, hue = c => over ? mustard : c; this.shade(px, py, 56 * z, 12 * z);
    const D = (x, y, r, c, w) => this.disc(...at(x, y), r * z, c, w), cone = (x, y, r) => { D(x, y, r, ink, 1); D(x, y, r * .82 * push, grey, 1.5); this.dot(...at(x, y), r * z * .32 * push, ink); };
    switch (type) {
      case 0: B(-18, -58, 36, 57, hue(brown), 3, edge); cone(0, -19, 13.5); cone(0, -45, 7); break;
      case 1: B(-26, -48, 52, 47, hue(brighter(ink, .3)), 4, edge); B(-22, -36, 44, 32, paper, 2, 1.6); cone(0, -20, 13); for (let i = 0; i < 4; i++) this.dot(...at(-15 + 10 * i, -42), 2.2 * z, mustard); break;
      case 2: B(-27, -36, 54, 35, hue(teal), 9 * z, edge); cone(-11, -18, 11); B(5, -28, 17, 9, cream, 2, 1.4); D(13, -9, 4.5, tomato, 1.4); this.line(grey, 2, at(18, -36), at(27, -60)); break;
      case 3: { const h = path().m(...at(-22, -30)).q(...at(0, -52), ...at(22, -30)); this.stroke(h, ink, 15 * z); this.stroke(h, hue(tomato), 11 * z); D(-22, -25, 9, hue(tomato), edge); D(22, -25, 9 * push, hue(tomato), edge); B(-18, -17, 36, 16, cream, 3); break; }
      case 4: B(-29, -54, 58, 53, hue(brighter(ink, .25)), 3, edge); cone(0, -28, 22); break;
      case 5: this.line(ink, 5 * z, at(-8, -30), at(-8, -2)); this.blob(path().m(...at(-20, -38)).l(...at(18, -56 * push)).l(...at(18, -10)).l(...at(-20, -28)).z(), hue(cream), edge); B(14, -57, 7, 48, tomato, 3); break;
      case 6: B(-16, -44, 32, 43, hue(pink), 12 * z, edge); cone(0, -17, 9.5); for (let i = 0; i < 5; i++) this.dot(...at(-10 + 5 * i, -35), 1.9 * z, i / 5 < this.out ? tomato : cream); this.line(grey, 3, at(10, -44), at(14, -58)); break;
      default: this.line(grey, 5 * z, at(0, -2), at(0, -30)); B(-20, -50 * push, 40, 22, hue(grey), 4, edge); for (const x of [-14, 14]) this.dot(...at(x, -39), 2.5 * z, ink); B(-15, -5, 30, 5, ink, 2);
    }
  }
  mic(px, py, z, type, over = false) {
    const at = (x, y) => [px + x * z, py + y * z], B = (x, y, w, h, c, r, e) => this.box(px + x * z, py + y * z, w * z, h * z, c, r, e), F = (x, y, w, h, c) => this.rect(px + x * z, py + y * z, w * z, h * z, c), D = (x, y, r, c, w) => this.disc(...at(x, y), r * z, c, w), edge = over ? 3.4 : 2.2, hue = c => over ? mustard : c; this.shade(px, py, 40 * z, 9 * z);
    if (type !== 4 && type !== 6) { this.line(ink, 4.5 * z, at(0, -2), at(0, -42)); this.line(ink, 4 * z, at(-13, 0), at(0, -9), at(13, 0)); }
    switch (type) {
      case 0: B(-8, -68, 16, 28, hue(grey), 7 * z, edge); for (let i = 0; i < 3; i++) F(-6, -63 + 4.5 * i, 12, 1.6, ink); break;
      case 1: B(-5, -52, 10, 16, ink, 3); D(0, -57, 9, hue(grey), edge); B(-9, -50, 18, 9, tomato, 2, 1.5); break;
      case 2: B(-11, -70, 22, 31, hue(cream), 6 * z, edge); for (let i = 0; i < 4; i++) F(-6.5 + 4 * i, -65, 1.6, 21, ink); break;
      case 3: D(0, -55, 13, hue(brown), edge); for (let i = 0; i < 6; i++) this.dot(...at(6.5 * sin(i * PI / 3), -55 - 6.5 * Math.cos(i * PI / 3)), 1.8 * z, ink); break;
      case 4: B(-13, -34, 26, 33, hue(blue), 4, edge); B(-7, -46, 14, 26, ink, 3, 1.5); F(-5, -43, 10, 13, cream); this.line(cream, 1.6, at(-13, -23), at(13, -23)); break;
      case 5: B(-5, -54, 10, 18, cream, 3); D(0, -60, 10, hue(pink), edge); this.dot(...at(0, -46), 2.6 * z, tomato); break;
      default: this.stroke(path().m(...at(0, -30)).c(...at(22, -26), ...at(-22, -10), ...at(6, 0)), ink, 3); D(0, -38, 12, hue(darker(mustard, .15)), edge); D(0, -38, 7, cream, 1.5); for (const s of [-1, 1]) B(s * 13 - 4, -43, 8, 10, paper, 1, 1.4);
    }
  }

  // Whoever it is, they come apart a little more with every take.
  person(px, py, z) {
    const wob = 3.6 * this.dissolve ** 2 * z, t = this.time, nod = sin(t * 1.7) * 1.2 + this.out * 2, talk = this.state === 'recording' && this.in > .03, clapping = this.startled > .75, shirt = this.hot.part === 'person' ? mustard : tomato;
    const T = q => { q = q.map((x, y) => [px + x * z, py + y * z]); return wob < .05 ? q : q.fine(2.5).map((x, y) => [x + wob * sin(y * .16 + t * 3.1) + wob * .3 * sin(y * .37 - t * 4.3), y]); };
    const put = (q, c, w = 2.2) => this.blob(T(q), c, w), stroke = (q, c, w) => { q = T(q); this.stroke(q, ink, (w + 4) * z); this.stroke(q, c, w * z); }; this.shade(px, py, 60 * z, 11 * z);
    put(path().box(-20, -50, 34, 34, 5), brown); stroke(path().m(-16, -14).l(-16, 0).m(10, -14).l(10, 0), brown, 3); stroke(path().m(0, -18).l(20, -17).l(21, -2), blue, 9); put(path().box(15, -5, 17, 7, 3), ink); put(path().box(-13, -47, 26, 33, 10), shirt);
    stroke(clapping ? path().m(0, -38).l(22, -44).m(0, -34).l(22, -40) : path().m(-1, -38).q(4, -22, 16, -24), shirt, 6);
    if (clapping) for (let i = 0; i < 5; i++) { const a = -.3 + .45 * i, x = px + 26 * z, y = py - 44 * z; this.line(mustard, 2.5, [x + 9 * z * sin(a), y - 9 * z * Math.cos(a)], [x + 17 * z * sin(a), y - 17 * z * Math.cos(a)]); }
    const y = -62 - nod; put(path().oval(-14, y - 14, 28, 29), hex(0xc98d66)); put(path().m(-14.5, y - 1).q(-15, y - 19, 1, y - 18).q(15, y - 18, 14.5, y - 3).q(6, y - 9, -14.5, y - 1).z(), ink);
    stroke(path().arc(0, y - 1, 16.5, 17.5, -PI / 2, PI / 2), cream, 2); put(path().box(-20, y - 7, 9, 15, 4), teal); put(path().box(11, y - 7, 9, 15, 4), teal);
    for (const x of [-5, 6]) this.stroke(T(this.blink > .4 ? path().m(x - 2, y).l(x + 2, y) : path().oval(x - .8, y - 1.5, 1.6, 3)), ink, 2.2 * z);
    if (talk) put(path().oval(-2.5, y + 5, 6, 2 + 8 * Math.min(1, this.in * 1.6)), ink, 1); else this.stroke(T(path().m(-3, y + 7).q(.5, y + 9.5, 4, y + 7)), ink, 2 * z);
  }
  cat(px, py, z) {
    const k = z * .92, up = this.startled > 0 ? sin(this.startled * PI) * 16 : 0, breath = sin(this.time * 1.6) * .9, T = q => q.map((x, y) => [px + x * k, py + (y - up) * k]), put = q => this.blob(T(q), cream, 2);
    const tail = T(path().m(-19, -5).c(-34, -3, -30, up > 0 ? -34 : -14, -22, up > 0 ? -30 : -11)); this.stroke(tail, ink, 8 * z); this.stroke(tail, cream, 4.5 * z);
    put(path().oval(-21, -15 - breath, 38, 16 + breath)); put(path().m(6, -14).l(7, -24).l(13, -19).l(18, -19).l(24, -24).l(25, -12).q(24, -3, 15.5, -3).q(6, -3, 6, -14).z()); this.fill(T(path().oval(-10, -15 - breath, 12, 7)), mustard);
    this.stroke(T(this.startled > .1 || this.out > .75 ? path().oval(10.5, -14, 3.4, 4).oval(17.5, -14, 3.4, 4) : path().m(10, -11.5).q(12, -10, 14, -11.5).m(17, -11.5).q(19, -10, 21, -11.5)), ink, 1.8 * z);
  }

  // The sentence. Every take pulls its letters a little further into the shape of what the tape really has on it.
  drawTape() {
    const g = this.g, v = this.view, y = 414, L = v.x + 60, R = v.x + v.w - 60, words = this.words, W = R - L - Math.max(104, 154 * Math.min(1, v.w / 1120)), left = (L + R - W) / 2, d = this.dissolve; this.rect(L - 2, y - 24, R - L + 4, 48, ink); this.rect(L - 2, y - 21, R - L + 4, 42, brown); this.rect(L - 2, y - 21, R - L + 4, 4, brighter(brown, .12));
    if (words) {
      const k = W / words.width, peaks = this.peaks, turn = this.notes[0] > 0 ? clamp(14, 60, 9 * Math.log2(this.notes[0] / 40)) : 26, pull = d ** 1.6; let most = .02; if (peaks) for (const p of peaks) most = Math.max(most, p);
      const worn = words.path.map((px, py) => { const x = px / words.width, wave = 17 * (peaks ? peaks[clamp(0, 599, x * 599 | 0)] / most : 0) * sin(x * turn * 2 * PI + (this.rolling ? this.time * 2 : 0)); return [left + px * k + d * 4 * sin(py * .5 + x * 40), y + py * k * (1 - .93 * pull) + wave * pull]; });
      const blank = this.state === 'empty'; g.save(); if (this.state === 'recording') { g.beginPath(); g.rect(left - 10, y - 24, 10 + W * this.position, 48); g.clip(); } this.fill(worn, cream, blank ? .28 : 1); if (d > .1) this.stroke(worn, cream, 1.7 * d); g.restore();
      if (!blank) { const x = left + W * this.position; this.rect(x - 1.5, y - 21, 3, 42, ink); this.blob(path().m(x - 8, y - 27).l(x + 8, y - 27).l(x, y - 15).z(), tomato, 1.8); }
    }
    for (const side of [0, 1]) {
      const x = side ? R : L, gone = Math.min(1, this.heard / 32), full = side ? .45 + .55 * gone : 1 - .55 * gone, a = this.reels % (2 * PI), on = (r, q) => [x + r * sin(q), y - r * Math.cos(q)]; this.disc(x, y, 35, cream, 3); this.dot(x, y, 14 + 17 * full, brownDark); this.disc(x, y, 12, cream, 2);
      for (let i = 0; i < 3; i++) { const q = a + i * 2 * PI / 3; this.line(cream, 6, on(12, q), on(32, q)); this.dot(...on(6.5, q), 2.2, ink); } this.stroke(path().arc(x, y, 35, 35, 0, 2 * PI), ink, 3);
    }
  }
  setWords(o) { const p = new Path(); p.subs = o.lines.map(l => { l.shut = true; return l; }); this.words = { width: o.width, path: p.fine(2) }; }
}

export function icon(canvas, place) {
  const s = new Scene(canvas, { x: 0, y: 0, w: 48, h: 40 }), g = s.g, c = paints[place]; s.begin(); const M = (x, y) => [24 + x, 20 + y]; s.box(2, 2, 44, 36, c.wall, 4, 2); s.rect(4, 28, 40, 8, c.floor);
  switch (place) {
    case 0: s.mid(24, 27, 24, 9, teal, 3, 1.6); s.mid(24, 20, 18, 8, teal, 3, 1.6); break;
    case 1: s.blob(path().arc(24, 22, 14, 12, PI / 2, 1.5 * PI).z(), cream, 1.8); s.disc(28, 17, 4, mustard, 1.4); break;
    case 2: s.line(ink, 2, M(-15, -11), M(15, -11)); [tomato, blue, mustard].forEach((k, i) => s.mid(14 + 10 * i, 20, 9, 19, k, 3, 1.5)); break;
    case 3: { const p = path().m(...M(-15, 11)); for (let i = 0; i < 5; i++) p.l(...M(-15 + 6 * i, 7 - 5 * i)).l(...M(-9 + 6 * i, 7 - 5 * i)); s.stroke(p, ink, 3); break; }
    case 4: for (let i = 0; i < 2; i++) { const p = path().m(...M(-15, 2 + 7 * i)); for (let k = 0; k < 3; k++) p.q(...M(-10 + 10 * k, (k % 2 ? 8 : -4) + 7 * i), ...M(-5 + 10 * k, 2 + 7 * i)); s.stroke(p, tealDark, 2.6); } break;
    case 5: s.blob(path().m(...M(-8, 13)).l(...M(-8, -3)).q(...M(-7, -11), ...M(0, -14)).q(...M(7, -11), ...M(8, -3)).l(...M(8, 13)).z(), tomato, 1.8); s.line(ink, 1.5, M(0, -13), M(0, 12)); s.line(ink, 1.5, M(-8, 0), M(8, 0)); break;
    case 6: s.mid(24, 20, 24, 24, hex(0xa66d47), 3, 1.8); s.blob(path().oval(12, 5, 24, 8), ink, 1.6); for (let i = 0; i < 3; i++) s.dot(17 + 7 * i, 25, 1.5, ink); break;
    case 7: s.mid(23, 16, 17, 10, tomato, 4, 1.8); s.mid(24, 24, 30, 11, tomato, 4, 1.8); s.rect(16, 18, 14, 4, tomato); for (const x of [-8, 8]) s.disc(24 + x, 30, 3.8, ink, 1); break;
    case 8: s.line(ink, 2, M(0, -15), M(0, -7)); s.disc(24, 17, 5, brighter(mustard, .3), 1.8); s.text('L4', 24, 30, 11, ink); break;
    default: s.mid(24, 20, 18, 28, white, 3, 1.8); s.line(ink, 1.6, M(-9, -4), M(9, -4)); s.line(ink, 2, M(5, 1), M(5, 7));
  }
}
export const boxColour = i => { const q = i / 32; return css(i === 0 ? cream : q < .5 ? between(tomato, mustard, q * 2) : between(mustard, teal, q * 2 - 1)); };
