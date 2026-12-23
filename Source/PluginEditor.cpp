#include "PluginEditor.h"
using namespace look;

Knob::Knob (AgainProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p), label (l)
{
    addAndMakeVisible (slider);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, cream);
    slider.setTooltip (tip); slider.setTitle (l); slider.setWantsKeyboardFocus (true);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    attach (id);
}
void Knob::attach (const juce::String& id)
{
    attachment.reset();
    auto* p = proc.apvts.getParameter (id);
    attachment = std::make_unique<juce::SliderParameterAttachment> (*p, slider);
    slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    slider.updateText();
}
void Knob::resized() { slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, getWidth(), 18); slider.setBounds (getLocalBounds().withTrimmedTop (18)); }
void Knob::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (13, true)); g.drawText (label, getLocalBounds().removeFromTop (17), juce::Justification::centred, false); }

void Rack::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / 10, h = (float) getHeight();
    for (int i = 0; i < 10; ++i)
    {
        const auto cell = juce::Rectangle<float> (w * (float) i, 0, w, h).reduced (1.5f, 0); const bool on = i == chosen;
        if (on || i == over) { g.setColour (on ? cream : cream.withAlpha (0.18f)); g.fillRoundedRectangle (cell, 5); }
        if (on && hasKeyboardFocus (true)) { g.setColour (mustard); g.drawRoundedRectangle (cell.reduced (1), 5, 2.5f); }
        RoomScene::drawPlaceIcon (g, cell.withHeight (46).reduced (2, 4), i);
        g.setColour (on ? ink : cream); g.setFont (font (13, on)); g.drawFittedText (juce::String (again::placeOf (i).name).replaceCharacter (' ', '\n'), cell.withTrimmedTop (46).toNearestInt(), juce::Justification::centredTop, 2, 0.82f);
    }
}
bool Rack::keyPressed (const juce::KeyPress& k)
{
    const int d = k == juce::KeyPress::rightKey ? 1 : k == juce::KeyPress::leftKey ? -1 : 0; if (d == 0) return false;
    if (onPick) onPick (juce::jlimit (0, 9, chosen + d));
    return true;
}

Picker::Picker (AgainProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p)
{
    box.addItemList (p.apvts.getParameter (id)->getAllValueStrings(), 1); box.setTooltip (tip);
    addAndMakeVisible (box);
    attach (id, l);
}
void Picker::attach (const juce::String& id, const juce::String& l)
{
    attachment.reset();
    attachment = std::make_unique<juce::ComboBoxParameterAttachment> (*proc.apvts.getParameter (id), box);
    label = l; box.setTitle (l); repaint();
}
void Picker::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (13, true)); g.drawText (label, 1, 0, getWidth(), 16, juce::Justification::centredLeft); }

Asker::Asker()
{
    setTitle ("Question"); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    addChildComponent (field); addAndMakeVisible (yes); addAndMakeVisible (no);
    field.setFont (font (18)); field.setTitle ("Name"); field.setInputRestrictions (60); field.setJustification (juce::Justification::centredLeft);
    field.onTextChange = [this] { looked(); };
    field.onReturnKey = [this] { looked(); if (yes.isEnabled()) yes.onClick(); };
    field.onEscapeKey = [this] { close(); };
    no.onClick = [this] { close(); };
    yes.onClick = [this] { const auto d = done; const auto text = field.getText(); close(); if (d) d (text); };
    setVisible (false);
}
void Asker::open (const juce::String& t, Done d)
{
    title_ = t; done = std::move (d); note = {}; look_ = nullptr;
    yes.setEnabled (true); no.setVisible (true); field.setVisible (false);
    setVisible (true); toFront (false); resized(); repaint();
    if (isShowing()) grabKeyboardFocus();
}
void Asker::ask (const juce::String& t, const juce::String& button, Done d) { open (t, std::move (d)); yes.setButtonText (button); }
void Asker::tell (const juce::String& t) { open (t, nullptr); yes.setButtonText ("OK"); no.setVisible (false); }
void Asker::askName (const juce::String& t, const juce::String& start, Done d, std::function<std::pair<juce::String, juce::String> (const juce::String&)> look)
{
    open (t, std::move (d)); look_ = std::move (look);
    field.setVisible (true); field.setText (start, juce::dontSendNotification); field.selectAll(); looked();
    if (field.isShowing()) field.grabKeyboardFocus();
}
void Asker::looked()
{
    if (! look_) return;
    const auto [words, button] = look_ (field.getText());
    note = words; yes.setEnabled (button.isNotEmpty()); yes.setButtonText (button.isEmpty() ? "SAVE" : button); yes.setAlpha (button.isEmpty() ? 0.45f : 1.0f); repaint();
}
bool Asker::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { close(); return true; }
    if (k == juce::KeyPress::returnKey && yes.isEnabled()) { yes.onClick(); return true; }
    return false;
}
void Asker::resized()
{
    auto c = card().reduced (22, 16);
    auto buttons = c.removeFromBottom (32);
    yes.setBounds (buttons.removeFromRight (104)); buttons.removeFromRight (10); no.setBounds (buttons.removeFromRight (104));
    c.removeFromTop (34); field.setBounds (c.removeFromTop (32));
}
void Asker::paint (juce::Graphics& g)
{
    g.fillAll (ink.withAlpha (0.6f));
    const auto c = card().toFloat();
    g.setColour (cream); g.fillRoundedRectangle (c, 7); g.setColour (ink); g.drawRoundedRectangle (c, 7, 3);
    auto t = card().reduced (22, 16);
    g.setFont (font (19, true)); g.drawFittedText (title_, field.isVisible() ? t.removeFromTop (28) : t.withTrimmedBottom (40), juce::Justification::centredLeft, 3);
    if (note.isNotEmpty()) { g.setColour (tomato.darker (0.25f)); g.setFont (font (14)); g.drawFittedText (note, field.getBounds().translated (0, 34).withHeight (20), juce::Justification::centredLeft, 1); }
}

Pusher::Pusher (AgainProcessor& p, const juce::String& id, const juce::String& text, const juce::String& tip) : juce::TextButton (text), attachment (*p.apvts.getParameter (id), [] (float) {}) { setTooltip (tip); }
void Pusher::buttonStateChanged()
{
    if (isDown() == was) return;
    was = isDown(); if (was) { attachment.beginGesture(); attachment.setValueAsPartOfGesture (1); } else { attachment.setValueAsPartOfGesture (0); attachment.endGesture(); }
}
void RecordButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto s = proc.engine.state.load(); const bool on = s == again::State::recording, soon = s == again::State::listening || s == again::State::waiting; const auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (on ? tomato : over || down ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 5); g.setColour (hasKeyboardFocus (true) ? mustard : ink); g.drawRoundedRectangle (r, 5, 2);
    const auto dot = juce::Rectangle<float> (17, 17).withCentre ({ r.getX() + 19, r.getCentreY() }); const bool lit = on || ! soon || juce::Time::getMillisecondCounter() % 900 < 500; g.setColour (on ? cream : lit ? tomato : pink); g.fillEllipse (dot); g.setColour (ink); g.drawEllipse (dot, 2);
    g.setColour (ink); g.setFont (font (15, true)); g.drawText (on ? "STOP" : s == again::State::listening ? "LISTENING" : s == again::State::waiting ? "WAITING" : "RECORD", r.withTrimmedLeft (34).withTrimmedRight (4), juce::Justification::centredLeft);
}

House::House (AgainProcessor& p) : scene (p), proc (p), record (p), top (p, "top", "FROM THE TOP", "Goes back to the first take and starts walking through them again.")
{
    addAndMakeVisible (scene); addAndMakeVisible (rack);
    const auto a = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (perRoom.add (new Knob (p, juce::String (id) + "1", name, tip))); perRoom.getLast()->setComponentID (id); };
    a ("width",  "WIDTH",     "From side to side. Or drag a side wall in the picture. The note is the lowest one that fits between those walls.");
    a ("depth",  "DEPTH",     "From front to back. Or drag the foot of the back wall.");
    a ("height", "HEIGHT",    "From floor to ceiling. Or drag the ceiling.");
    a ("sofas",  "FURNITURE", "Soft things soak up sound. An empty room rings longer.");
    const auto r = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (rest.add (new Knob (p, id, name, tip))); };
    r ("creep",   "WALLS CREEP", "The walls move in, or out, a little between takes, so the notes slide.");
    r ("wander",  "MIC WANDERS", "Somebody nudges the microphone between takes, so each one catches the room differently.");
    r ("takes",   "TAKES",       "How many times it is played into the room and recorded again. Or drag the flag on the shelf.");
    r ("seconds", "PASSAGE",     "How much to record. In LIVE, how long each take lasts before the next. Not used when cut to tempo.");
    r ("splice",  "SPLICE",      "0% cuts from one take to the next. 100% is always melting into the next.");
    r ("wear",    "WEAR",        "How tired the tape machine is: hiss, wobble and crunch, added on every take.");
    r ("balance", "EVEN UP",     "How much the engineer corrects the tone between takes. At 0% nobody does, and the loudest thing wins quickly.");
    r ("spread",  "EARS APART",  "How far apart the two microphones are. The two sides drift into different notes.");
    r ("mix",     "MIX",         "What you put in, against what comes back. At 50% both are at full level.");
    r ("level",   "LEVEL",       "Output level.");
    const auto c = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (pickers.add (new Picker (p, id, name, tip))); };
    c ("route",   "THE DOOR",       "Which room each take is recorded in. Or click the door.");
    c ("catch",   "RECORD WHEN",    "What starts a recording.");
    c ("sync",    "CUT TO TEMPO",   "Makes the passage an exact length in your song, and keeps it in step.");
    c ("pace",    "NEW TAKE",       "How soon to move on to the next take.");
    c ("end",     "AFTER THE LAST", "What happens when it gets to the last take.");
    c ("speaker", "SPEAKER",        "What plays each take into the room.");
    c ("mic",     "MICROPHONE",     "What records it.");
    c ("machine", "TAPE MACHINE",   "What it is recorded on.");
    c ("key",     "TUNE THE WALLS", "Moves each wall to the nearest place where it sings a note of the chord, and keeps the room to those notes.");
    c ("chord",   "TO",             "The chord the walls are tuned to.");

    tape.setTooltip ("Records a passage, then re-records it, take after take."); live_.setTooltip ("No recording: what you play goes through all the takes at once, straight away.");
    for (auto* b : { &tape, &live_ }) addAndMakeVisible (b);
    howAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("how"), [this] (float v) { tape.setToggleState (v < 0.5f, juce::dontSendNotification); live_.setToggleState (v > 0.5f, juce::dontSendNotification); record.setEnabled (v < 0.5f); record.setAlpha (v < 0.5f ? 1.0f : 0.4f); turn.setEnabled (v < 0.5f); turn.setAlpha (v < 0.5f ? 1.0f : 0.4f); });
    tape.onClick = [this] { howAttachment->setValueAsCompleteGesture (0); }; live_.onClick = [this] { howAttachment->setValueAsCompleteGesture (1); }; howAttachment->sendInitialUpdate();
    hold.setTooltip ("Puts a hand on the reels. The tape slows to a stop."); keep.setTooltip ("Lines every note up with the start again after each take, so rhythms stay sharp and only the tone changes. Off is what really happens: each take smears a little further.");
    turn.setTooltip ("Turns the tape over before each take, so every other one is heard backwards. Tape only.");
    for (auto* b : { &hold, &keep, &turn }) { b->setClickingTogglesState (true); addAndMakeVisible (b); }
    holdAttachment = std::make_unique<juce::ButtonParameterAttachment> (*p.apvts.getParameter ("hold"), hold); keepAttachment = std::make_unique<juce::ButtonParameterAttachment> (*p.apvts.getParameter ("keepTime"), keep); turnAttachment = std::make_unique<juce::ButtonParameterAttachment> (*p.apvts.getParameter ("turnOver"), turn);
    addAndMakeVisible (record); addAndMakeVisible (top);

    presets.setTitle ("Preset"); presets.setTooltip ("Presets, and the ones you have saved"); presets.beforeOpening = [this] { listPresets(); };
    presets.onChange = [this] { if (presets.getSelectedId() > 0) choosePreset (presets.getSelectedId()); }; listPresets();
    prev.onClick = [this] { turnPreset (-1); }; next.onClick = [this] { turnPreset (1); }; prev.setTitle ("Previous preset"); next.setTitle ("Next preset");
    save.setTooltip ("Saves these settings as a preset of your own."); save.setTitle ("Save preset"); save.onClick = [this] { askToSave(); };
    for (auto* x : { (juce::Component*) &presets, (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &save, (juce::Component*) &tab1, (juce::Component*) &tab2 }) addAndMakeVisible (x);
    tab1.onClick = [this] { pickRoom (0); }; tab2.onClick = [this] { pickRoom (1); }; scene.onRoomPicked = [this] (int n) { pickRoom (n); };
    scene.onGearClicked = [this] (int, bool speaker, juce::Rectangle<int> where) { chooseGear (speaker, where); }; scene.onTakeMenu = [this] (int t) { takeMenu (t); };
    rack.onPick = [this] (int place) { proc.moveInto (room_, place); };
    addChildComponent (asker); setSize (W, H); pickRoom (0); startTimerHz (30);
}

// ---- presets. Built-in ones are 1 and up, yours 1001 and up; 9001 and 9002 are things to do.
void House::listPresets()
{
    mine = AgainProcessor::savedPresets();
    presets.clear (juce::dontSendNotification);
    if (! mine.isEmpty())
    {
        presets.addSectionHeading ("Yours");
        for (int i = 0; i < mine.size(); ++i) presets.addItem (mine[i], 1001 + i);
        presets.addSectionHeading ("Built in");
    }
    int id = 0; for (const auto& q : factoryPresets()) presets.addItem (q.name, ++id);
    presets.addSeparator();
    const auto name = proc.savedPresetName();
    presets.addItem (mine.contains (name) ? "Delete \"" + name + "\"..." : juce::String ("Delete..."), 9001);
    presets.setItemEnabled (9001, mine.contains (name));
    presets.addItem ("Show my presets in Finder", 9002);
    showPreset();
}
void House::showPreset()
{
    shown = presetKey();
    const auto name = proc.savedPresetName();
    if (name.isEmpty()) presets.setSelectedId ((int) proc.apvts.state.getProperty ("preset", 0) + 1, juce::dontSendNotification);
    else if (const int i = mine.indexOf (name); i >= 0) presets.setSelectedId (1001 + i, juce::dontSendNotification);
    else { presets.setSelectedId (0, juce::dontSendNotification); presets.setText (name, juce::dontSendNotification); }   // since deleted, but still what this is
}
void House::choosePreset (int id)
{
    if (id == 9001) { showPreset(); askToDelete(); return; }
    if (id == 9002) { showPreset(); Shelves::presets().createDirectory(); Shelves::presets().revealToUser(); return; }
    if (id > 1000)
    {
        const auto name = mine[id - 1001];
        if (! proc.loadSavedPreset (name)) asker.tell ("\"" + name + "\" would not open. The file may be damaged or gone.");
    }
    else proc.loadPreset (id - 1);
    listPresets();
}
void House::turnPreset (int by)
{
    listPresets();
    const int all = mine.size() + (int) factoryPresets().size(), id = presets.getSelectedId();
    const int at = id > 1000 ? id - 1001 : id > 0 ? mine.size() + id - 1 : by > 0 ? -1 : 0, to = (at + by + all) % all;
    choosePreset (to < mine.size() ? 1001 + to : to - mine.size() + 1);
}
void House::askToSave()
{
    asker.askName ("Name this preset", proc.savedPresetName(),
        [this] (const juce::String& name)
        {
            if (! proc.savePreset (name)) asker.tell ("That could not be saved. Check that this folder can be written to: " + Shelves::presets().getFullPathName());
            listPresets();
        },
        [] (const juce::String& typed) -> std::pair<juce::String, juce::String>
        {
            const auto name = AgainProcessor::tidyName (typed);
            if (name.isEmpty()) return { typed.trim().isEmpty() ? "" : "That name cannot be used.", "" };
            if (AgainProcessor::presetFile (name).existsAsFile()) return { "You already have one called that. This replaces it.", "REPLACE" };
            return { name != typed.trim() ? "Saved as: " + name : juce::String(), "SAVE" };
        });
}
void House::askToDelete()
{
    const auto name = proc.savedPresetName();
    if (! mine.contains (name)) return;
    asker.ask ("Delete \"" + name + "\"? It goes to the Trash.", "DELETE", [this, name] (const juce::String&)
    {
        if (! AgainProcessor::presetFile (name).moveToTrash()) asker.tell ("\"" + name + "\" could not be deleted.");
        listPresets();
    });
}
void House::timerCallback()
{
    scene.tick (1.0 / 30); if (++ticks % 6) return;
    record.repaint(); if (shown != presetKey()) listPresets();   // the host may have changed things
}
void House::pickRoom (int n)
{
    room_ = n; const juce::String s (n + 1); for (auto* k : perRoom) k->attach (k->getComponentID() + s);
    placeAttachment = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("place" + s), [this] (float v) { rack.chosen = juce::roundToInt (v); rack.repaint(); }); placeAttachment->sendInitialUpdate();
    tab1.setToggleState (n == 0, juce::dontSendNotification); tab2.setToggleState (n == 1, juce::dontSendNotification); scene.setSelected (n); repaint();
}
void House::chooseGear (bool speaker, juce::Rectangle<int> where)
{
    auto* q = proc.apvts.getParameter (speaker ? "speaker" : "mic"); const auto names = q->getAllValueStrings(); const int now = juce::roundToInt (q->convertFrom0to1 (q->getValue()));
    juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader (speaker ? "Speaker" : "Microphone"); for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i], true, i == now);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (scene.localAreaToGlobal (where)).withParentComponent (getTopLevelComponent()), [q] (int chosen) { if (chosen > 0) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) chosen - 1)); q->endChangeGesture(); } });
}
void House::takeMenu (int take)
{
    juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader ("Take " + juce::String (take)); m.addItem (1, "Save it as a WAV file...", proc.engine.take (take) != nullptr); m.addItem (2, "Make this the last take");
    m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (getTopLevelComponent()), [safe = juce::Component::SafePointer<House> (this), take] (int chosen)
    {
        if (! safe) return;
        if (chosen == 2) safe->proc.setParameter ("takes", (float) take);
        if (chosen != 1) return;
        safe->chooser = std::make_unique<juce::FileChooser> ("Save take " + juce::String (take), juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Take " + juce::String (take).paddedLeft ('0', 2) + ".wav"), "*.wav");
        safe->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [safe, take] (const juce::FileChooser& f)
        { if (safe && f.getResult() != juce::File() && ! safe->proc.saveTake (take, f.getResult().withFileExtension ("wav"))) safe->asker.tell ("That could not be saved there."); });
    });
}

void House::paint (juce::Graphics& g)
{
    g.fillAll (panel); g.setColour (ink); g.fillRect (0, 511, W, 3);
    g.setColour (panelLight); g.fillRoundedRectangle (10, 550, 538, 268, 6); g.setColour (ink); g.drawRoundedRectangle (10, 550, 538, 268, 6, 2);
}
void House::resized()
{
    scene.setBounds (0, 0, RoomScene::W, RoomScene::H); asker.setBounds (0, 0, W, H);
    prev.setBounds (832, 14, 24, 30); presets.setBounds (859, 14, 172, 30); next.setBounds (1034, 14, 24, 30); save.setBounds (1061, 14, 50, 30);
    tape.setBounds (832, 52, 137, 30); live_.setBounds (974, 52, 137, 30);
    tab1.setBounds (20, 522, 92, 29); tab2.setBounds (116, 522, 92, 29); rack.setBounds (16, 556, 526, 82);
    for (int i = 0; i < 4; ++i) perRoom[i]->setBounds (18 + i * 88, 694, 86, 118); rest[0]->setBounds (18 + 4 * 88, 694, 86, 118); rest[1]->setBounds (18 + 5 * 88 - 2, 694, 90, 118);
    pickers[0]->setBounds (20, 644, 206, 46); pickers[8]->setBounds (234, 644, 146, 46); pickers[9]->setBounds (388, 644, 150, 46);
    record.setBounds (560, 520, 118, 36); top.setBounds (682, 520, 112, 36); hold.setBounds (798, 520, 116, 36); keep.setBounds (918, 520, 88, 36); turn.setBounds (1010, 520, 101, 36);
    const int w1[] { 146, 134, 142, 112 }; int x = 560; for (int i = 0; i < 4; ++i) { pickers[1 + i]->setBounds (x, 564, w1[i], 46); x += w1[i] + 5; }
    x = 560; for (int i = 0; i < 3; ++i) { pickers[5 + i]->setBounds (x, 620, 180, 46); x += 185; }
    for (int i = 0; i < 8; ++i) rest[2 + i]->setBounds (558 + i * 69, 694, 69, 118);
}

AgainEditor::AgainEditor (AgainProcessor& p) : AudioProcessorEditor (p), house (p), proc (p)
{
    setLookAndFeel (&laf); addAndMakeVisible (house); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) House::W / House::H);
    setResizeLimits (House::W * 3 / 4, House::H * 3 / 4, House::W * 2, House::H * 2); setSize (House::W, House::H);
}
