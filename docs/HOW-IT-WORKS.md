# How it works

## The idea

Re-recording a sound in a room multiplies its spectrum by the room's response. Do it *n* times and you have
`sound × room^n`. A note the room favours by 3 dB is 30 dB ahead after ten takes. Speech becomes the few frequencies
the room likes best, held for longer and longer. That is all the piece is, so that is all the engine does, literally.

## A take (`TapeEngine::nextTake`)

1. The previous take is convolved with the response for this take. The passage is a loop, so its tail wraps round to the start: the room is still ringing when the tape comes round.
2. The level is matched to the original, as anyone with a tape machine would do by hand. Without it the sound vanishes or explodes.
3. The machine does its damage: overload, wow, flutter, hiss, and on some, fewer bits. The next take records that damage too.

A worker thread does this, never the audio thread. The audio thread only crossfades between finished takes.

## The room (`Responses::build`)

- **Low down**: every standing wave of a shoebox room, one by one, for about the first 600. Pitch comes from the walls, strength from where the speaker and microphone are. A 2 m wall rings at 85.8 Hz.
- **Higher up**: too many waves to count, so the first reflections are placed by mirroring the speaker in the walls, followed by noise that dies away at the right rate in each octave.
- **Ring time** follows volume over surface (Sabine), starting from a table for each place.

## Live

The responses for takes 1 to *n* are multiplied together and run as one convolution. That is the same thing as
re-recording *n* times, minus the wear, which is applied once at the end.

## Where it cheats

- Real rooms are not shoeboxes. The water tank isn't round and the cathedral has no pillars.
- The ring times are plausible, not measured. So are the speakers, microphones and machines: ten-point tone curves, not models of particular ones.
- Rings are capped at 4.5 seconds.
- **Even Up** is an engineer with an equaliser between takes, which is more help than a room gives you. Turn it to 0 for the plain truth: fewer notes, sooner.
- **Tune the Walls** moves the walls, then also turns down what lies between the chord's notes, by up to 5 dB per take. Walls alone have too many overtones to spell a chord.
- **Mic Wanders** is a random tilt of the tone for each take, not a moved microphone. Dragging the microphone does move it.
- **Walls Creep** plays the finished response faster or slower, which is what shrinking everything would do.
- The silence before the first sound reaches the microphone is trimmed off each take, or the passage would slide late.

## Tests

`tools/check.sh` measures what is claimed above: wall pitch, ring times, that takes narrow towards a few notes, that
tuned rooms land on their chords, that loops join, that bounces repeat exactly, and the CPU cost.
