// The picture: a house cut open at night, the tape that runs under it, and the shelf the takes are kept on.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

class RoomScene : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int W = 1120, H = 512;
    explicit RoomScene (AgainProcessor&);
    void tick (double seconds);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hot = {}; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    std::function<void (int)> onRoomPicked; std::function<void (int, bool, juce::Rectangle<int>)> onGearClicked; std::function<void (int)> onTakeMenu;
    void setSelected (int room) { selected = room; repaint(); }
    static void drawPlaceIcon (juce::Graphics&, juce::Rectangle<float>, int place);
    juce::String statusWords() const;
    bool fileOver = false;

private:
    enum class Part { none, speaker, mic, sideWall, ceiling, backWall, person, cat, door, box, flag, room, tape };
    struct Spot { Part part = Part::none; int room = 0, take = 0; bool operator== (const Spot& o) const { return part == o.part && room == o.room && take == o.take; } };
    struct Shape   // a room, as drawn
    {
        juce::Rectangle<float> front, back; juce::Point<float> vanish; float deep = 0.6f, things = 1;
        juce::Point<float> floor (float x, float y) const { const float s = size (y); return { vanish.x + (x - 0.5f) * front.getWidth() * s, vanish.y + (front.getBottom() - vanish.y) * s }; }
        float size (float y) const { return 1 / (1 + y * (1 / deep - 1)); }
    };
    float live (const juce::String& id) const { auto* q = proc.apvts.getParameter (id); return q->convertFrom0to1 (q->getValue()); }
    Shape shape (int room) const;
    juce::Point<float> gearAt (int room, bool speaker) const { const auto s = shape (room); const juce::String n (room + 1), a (speaker ? "spk" : "mic"); return s.floor (live (a + "X" + n) * 0.01f, live (a + "Y" + n) * 0.01f); }
    juce::Point<float> personAt() const;
    juce::Rectangle<float> boxAt (int take) const { return { 24 + (float) take * 32.5f, 458, 31, 46 }; }
    Spot at (juce::Point<float>) const;
    void drawRoom (juce::Graphics&, int room, bool lit);
    void drawDecor (juce::Graphics&, const Shape&, int place);
    void drawSpeaker (juce::Graphics&, juce::Point<float>, float size, int type, bool over);
    void drawMic (juce::Graphics&, juce::Point<float>, float size, int type, bool over);
    void drawPerson (juce::Graphics&, juce::Point<float>, float size);
    void drawCat (juce::Graphics&, juce::Point<float>, float size);
    void drawSign (juce::Graphics&);
    void drawTape (juce::Graphics&);
    void drawShelf (juce::Graphics&);
    void change (const juce::String& id, float plain);
    void letGo();
    juce::Path wavy (const juce::Path&, float amount) const;

    AgainProcessor& proc;
    int selected = 0; double time = 0, reels = 0; float in = 0, out = 0, heard = 0, blink = 0, startled = 0, moved = 0, dissolve = 0; double nextBlink = 2;
    Spot hot, held; juce::Point<float> from; float startA = 0, startB = 0; bool dragged = false, exporting = false;
    std::vector<juce::RangedAudioParameter*> gestures;
    juce::Path sentence; float sentenceWidth = 1; std::array<float, 3> notes {};
};
