#pragma once
#include "RoomScene.h"

struct Knob : juce::Component
{
    Knob (AgainProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void attach (const juce::String& id);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
private:
    AgainProcessor& proc; juce::String label;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// Ten places, any of which will do.
struct Rack : juce::Component, juce::SettableTooltipClient
{
    std::function<void (int)> onPick; int chosen = 0, over = -1;
    Rack() { setTitle ("Place"); setWantsKeyboardFocus (true); }
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent& e) override { over = at (e.x); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { if (onPick) onPick (at (e.x)); }
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    juce::String getTooltip() override { return over < 0 ? juce::String() : juce::String (again::placeOf (over).name) + ". " + again::placeOf (over).blurb; }
private:
    int at (int x) const { return juce::jlimit (0, 9, x * 10 / juce::jmax (1, getWidth())); }
};

struct Picker : juce::Component
{
    Picker (AgainProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void resized() override { box.setBounds (0, 18, getWidth(), getHeight() - 18); }
    void paint (juce::Graphics&) override;
    void attach (const juce::String& id, const juce::String& label);
    juce::ComboBox box;
private:
    AgainProcessor& proc; juce::String label; std::unique_ptr<juce::ComboBoxParameterAttachment> attachment;
};

struct PresetBox : juce::ComboBox
{
    std::function<void()> beforeOpening;
    std::function<void (int)> onPick;   // unlike onChange, also when it is the one already showing
    void showPopup() override
    {
        if (beforeOpening) beforeOpening();
        auto menu = *getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();) if (it.getItem().itemID != 0) it.getItem().isTicked = it.getItem().itemID == getSelectedId();
        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withItemThatMustBeVisible (getSelectedId()),
            [safe = juce::Component::SafePointer<PresetBox> (this)] (int id) { if (safe != nullptr) { safe->hidePopup(); if (id > 0 && safe->onPick) safe->onPick (id); } });
    }
};

// A question, asked inside the plugin's own window: hosts do not always cope with a second one.
struct Asker : juce::Component
{
    Asker();
    using Done = std::function<void (const juce::String&)>;
    void ask (const juce::String& title, const juce::String& button, Done);                       // yes or no
    void askName (const juce::String& title, const juce::String& start, Done,                     // a name
                  std::function<std::pair<juce::String, juce::String> (const juce::String&)> look); // what to say about it, and the button's words (none: not allowed)
    void tell (const juce::String& title);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.getPosition())) close(); }
    bool keyPressed (const juce::KeyPress&) override;
    void close() { setVisible (false); }
    juce::TextEditor field; juce::TextButton yes, no { "CANCEL" };
private:
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre (400, 178); }
    void open (const juce::String& title, Done); void looked();
    juce::String title_, note; Done done; std::function<std::pair<juce::String, juce::String> (const juce::String&)> look_;
};

// A button that is down for as long as it is held.
struct Pusher : juce::TextButton
{
    Pusher (AgainProcessor&, const juce::String& id, const juce::String& text, const juce::String& tip);
    void buttonStateChanged() override;
private:
    bool was = false; juce::ParameterAttachment attachment;
};
struct RecordButton : Pusher
{
    explicit RecordButton (AgainProcessor& p) : Pusher (p, "record", "RECORD", "Records a new passage. If RECORD WHEN is set to hear something, it waits for that. Press again to stop early."), proc (p) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    AgainProcessor& proc;
};

class House : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1120, H = 826;
    explicit House (AgainProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void pickRoom (int);
    void askToSave(); void askToDelete();
    RoomScene scene; Asker asker; PresetBox presets;
private:
    void timerCallback() override;
    void listPresets(); void showPreset(); void choosePreset (int id); void turnPreset (int by);
    juce::String presetKey() const { return proc.savedPresetName() + "/" + proc.apvts.state.getProperty ("preset", 0).toString(); }
    void chooseGear (bool speaker, juce::Rectangle<int> at);
    void takeMenu (int take);
    float live (const juce::String& id) const { auto* q = proc.apvts.getParameter (id); return q->convertFrom0to1 (q->getValue()); }
    AgainProcessor& proc; int room_ = 0, ticks = 0;
    Rack rack; juce::TextButton tab1 { "ROOM 1" }, tab2 { "ROOM 2" }, tape { "TAPE" }, live_ { "LIVE" }, hold { "HOLD THE REELS" }, keep { "KEEP TIME" }, turn { "TURN IT OVER" }, prev { "<" }, next { ">" }, save { "SAVE" };
    RecordButton record; Pusher top;
    juce::StringArray mine; juce::String shown;
    juce::OwnedArray<Knob> perRoom, rest; juce::OwnedArray<Picker> pickers;
    std::unique_ptr<juce::ParameterAttachment> placeAttachment, howAttachment; std::unique_ptr<juce::ButtonParameterAttachment> holdAttachment, keepAttachment, turnAttachment;
    std::unique_ptr<juce::FileChooser> chooser;
};

class AgainEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer
{
public:
    explicit AgainEditor (AgainProcessor&);
    ~AgainEditor() override { setLookAndFeel (nullptr); }
    void resized() override { house.setTransform (juce::AffineTransform::scale ((float) getWidth() / House::W)); house.setBounds (0, 0, House::W, House::H); }
    void paint (juce::Graphics& g) override { g.fillAll (look::panel); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;caf;m4a"); }
    void fileDragEnter (const juce::StringArray&, int, int) override { house.scene.fileOver = true; }
    void fileDragExit (const juce::StringArray&) override { house.scene.fileOver = false; }
    void filesDropped (const juce::StringArray& f, int, int) override { house.scene.fileOver = false; if (! proc.loadSound (juce::File (f[0]))) house.asker.tell ("That would not play. Try a WAV, AIFF, FLAC or MP3."); }
    look::Look laf; House house;
private:
    AgainProcessor& proc; juce::TooltipWindow tips { this, 600 };
};
