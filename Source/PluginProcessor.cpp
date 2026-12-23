#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::File& Shelves::presets()
{
    static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
       #if ! JUCE_MAC
        .getChildFile ("AMFAS")
       #endif
        .getChildFile ("Audio/Presets/AMFAS/Again and Again");
    return f;
}

const juce::StringArray& AgainProcessor::syncNames()
{
    static const juce::StringArray n { "Not cut to tempo", "1/8", "1/4", "1/4 dotted", "1/2", "3 beats", "7 half-beats", "1 bar (4/4)", "2 bars", "4 bars", "8 bars" };
    return n;
}
double AgainProcessor::syncBeats (int i)
{
    static constexpr double b[] { 0, 0.5, 1, 1.5, 2, 3, 3.5, 4, 8, 16, 32 };
    return b[juce::jlimit (0, 10, i)];
}
const juce::StringArray& AgainProcessor::keyNames()
{
    static const juce::StringArray n { "Off", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n;
}

juce::AudioProcessorValueTreeState::ParameterLayout AgainProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout out;
    const auto number = [&] (const String& id, const String& name, NormalisableRange<float> range, float def, std::function<String (float)> text)
    {
        out.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })
                                           .withValueFromStringFunction ([] (const String& s) { return s.trimCharactersAtStart ("x +").getFloatValue(); })));
    };
    const auto percent = [&] (const String& id, const String& name, float def) { number (id, name, { 0.0f, 100.0f, 0.1f }, def, [] (float v) { return String (roundToInt (v)) + "%"; }); };
    const auto choice = [&] (const String& id, const String& name, const StringArray& items, int def) { out.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    const auto button = [&] (const String& id, const String& name) { out.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, false)); };
    const auto logarithmic = [] (float from, float to)
    {
        return NormalisableRange<float> (from, to, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); });
    };
    StringArray spots, spk, mics, macs, chord;
    for (const auto& t : again::places()) spots.add (t.name);
    for (const auto& t : again::speakers()) spk.add (t.name);
    for (const auto& t : again::microphones()) mics.add (t.name);
    for (const auto& t : again::machines()) macs.add (t.name);
    for (const auto& t : again::chords()) chord.add (t.name);

    choice ("how", "How", { "Tape", "Live" }, 0);
    number ("takes", "Takes", { 0.0f, (float) again::kMaxTakes, 0.01f }, 12, [] (float v) { return std::abs (v - std::round (v)) < 0.005f ? String (roundToInt (v)) : String (v, 2); });
    number ("seconds", "Passage", logarithmic (0.25f, (float) again::TapeEngine::kMaxSeconds), 6, [] (float v) { return String (v, v < 10 ? 2 : 1) + " s"; });
    choice ("sync", "Cut To", syncNames(), 0);
    choice ("catch", "Record When", { "I press the button", "It hears a sound", "The song starts" }, 1);
    choice ("pace", "New Take", { "Skip to the last", "Every time round", "Every 2nd time", "Every 4th time" }, 1);
    choice ("end", "After The Last Take", { "Stay there", "Start again", "Walk back" }, 0);
    percent ("splice", "Splice", 30);
    button ("turnOver", "Turn The Tape Over");
    button ("record", "Record"); button ("top", "From The Top"); button ("clap", "Clap"); button ("hold", "Hold The Reels");

    for (int r = 1; r <= 2; ++r)
    {
        const String s (r), n = "Room " + s + " "; const auto& p = again::placeOf (r - 1);
        const auto metres = [] (float v) { return String (v, v < 10 ? 2 : 1) + " m"; };
        choice ("place" + s, n + "Place", spots, r - 1);
        number ("width" + s, n + "Width", logarithmic (0.4f, 60.0f), p.w, metres);
        number ("depth" + s, n + "Depth", logarithmic (0.4f, 60.0f), p.d, metres);
        number ("height" + s, n + "Height", logarithmic (0.4f, 60.0f), p.h, metres);
        percent ("sofas" + s, n + "Furniture", 30);
        percent ("spkX" + s, n + "Speaker Across", 22); percent ("spkY" + s, n + "Speaker Back", 35);
        percent ("micX" + s, n + "Mic Across", 48);     percent ("micY" + s, n + "Mic Back", 52);
    }
    choice ("route", "Rooms", { "Stay in room 1", "Move gradually to room 2", "Move halfway through", "Take turns", "Both, door open" }, 0);
    choice ("key", "Key", keyNames(), 0);
    choice ("chord", "Chord", chord, 0);
    number ("creep", "Walls Creep", { -3.0f, 3.0f, 0.01f }, 0, [] (float v) { return std::abs (v) < 0.005f ? String ("still") : String (std::abs (v), 2) + (v > 0 ? "% in" : "% out"); });
    percent ("wander", "Mic Wanders", 0);
    choice ("speaker", "Speaker", spk, 0); choice ("mic", "Microphone", mics, 0); choice ("machine", "Machine", macs, 1);
    percent ("wear", "Wear", 25); percent ("balance", "Even Up", 50);
    out.add (std::make_unique<AudioParameterBool> (ParameterID { "keepTime", 1 }, "Keep Time", false));
    percent ("spread", "Ears Apart", 70); percent ("mix", "Mix", 100);
    number ("level", "Level", { -24.0f, 12.0f, 0.1f }, 0, [] (float v) { return String (v, 1) + " dB"; });
    return out;
}

AgainProcessor::AgainProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AgainAndAgain", layout()),
      engine ([this] { return again::Request { readSound(), value ("takes"), value ("how") > 0.5f }; })
{
}

bool AgainProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono || in == stereo) && (out == stereo || (out == mono && in == mono));
}

void AgainProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    spare.assign ((size_t) juce::jmax (1, blockSize), 0.0f);
    engine.prepare (sampleRate, blockSize);
}

again::Sound AgainProcessor::readSound() const
{
    again::Sound s;
    const auto pick = [this] (const char* id) { return juce::roundToInt (value (id)); };
    static constexpr const char* ids[2][9] {
        { "place1", "width1", "depth1", "height1", "sofas1", "spkX1", "spkY1", "micX1", "micY1" },
        { "place2", "width2", "depth2", "height2", "sofas2", "spkX2", "spkY2", "micX2", "micY2" } };
    for (size_t i = 0; i < 2; ++i)
        s.room[i] = { pick (ids[i][0]), value (ids[i][1]), value (ids[i][2]), value (ids[i][3]), value (ids[i][4]) * 0.01f,
                      value (ids[i][5]) * 0.01f, value (ids[i][6]) * 0.01f, value (ids[i][7]) * 0.01f, value (ids[i][8]) * 0.01f };
    s.route = (again::Route) pick ("route"); s.routeTakes = std::max (1.0f, std::ceil (value ("takes")));
    s.speaker = pick ("speaker"); s.mic = pick ("mic"); s.machine = pick ("machine"); s.key = pick ("key"); s.chord = pick ("chord");
    s.wear = value ("wear") * 0.01f; s.balance = value ("balance") * 0.01f; s.creep = value ("creep"); s.wander = value ("wander") * 0.01f; s.spread = value ("spread") * 0.01f;
    s.keepTime = value ("keepTime") > 0.5f; s.turnOver = value ("turnOver") > 0.5f;
    return s;
}
again::Controls AgainProcessor::readControls() const
{
    again::Controls c;
    const auto pick = [this] (const char* id) { return juce::roundToInt (value (id)); };
    c.live = pick ("how") == 1; c.hold = value ("hold") > 0.5f; c.record = value ("record") > 0.5f; c.fromTop = value ("top") > 0.5f; c.clap = value ("clap") > 0.5f;
    c.takes = value ("takes"); c.seconds = value ("seconds"); c.beats = syncBeats (pick ("sync"));
    static constexpr int paces[] { 0, 1, 2, 4 };
    c.when = (again::Catch) pick ("catch"); c.pace = paces[juce::jlimit (0, 3, pick ("pace"))]; c.end = (again::AtEnd) pick ("end"); c.splice = value ("splice") * 0.01f;
    c.mix = value ("mix") * 0.01f; c.levelDb = value ("level"); c.machine = pick ("machine"); c.wear = value ("wear") * 0.01f;
    return c;
}

void AgainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (n == 0 || outs == 0) return;
    host.known = host.playing = host.hasPpq = false;
    if (auto* head = getPlayHead())
        if (const auto p = head->getPosition())
        {
            host.known = true; host.playing = p->getIsPlaying();
            if (const auto bpm = p->getBpm(); bpm && *bpm > 0) host.bpm = *bpm;
            if (const auto ppq = p->getPpqPosition()) { host.ppq = *ppq; host.hasPpq = true; }
            if (const auto sig = p->getTimeSignature(); sig && sig->denominator > 0) host.barBeats = 4.0 * sig->numerator / sig->denominator;
        }
    const auto c = readControls(); const bool offline = isNonRealtime();
    auto* l = buffer.getWritePointer (0);
    if (outs > 1) { auto* r = buffer.getWritePointer (1); engine.process (l, ins > 1 ? r : l, l, r, n, c, host, offline); return; }
    for (int at = 0; at < n;)   // mono out
    {
        const int some = juce::jmin (n - at, (int) spare.size());
        engine.process (l + at, l + at, l + at, spare.data(), some, c, host, offline);
        for (int i = 0; i < some; ++i) l[at + i] = 0.5f * (l[at + i] + spare[(size_t) i]);
        at += some;
    }
}

void AgainProcessor::setParameter (const juce::String& id, float plain)
{
    auto* r = apvts.getParameter (id); const float v = r->convertTo0to1 (r->getNormalisableRange().getRange().clipValue (plain));
    if (std::abs (r->getValue() - v) > 1e-6f) { r->beginChangeGesture(); r->setValueNotifyingHost (v); r->endChangeGesture(); }
}
void AgainProcessor::moveInto (int room, int place)
{
    const juce::String s (room + 1); const auto& p = again::placeOf (place);
    setParameter ("place" + s, (float) place); setParameter ("width" + s, p.w); setParameter ("depth" + s, p.d); setParameter ("height" + s, p.h);
}

void AgainProcessor::apply (const std::function<bool (const juce::String&, float&)>& find)
{
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r && ! isButton (r->paramID))
        {
            float plain = r->convertFrom0to1 (r->getDefaultValue());
            if (! find (r->paramID, plain))
            {
                const auto room = r->paramID.getLastCharacters (1);   // a room nobody has measured is as big as that kind of place usually is
                float place = room == "2" ? 1.0f : 0.0f; find ("place" + room, place); const auto& p = again::placeOf (juce::roundToInt (place));
                if (r->paramID.startsWith ("width")) plain = p.w; else if (r->paramID.startsWith ("depth")) plain = p.d; else if (r->paramID.startsWith ("height")) plain = p.h;
            }
            setParameter (r->paramID, plain);
        }
}
void AgainProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return;
    const auto& preset = factoryPresets()[(size_t) index];
    apply ([&] (const juce::String& id, float& plain) { for (const auto& [name, v] : preset.values) if (id == name) { plain = v; return true; } return false; });
    apvts.state.setProperty ("preset", index, nullptr); apvts.state.removeProperty ("savedPreset", nullptr);
}

juce::String AgainProcessor::tidyName (const juce::String& name) { return juce::File::createLegalFileName (name.trim()).trimCharactersAtStart (". ").substring (0, 60).trim(); }
juce::StringArray AgainProcessor::savedPresets()
{
    juce::StringArray names;
    for (const auto& f : Shelves::presets().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kPresetEnding))
        names.add (f.getFileName().dropLastCharacters ((int) std::strlen (kPresetEnding)));
    names.sortNatural(); return names;
}
bool AgainProcessor::savePreset (const juce::String& wanted)
{
    const auto name = tidyName (wanted); if (name.isEmpty()) return false;
    juce::XmlElement xml ("AgainAndAgainPreset"); xml.setAttribute ("version", 1);
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r && ! isButton (r->paramID))
        { auto* e = xml.createNewChildElement ("set"); e->setAttribute ("id", r->paramID); e->setAttribute ("value", (double) r->convertFrom0to1 (r->getValue())); }
    if (! Shelves::presets().createDirectory() || ! xml.writeTo (presetFile (name))) return false;
    apvts.state.setProperty ("savedPreset", name, nullptr); return true;
}
bool AgainProcessor::loadSavedPreset (const juce::String& name)
{
    const auto xml = juce::parseXML (presetFile (name));
    if (xml == nullptr || ! xml->hasTagName ("AgainAndAgainPreset")) return false;
    apply ([&] (const juce::String& id, float& plain)
    {
        const auto* e = xml->getChildByAttribute ("id", id); const double none = std::numeric_limits<double>::quiet_NaN(), v = e ? e->getDoubleAttribute ("value", none) : none;
        if (! std::isfinite (v)) return false;
        plain = (float) v; return true;
    });
    apvts.state.setProperty ("savedPreset", name, nullptr); return true;
}

// ---- sound files, and the project file, which keeps the passage so that it is still there tomorrow
bool AgainProcessor::loadSound (const juce::File& f)
{
    juce::AudioFormatManager m; m.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f)); if (! r || r->sampleRate <= 0) return false;
    juce::AudioBuffer<float> b (2, (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * again::TapeEngine::kMaxSeconds)));
    if (b.getNumSamples() < 64) return false;
    b.clear(); r->read (&b, 0, b.getNumSamples(), 0, true, true);
    if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, b.getNumSamples());
    setParameter ("how", 0);
    if (! engine.loadPassage (b, r->sampleRate)) return false;
    engine.jumpTo = 1;   // whoever dropped it wants to hear it, song playing or not. An opened project waits for the song instead
    return true;
}
bool AgainProcessor::saveTake (int number, const juce::File& f) const
{
    const auto t = engine.take (number); if (! t) return false;
    juce::AudioBuffer<float> b (2, (int) t->audio[0].size()); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, t->audio[(size_t) c].data(), b.getNumSamples());
    f.getParentDirectory().createDirectory(); f.deleteFile();
    std::unique_ptr<juce::OutputStream> out = f.createOutputStream(); if (! out) return false;
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (engine.rate()).withNumChannels (2).withBitsPerSample (24));
    return w && w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

void AgainProcessor::getStateInformation (juce::MemoryBlock& out)
{
    const auto xml = apvts.copyState().createXml(); if (! xml) return;
    for (auto* e : xml->getChildIterator()) if (isButton (e->getStringAttribute ("id")) && e->getStringAttribute ("id") != "hold") e->setAttribute ("value", 0);
    const juce::ScopedLock l (stateLock);
    if (const auto t = engine.take (0))
    {
        double beats = 0, bpm = 0; const auto b = engine.passage (beats, bpm);
        if (t != packedFrom)
        {
            juce::MemoryBlock data; juce::FlacAudioFormat flac;
            { std::unique_ptr<juce::OutputStream> s = std::make_unique<juce::MemoryOutputStream> (data, false);
              if (auto w = flac.createWriterFor (s, juce::AudioFormatWriterOptions().withSampleRate (engine.rate()).withNumChannels (2).withBitsPerSample (16))) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
            packed = data.toBase64Encoding(); packedFrom = t;
        }
        xml->setAttribute ("passage", packed); xml->setAttribute ("passageBeats", beats); xml->setAttribute ("passageBpm", bpm);
    }
    copyXmlToBinary (*xml, out);
}
void AgainProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return;
    const auto passage = xml->getStringAttribute ("passage"); const double beats = xml->getDoubleAttribute ("passageBeats"), bpm = xml->getDoubleAttribute ("passageBpm");
    for (const char* a : { "passage", "passageBeats", "passageBpm" }) xml->removeAttribute (a);
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    juce::MemoryBlock block;
    if (passage.isEmpty()) { if (engine.take (0)) engine.erase(); return; }
    if (! block.fromBase64Encoding (passage)) return;
    juce::FlacAudioFormat flac; const std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (block, false), true));
    if (! r || r->lengthInSamples < 64 || r->sampleRate <= 0 || r->lengthInSamples > (juce::int64) (r->sampleRate * 21)) return;
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true);
    engine.loadPassage (b, r->sampleRate, beats, bpm);
}

juce::AudioProcessorEditor* AgainProcessor::createEditor() { return new AgainEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AgainProcessor(); }
