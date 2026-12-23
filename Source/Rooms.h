// The places, the equipment and the notes. Plain tables; the sums are in RoomResponse.cpp.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace again
{
constexpr int kMaxTakes = 32;
constexpr float kSpeedOfSound = 343.0f;

struct Place
{
    const char* name; const char* blurb;
    float w, d, h;                    // metres: across, back, up
    std::array<float, 8> ring;        // seconds to die away by 60 dB, at 63 Hz to 8 kHz, at the size above
};

inline const std::vector<Place>& places()
{
    static const std::vector<Place> p {
        { "Living Room",   "A rug, a lamp, a sofa. Where these things usually start.", 4.2f, 5.3f, 2.6f, { 0.80f, 0.70f, 0.58f, 0.50f, 0.46f, 0.42f, 0.38f, 0.30f } },
        { "Bathroom",      "Tiles. Everybody sounds good in here.",                    2.0f, 2.6f, 2.4f, { 0.90f, 1.00f, 1.15f, 1.25f, 1.20f, 1.05f, 0.80f, 0.50f } },
        { "Wardrobe",      "Coats on all sides. Very close, very dead.",               1.1f, 0.7f, 2.0f, { 0.34f, 0.28f, 0.20f, 0.15f, 0.12f, 0.10f, 0.08f, 0.06f } },
        { "Stairwell",     "Tall, bare and concrete. Echoes go up and come back.",     2.6f, 5.2f, 13.0f, { 2.6f, 2.8f, 2.9f, 2.7f, 2.4f, 1.9f, 1.3f, 0.7f } },
        { "Swimming Pool", "Out of hours. Wet, wide and splashy.",                     12.0f, 25.0f, 6.0f, { 3.0f, 3.4f, 3.8f, 3.8f, 3.4f, 2.7f, 1.7f, 0.8f } },
        { "Cathedral",     "Takes a while to finish what it was saying.",              22.0f, 55.0f, 24.0f, { 4.4f, 4.5f, 4.4f, 4.2f, 3.8f, 3.0f, 1.8f, 0.8f } },
        { "Water Tank",    "Empty steel. Rings for as long as you let it.",            4.0f, 4.6f, 6.0f, { 3.2f, 3.8f, 4.3f, 4.5f, 4.3f, 3.7f, 2.6f, 1.4f } },
        { "Parked Car",    "Windows up. Boomy, stuffy, private.",                      1.4f, 2.5f, 1.15f, { 0.30f, 0.24f, 0.16f, 0.11f, 0.09f, 0.08f, 0.07f, 0.05f } },
        { "Bunker",        "Long, low, bare. A few notes it really likes.",            3.0f, 7.4f, 2.3f, { 2.2f, 2.3f, 2.1f, 1.8f, 1.5f, 1.2f, 0.8f, 0.45f } },
        { "Fridge",        "Someone has taken the shelves out.",                       0.56f, 0.52f, 1.3f, { 0.30f, 0.34f, 0.36f, 0.36f, 0.32f, 0.26f, 0.18f, 0.10f } } };
    return p;
}
inline const Place& placeOf (int i) { return places()[(size_t) std::clamp (i, 0, (int) places().size() - 1)]; }

// What one trip through the thing does to the tone, in dB at 31 Hz to 16 kHz. It happens on every take, so small numbers matter.
struct Gear { const char* name; const char* blurb; std::array<float, 10> tone; };

inline const std::vector<Gear>& speakers()
{   //                                                                                     31   63  125  250  500   1k   2k   4k   8k  16k
    static const std::vector<Gear> s {
        { "Hi-Fi Cabinet",    "Honest, near enough.",                                { { -9,  -3,   0,   0,   0,   0,   0,   0,  -1,  -4 } } },
        { "Guitar Amp",       "Thick in the middle, nothing on top.",                { { -18, -8,  -1,   1,   0,   0,   2,   1,  -9, -24 } } },
        { "Kitchen Radio",    "Boxy, with crumbs in it.",                            { { -28, -18, -7,   0,   2,   1,   0,  -2,  -8, -18 } } },
        { "Telephone",        "Only the part of you that says words.",               { { -40, -32, -20, -7,   0,   2,   3,  -2, -20, -40 } } },
        { "Subwoofer",        "Only the part of you that moves furniture.",          { { -1,   2,   1,  -3,  -8, -14, -20, -26, -32, -40 } } },
        { "Megaphone",        "Attention please.",                                   { { -40, -30, -18, -8,  -1,   3,   3,  -1, -10, -26 } } },
        { "Baby Monitor",     "Thin and worried.",                                   { { -36, -26, -14, -5,   0,   1,   1,   2,  -6, -22 } } },
        { "Bone Conductor",   "Bolted to the wall. The wall does the rest.",         { { -12, -6,  -2,   3,   1,  -2,  -3,  -6, -14, -26 } } } };
    return s;
}
inline const std::vector<Gear>& microphones()
{
    static const std::vector<Gear> m {
        { "Good Condenser",   "Hears everything, including the fridge.",             { { -4,  -1,   0,   0,   0,   0,   0,   1,   1,  -2 } } },
        { "Reporter's Mic",   "Dropped twice. Still works.",                         { { -14, -7,  -3,   0,   0,   0,   1,   3,  -2, -12 } } },
        { "Old Ribbon",       "Warm, and a little sleepy.",                          { { -5,   0,   1,   1,   0,   0,  -1,  -3,  -7, -15 } } },
        { "Carbon Button",    "From inside a 1930s telephone.",                      { { -36, -28, -16, -5,   0,   2,   4,   0, -16, -34 } } },
        { "Phone in a Pocket","Recorded by accident.",                               { { -16, -8,  -2,   2,   2,   0,  -4,  -8, -14, -24 } } },
        { "Toy Microphone",   "Pink. Has a button that does applause.",              { { -32, -22, -12, -4,   0,   1,   4,   2,  -6, -20 } } },
        { "Contact Mic",      "Taped to the wallpaper.",                             { { -10, -3,   1,   2,   0,  -3,  -2,   1,  -4, -14 } } } };
    return m;
}

struct Machine { const char* name; const char* blurb; std::array<float, 10> tone; float drive, hissDb, wowMs, flutterMs; int bits; };
inline const std::vector<Machine>& machines()
{
    static const std::vector<Machine> m {
        { "Studio Reel-to-Reel", "Big, heavy, serviced last week.",         { { -2,   1,   1,   0,   0,   0,   0,   0,  -1,  -3 } }, 0.8f, -66, 0.10f, 0.010f, 0 },
        { "Portable Reel",       "Goes round, more or less evenly.",        { { -8,  -1,   1,   0,   0,   0,   0,  -1,  -3, -10 } }, 1.3f, -54, 0.45f, 0.035f, 0 },
        { "Cassette Deck",       "Hiss, warmth, a bit of chewing.",         { { -6,   0,   1,   0,   0,   0,   0,  -1,  -4, -14 } }, 1.6f, -48, 0.60f, 0.060f, 0 },
        { "Dictaphone",          "Memo to self.",                           { { -34, -22, -10, -2,   1,   2,   1,  -2, -14, -34 } }, 2.4f, -42, 1.10f, 0.120f, 0 },
        { "Answering Machine",   "You have one new message.",               { { -30, -20, -8,  -1,   1,   1,   0,  -4, -18, -36 } }, 2.0f, -44, 0.80f, 0.080f, 9 },
        { "Wire Recorder",       "1947. Do not let go of the wire.",        { { -20, -10, -3,   0,   1,   1,   0,  -5, -14, -28 } }, 2.0f, -42, 0.90f, 0.180f, 0 },
        { "Early Sampler",       "Twelve bits, which was plenty.",          { { -3,   0,   0,   0,   0,   0,   0,   0,  -3, -12 } }, 0.6f, -70, 0.0f,  0.0f,   12 },
        { "Perfect Machine",     "Adds nothing. Slightly boring to talk to.", { { 0,  0,   0,   0,   0,   0,   0,   0,   0,   0 } }, 0.0f, -200, 0.0f,  0.0f,  0 } };
    return m;
}

// ---- notes
struct Chord { const char* name; std::vector<int> steps; };
inline const std::vector<Chord>& chords()
{
    static const std::vector<Chord> c {
        { "Major", { 0, 4, 7 } }, { "Minor", { 0, 3, 7 } }, { "Fifths", { 0, 7 } }, { "Sus 4", { 0, 5, 7 } }, { "Major 7", { 0, 4, 7, 11 } },
        { "Minor 7", { 0, 3, 7, 10 } }, { "Minor 9", { 0, 2, 3, 7, 10 } }, { "Pentatonic", { 0, 2, 4, 7, 9 } }, { "Whole Tone", { 0, 2, 4, 6, 8, 10 } }, { "One Note", { 0 } } };
    return c;
}
inline float hzToMidi (float hz) { return 69.0f + 12.0f * std::log2 (std::max (1.0f, hz) / 440.0f); }
inline float midiToHz (float m) { return 440.0f * std::pow (2.0f, (m - 69.0f) / 12.0f); }
inline std::string noteName (float hz)
{
    static const char* n[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = (int) std::lround (hzToMidi (hz));
    return std::string (n[((m % 12) + 12) % 12]) + std::to_string ((int) std::floor (m / 12.0) - 1);
}
// How far, in semitones, from the nearest note of the chord. key: 0 is off, 1 is C.
inline float nearestChordNote (float midi, int key, int chord)
{
    float best = 1.0e9f;
    for (int s : chords()[(size_t) std::clamp (chord, 0, (int) chords().size() - 1)].steps)
    {
        const float target = (float) (key - 1 + s), n = target + 12.0f * std::round ((midi - target) / 12.0f);
        if (std::abs (n - midi) < std::abs (best - midi)) best = n;
    }
    return best;
}
inline float wallHz (float metres) { return kSpeedOfSound / (2.0f * std::max (0.05f, metres)); }
// A wall moved to where its own note belongs to the chord.
inline float tunedWall (float metres, int key, int chord)
{
    if (key <= 0) return metres;
    return kSpeedOfSound / (2.0f * midiToHz (nearestChordNote (hzToMidi (wallHz (metres)), key, chord)));
}

struct RoomSpec
{
    int place = 0; float w = 4.2f, d = 5.3f, h = 2.6f, furniture = 0.3f;
    float sx = 0.22f, sy = 0.35f, mx = 0.72f, my = 0.62f;   // where the speaker and microphone are, 0 to 1 across and back
    bool operator== (const RoomSpec& o) const { return place == o.place && w == o.w && d == o.d && h == o.h && furniture == o.furniture && sx == o.sx && sy == o.sy && mx == o.mx && my == o.my; }
};
enum class Route { stay, drift, halfway, alternate, bothOpen };
inline float roomTwoShare (Route r, int take, float takes)   // how much of take number `take` is recorded in room 2
{
    switch (r)
    {
        case Route::stay:      return 0.0f;
        case Route::drift:     return takes <= 1.0f ? 0.5f : std::clamp ((float) (take - 1) / std::max (1.0f, std::ceil (takes) - 1.0f), 0.0f, 1.0f);
        case Route::halfway:   return (float) take > std::ceil (takes) * 0.5f ? 1.0f : 0.0f;
        case Route::alternate: return take % 2 == 0 ? 1.0f : 0.0f;
        case Route::bothOpen:  return 0.5f;
    }
    return 0.0f;
}

// Everything that decides what a take sounds like.
struct Sound
{
    std::array<RoomSpec, 2> room;
    Route route = Route::stay; float routeTakes = 12;   // the journey is spread over this many takes
    int speaker = 0, mic = 0, machine = 1, key = 0, chord = 0;
    float wear = 0.25f, balance = 0.5f, creep = 0, wander = 0, spread = 0.7f;
    bool keepTime = false, turnOver = false;
    bool operator== (const Sound& o) const
    {
        return room == o.room && route == o.route && (route == Route::stay || routeTakes == o.routeTakes) && speaker == o.speaker && mic == o.mic && machine == o.machine
            && key == o.key && chord == o.chord && wear == o.wear && balance == o.balance && creep == o.creep && wander == o.wander && spread == o.spread
            && keepTime == o.keepTime && turnOver == o.turnOver;
    }
};
} // namespace again
