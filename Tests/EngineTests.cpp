// Does the sound do what the piece does? No host, no window.
#include "PluginProcessor.h"
#include <iostream>
using namespace again;
static int bad = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  WRONG ") << what << std::endl; if (! ok) ++bad; }

struct Head : juce::AudioPlayHead
{
    bool playing = true; double ppq = 0, bpm = 120;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (playing); p.setBpm (bpm); p.setPpqPosition (ppq); p.setTimeSignature (TimeSignature {}); return p; }
};
static juce::AudioBuffer<float> talk (double sr, double seconds)   // something like speech: buzzy syllables at moving pitches, with gaps
{
    juce::AudioBuffer<float> b (2, (int) (sr * seconds)); std::minstd_rand rng (3); double ph = 0; float a = 0, c = 0;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / sr, s = std::fmod (t, 0.28) / 0.28, f = 120 + 45 * std::sin (t * 2.1) + 20 * std::sin (t * 9);
        ph += f / sr; const float saw = (float) (2 * (ph - std::floor (ph)) - 1), n = (float) rng() / 2147483647.0f * 2 - 1;
        const float e = s < 0.7 ? (float) std::sin (s / 0.7 * 3.14159) : 0.0f, x = (saw * 0.7f + n * 0.15f) * e;
        a += (x - a) * 0.25f; c += (a - c) * 0.6f; b.setSample (0, i, c * 0.5f); b.setSample (1, i, c * 0.5f);
    }
    return b;
}
static float level (const std::vector<float>& v) { double s = 0; for (float x : v) s += x * x; return (float) std::sqrt (s / (double) v.size()); }
// How much of the sound sits in its 40 strongest places: near 0 for speech, near 1 for a drone.
static float narrow (const std::vector<float>& v)
{
    Fourier f; Spectrum s; const int o = Fourier::orderFor (v.size()); f.forward (v.data(), v.size(), o, s);
    std::vector<double> p (s.size() / 16 + 1, 0.0); double all = 0; for (size_t i = 0; i < s.size(); ++i) { const double q = std::norm (s[i]); p[i / 16] += q; all += q; }
    std::sort (p.rbegin(), p.rend()); double t = 0; for (size_t i = 0; i < 40; ++i) t += p[i]; return (float) (t / all);
}
struct Rig
{
    AgainProcessor p; Head head; double sr; juce::MidiBuffer midi;
    explicit Rig (double rate = 48000, bool offline = true, int preset = 0) : sr (rate) { p.setPlayHead (&head); p.setNonRealtime (offline); p.setPlayConfigDetails (2, 2, sr, 512); p.loadPreset (preset); p.prepareToPlay (sr, 512); }
    juce::AudioBuffer<float> run (juce::AudioBuffer<float> b, int block = 512)
    {
        for (int at = 0; at < b.getNumSamples(); at += block)
        {
            const int n = std::min (block, b.getNumSamples() - at); juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, at, n);
            p.processBlock (v, midi); if (head.playing) head.ppq += n / sr * head.bpm / 60;
        }
        return b;
    }
    juce::AudioBuffer<float> quiet (double seconds) { juce::AudioBuffer<float> b (2, (int) (sr * seconds)); b.clear(); return run (b); }
};
static bool sane (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.6f) return false; return true; }
static float db (float x) { return juce::Decibels::gainToDecibels (x); }

static void rooms()
{
    std::cout << "Rooms\n"; Responses r; r.prepare (48000);
    Sound s; s.machine = 7; s.balance = 0; s.spread = 0; s.room[0] = { 1, 2.0f, 2.6f, 2.4f, 0.0f, 0.1f, 0.1f, 0.9f, 0.1f };
    const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto h = r.forTake (s, 1); const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
    check (ms < 500, "a room takes " + juce::String (juce::roundToInt (ms)) + " ms to build");
    Fourier f; Spectrum H; f.forward ((*h)[0].data(), (*h)[0].size(), 18, H); const float df = 48000.0f / (1 << 18);
    float best = 0, at = 0; for (float x = 76; x < 96; x += df) { const float m = std::norm (H[(size_t) (x / df)]); if (m > best) { best = m; at = x; } }
    check (std::abs (at - 343.0f / 4) < 1.0f, "a 2 m wide room rings at " + juce::String (at, 1) + " Hz (343 / 4 = 85.8)");
    // Dying away: Schroeder's backwards sum, on the whole response
    for (int place : { 0, 1, 5, 9 })
    {
        const auto& p = placeOf (place); Sound q = s; q.room[0] = { place, p.w, p.d, p.h, 0.3f, 0.22f, 0.35f, 0.72f, 0.62f }; const auto& v = (*r.forTake (q, 1))[0];
        std::vector<double> e (v.size() + 1, 0.0); for (size_t i = v.size(); i-- > 0;) e[i] = e[i + 1] + v[i] * v[i];
        size_t a = 0, b = 0; while (a < v.size() && e[a] > e[0] * 0.316) ++a; while (b < v.size() && e[b] > e[0] * 0.00316) ++b;
        const float got = (float) (b - a) / 48000 * 3, want = Responses::ringTime (q.room[0], 700);
        check (got > want * 0.55f && got < want * 1.8f, juce::String (p.name) + " dies away in " + juce::String (got, 2) + " s (asked for about " + juce::String (want, 2) + ")");
    }
    RoomSpec t = Responses::tuned (s.room[0], [&] { Sound k = s; k.key = 1; k.chord = 0; return k; }());
    check (std::abs (nearestChordNote (hzToMidi (wallHz (t.w)), 1, 0) - hzToMidi (wallHz (t.w))) < 0.01f && std::abs (t.w - 2.0f) < 0.3f, "tuning to C major moves a 2 m wall to " + juce::String (t.w, 2) + " m, which is " + juce::String (noteName (wallHz (t.w))));
}
static void takes()
{
    std::cout << "Takes\n"; Rig g; g.p.setParameter ("takes", 32); g.p.setParameter ("pace", 0);
    const auto said = talk (48000, 6); const auto t0 = juce::Time::getMillisecondCounterHiRes();
    auto out = g.run (said); out = g.quiet (1); const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
    check (g.p.engine.state.load() == State::playing, "hearing something started the tape, and it is now going round");
    check (g.p.engine.made.load() == 32, "32 takes of 6 s made in " + juce::String (ms / 1000, 1) + " s");
    std::vector<float> n; float lo = 9, hi = 0; juce::String line;
    for (int k : { 0, 1, 2, 4, 8, 16, 32 }) { const auto t = g.p.engine.take (k); n.push_back (narrow (t->audio[0])); const float l = level (t->audio[0]); lo = std::min (lo, l); hi = std::max (hi, l); line << k << ": " << juce::String (n.back(), 2) << " (" << juce::String (juce::roundToInt (db (l))) << " dB)  "; }
    std::cout << "        narrowness by take  " << line << "\n";
    check (n[6] > 0.6f && n[6] > n[0] * 1.8f, "by take 32 the room has taken over"); check (n[1] < n[6] * 0.75f && n[4] > n[1] && n[6] > n[4], "and it happened gradually");
    check (hi / lo < 5, "no take is much louder than another");
    juce::String notes; for (float f : g.p.engine.take (32)->notes) notes << noteName (f) << " " << juce::String (juce::roundToInt (f)) << " Hz  "; std::cout << "        the room is singing " << notes << "\n";
    const auto& a = g.p.engine.take (32)->audio[0]; float usual = 0; for (size_t i = 1; i < a.size(); ++i) usual = std::max (usual, std::abs (a[i] - a[i - 1])); const float jump = std::abs (a[0] - a.back());
    check (jump <= usual * 1.2f, "the loop joins up"); check (sane (g.quiet (13)), "it plays without trouble");
}
static void tuned()
{
    std::cout << "Tuned rooms\n";
    for (int preset : { 5, 6, 17 })
    {
        Rig g (48000, true, preset); g.p.setParameter ("seconds", 4); g.run (talk (48000, 4.1)); g.quiet (0.5); const int last = (int) g.p.value ("takes"); const auto t = g.p.engine.take (last); juce::String line; float worst = 0;
        for (float f : t->notes) { const float m = hzToMidi (f); worst = std::max (worst, std::abs (m - nearestChordNote (m, (int) g.p.value ("key"), (int) g.p.value ("chord")))); line << " " << noteName (f); }
        check (worst < 0.45f, juce::String (factoryPresets()[(size_t) preset].name) + ", take " + juce::String (last) + " sings" + line + ", within " + juce::String (worst, 2) + " semitones of its chord");
    }
}
static void walking()
{
    std::cout << "Walking through takes\n";
    check (walk (0.2, 12, 1, 1, AtEnd::stay, 0.3f).centre() == 1.0f, "first time round is take 1"); check (std::abs (walk (5.0, 12, 1, 1, AtEnd::stay, 0.3f).centre() - 6) < 0.01f, "sixth time round is take 6");
    check (walk (99, 12, 1, 1, AtEnd::stay, 0.3f).centre() == 12.0f, "it stays at the last"); check (walk (12, 12, 1, 1, AtEnd::startAgain, 0).centre() == 1.0f, "or starts again");
    check (walk (12, 12, 1, 1, AtEnd::walkBack, 0).centre() == 11.0f, "or walks back"); check (std::abs (walk (0, 2.5f, 0, 0, AtEnd::stay, 0).centre() - 2.5f) < 0.001f, "half a take is between two");
    Rig g; g.p.setParameter ("seconds", 1); g.p.setParameter ("takes", 4); g.run (talk (48000, 1.02)); g.quiet (2.4);
    check (std::abs (g.p.engine.heard.load() - 3) < 0.6f, "after 2.4 more seconds of a 1 s passage, take " + juce::String (g.p.engine.heard.load(), 1));
}
static void bouncing()
{
    std::cout << "Bouncing\n";
    for (int preset : { 0, 3, 9 })
    {
        const auto once = [&] { Rig g (44100, true, preset); g.p.setParameter ("seconds", 1.5f); return g.run (talk (44100, 6)); }; const auto a = once(), b = once(); float d = 0;
        for (int i = 0; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i)));
        check (d < 1.0e-4f, juce::String (factoryPresets()[(size_t) preset].name) + " bounces the same twice (difference " + juce::String (d, 6) + ")");
    }
}
static void live()
{
    std::cout << "Live\n"; Rig g; g.p.setParameter ("how", 1); g.p.setParameter ("pace", 0); g.p.setParameter ("takes", 0); g.p.setParameter ("wear", 0); g.p.setParameter ("machine", 7);
    const auto in = talk (48000, 2); auto out = g.run (in); float d = 0; for (int i = 48000; i < 96000; ++i) d = std::max (d, std::abs (out.getSample (0, i) - in.getSample (0, i)));
    check (d < 0.01f, "no takes is no change (difference " + juce::String (d, 4) + ")");
    for (float t : { 1.0f, 8.0f, 24.0f }) { g.p.setParameter ("takes", t); out = g.run (in); out = g.run (in); check (sane (out) && out.getRMSLevel (0, 0, 96000) > in.getRMSLevel (0, 0, 96000) * 0.2f, juce::String (t) + " takes: " + juce::String (db (out.getRMSLevel (0, 0, 96000) / in.getRMSLevel (0, 0, 96000)), 1) + " dB against the input"); }
}
static void instep()
{
    std::cout << "In step with the song\n"; Rig g; g.p.setParameter ("sync", 7); g.p.setParameter ("catch", 0); g.quiet (0.02); g.head.ppq = 1.3; g.p.setParameter ("record", 1); g.quiet (0.2);
    check (g.p.engine.state.load() == State::waiting, "it waits for the bar"); auto b = talk (48000, 3.5); g.run (b);
    check (g.p.engine.state.load() == State::playing && g.p.engine.take (0) && std::abs ((int) g.p.engine.take (0)->audio[0].size() - 96000) < 3, "and records exactly one bar");
    g.quiet (7.7); const double beat = std::fmod (g.head.ppq, 4.0) / 4; check (std::abs (g.p.engine.position.load() - beat) < 0.01, "and is still in step four bars later");
    g.head.playing = false; g.quiet (1); check (! g.p.engine.rolling.load() && g.quiet (0.5).getMagnitude (0, 24000) < 1e-4f, "it stops when the song stops");
}
static int share = 0, shares = 1;
static void allPresets()
{
    std::cout << "Presets\n";
    for (int i = share; i < (int) factoryPresets().size(); i += shares)
    {
        Rig g (48000, true, i); g.p.setParameter ("seconds", 2); g.head.ppq = 0; const auto a = g.run (talk (48000, 4.2)), b = g.quiet (6); const float l = std::max (a.getRMSLevel (0, 100000, 90000), b.getRMSLevel (0, 0, 96000));
        check (sane (a) && sane (b) && l > 0.004f, juce::String (factoryPresets()[(size_t) i].name).paddedRight (' ', 26) + juce::String (juce::roundToInt (db (l))) + " dB, peak " + juce::String (std::max (a.getMagnitude (0, 200000), b.getMagnitude (0, 280000)), 2));
    }
}
static void realtime()
{
    std::cout << "In real time\n";
    for (int preset : { 0, 16 })
    {
        Rig g (48000, false, preset); g.p.setParameter ("seconds", 1); const auto in = talk (48000, 6); juce::AudioBuffer<float> b (in); double worst = 0, sum = 0; int n = 0;
        for (int at = 0; at + 256 <= b.getNumSamples(); at += 256)
        {
            juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, at, 256); const auto t = juce::Time::getMillisecondCounterHiRes(); g.p.processBlock (v, g.midi); const double ms = juce::Time::getMillisecondCounterHiRes() - t;
            worst = std::max (worst, ms); sum += ms; ++n; juce::Thread::sleep (3); if (at % 25600 == 0) { g.p.setParameter ("width1", 2.0f + (float) (at % 7)); g.p.setParameter ("micX1", (float) (at / 256 % 90)); }
        }
        check (sane (b) && sum / n < 1.0, juce::String (factoryPresets()[(size_t) preset].name) + ": " + juce::String (sum / n / 5.333 * 100, 1) + "% of one core, worst block " + juce::String (worst, 2) + " of 5.33 ms");
    }
}
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init; const juce::String only (argc > 1 ? argv[1] : ""); if (argc > 3) { share = std::atoi (argv[2]); shares = std::atoi (argv[3]); }
    const std::pair<const char*, void (*)()> all[] { { "rooms", rooms }, { "takes", takes }, { "tuned", tuned }, { "walking", walking }, { "bouncing", bouncing }, { "live", live }, { "instep", instep }, { "presets", allPresets }, { "realtime", realtime } };
    for (const auto& [name, f] : all) if (only.isEmpty() || only == name) f();
    std::cout << (bad ? juce::String (bad) + " wrong" : juce::String ("All good")) << std::endl; return bad ? 1 : 0;
}
