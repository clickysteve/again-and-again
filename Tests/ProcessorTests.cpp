// Saving, loading, layouts, files, and the picture.
#include "PluginEditor.h"
#include <iostream>
static int bad = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  WRONG ") << what << std::endl; if (! ok) ++bad; }
static void play (AgainProcessor& p, double secs, float loud, double sr = 48000)
{
    juce::MidiBuffer m; double ph = 0; const int ch = juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
    for (int at = 0; at < secs * sr; at += 512) { juce::AudioBuffer<float> b (ch, 512); for (int i = 0; i < 512; ++i) { ph += 173 / sr; for (int c = 0; c < ch; ++c) b.setSample (c, i, loud * (float) std::sin (ph * 6.283)); } p.processBlock (b, m); }
}
static juce::MouseEvent mouse (juce::Component& c, juce::Point<float> at, juce::Point<float> from)
{ return { juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), from, juce::Time::getCurrentTime(), 1, at != from }; }
static void drag (RoomScene& s, juce::Point<float> a, juce::Point<float> b) { s.mouseDown (mouse (s, a, a)); s.mouseDrag (mouse (s, b, a)); s.mouseUp (mouse (s, b, a)); }

int main()
{
    const juce::ScopedJuceInitialiser_GUI init; const auto temp = juce::File::createTempFile ("again"); temp.createDirectory(); Shelves::presets() = temp.getChildFile ("presets");
    const auto ready = [] (AgainProcessor& p, double sr = 48000) { p.setNonRealtime (true); p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); };
    std::cout << "Projects\n";
    juce::MemoryBlock saved;
    { AgainProcessor p; ready (p); p.setParameter ("seconds", 1); p.setParameter ("takes", 3); p.setParameter ("width1", 7.5f); play (p, 1.6, 0.4f); check (p.engine.take (3) != nullptr, "a take is made"); p.getStateInformation (saved); check (saved.getSize() < 400000, "a 1 s passage adds up to a " + juce::String (saved.getSize() / 1024) + " KB project"); }
    for (double sr : { 48000.0, 44100.0, 96000.0 })
    {
        AgainProcessor p; p.setStateInformation (saved.getData(), (int) saved.getSize()); ready (p, sr); play (p, 0.2, 0, sr); const auto t = p.engine.take (0);
        check (t && std::abs ((double) t->audio[0].size() / sr - 1.0) < 0.001 && std::abs (p.value ("width1") - 7.5f) < 0.01f, "opened at " + juce::String (sr / 1000, 1) + " kHz, the passage and settings are still there");
        check (p.engine.take (3) != nullptr && ! p.engine.rolling.load(), "its takes are made again, and it waits for the song");
    }
    { AgainProcessor p; ready (p); play (p, 0.1, 0); p.setStateInformation (saved.getData(), (int) saved.getSize()); AgainProcessor blank; juce::MemoryBlock none; blank.getStateInformation (none); p.setStateInformation (none.getData(), (int) none.getSize()); play (p, 0.1, 0); check (p.engine.take (0) == nullptr, "opening an empty project empties the tape"); p.setStateInformation ("rubbish", 7); check (true, "rubbish is ignored"); }
    std::cout << "Changes of rate\n";
    { AgainProcessor p; ready (p, 44100); p.setParameter ("seconds", 1); play (p, 1.4, 0.4f, 44100); p.releaseResources(); p.prepareToPlay (88200, 512); play (p, 0.3, 0, 88200); const auto t = p.engine.take (0); check (t && std::abs ((int) t->audio[0].size() - 88200) < 4, "a passage survives going from 44.1 to 88.2 kHz"); }
    std::cout << "Layouts\n";
    for (auto [in, out] : { std::pair { 1, 1 }, { 1, 2 }, { 2, 2 } })
    {
        AgainProcessor p; juce::AudioProcessor::BusesLayout l; l.inputBuses.add (in == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo()); l.outputBuses.add (out == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
        const bool ok = p.setBusesLayout (l); p.setNonRealtime (true); p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512); p.setParameter ("seconds", 0.5f); play (p, 1, 0.4f); check (ok && p.engine.take (1), juce::String (in) + " in, " + juce::String (out) + " out");
    }
    std::cout << "Presets\n";
    { AgainProcessor p; p.loadPreset (5); check (juce::roundToInt (p.value ("place1")) == 6 && std::abs (p.value ("height1") - 6) < 0.01f, "a preset's room is the size of its place"); p.setParameter ("wear", 61); check (p.savePreset ("Mine") && AgainProcessor::savedPresets().contains ("Mine"), "saved"); p.loadPreset (0); check (std::abs (p.value ("wear") - 25) < 0.1f, "defaults come back"); check (p.loadSavedPreset ("Mine") && std::abs (p.value ("wear") - 61) < 0.1f && juce::roundToInt (p.value ("place1")) == 6, "and so does mine"); check (! p.savePreset ("  ..  "), "a name of dots is refused"); }
    std::cout << "Files\n";
    { AgainProcessor p; ready (p); p.setParameter ("seconds", 1); p.setParameter ("takes", 2); play (p, 1.5, 0.4f); const auto f = temp.getChildFile ("take.wav"); check (p.saveTake (2, f) && f.getSize() > 250000, "a take is saved as a WAV"); check (p.loadSound (f), "and dropped back in"); play (p, 0.3, 0); check (p.engine.rolling.load(), "it plays straight away, with the song stopped"); const auto t = p.engine.take (0); check (t && t->audio[0].size() == 48000 && p.engine.take (2), "it becomes the passage, and new takes are made from it"); check (! p.loadSound (temp.getChildFile ("none.wav")) && ! p.saveTake (30, f), "missing things are refused"); }
    std::cout << "The picture\n";
    {
        AgainProcessor p; ready (p); p.setParameter ("seconds", 1); p.setParameter ("takes", 8); play (p, 1.5, 0.4f); AgainEditor e (p); auto& s = e.house.scene; s.setSize (RoomScene::W, RoomScene::H); s.tick (0.03);
        const float w = p.value ("width1"); drag (s, { 440, 260 }, { 500, 260 }); check (p.value ("width1") > w * 1.3f, "dragging a wall widens the room to " + juce::String (p.value ("width1"), 1) + " m");
        p.setParameter ("width1", 4.2f); const float h = p.value ("height1"); drag (s, { 268, 183 }, { 268, 150 }); check (p.value ("height1") > h * 1.2f, "dragging the ceiling raises it"); p.setParameter ("height1", 2.6f);
        const float x = p.value ("micX1"); drag (s, { 263, 325 }, { 303, 325 }); check (p.value ("micX1") > x + 5, "dragging the microphone moves it");
        drag (s, { 24 + 5.5f * 32.5f, 490 }, { 24 + 5.5f * 32.5f, 490 }); play (p, 0.05, 0); check (std::abs (p.engine.heard.load() - 5) < 0.3f, "clicking box 5 plays take 5"); check (std::abs (p.value ("takes") - 8) < 0.01f, "and the last take stays where it was");
        drag (s, { 24 + 20.5f * 32.5f, 490 }, { 24 + 20.5f * 32.5f, 490 }); check (std::abs (p.value ("takes") - 20) < 0.01f, "clicking box 20 makes it 20 takes"); play (p, 0.05, 0); check (p.engine.take (20) != nullptr, "and they are made");
        drag (s, { 23.3f + 21 * 32.5f + 8, 455 }, { 23.3f + 11 * 32.5f, 455 }); check (std::abs (p.value ("takes") - 10) < 0.01f, "dragging the flag back makes it 10");
        drag (s, { 560, 338 }, { 560, 338 }); check (juce::roundToInt (p.value ("route")) == 1, "clicking the door opens it");
        for (int i = 0; i < (int) factoryPresets().size(); ++i) { p.loadPreset (i); s.tick (0.03); (void) e.createComponentSnapshot (e.getLocalBounds(), true, 0.5f); } check (true, "every preset can be drawn");
    }
    temp.deleteRecursively(); std::cout << (bad ? juce::String (bad) + " wrong" : juce::String ("All good")) << std::endl; return bad ? 1 : 0;
}
