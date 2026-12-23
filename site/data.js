// Made by tools/manual/build.py from Source/Rooms.h and Source/Presets.h. Do not edit.
export const version = "0.1.0";
export const places = [
  {"name": "Living Room", "blurb": "A rug, a lamp, a sofa. Where these things usually start.", "w": 4.2, "d": 5.3, "h": 2.6, "ring": [0.8, 0.7, 0.58, 0.5, 0.46, 0.42, 0.38, 0.3]},
  {"name": "Bathroom", "blurb": "Tiles. Everybody sounds good in here.", "w": 2.0, "d": 2.6, "h": 2.4, "ring": [0.9, 1.0, 1.15, 1.25, 1.2, 1.05, 0.8, 0.5]},
  {"name": "Wardrobe", "blurb": "Coats on all sides. Very close, very dead.", "w": 1.1, "d": 0.7, "h": 2.0, "ring": [0.34, 0.28, 0.2, 0.15, 0.12, 0.1, 0.08, 0.06]},
  {"name": "Stairwell", "blurb": "Tall, bare and concrete. Echoes go up and come back.", "w": 2.6, "d": 5.2, "h": 13.0, "ring": [2.6, 2.8, 2.9, 2.7, 2.4, 1.9, 1.3, 0.7]},
  {"name": "Swimming Pool", "blurb": "Out of hours. Wet, wide and splashy.", "w": 12.0, "d": 25.0, "h": 6.0, "ring": [3.0, 3.4, 3.8, 3.8, 3.4, 2.7, 1.7, 0.8]},
  {"name": "Cathedral", "blurb": "Takes a while to finish what it was saying.", "w": 22.0, "d": 55.0, "h": 24.0, "ring": [4.4, 4.5, 4.4, 4.2, 3.8, 3.0, 1.8, 0.8]},
  {"name": "Water Tank", "blurb": "Empty steel. Rings for as long as you let it.", "w": 4.0, "d": 4.6, "h": 6.0, "ring": [3.2, 3.8, 4.3, 4.5, 4.3, 3.7, 2.6, 1.4]},
  {"name": "Parked Car", "blurb": "Windows up. Boomy, stuffy, private.", "w": 1.4, "d": 2.5, "h": 1.15, "ring": [0.3, 0.24, 0.16, 0.11, 0.09, 0.08, 0.07, 0.05]},
  {"name": "Bunker", "blurb": "Long, low, bare. A few notes it really likes.", "w": 3.0, "d": 7.4, "h": 2.3, "ring": [2.2, 2.3, 2.1, 1.8, 1.5, 1.2, 0.8, 0.45]},
  {"name": "Fridge", "blurb": "Someone has taken the shelves out.", "w": 0.56, "d": 0.52, "h": 1.3, "ring": [0.3, 0.34, 0.36, 0.36, 0.32, 0.26, 0.18, 0.1]}
];
export const speakers = [
  {"name": "Hi-Fi Cabinet", "blurb": "Honest, near enough.", "tone": [-9, -3, 0, 0, 0, 0, 0, 0, -1, -4]},
  {"name": "Guitar Amp", "blurb": "Thick in the middle, nothing on top.", "tone": [-18, -8, -1, 1, 0, 0, 2, 1, -9, -24]},
  {"name": "Kitchen Radio", "blurb": "Boxy, with crumbs in it.", "tone": [-28, -18, -7, 0, 2, 1, 0, -2, -8, -18]},
  {"name": "Telephone", "blurb": "Only the part of you that says words.", "tone": [-40, -32, -20, -7, 0, 2, 3, -2, -20, -40]},
  {"name": "Subwoofer", "blurb": "Only the part of you that moves furniture.", "tone": [-1, 2, 1, -3, -8, -14, -20, -26, -32, -40]},
  {"name": "Megaphone", "blurb": "Attention please.", "tone": [-40, -30, -18, -8, -1, 3, 3, -1, -10, -26]},
  {"name": "Baby Monitor", "blurb": "Thin and worried.", "tone": [-36, -26, -14, -5, 0, 1, 1, 2, -6, -22]},
  {"name": "Bone Conductor", "blurb": "Bolted to the wall. The wall does the rest.", "tone": [-12, -6, -2, 3, 1, -2, -3, -6, -14, -26]}
];
export const microphones = [
  {"name": "Good Condenser", "blurb": "Hears everything, including the fridge.", "tone": [-4, -1, 0, 0, 0, 0, 0, 1, 1, -2]},
  {"name": "Reporter's Mic", "blurb": "Dropped twice. Still works.", "tone": [-14, -7, -3, 0, 0, 0, 1, 3, -2, -12]},
  {"name": "Old Ribbon", "blurb": "Warm, and a little sleepy.", "tone": [-5, 0, 1, 1, 0, 0, -1, -3, -7, -15]},
  {"name": "Carbon Button", "blurb": "From inside a 1930s telephone.", "tone": [-36, -28, -16, -5, 0, 2, 4, 0, -16, -34]},
  {"name": "Phone in a Pocket", "blurb": "Recorded by accident.", "tone": [-16, -8, -2, 2, 2, 0, -4, -8, -14, -24]},
  {"name": "Toy Microphone", "blurb": "Pink. Has a button that does applause.", "tone": [-32, -22, -12, -4, 0, 1, 4, 2, -6, -20]},
  {"name": "Contact Mic", "blurb": "Taped to the wallpaper.", "tone": [-10, -3, 1, 2, 0, -3, -2, 1, -4, -14]}
];
export const machines = [
  {"name": "Studio Reel-to-Reel", "blurb": "Big, heavy, serviced last week.", "tone": [-2, 1, 1, 0, 0, 0, 0, 0, -1, -3], "drive": 0.8, "hissDb": -66, "wowMs": 0.1, "flutterMs": 0.01, "bits": 0},
  {"name": "Portable Reel", "blurb": "Goes round, more or less evenly.", "tone": [-8, -1, 1, 0, 0, 0, 0, -1, -3, -10], "drive": 1.3, "hissDb": -54, "wowMs": 0.45, "flutterMs": 0.035, "bits": 0},
  {"name": "Cassette Deck", "blurb": "Hiss, warmth, a bit of chewing.", "tone": [-6, 0, 1, 0, 0, 0, 0, -1, -4, -14], "drive": 1.6, "hissDb": -48, "wowMs": 0.6, "flutterMs": 0.06, "bits": 0},
  {"name": "Dictaphone", "blurb": "Memo to self.", "tone": [-34, -22, -10, -2, 1, 2, 1, -2, -14, -34], "drive": 2.4, "hissDb": -42, "wowMs": 1.1, "flutterMs": 0.12, "bits": 0},
  {"name": "Answering Machine", "blurb": "You have one new message.", "tone": [-30, -20, -8, -1, 1, 1, 0, -4, -18, -36], "drive": 2.0, "hissDb": -44, "wowMs": 0.8, "flutterMs": 0.08, "bits": 9},
  {"name": "Wire Recorder", "blurb": "1947. Do not let go of the wire.", "tone": [-20, -10, -3, 0, 1, 1, 0, -5, -14, -28], "drive": 2.0, "hissDb": -42, "wowMs": 0.9, "flutterMs": 0.18, "bits": 0},
  {"name": "Early Sampler", "blurb": "Twelve bits, which was plenty.", "tone": [-3, 0, 0, 0, 0, 0, 0, 0, -3, -12], "drive": 0.6, "hissDb": -70, "wowMs": 0.0, "flutterMs": 0.0, "bits": 12},
  {"name": "Perfect Machine", "blurb": "Adds nothing. Slightly boring to talk to.", "tone": [0, 0, 0, 0, 0, 0, 0, 0, 0, 0], "drive": 0.0, "hissDb": -200, "wowMs": 0.0, "flutterMs": 0.0, "bits": 0}
];
export const chords = [
  {"name": "Major", "steps": [0, 4, 7]},
  {"name": "Minor", "steps": [0, 3, 7]},
  {"name": "Fifths", "steps": [0, 7]},
  {"name": "Sus 4", "steps": [0, 5, 7]},
  {"name": "Major 7", "steps": [0, 4, 7, 11]},
  {"name": "Minor 7", "steps": [0, 3, 7, 10]},
  {"name": "Minor 9", "steps": [0, 2, 3, 7, 10]},
  {"name": "Pentatonic", "steps": [0, 2, 4, 7, 9]},
  {"name": "Whole Tone", "steps": [0, 2, 4, 6, 8, 10]},
  {"name": "One Note", "steps": [0]}
];
export const presets = [
  {"name": "Sitting Here", "values": {}},
  {"name": "The Room Wins", "values": {"takes": 32, "place1": 0, "balance": 35, "splice": 60}},
  {"name": "Just a Little Room", "values": {"how": 1, "takes": 0.7, "pace": 0, "balance": 40, "wear": 10, "machine": 0, "mix": 45}},
  {"name": "Bathroom Mirror", "values": {"how": 1, "takes": 1.5, "pace": 0, "place1": 1, "machine": 0, "wear": 15, "mix": 40, "keepTime": 1}},
  {"name": "Coat Cupboard", "values": {"how": 1, "takes": 2, "pace": 0, "place1": 2, "mic": 2, "machine": 1, "wear": 40, "mix": 70}},
  {"name": "Choir in the Water Tank", "values": {"takes": 18, "place1": 6, "key": 3, "chord": 4, "balance": 70, "splice": 80, "machine": 0}},
  {"name": "Fridge Organ", "values": {"takes": 14, "place1": 9, "key": 10, "chord": 1, "balance": 75, "seconds": 4, "splice": 50}},
  {"name": "Moving House", "values": {"takes": 20, "place1": 0, "place2": 5, "route": 1, "balance": 60, "splice": 70}},
  {"name": "Through the Wall", "values": {"takes": 16, "place1": 1, "place2": 8, "route": 3, "balance": 60, "wander": 20}},
  {"name": "The Walls Are Closing In", "values": {"takes": 20, "place1": 8, "creep": 1.5, "balance": 65, "splice": 60}},
  {"name": "Turn the Tape Over", "values": {"takes": 10, "place1": 3, "turnOver": 1, "balance": 60, "seconds": 5}},
  {"name": "Whisper Down the Line", "values": {"takes": 8, "speaker": 3, "mic": 3, "machine": 3, "wear": 70, "place1": 7, "balance": 20, "seconds": 4}},
  {"name": "You Have One Old Message", "values": {"takes": 12, "speaker": 2, "mic": 4, "machine": 4, "wear": 80, "balance": 35, "end": 2}},
  {"name": "One Bar, Again", "values": {"sync": 7, "takes": 8, "splice": 0, "keepTime": 1, "place1": 1, "balance": 70, "end": 1, "key": 5, "chord": 5}},
  {"name": "Four Bars of Fog", "values": {"sync": 9, "takes": 12, "splice": 100, "place1": 4, "balance": 70, "key": 8, "chord": 3, "machine": 2, "wear": 40}},
  {"name": "Drums in a Tuned Shed", "values": {"how": 1, "takes": 6, "pace": 0, "keepTime": 1, "place1": 2, "key": 6, "chord": 2, "balance": 80, "mix": 50, "wear": 10}},
  {"name": "Chord Made of Tiles", "values": {"how": 1, "takes": 12, "pace": 0, "keepTime": 1, "place1": 1, "key": 5, "chord": 6, "balance": 85, "mix": 60, "machine": 0}},
  {"name": "Straight to the Drone", "values": {"takes": 32, "pace": 0, "place1": 4, "key": 10, "chord": 2, "balance": 75, "seconds": 10, "wear": 15}},
  {"name": "Stairs, Up and Down", "values": {"takes": 9, "place1": 3, "end": 2, "splice": 70, "balance": 55, "mic": 2}},
  {"name": "Unsteady Engineer", "values": {"takes": 18, "wander": 85, "wear": 85, "machine": 5, "balance": 50, "creep": -0.6, "place1": 8}},
  {"name": "Nobody Touch Anything", "values": {"takes": 32, "balance": 0, "wear": 0, "machine": 7, "place1": 0, "splice": 0}},
  {"name": "The Furniture Hums", "values": {"how": 1, "takes": 20, "pace": 1, "place1": 6, "speaker": 7, "mic": 6, "balance": 70, "seconds": 3, "splice": 100, "mix": 70, "key": 1, "chord": 3}}
];
