// Draws the manual's pictures from the plugin itself:  Art <folder> <list>
// Each line of the list:  name  scale  x,y,w,h  setting=value ...     a piece of the window, in window units (1120 x 826)
//                         name  scale  icon=n | speaker=n | mic=n | logo     one thing, with nothing behind it
//                         name  0      outline  words ...                     the outline of some lettering, as numbers, for the web page's tape
// Settings are parameter names. Also: only=tape or only=shelf (just that, with nothing behind it), preset=n (goes first), take=n (records something and goes to that take), room=2 (shows its tab).
#include "PluginProcessor.h"
#include "Look.h"
#define private public   // only this drawing tool looks inside
#include "PluginEditor.h"
#undef private
static void write (const juce::Image& img, const juce::File& f) { f.deleteFile(); juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out); }
static void outline (const juce::String& words, const juce::File& f)
{
    juce::GlyphArrangement a; a.addLineOfText (look::font (23, true), words, 0, 0); juce::Path p; a.createPath (p); const auto b = p.getBounds(); p.applyTransform (juce::AffineTransform::translation (-b.getX(), -b.getCentreY()));
    juce::String s; s << "{\"width\":" << juce::String (b.getWidth(), 1) << ",\"lines\":["; bool first = true, open = false; juce::Point<float> was;
    const auto n = [] (float v) { return juce::String (v, 1); };
    for (juce::PathFlatteningIterator it (p, {}, 0.25f); it.next();)
    {
        if (! open || was.getDistanceFrom ({ it.x1, it.y1 }) > 0.001f) { s << (first ? "[" : "],[") << n (it.x1) << "," << n (it.y1); first = false; }
        s << "," << n (it.x2) << "," << n (it.y2); was = { it.x2, it.y2 }; open = ! it.closesSubPath;
    }
    f.replaceWithText (s + "]]}");
}
int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("Art <folder> <list>"); return 1; }
    const juce::ScopedJuceInitialiser_GUI init; const auto here = juce::File::getCurrentWorkingDirectory(); const auto dir = here.getChildFile (argv[1]); dir.createDirectory();
    const auto temp = juce::File::createTempFile ("again"); temp.createDirectory(); Shelves::presets() = temp;   // not the owner's presets
    int bad = 0; juce::StringArray lines; here.getChildFile (argv[2]).readLines (lines);
    for (const auto& line : lines)
    {
        auto w = juce::StringArray::fromTokens (line, " ", ""); w.removeEmptyStrings(); if (w.size() < 3 || w[0].startsWith ("#")) continue;
        const auto f = dir.getChildFile (w[0] + ".png"); const float scale = w[1].getFloatValue(); const int which = w[2].fromFirstOccurrenceOf ("=", false, false).getIntValue();
        if (w[2] == "outline") { outline (w.joinIntoString (" ", 3), f.withFileExtension ("json")); continue; }
        AgainProcessor p; p.setNonRealtime (true); p.setPlayConfigDetails (2, 2, 48000, 512);
        if (! w[2].containsChar (','))
        {
            const bool icon = w[2].startsWith ("icon"), logo = w[2] == "logo"; const juce::Rectangle<float> r (logo ? 440.0f : icon ? 48.0f : 84.0f, logo ? 52.0f : icon ? 40.0f : 78.0f);
            juce::Image img (juce::Image::ARGB, juce::roundToInt (r.getWidth() * scale), juce::roundToInt (r.getHeight() * scale), true); juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (scale)); RoomScene s (p);
            if (logo) look::drawTitle (g, { 10, 9, 0, 33 }); else if (icon) RoomScene::drawPlaceIcon (g, r, which); else if (w[2].startsWith ("speaker")) s.drawSpeaker (g, { 42, 70 }, 1, which, false); else s.drawMic (g, { 42, 73 }, 1, which, false);
            write (img, f); continue;
        }
        int take = -1; bool second = false, tapeOnly = false, shelfOnly = false; p.loadPreset (0);
        for (int i = 3; i < w.size(); ++i)
        {
            const auto id = w[i].upToFirstOccurrenceOf ("=", false, false), v = w[i].fromFirstOccurrenceOf ("=", false, false);
            if (id == "preset") p.loadPreset (v.getIntValue());
            else if (id == "take") take = v.getIntValue();
            else if (id == "only") (v == "tape" ? tapeOnly : shelfOnly) = true;
            else if (id == "room") second = v == "2";
            else if (id == "place1" || id == "place2") p.moveInto (id == "place2", v.getIntValue());
            else if (p.apvts.getParameter (id) != nullptr) p.setParameter (id, v.getFloatValue());
            else { std::printf ("%s: no setting called %s\n", w[0].toRawUTF8(), id.toRawUTF8()); ++bad; }
        }
        p.prepareToPlay (48000, 512); AgainEditor e (p); juce::MidiBuffer m; double ph = 0;
        const auto run = [&] (double secs, bool sound) { for (int at = 0; at < secs * 48000; at += 512) { juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const double t = (at + i) / 48000.0; ph += (140 + 40 * std::sin (t * 3)) / 48000; const float v = sound ? (float) (0.5 * (2 * (ph - std::floor (ph)) - 1) * std::pow (std::abs (std::sin (t * 7)), 2)) : 0; b.setSample (0, i, v); b.setSample (1, i, v); } p.processBlock (b, m); } };
        if (take >= 0) { const float was = p.value ("seconds"); p.setParameter ("seconds", 2); run (2.6, true); p.engine.jumpTo = (float) take; run (0.9, p.value ("how") > 0.5f); p.setParameter ("seconds", was); }
        e.house.scene.setSelected (second); if (second) e.house.tab2.onClick();
        for (int i = 0; i < 90; ++i) e.house.scene.tick (1.0 / 30);
        const auto xy = juce::StringArray::fromTokens (w[2], ",", ""); const float fit = (float) e.getWidth() / 1120.0f; const juce::Rectangle<float> area (xy[0].getFloatValue() * fit, xy[1].getFloatValue() * fit, xy[2].getFloatValue() * fit, xy[3].getFloatValue() * fit);
        if (tapeOnly || shelfOnly) { juce::Image img (juce::Image::ARGB, juce::roundToInt (xy[2].getFloatValue() * scale), juce::roundToInt (xy[3].getFloatValue() * scale), true); juce::Graphics g (img); g.addTransform (juce::AffineTransform::translation (-xy[0].getFloatValue(), -xy[1].getFloatValue()).scaled (scale)); if (tapeOnly) e.house.scene.drawTape (g); else e.house.scene.drawShelf (g); write (img, f); continue; }
        write (e.createComponentSnapshot (area.toNearestInt(), true, scale / fit), f);
    }
    temp.deleteRecursively(); return bad;
}
