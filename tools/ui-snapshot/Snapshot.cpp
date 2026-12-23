// Draws the real editor to PNGs without a window:  Snapshot <folder> [preset[:take[:scale]] ...]
#include "PluginEditor.h"
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "."); dir.createDirectory();
    for (int k = 2; k < juce::jmax (3, argc); ++k)
    {
        const auto w = juce::StringArray::fromTokens (argc > k ? argv[k] : "0", ":", ""); const int preset = w[0].getIntValue(), take = w.size() > 1 ? w[1].getIntValue() : -1; const float scale = w.size() > 2 ? w[2].getFloatValue() : 1.5f;
        AgainProcessor p; p.setNonRealtime (true); p.setPlayConfigDetails (2, 2, 48000, 512); p.loadPreset (preset); p.prepareToPlay (48000, 512); juce::MidiBuffer m; double ph = 0;
        const auto run = [&] (double secs, bool sound) { for (int at = 0; at < secs * 48000; at += 512) { juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const double t = (at + i) / 48000.0; ph += (140 + 40 * std::sin (t * 3)) / 48000; const float v = sound ? (float) (0.5 * (2 * (ph - std::floor (ph)) - 1) * std::pow (std::abs (std::sin (t * 7)), 2)) : 0; b.setSample (0, i, v); b.setSample (1, i, v); } p.processBlock (b, m); } };
        AgainEditor e (p);
        if (take >= 0) { p.setParameter ("seconds", 2); run (2.6, true); p.engine.jumpTo = (float) take; run (0.9, p.value ("how") > 0.5f); }
        for (int i = 0; i < 90; ++i) e.house.scene.tick (1.0 / 30);
        const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, scale); const auto f = dir.getChildFile ("ui" + juce::String (preset) + "-" + juce::String (take) + ".png"); f.deleteFile(); juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out);
    }
    return 0;
}
