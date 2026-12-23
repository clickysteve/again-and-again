// Colours, lettering and controls. A dark house, lit rooms, thick outlines.
#pragma once
#include <JuceHeader.h>

namespace look
{
using C = juce::Colour;
const C ink { 0xff24172b }, cream { 0xfff8ebce }, paper { 0xffefd7a6 }, night { 0xff3b2350 }, nightDeep { 0xff2e1a40 }, panel { 0xff4a2a4d }, panelLight { 0xff63395f },
        tomato { 0xffe0503a }, mustard { 0xfff0b53c }, teal { 0xff2f9490 }, tealDark { 0xff1f6a6b }, pink { 0xffee9a92 }, brown { 0xff7a4630 }, brownDark { 0xff4c2a20 }, blue { 0xff5d86b8 }, grey { 0xffaaa3b0 };

inline juce::Font font (float size, bool bold = false)
{
   #if JUCE_MAC
    const juce::String face = "Futura";
   #else
    const juce::String face = juce::Font::getDefaultSansSerifFontName();
   #endif
    return juce::Font (juce::FontOptions (face, size, bold ? juce::Font::bold : juce::Font::plain));
}

// Letters drawn as one line each, so they can be made out of tape. Units: 1 high.
inline juce::Path letter (char c)
{
    juce::Path p; const float pi = juce::MathConstants<float>::pi;
    const auto arc = [&] (float x, float y, float rx, float ry, float a, float b, bool start) { p.addCentredArc (x, y, rx, ry, 0, a * pi, b * pi, start); };
    switch (c)
    {
        case 'A': p.startNewSubPath (0, 1); p.lineTo (0.35f, 0); p.lineTo (0.70f, 1); p.startNewSubPath (0.14f, 0.66f); p.lineTo (0.56f, 0.66f); break;
        case 'G': arc (0.36f, 0.5f, 0.36f, 0.5f, 0.25f, -1.5f, true); p.lineTo (0.42f, 0.5f); break;
        case 'I': p.startNewSubPath (0.05f, 0); p.lineTo (0.05f, 1); break;
        case 'N': p.startNewSubPath (0, 1); p.lineTo (0, 0); p.lineTo (0.6f, 1); p.lineTo (0.6f, 0); break;
        case 'D': p.startNewSubPath (0, 0); p.lineTo (0.2f, 0); arc (0.2f, 0.5f, 0.46f, 0.5f, 0, 1, false); p.lineTo (0, 1); p.closeSubPath(); break;
        default: break;
    }
    return p;
}

// Bends every point of a path. Curves are cut into short lines first.
template <typename F> juce::Path bent (const juce::Path& in, F&& move, float step = 3.0f)
{
    juce::Path out; juce::PathFlatteningIterator it (in, {}, 0.4f); bool open = false; juce::Point<float> was;
    while (it.next())
    {
        const juce::Point<float> a (it.x1, it.y1), b (it.x2, it.y2); const int n = juce::jmax (1, (int) (a.getDistanceFrom (b) / step));
        if (! open || a.getDistanceFrom (was) > 0.001f) out.startNewSubPath (move (a));
        open = ! it.closesSubPath; was = b;
        for (int i = 1; i <= n; ++i) out.lineTo (move (a + (b - a) * ((float) i / (float) n)));
        if (it.closesSubPath) out.closeSubPath();
    }
    return out;
}

// The name, in recording tape. The second AGAIN has been through a room a few times.
inline void drawTitle (juce::Graphics& g, juce::Rectangle<float> area)
{
    const juce::String text = "AGAIN AND AGAIN"; const float size = area.getHeight(); juce::Path all; float x = area.getX();
    for (int i = 0; i < text.length(); ++i)
    {
        if (text[i] == ' ') { x += size * 0.42f; continue; }
        auto l = letter ((char) text[i]).createPathWithRoundedCorners (0.12f); const float w = l.getBounds().getRight();
        l.applyTransform (juce::AffineTransform::scale (size).translated (x, area.getY()));
        const float worn = i < 6 ? 0.0f : i < 10 ? 0.35f : 0.6f + 0.25f * (float) (i - 10);
        if (worn > 0) l = bent (l, [&] (juce::Point<float> p) { return p.translated (worn * size * 0.045f * std::sin (p.y / size * 13.0f), worn * size * 0.03f * std::sin (p.x / size * 15.0f)); }, 2.0f);
        all.addPath (l); x += (w + 0.31f) * size;
    }
    const auto round = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (ink);     g.strokePath (all, round (size * 0.31f));
    g.setColour (tomato);  g.strokePath (all, round (size * 0.19f));
    g.setColour (mustard); g.strokePath (all, round (size * 0.05f));
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::ComboBox::backgroundColourId, cream);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::PopupMenu::backgroundColourId, cream);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, tomato);
        setColour (juce::PopupMenu::highlightedTextColourId, cream);
        setColour (juce::TooltipWindow::backgroundColourId, cream);
        setColour (juce::TooltipWindow::textColourId, ink);
        setColour (juce::TooltipWindow::outlineColourId, ink);
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, tomato);
        setColour (juce::TextEditor::backgroundColourId, ink);
        setColour (juce::TextEditor::textColourId, cream);
        setColour (juce::TextEditor::focusedOutlineColourId, mustard);
        setColour (juce::CaretComponent::caretColourId, mustard);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15); }
    juce::Font getPopupMenuFont() override { return font (15); }
    juce::Font getLabelFont (juce::Label&) override { return font (13); }

    // A reel of tape: the more, the fuller.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float from, float to, juce::Slider& s) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3); const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f, angle = from + pos * (to - from); const bool on = s.isMouseOverOrDragging() || s.hasKeyboardFocus (true);
        const auto disc = [&] (float q) { return juce::Rectangle<float> (q * 2, q * 2).withCentre (c); };
        juce::Path track, value; track.addCentredArc (c.x, c.y, r - 1, r - 1, 0, from, to, true);
        const float zero = s.getMinimum() < 0 ? from + (float) s.valueToProportionOfLength (0) * (to - from) : from;
        value.addCentredArc (c.x, c.y, r - 1, r - 1, 0, zero, angle, true);
        g.setColour (ink.withAlpha (0.55f)); g.strokePath (track, juce::PathStrokeType (4)); g.setColour (mustard); g.strokePath (value, juce::PathStrokeType (4));
        const float o = r - 5.5f;
        g.setColour (on ? juce::Colours::white : cream); g.fillEllipse (disc (o));
        g.setColour (brown); g.fillEllipse (disc (o * (0.52f + 0.36f * pos))); g.setColour (brownDark.withAlpha (0.5f)); g.drawEllipse (disc (o * (0.48f + 0.2f * pos)), 1);
        g.setColour (ink); g.drawEllipse (disc (o), 2);
        g.setColour (cream); g.fillEllipse (disc (o * 0.42f)); g.setColour (ink); g.drawEllipse (disc (o * 0.42f), 1.5f);
        for (int i = 0; i < 3; ++i) g.fillEllipse (juce::Rectangle<float> (o * 0.13f, o * 0.13f).withCentre (c.getPointOnCircumference (o * 0.22f, angle + (float) i * juce::MathConstants<float>::twoPi / 3)));
        g.setColour (ink); g.drawLine ({ c.getPointOnCircumference (o * 0.42f, angle), c.getPointOnCircumference (o * 0.98f, angle) }, 6.5f);
        g.setColour (tomato); g.drawLine ({ c.getPointOnCircumference (o * 0.46f, angle), c.getPointOnCircumference (o * 0.96f, angle) }, 3.5f);
    }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    {
        const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (1);
        g.setColour (b.isMouseOver (true) || b.hasKeyboardFocus (true) ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
        juce::Path t; const float cx = (float) w - 13, cy = (float) h * 0.5f;
        t.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 4);
        g.setColour (tomato); g.fillPath (t);
    }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override
    {
        l.setBounds (4, 1, b.getWidth() - 26, b.getHeight() - 2); l.setFont (getComboBoxFont (b));
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1);
        g.setColour (down || b.getToggleState() ? mustard : over ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (ink); g.setFont (font (14, true));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4), juce::Justification::centred, 2);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> at, juce::Rectangle<int> parent) override
    {
        const auto l = tip (text);
        const int w = (int) l.getWidth() + 18, h = (int) l.getHeight() + 14;
        return juce::Rectangle<int> (at.x > parent.getCentreX() ? at.x - w - 12 : at.x + 20, at.y > parent.getCentreY() ? at.y - h - 6 : at.y + 14, w, h).constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.fillAll (cream); g.setColour (ink); g.drawRect (0, 0, w, h, 2);
        tip (text).draw (g, juce::Rectangle<int> (w, h).toFloat().reduced (9, 7));
    }
private:
    static juce::TextLayout tip (const juce::String& text)
    {
        juce::AttributedString s; s.setWordWrap (juce::AttributedString::byWord); s.append (text, font (14), ink);
        juce::TextLayout l; l.createLayout (s, 270); return l;
    }
};
} // namespace look
