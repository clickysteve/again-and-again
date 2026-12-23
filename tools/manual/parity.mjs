// Does site/engine.js make the same takes as the plugin?  run by parity.sh
import { readFileSync } from 'node:fs';
import { Tape, referenceOf } from '../../site/engine.js';
const dir = process.argv[2], read = (k, t) => { const b = readFileSync(`${dir}/${k}-${t}.f32`), f = new Float32Array(b.buffer, b.byteOffset, b.length / 4), n = f.length / 2; return [Float64Array.from(f.slice(0, n)), Float64Array.from(f.slice(n))]; };
const room = (place, w, d, h, furniture = .3, sx = .22, sy = .35, mx = .48, my = .52) => ({ place, w, d, h, furniture, sx, sy, mx, my });
const plain = { room: [room(0, 4.2, 5.3, 2.6), room(1, 2, 2.6, 2.4)], route: 0, routeTakes: 12, speaker: 0, mic: 0, machine: 1, key: 0, chord: 0, wear: .25, balance: .5, creep: 0, wander: 0, spread: .7, keepTime: false, turnOver: false };
const cases = [['as it comes', {}], ['water tank in D', { room: [room(6, 4, 4.6, 6), plain.room[1]], key: 3, chord: 4, balance: .7, machine: 0 }], ['moving rooms, telephone, cassette', { route: 1, machine: 2, wear: .8, speaker: 3 }],
  ['shrinking fridge', { creep: 1.5, wander: .6, room: [room(9, .56, .52, 1.3, .1, .3, .35, .7, .6), plain.room[1]] }], ['in time, backwards', { keepTime: true, turnOver: true, balance: 0, mic: 4, spread: .2 }], ['cathedral, sampler, taking turns', { room: [room(5, 22, 55, 24, .6), plain.room[1]], machine: 6, route: 3 }]];
let bad = 0;
cases.forEach(([name, change], k) => { if (process.argv[3] && +process.argv[3] !== k) return;
  const s = { ...plain, ...change }, tape = new Tape(48000); let a = read(k, 0); const ref = referenceOf(a, 48000), start = performance.now(); let line = '';
  for (let t = 1; t <= 8; t++) {
    a = tape.next(a, ref, s, t).audio; if (![1, 4, 8].includes(t)) continue;
    const b = read(k, t); let xy = 0, xx = 0, yy = 0; for (let c = 0; c < 2; c++) for (let i = 0; i < b[c].length; i++) { xy += a[c][i] * b[c][i]; xx += a[c][i] ** 2; yy += b[c][i] ** 2; }
    const alike = xy / Math.sqrt(xx * yy); if (!(alike >= .99)) bad = 1; line += `  take ${t}: ${(alike * 100).toFixed(2)}%`;
  }
  console.log(`${line.includes('NaN') ? 'BAD ' : 'same'} ${name.padEnd(36)}${line}   ${((performance.now() - start) / 8).toFixed(0)} ms a take`);
});
process.exit(bad);
