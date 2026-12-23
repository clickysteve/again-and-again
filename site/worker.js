// Makes takes in the background, one after another, starting over whenever the room changes.
import { Tape, referenceOf, peaksOf } from './engine.js';
let tape = null, origin = null, reference = null, sound = null, building = '', takes = 0, number = 1, before = null, revision = 0, tapeId = 0, busy = false, heard = 0;
const wait = new MessageChannel(); wait.port1.onmessage = step;
const kick = () => { if (!busy) { busy = true; wait.port2.postMessage(0); } };
onmessage = ({ data: m }) => {
  if (m.passage) {
    if (!tape || tape.sr !== m.sr) tape = new Tape(m.sr);
    origin = m.passage.map(a => Float64Array.from(a)); reference = referenceOf(origin, m.sr); tapeId = m.id; building = '';
    postMessage({ id: tapeId, revision, number: 0, peaks: peaksOf(origin), notes: [0, 0, 0] });
  }
  if (m.sound) { sound = m.sound; takes = m.takes; }
  heard = m.heard ?? heard; kick();
};
function step() {
  busy = false; if (!origin || !sound) return;
  const want = JSON.stringify(sound), need = Math.min(32, Math.ceil(takes));
  // While something is being turned, get as far as the take being heard before starting over, or it would never be heard to change.
  if (want !== building && (building === '' || number > Math.min(need, Math.ceil(heard)))) { building = want; number = 1; before = origin; ++revision; }
  if (number > need) return;
  const t = tape.next(before, reference, JSON.parse(building), number); before = t.audio; number++;
  const audio = t.audio.map(a => Float32Array.from(a));
  postMessage({ id: tapeId, revision, number: t.number, audio, peaks: t.peaks, notes: t.notes }, audio.map(a => a.buffer));
  kick();
}
