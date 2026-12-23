// Makes takes with the plugin's engine, for site/engine.js to be compared with:  Reference <folder>
#include "TapeEngine.h"
#include <iostream>
int main (int, char** argv)
{
    using namespace again; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); dir.createDirectory(); constexpr double sr = 48000;
    juce::AudioBuffer<float> in (2, (int) (sr * 2)); juce::Random r (3); double ph = 0;
    for (int i = 0; i < in.getNumSamples(); ++i) { const double t = i / sr, e = std::exp (-6 * std::fmod (t, 0.4)); ph += (110 + 60 * std::floor (t / 0.4)) / sr; for (int c = 0; c < 2; ++c) in.setSample (c, i, (float) (0.3 * e * (2 * (ph - std::floor (ph)) - 1) + 0.03 * e * (r.nextFloat() - 0.5f))); }
    // The same six as in parity.mjs
    for (int k = 0; k < 6; ++k)
    {
        Sound s; s.room[1] = { 1, 2.0f, 2.6f, 2.4f, 0.3f, 0.22f, 0.35f, 0.48f, 0.52f }; s.room[0].mx = 0.48f; s.room[0].my = 0.52f;
        if (k == 1) { s.room[0] = { 6, 4.0f, 4.6f, 6.0f, 0.3f, 0.22f, 0.35f, 0.48f, 0.52f }; s.key = 3; s.chord = 4; s.balance = 0.7f; s.machine = 0; }
        if (k == 2) { s.route = Route::drift; s.machine = 2; s.wear = 0.8f; s.speaker = 3; }
        if (k == 3) { s.creep = 1.5f; s.wander = 0.6f; s.room[0] = { 9, 0.56f, 0.52f, 1.3f, 0.1f, 0.3f, 0.35f, 0.7f, 0.6f }; }
        if (k == 4) { s.keepTime = true; s.turnOver = true; s.balance = 0; s.mic = 4; s.spread = 0.2f; }
        if (k == 5) { s.room[0] = { 5, 22, 55, 24, 0.6f, 0.22f, 0.35f, 0.48f, 0.52f }; s.machine = 6; s.route = Route::alternate; }
        TapeEngine e ([&] { Request q; q.sound = s; q.takes = 8; return q; }); e.prepare (sr, 512); e.loadPassage (in, sr);
        for (int i = 0; i < 6000 && e.take (8) == nullptr; ++i) juce::Thread::sleep (10);
        for (int t : { 0, 1, 4, 8 })
        {
            const auto take = e.take (t); if (! take) { std::cout << "no take\n"; return 1; }
            juce::FileOutputStream f (dir.getChildFile (juce::String (k) + "-" + juce::String (t) + ".f32")); f.setPosition (0); f.truncate(); for (const auto& c : take->audio) f.write (c.data(), c.size() * sizeof (float));
        }
    }
    return 0;
}
