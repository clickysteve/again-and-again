// The page: a player that walks through the takes, the controls round it, and the chapters underneath.
import { places, speakers, microphones, machines, chords, presets } from './data.js';
import { walk, tuned, wallHz, noteName, gearDb } from './engine.js';
import { Scene, icon, boxColour, css, cream, ink, mustard, teal, tomato, between } from './scene.js';
import { sounds } from './sounds.js';
const $ = (q, el = document) => el.querySelector(q), $$ = (q, el = document) => [...el.querySelectorAll(q)], clamp = (lo, hi, v) => Math.min(hi, Math.max(lo, v));
const params = new URLSearchParams(location.search);

// ---------------------------------------------------------------- settings, with the plugin's names and defaults
const metres = v => v.toFixed(v < 10 ? 2 : 1) + ' m', percent = v => Math.round(v) + '%', log = (a, b) => ({ to: x => a * (b / a) ** x, from: v => Math.log(v / a) / Math.log(b / a), min: a, max: b }), line = (a, b) => ({ to: x => a + x * (b - a), from: v => (v - a) / (b - a), min: a, max: b });
const pc = { ...line(0, 100), text: percent, step: 1 };
const kinds = { width: { ...log(.4, 60), text: metres }, depth: { ...log(.4, 60), text: metres }, height: { ...log(.4, 60), text: metres }, sofas: pc, creep: { ...line(-3, 3), text: v => Math.abs(v) < .005 ? 'still' : Math.abs(v).toFixed(2) + (v > 0 ? '% in' : '% out'), step: .05 }, wander: pc, takes: { ...line(0, 32), text: v => Number.isInteger(v) ? '' + v : v.toFixed(1), step: 1 }, splice: pc, wear: pc, balance: pc, spread: pc, level: { ...line(-24, 12), text: v => v.toFixed(1) + ' dB', step: .5 } };
const perRoom = ['width', 'depth', 'height', 'sofas'];
const defaults = { takes: 12, route: 0, key: 0, chord: 0, creep: 0, wander: 0, speaker: 0, mic: 0, machine: 1, wear: 25, balance: 50, spread: 70, splice: 30, pace: 1, end: 0, keepTime: 0, turnOver: 0, hold: 0, level: 0 };
for (const r of [1, 2]) Object.assign(defaults, { ['place' + r]: r - 1, ['sofas' + r]: 30, ['spkX' + r]: 22, ['spkY' + r]: 35, ['micX' + r]: 48, ['micY' + r]: 52 }, sizeOf(r, r - 1));
function sizeOf(r, place) { const p = places[place]; return { ['width' + r]: p.w, ['depth' + r]: p.d, ['height' + r]: p.h }; }
const v = { ...defaults }; let room = 1, preset = 0, changed = false;
const own = id => perRoom.includes(id) ? id + room : id;
const sound = () => ({ room: [1, 2].map(r => ({ place: v['place' + r], w: v['width' + r], d: v['depth' + r], h: v['height' + r], furniture: v['sofas' + r] / 100, sx: v['spkX' + r] / 100, sy: v['spkY' + r] / 100, mx: v['micX' + r] / 100, my: v['micY' + r] / 100 })),
  route: v.route, routeTakes: v.route ? Math.max(1, Math.ceil(v.takes)) : 12, speaker: v.speaker, mic: v.mic, machine: v.machine, key: v.key, chord: v.key ? v.chord : 0, wear: v.wear / 100, balance: v.balance / 100, creep: v.creep, wander: v.wander / 100, spread: v.spread / 100, keepTime: !!v.keepTime, turnOver: !!v.turnOver });

// ---------------------------------------------------------------- the player
const worker = new Worker('worker.js', { type: 'module' }); worker.onerror = () => say('This browser could not build the room. Try a newer one.');
const player = { ctx: null, sr: 44100, takes: [], id: 0, revision: 0, playing: false, state: 'empty', pos: 0, passes: 0, speed: 0, heard: 0, voices: [], last: 0, length: 1, recording: null };
function context() {
  if (player.ctx) return player.ctx; const c = player.ctx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: player.sr }), limit = c.createDynamicsCompressor(); player.out = c.createGain(); player.meter = c.createAnalyser(); player.meter.fftSize = 1024;
  Object.assign(limit.threshold, { value: -3 }); limit.knee.value = 3; limit.ratio.value = 12; limit.attack.value = .003; limit.release.value = .12; player.out.connect(limit).connect(player.meter).connect(c.destination); return c;
}
function load(audio, sr, own = false) {   // a new passage, as two arrays
  stopVoices(); player.id++; player.sr = sr; player.takes = []; player.pos = player.passes = 0; player.length = audio[0].length / sr; player.heard = 0; player.state = 'playing'; player.own = own;
  player.takes[0] = { audio, buffer: null, number: 0, revision: 0, notes: [0, 0, 0] };
  worker.postMessage({ passage: audio, sr, id: player.id }); ask(); shelf();
}
let asked = '';
function ask() { const s = sound(), m = { sound: s, takes: v.takes, heard: player.heard }, j = JSON.stringify(m) + player.id; if (j !== asked) { asked = j; worker.postMessage(m); } }
worker.onmessage = ({ data: t }) => { if (t.id !== player.id) return; player.revision = t.revision; if (t.number === 0) Object.assign(player.takes[0], { peaks: t.peaks }); else player.takes[t.number] = { ...t, buffer: null }; shelf(); };
function bufferOf(t) { if (!t.buffer) { const b = context().createBuffer(2, t.audio[0].length, player.sr); for (const c of [0, 1]) b.copyToChannel(t.audio[c] instanceof Float32Array ? t.audio[c] : Float32Array.from(t.audio[c]), c); t.buffer = b; } return t.buffer; }
function ready(n) { while (n > 0 && !player.takes[n]) n--; return n; }

function tick() {   // forty times a second: how far has the tape got, and which takes should be heard?
  const p = player, now = p.ctx ? p.ctx.currentTime : 0, dt = clamp(0, 1.5, now - p.last); p.last = now;
  if (p.playing && p.state === 'playing') {
    const goal = v.hold ? 0 : 1; p.speed += clamp(-dt / .5, dt / .5, goal - p.speed); const step = dt * p.speed / p.length; p.pos += step; while (p.pos >= 1) p.pos--; p.passes += step;
    const blend = new Map(); const want = walk(p.passes, v.takes, 0, v.pace, v.end, v.splice / 100); for (const [n, power] of want) { const k = ready(n); blend.set(k, (blend.get(k) || 0) + power); }
    // If the take it wants is not ready, wait on the last one that is
    const lead = Math.max(...want.map(w => w[0])); if (lead > 1 && !p.takes[lead] && v.pace > 0) p.passes -= step;
    p.heard = [...blend].reduce((s, [n, q]) => s + n * q, 0);
    if (p.speed < .02) { stopVoices(); blend.clear(); }   // a hand is on the reels: pick the takes up again together when it lets go
    for (const [n, power] of blend) { const t = p.takes[n]; let one = p.voices.find(x => x.take === t); if (!one) p.voices.push(one = voice(t)); one.goal = Math.sqrt(power); }
    for (const x of p.voices) { const g = p.takes[x.take.number] === x.take && blend.has(x.take.number) ? x.goal : 0; x.gain.gain.setTargetAtTime(g, now, .02); x.quiet = g > 0 ? 0 : (x.quiet || 0) + dt; x.source.playbackRate.value = Math.max(.0001, p.speed); }
    p.voices = p.voices.filter(x => x.quiet < .25 || (x.source.stop(), x.gain.disconnect(), false)); p.out.gain.setTargetAtTime(p.speed < .02 ? 0 : 10 ** (v.level / 20), now, .015);
  }
  ask();
}
function voice(take) { const c = context(), source = c.createBufferSource(), gain = c.createGain(); source.buffer = bufferOf(take); source.loop = true; gain.gain.value = 0; source.connect(gain).connect(player.out); source.start(c.currentTime, player.pos * player.length); return { take, source, gain, goal: 0, quiet: 0 }; }
function stopVoices() { for (const x of player.voices) { x.gain.gain.setTargetAtTime(0, player.ctx.currentTime, .02); x.source.stop(player.ctx.currentTime + .15); } player.voices = []; }
async function play(on = !player.playing) {
  if (on) { await context().resume(); player.last = player.ctx.currentTime; if (player.speed < 1 && !v.hold) player.speed = 1; } else if (player.ctx) stopVoices();
  player.playing = on; started ||= on; mini(); for (const b of [$('#play'), $('#mini-play')]) b.textContent = on ? 'STOP' : 'PLAY';
}
function goTo(n) { if (v.pace === 0 || n > v.takes) set('takes', n); player.passes = n * Math.max(1, v.pace); if (!player.playing) play(true); }
function clap() {
  scene.startled = 1; const c = context(), n = Math.floor(c.sampleRate * .09), b = c.createBuffer(1, n, c.sampleRate), d = b.getChannelData(0); let low = 0, band = 0;
  for (let i = 0; i < n; i++) { const t = i / c.sampleRate; let e = 0; for (const at of [0, .007, .013]) if (t >= at) e += Math.exp(-(t - at) * (at > .01 ? 95 : 420)); low += (Math.random() * 2 - 1 - low) * .9; band += (low - band) * Math.min(1, 4200 / c.sampleRate); d[i] = (low - band) * e * .8; }
  c.resume(); const s = c.createBufferSource(), to = c.createGain(); s.buffer = b; to.gain.value = 1; s.connect(to).connect(player.meter); s.start();
}

// ---------------------------------------------------------------- your own sound
const say = text => { $('#message').textContent = text; };
async function record() {
  if (player.recording) return player.recording.stop(); if (!navigator.mediaDevices) return say('This browser will not share its microphone here.');
  let stream; try { stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } }); } catch { return say('No microphone. You can open a file instead, or clap: click the person.'); }
  await play(false); const c = context(); await c.resume(); const from = c.createMediaStreamSource(stream), tap = c.createScriptProcessor(1024, 1, 1), got = [], most = 8; let n = 0, started = false, done = false; player.state = 'recording'; player.heard = 0; $('#say span').textContent = 'THAT IS ALL'; $('#say').classList.add('on'); say('Listening. Say something. It stops after 8 seconds, or when you press the button.');
  const stop = () => {
    if (done) return; done = true; tap.disconnect(); from.disconnect(); stream.getTracks().forEach(t => t.stop()); player.recording = null; player.state = 'playing'; $('#say span').textContent = 'SAY SOMETHING'; $('#say').classList.remove('on'); player.micLevel = 0;
    const all = new Float32Array(n); let at = 0; for (const g of got) { all.set(g, at); at += g.length; } let peak = 0; for (const x of all) peak = Math.max(peak, Math.abs(x));
    if (n < c.sampleRate * .3 || peak < .004) { say('I did not catch that.'); player.pos = 0; return; }
    let end = all.length; while (end > c.sampleRate * .5 && Math.abs(all[end - 1]) < peak * .03) end--; end = Math.min(all.length, end + Math.floor(c.sampleRate * .25)); use([all.slice(0, end)], c.sampleRate, .7 / peak); say('Got it. That is only on your computer.');
  };
  player.recording = { stop }; tap.onaudioprocess = e => { const x = e.inputBuffer.getChannelData(0); let peak = 0; for (const s of x) peak = Math.max(peak, Math.abs(s)); player.micLevel = peak; if (!started && peak < .02) return; started = true; got.push(x.slice()); n += x.length; player.pos = Math.min(.999, n / c.sampleRate / most); if (n >= c.sampleRate * most) stop(); }; from.connect(tap); tap.connect(c.destination); setTimeout(() => { if (!started) stop(); }, 12000);
}
function use(channels, sr, gain = 1) {   // joins the ends up, and plays it
  const seam = Math.floor(sr * .02), L = channels[0].length - seam, two = [0, 1].map(c => { const x = channels[Math.min(c, channels.length - 1)], a = new Float32Array(L); for (let i = 0; i < L; i++) a[i] = x[i] * gain; for (let i = 0; i < seam; i++) { const q = i / seam; a[i] = a[i] * Math.sqrt(q) + x[L + i] * gain * Math.sqrt(1 - q); } return a; });
  $('#sound').querySelector('[value=own]').hidden = false; $('#sound').value = 'own'; load(two, sr, true); play(true);
}
async function open(file) {
  if (!file) return; try { const b = await context().decodeAudioData(await file.arrayBuffer()), n = Math.min(b.length, b.sampleRate * 12), ch = []; for (let c = 0; c < Math.min(2, b.numberOfChannels); c++) ch.push(b.getChannelData(c).slice(0, n)); if (n < b.sampleRate * .2) throw 0; let peak = .001; for (const c of ch) for (const x of c) peak = Math.max(peak, Math.abs(x)); use(ch, b.sampleRate, Math.min(1, .9 / peak)); say(b.duration > 12 ? 'Using the first 12 seconds.' : ''); }
  catch { say('That would not play. Try a WAV or an MP3.'); }
}
function builtIn(name) { load(sounds[name](player.sr), player.sr); say(''); }
function keepTake() {
  const n = Math.round(player.heard), t = player.takes[ready(n)], [l, r] = t.audio, d = new DataView(new ArrayBuffer(44 + l.length * 4)), text = (at, s) => [...s].forEach((c, i) => d.setUint8(at + i, c.charCodeAt(0)));
  text(0, 'RIFF'); d.setUint32(4, 36 + l.length * 4, true); text(8, 'WAVEfmt '); d.setUint32(16, 16, true); d.setUint16(20, 1, true); d.setUint16(22, 2, true); d.setUint32(24, player.sr, true); d.setUint32(28, player.sr * 4, true); d.setUint16(32, 4, true); d.setUint16(34, 16, true); text(36, 'data'); d.setUint32(40, l.length * 4, true);
  for (let i = 0; i < l.length; i++) { d.setInt16(44 + i * 4, clamp(-1, 1, l[i]) * 32767, true); d.setInt16(46 + i * 4, clamp(-1, 1, r[i]) * 32767, true); }
  const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([d], { type: 'audio/wav' })); a.download = `Take ${String(t.number).padStart(2, '0')}.wav`; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000);
}

// ---------------------------------------------------------------- the picture
const scene = new Scene($('#house'), { x: 0, y: 92, w: 1120, h: 290 }), reel = new Scene($('#reel'), { x: 0, y: 376, w: 1120, h: 76 }); scene.tape = false; scene.values = reel.values = v; const lines = {};
const narrow = matchMedia('(max-width: 760px)');
function fit() { const small = narrow.matches; reel.view = small ? { x: 0, y: 372, w: 520, h: 84 } : { x: 0, y: 376, w: 1120, h: 76 }; scene.view = small ? { x: room === 1 ? 0 : 520, y: 96, w: 600, h: 282 } : { x: 0, y: 92, w: 1120, h: 290 }; const l = lines[small ? 'short' : 'long']; if (l) reel.setWords(structuredClone(l)); }
narrow.addEventListener('change', fit); fetch('sentence.json').then(r => r.json()).then(j => { Object.assign(lines, j); fit(); });
let was = performance.now(), seen = true, started = false; const mini = () => { $('#mini').hidden = seen || !started; }; const samples = new Float32Array(1024);
function frame(t) {
  const dt = Math.min(.1, (t - was) / 1000); was = t; let out = 0; if (player.meter) { player.meter.getFloatTimeDomainData(samples); for (const x of samples) out = Math.max(out, Math.abs(x)); }
  const take = player.takes[ready(Math.round(player.heard))], now = { heard: player.heard, out: player.playing ? out : 0, in: player.micLevel || 0, speed: player.playing || player.state === 'recording' ? player.state === 'recording' ? 1 : player.speed : 0, state: player.state, position: player.pos, peaks: take?.peaks, notes: take?.notes || [0, 0, 0] };
  scene.tick(dt, now); reel.tick(dt, now); if (seen) { scene.paint(); reel.begin(); reel.rect(0, 360, 1120, 100, [46, 26, 64]); if (reel.words) reel.drawTape(); } else if (started) { const c = $('#peep'), w = scene.canvas; if (c.width !== w.width || c.height !== w.height) { c.width = w.width; c.height = w.height; } scene.paint(); c.getContext('2d').drawImage(w, 0, 0); } status(); requestAnimationFrame(frame);
}
new IntersectionObserver(([e]) => { seen = e.isIntersecting; mini(); }, { rootMargin: '-60px' }).observe($('.picture'));
const spot = e => { const r = scene.canvas.getBoundingClientRect(), w = scene.view; return [w.x + (e.clientX - r.left) / r.width * w.w, w.y + (e.clientY - r.top) / r.height * w.h]; };
const drags = { side: 'ew-resize', ceiling: 'ns-resize', back: 'ns-resize', spk: 'grab', mic: 'grab', person: 'pointer', door: 'pointer', room: 'pointer' };
const house = scene.canvas; let from = null;
house.addEventListener('pointermove', e => {
  const [x, y] = spot(e); if (!from) { scene.hot = e.pointerType === 'touch' ? {} : scene.at(x, y); house.style.cursor = drags[scene.hot.part] || ''; return; }
  const dx = x - from.x, dy = y - from.y, { part, room: r } = scene.held, n = r + 1, s = scene.shape(r); if (Math.hypot(dx, dy) > 4) from.moved = true; if (!from.moved) return; const was = from.was, put = (id, val) => set(id + n, clamp(...(kinds[id] ? [kinds[id].min, kinds[id].max] : [0, 100]), val));
  if (part === 'spk' || part === 'mic') { put(part + 'X', was[part + 'X' + n] + dx / (s.front.w * s.size(was[part + 'Y' + n] / 100)) * 100); put(part + 'Y', was[part + 'Y' + n] - dy / Math.max(30, s.front.b - s.back.b) * 100); }
  if (part === 'side') put('width', was['width' + n] * Math.exp((from.x < s.vx ? -dx : dx) * .018)); if (part === 'ceiling') put('height', was['height' + n] * Math.exp(-dy * .022)); if (part === 'back') put('depth', was['depth' + n] * Math.exp(-dy * .035));
});
house.addEventListener('pointerdown', e => {
  const [x, y] = spot(e), h = scene.at(x, y, e.pointerType === 'touch' ? 7 : 0); scene.held = h; if (!h.part) return; from = { x, y, was: { ...v } }; if (['side', 'ceiling', 'back', 'spk', 'mic'].includes(h.part)) { house.setPointerCapture(e.pointerId); house.style.touchAction = 'none'; }
  if (h.part === 'person') clap(); else if (h.part === 'door') set('route', (v.route + 1) % 5); else if (h.room !== undefined && !narrow.matches) pickRoom(h.room + 1);
});
house.addEventListener('touchstart', e => { const t = e.touches[0], h = scene.at(...spot(t), 7); if (['side', 'ceiling', 'back', 'spk', 'mic'].includes(h.part)) e.preventDefault(); }, { passive: false });
for (const x of ['pointerup', 'pointercancel']) house.addEventListener(x, () => { if (from && !from.moved && x === 'pointerup') { const h = scene.held.part; if (h === 'spk') set('speaker', (v.speaker + 1) % 8); if (h === 'mic') set('mic', (v.mic + 1) % 7); } from = null; scene.held = {}; });
house.addEventListener('pointerleave', () => { if (!from) scene.hot = {}; });

// ---------------------------------------------------------------- words and boxes
const count = h => Math.abs(h - Math.round(h)) < .06 ? Math.round(h) : h.toFixed(1); let lastWords = '';
function status() {
  const p = player, h = p.heard, rec = p.state === 'recording', head = rec ? 'TAKE 0' : p.playing ? `TAKE ${count(h)} of ${count(v.takes)}` : 'STOPPED', next = Math.min(Math.ceil(v.takes), Math.round(h) + 1), waiting = p.playing && v.pace > 0 && !p.takes[next];
  const words = rec ? 'Recording. Carry on.' : !p.playing ? (p.passes > 0 ? 'Press PLAY to carry on.' : 'Press PLAY. Or say something.') : v.hold ? 'Somebody is holding the reels.' : waiting && h > .5 ? 'Rewinding...' : h < .5 ? 'That is what went in.' : h < 4 ? 'Still words, mostly.' : h < 9 ? 'The room is joining in.' : h < 18 ? 'Mostly the room now.' : 'Only the room.';
  const notes = p.takes[ready(Math.round(h))]?.notes?.filter(n => n > 0).map(noteName) || [], sings = p.playing && h > .5 && notes.length ? 'It is singing ' + notes.join(' ') : '\u00a0', all = head + words + sings; if (all === lastWords) return; lastWords = all;
  $$('.take').forEach(e => e.textContent = head); $$('.words').forEach(e => { if (e.textContent !== words) e.textContent = words; }); $('.singing').textContent = sings; $('.lamp').className = 'lamp ' + (rec ? 'rec' : p.playing ? 'on' : ''); if (document.activeElement !== $('#mini-take')) $('#mini-take').value = Math.round(h); shelf();
}
const boxes = Array.from({ length: 33 }, (_, i) => { const b = document.createElement('button'); b.className = 'box'; b.innerHTML = `<b>${i}</b><canvas width="54" height="36"></canvas>`; b.style.setProperty('--c', boxColour(i)); b.onclick = () => goTo(i); $('.shelf').append(b); return b; });
let shelfWas = [];
function shelf() {
  const last = Math.ceil(v.takes), now = player.playing ? Math.round(player.heard) : -1;
  boxes.forEach((b, i) => {
    const t = player.takes[i], stale = t && i > 0 && t.revision !== player.revision, cls = `box ${i > last ? 'out' : ''} ${!t ? 'none' : ''} ${stale ? 'stale' : ''} ${i === now ? 'now' : ''} ${i === last ? 'last' : ''}`; if (shelfWas[i] !== cls) { b.className = shelfWas[i] = cls; b.setAttribute('aria-label', i > last ? `Make it ${i} takes` : i ? `Take ${i}` : 'Take 0, what went in'); if (i === now && b.parentElement.scrollWidth > b.parentElement.clientWidth) b.parentElement.scrollTo({ left: b.offsetLeft - b.parentElement.clientWidth / 2, behavior: 'smooth' }); }
    if (b.peaks !== t?.peaks) { b.peaks = t?.peaks; const g = $('canvas', b).getContext('2d'); g.clearRect(0, 0, 54, 36); g.fillStyle = css(ink); if (t?.peaks) { let top = .02; for (const p of t.peaks) top = Math.max(top, p); for (let x = 0; x < 12; x++) { let h = 0; for (let j = 0; j < 50; j++) h = Math.max(h, t.peaks[x * 50 + j]); g.fillRect(x * 4.5, 18 - 17 * h / top, 2.6, 34 * h / top + 1); } } }
  }); $('#mini-take').max = Math.max(1, last);
}

// ---------------------------------------------------------------- controls
function set(id, value, mine = true) { if (v[id] === value) return; v[id] = value; if (mine && id !== 'hold') changed = true; show(); }
function pickRoom(r) { room = r; scene.selected = r - 1; fit(); show(); }
function moveIn(r, place) { Object.assign(v, sizeOf(r, place)); v['place' + r] = place; if (r === 2 && v.route === 0) say('Room 2 is ready. Open the door to use it.'); changed = true; show(); }
function usePreset(i) { preset = (i + presets.length) % presets.length; const p = presets[preset].values; Object.assign(v, defaults, { level: v.level }); for (const r of [1, 2]) if ('place' + r in p) Object.assign(v, sizeOf(r, p['place' + r])); for (const k in p) if (k in v) v[k] = p[k]; player.passes = 0; changed = false; $('#preset').value = preset; say(p.how ? 'In the plugin this one works live. Here it is on tape.' : ''); show(); }
const art = 'http://www.w3.org/2000/svg';
const reels = $$('.knob').map(el => {
  const id = el.dataset.id, k = kinds[id], dial = $('.reel', el), out = $('output', el); dial.innerHTML = `<svg viewBox="-44 -44 88 88"><path class="track"/><path class="value"/><circle r="31" class="rim"/><circle class="tape"/><circle r="13" class="hub"/><g class="hand"><path d="M0 -13V-30" class="under"/><path d="M0 -14V-29" class="over"/>${[0, 120, 240].map(a => `<circle r="2" cy="-7" transform="rotate(${a})"/>`).join('')}</g></svg>`;
  const at = a => `${(38 * Math.sin(a)).toFixed(2)} ${(-38 * Math.cos(a)).toFixed(2)}`, arc = (a, b) => `M${at(Math.min(a, b))}A38 38 0 ${Math.abs(b - a) > Math.PI ? 1 : 0} 1 ${at(Math.max(a, b))}`, turn = x => -2.35 + x * 4.7; $('.track', el).setAttribute('d', arc(-2.35, 2.35));
  const put = x => { let val = k.to(clamp(0, 1, x)); if (k.step) val = Math.round(val / k.step) * k.step; set(own(id), clamp(k.min, k.max, val)); }; let start = null;
  dial.addEventListener('pointerdown', e => { start = { x: e.clientX, y: e.clientY, at: k.from(v[own(id)]) }; dial.setPointerCapture(e.pointerId); }); dial.addEventListener('pointermove', e => { if (start) put(start.at + (start.y - e.clientY + e.clientX - start.x) / (e.shiftKey ? 900 : 180)); }); for (const x of ['pointerup', 'pointercancel']) dial.addEventListener(x, () => start = null);
  dial.addEventListener('dblclick', () => { const n = own(id), p = places[v['place' + room]]; set(n, { width: p.w, depth: p.d, height: p.h }[id] ?? defaults[n]); });
  dial.addEventListener('keydown', e => { const d = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1, PageUp: 5, PageDown: -5 }[e.key]; if (e.key === 'Home') put(0); else if (e.key === 'End') put(1); else if (d) { if (k.step) set(own(id), clamp(k.min, k.max, Math.round((v[own(id)] + d * k.step) / k.step) * k.step)); else put(k.from(v[own(id)]) + d * .02); } else return; e.preventDefault(); });
  return () => { const val = v[own(id)], x = k.from(val), zero = turn(k.min < 0 ? k.from(0) : 0); $('.value', el).setAttribute('d', arc(zero, turn(x))); $('.tape', el).setAttribute('r', 31 * (.52 + .36 * x)); $('.hand', el).setAttribute('transform', `rotate(${turn(x) * 180 / Math.PI})`); out.textContent = k.text(val); dial.setAttribute('aria-valuemin', k.min); dial.setAttribute('aria-valuemax', k.max); dial.setAttribute('aria-valuenow', +val.toFixed(2)); dial.setAttribute('aria-valuetext', k.text(val)); };
});
function show() {
  reels.forEach(f => f()); $$('select[data-id]').forEach(s => s.value = v[s.dataset.id]); $$('[data-toggle]').forEach(b => b.setAttribute('aria-pressed', !!v[b.dataset.toggle])); $$('[data-room]').forEach(b => b.setAttribute('aria-selected', +b.dataset.room === room)); $$('.place').forEach(b => b.setAttribute('aria-pressed', +b.dataset.place === v['place' + room])); $$('.placecard').forEach(b => b.setAttribute('aria-pressed', +b.dataset.place === v['place' + room]));
  $$('[data-key]').forEach(b => b.setAttribute('aria-pressed', +b.dataset.key === v.key)); $$('[data-chord]').forEach(b => b.setAttribute('aria-pressed', v.key > 0 && +b.dataset.chord === v.chord)); $$('.gear').forEach(g => $$('.thing', g).forEach(b => b.setAttribute('aria-pressed', +b.dataset.n === v[g.dataset.gear]))); $$('.chips [data-preset]').forEach(b => b.setAttribute('aria-pressed', !changed && +b.dataset.preset === preset));
  const inChord = new Set(v.key ? chords[v.chord].steps.map(s => (v.key - 1 + s) % 12 + 1) : []); $$('[data-key]').forEach(b => b.classList.toggle('in', inChord.has(+b.dataset.key)));
  const r = tuned({ w: v['width' + room], d: v['depth' + room], h: v['height' + room] }, v), sing = m => wallHz(m) < 16 ? 'too low to hear' : noteName(wallHz(m)); $('#walls-now').textContent = `Room ${room} is ${metres(r.w)} wide (${sing(r.w)}), ${metres(r.d)} deep (${sing(r.d)}) and ${metres(r.h)} high (${sing(r.h)}).`;
  curve(); shelf();
}
for (const s of $$('select[data-id]')) s.onchange = () => set(s.dataset.id, +s.value);
for (const b of $$('[data-toggle]')) b.onclick = () => set(b.dataset.toggle, v[b.dataset.toggle] ? 0 : 1);
for (const b of $$('[data-room]')) b.onclick = () => pickRoom(+b.dataset.room);
for (const b of $$('.place')) { icon($('canvas', b), +b.dataset.place); b.onclick = () => moveIn(room, +b.dataset.place); }
$('#preset').onchange = e => usePreset(+e.target.value); for (const b of $$('[data-turn]')) b.onclick = () => usePreset(preset + +b.dataset.turn);
$('#sound').onchange = e => builtIn(e.target.value); $('#open').onclick = () => $('#file').click(); $('#file').onchange = e => { open(e.target.files[0]); e.target.value = ''; }; $('#play').onclick = $('#mini-play').onclick = () => play(); $('#say').onclick = record; $('#top').onclick = () => { player.passes = 0; player.pos = 0; stopVoices(); play(true); }; $('#keep').onclick = keepTake; $('#mini-take').oninput = e => goTo(+e.target.value);
addEventListener('dragover', e => { e.preventDefault(); document.body.classList.add('over'); }); addEventListener('dragleave', e => { if (!e.relatedTarget) document.body.classList.remove('over'); }); addEventListener('drop', e => { e.preventDefault(); document.body.classList.remove('over'); open(e.dataTransfer.files[0]); });
addEventListener('keydown', e => { if (e.code === 'Space' && !e.target.closest('button,select,input,a,[role=slider]')) { e.preventDefault(); play(); } });

// ---------------------------------------------------------------- the chapters
for (const b of $$('.try[data-set]')) b.onclick = () => {
  const s = JSON.parse(b.dataset.set); if (s.clap) return clap(); if (s.top) return $('#top').click(); if (s.say) { $('#room').scrollIntoView(); return record(); }
  for (const [k, x] of Object.entries(s)) { const id = k in v ? k : k + room; set(id, x === 'toggle' ? 1 - v[id] : x); } if (!player.playing) play(true);
};
for (const b of $$('.chapter [data-preset]')) b.onclick = () => { usePreset(+b.dataset.preset); play(true); };
for (const b of $$('.placecard')) b.onclick = () => { moveIn(room, +b.dataset.place); if (!player.playing) play(true); };
for (const b of $$('[data-key]')) b.onclick = () => { set('key', v.key === +b.dataset.key ? 0 : +b.dataset.key); if (!player.playing) play(true); }; for (const b of $$('[data-chord]')) b.onclick = () => { if (!v.key) set('key', 1); set('chord', +b.dataset.chord); };
for (const g of $$('.gear')) for (const b of $$('.thing', g)) b.onclick = () => set(g.dataset.gear, +b.dataset.n);

function stills() {   // pictures of the places and the equipment, drawn once
  for (const b of $$('.placecard')) { const s = new Scene($('canvas', b), { x: 0, y: 98, w: 536, h: 280 }); s.values = { ...defaults, ...sizeOf(1, +b.dataset.place), place1: +b.dataset.place, sofas1: [0, 1, 5, 6].includes(+b.dataset.place) ? 30 : 0 }; s.time = 1; s.begin(); s.rect(0, 0, 1120, 400, [59, 35, 80]); s.selected = 1; s.room(0, true); s.person(...s.personAt(), clamp(.72, 1.1, s.shape(0).things)); }
  for (const kind of ['speaker', 'mic']) for (const b of $$(`[data-gear=${kind}] .thing`)) { const s = new Scene($('canvas', b), { x: 0, y: 0, w: 110, h: 84 }); s.begin(); s[kind](55, 76, 1, +b.dataset.n); }
  for (const c of $$('.road')) { const s = new Scene(c, { x: 0, y: 0, w: 200, h: 62 }), k = +c.dataset.road; s.begin(); for (let t = 1; t <= 12; t++) { const q = [0, (t - 1) / 11, +(t > 6), +(t % 2 === 0), .5][k]; s.box(7 + (t - 1) * 15.6, 6 + 30 * q, 13, 20, between(mustard, [131, 189, 183], q), 2, 1.6); } }
}
function sum() {
  const db = +$('#like').value, n = +$('#often').value, all = db * n, x = 10 ** (all / 10); $('#db').value = db; $('#times').value = n; $('#total').textContent = all + ' dB'; $('#power').textContent = `That is ${x < 1e6 ? Math.round(x).toLocaleString('en') : x < 1e9 ? Math.round(x / 1e6).toLocaleString('en') + ' million' : x < 1e12 ? Math.round(x / 1e9).toLocaleString('en') + ' billion' : 'over a trillion'} times the power.`;
  $('#bars').innerHTML = Array.from({ length: n }, (_, i) => { const h = 116 * db * (i + 1) / Math.max(48, all), w = 620 / 32; return `<rect x="${10 + i * w}" y="${126 - Math.max(3, h)}" width="${w - 4}" height="${Math.max(3, h)}" rx="2" fill="${boxColour(i + 1)}" stroke="#24172b" stroke-width="2"/>`; }).join('');
}
$('#like').oninput = $('#often').oninput = sum;
function curve() {
  const n = +$('#gear-takes').value, W = 640, H = 200, tones = [speakers[v.speaker].tone, microphones[v.mic].tone, machines[v.machine].tone], y = db => 8 + (H - 16) * clamp(0, 1, (12 - db) / 72), path = k => 'M' + Array.from({ length: 121 }, (_, i) => { const f = 31.25 * 2 ** (i / 120 * 8.99); return `${(i / 120 * W).toFixed(1)} ${y(k * tones.reduce((s, t) => s + gearDb(t, f), 0)).toFixed(1)}`; }).join('L'); $('#after').value = n; const line = $('#curve');
  line.innerHTML = `<rect width="${W}" height="${H}" rx="6" fill="#2e1a40"/><path d="M0 ${y(0)}H${W}" stroke="#f8ebce" stroke-opacity=".25" stroke-width="2" stroke-dasharray="6 6"/><path d="${path(n)}V${H}H0Z" fill="#e0503a" fill-opacity=".25"/><path d="${path(1)}" fill="none" stroke="#f8ebce" stroke-width="3"/><path d="${path(n)}" fill="none" stroke="#e0503a" stroke-width="5" stroke-linejoin="round"/>` + [[31, '31 Hz'], [125, '125'], [500, '500'], [2000, '2k'], [8000, '8k']].map(([f, t], i) => `<text x="${Math.max(24, Math.log2(f / 31.25) / 8.99 * W)}" y="222">${t}</text>`).join('') + `<text x="${W / 2 - 50}" y="180">1 take</text><text x="${W / 2 + 50}" y="180" style="fill:#ff9c8a">${n} take${n > 1 ? "s" : ""}</text>`;
}
$('#gear-takes').oninput = curve;

document.fonts.ready.then(() => { stills(); }); addEventListener('resize', () => { clearTimeout(stills.later); stills.later = setTimeout(stills, 200); });
sum(); usePreset(clamp(0, presets.length - 1, +(params.get('preset') || 0))); builtIn('drums'); fit(); setInterval(tick, 25); requestAnimationFrame(frame);
window.again = { player, v, set, usePreset, goTo, play, scene, use };   // for the tests, and for the curious
