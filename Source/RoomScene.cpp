#include "RoomScene.h"
using namespace look;
using P = juce::Point<float>; using R = juce::Rectangle<float>;
static const float kPi = juce::MathConstants<float>::pi;
static juce::PathStrokeType pen (float w) { return { w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }
static void blob (juce::Graphics& g, const juce::Path& p, C fill, float line = 2.2f) { g.setColour (fill); g.fillPath (p); g.setColour (ink); g.strokePath (p, pen (line)); }
static void box (juce::Graphics& g, R r, C fill, float corner = 3, float line = 2.2f) { juce::Path p; p.addRoundedRectangle (r, corner); blob (g, p, fill, line); }
static void oval (juce::Graphics& g, R r, C fill, float line = 2.2f) { juce::Path p; p.addEllipse (r); blob (g, p, fill, line); }
static juce::String count (float v) { return std::abs (v - std::round (v)) < 0.06f ? juce::String (juce::roundToInt (v)) : juce::String (v, 1); }
static R disc (P c, float r) { return R (2 * r, 2 * r).withCentre (c); }
static void line (juce::Graphics& g, std::initializer_list<P> pts, C c, float w) { juce::Path p; bool first = true; for (auto q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } g.setColour (c); g.strokePath (p, pen (w)); }

struct Paint { C wall, side, floor, trim; };
static Paint paintOf (int place)
{
    switch (place)
    {
        case 0: return { C (0xfff2b950), C (0xffd69a3a), C (0xffa85f3c), C (0xffe0a03f) };
        case 1: return { C (0xffa9dcd3), C (0xff83bdb7), C (0xff5f9ea0), C (0xff8cc8c1) };
        case 2: return { C (0xff9c5b3a), C (0xff7d452d), C (0xff6a3a28), C (0xff8b4f33) };
        case 3: return { C (0xffc9bcae), C (0xffa99b90), C (0xff8a7d78), C (0xffb5a79b) };
        case 4: return { C (0xffbfe4ea), C (0xff97c7d3), C (0xff3b9fc0), C (0xff9fd2dc) };
        case 5: return { C (0xffb9a5c9), C (0xff9582ab), C (0xff7b6a90), C (0xffa591b8) };
        case 6: return { C (0xffc98a5c), C (0xffa66d47), C (0xff8a583a), C (0xffb87b50) };
        case 7: return { C (0xff486a94), C (0xffb5443a), C (0xff6d3036), C (0xff3a5577) };
        case 8: return { C (0xffa8ae98), C (0xff88907c), C (0xff6c7364), C (0xff989f89) };
        default: return { C (0xffeef6f7), C (0xffcfe0e4), C (0xffb7cfd6), C (0xffdbe9ec) };
    }
}

RoomScene::RoomScene (AgainProcessor& p) : proc (p)
{
    setTitle ("The house"); setMouseCursor (juce::MouseCursor::NormalCursor);
    juce::GlyphArrangement a; a.addLineOfText (font (23, true), "This is a room. I will say this once, and then the room will say it for me.", 0, 0);
    a.createPath (sentence); const auto b = sentence.getBounds(); sentence.applyTransform (juce::AffineTransform::translation (-b.getX(), -b.getCentreY())); sentenceWidth = b.getWidth();
}

void RoomScene::tick (double dt)
{
    auto& e = proc.engine; time += dt; reels += dt * e.reelSpeed.load() * 2.4;
    in += (e.inLevel.load() - in) * 0.45f; out += (e.outLevel.load() - out) * 0.45f; heard += (e.heard.load() - heard) * 0.25f;
    const bool any = live ("how") > 0.5f || e.state.load() == again::State::playing;
    const float want = any ? 1 - std::exp (-heard / 7.0f) : 0.0f; dissolve += (want - dissolve) * 0.12f;
    if (time > nextBlink) { blink = 1; nextBlink = time + 1.7 + std::fmod (time * 7.31, 3.2); } blink = std::max (0.0f, blink - (float) dt * 7); startled = std::max (0.0f, startled - (float) dt * 0.8f);
    const float share = any ? again::roomTwoShare ((again::Route) juce::roundToInt (live ("route")), juce::jmax (1, juce::roundToInt (heard)), live ("takes")) : 0.0f; moved += (share - moved) * 0.14f;
    notes = {};
    if (live ("how") > 0.5f) notes = e.liveNotes(); else if (const auto t = e.take (juce::roundToInt (e.heard.load())); t && any) notes = t->notes;
    repaint();
}

// ---- where things are
RoomScene::Shape RoomScene::shape (int room) const
{
    const auto s = proc.readSound(); const auto r = again::Responses::tuned (s.room[(size_t) room], s);
    // As walls creep, the drawing creeps too
    const float creep = std::pow (1 - 0.01f * s.creep, juce::jmax (0.0f, heard - 1));
    const auto scale = [] (float m, float lo, float hi) { return juce::jlimit (lo * 0.8f, hi, lo + (hi - lo) * std::pow (std::log (juce::jmax (0.4f, m) / 0.4f) / std::log (150.0f), 0.8f)); };
    const float w = scale (r.w * creep, 170, 478), h = scale (r.h * creep, 124, 262), cx = room == 0 ? 268.0f : 852.0f;
    Shape o; o.front = { cx - w / 2, 372 - h, w, h }; o.deep = juce::jlimit (0.34f, 0.86f, 0.86f - 0.52f * std::log (juce::jmax (0.4f, r.d * creep) / 0.4f) / std::log (150.0f));
    o.vanish = { cx, o.front.getY() + h * 0.42f };
    o.back = R (w * o.deep, h * o.deep).withPosition (cx - w * o.deep / 2, o.vanish.y - h * 0.42f * o.deep);
    o.things = juce::jlimit (0.72f, 1.15f, h / juce::jmax (0.5f, r.h * creep) / 72.0f);
    return o;
}
P RoomScene::personAt() const
{
    const auto a = shape (0).floor (0.86f, 0.12f), b = shape (1).floor (0.14f, 0.12f); const float t = moved * moved * (3 - 2 * moved);
    return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
}
RoomScene::Spot RoomScene::at (P p) const
{
    if (p.y > 440 && p.x < 1099) { const float fx = 23.3f + (live ("takes") + 1) * 32.5f; if (p.y < 466 && p.x > fx - 9 && p.x < fx + 24) return { Part::flag }; }
    if (p.y > 452) { const int n = (int) std::floor ((p.x - 24) / 32.5f); if (n >= 0 && n <= again::kMaxTakes) { const float f = 23.3f + (live ("takes") + 1) * 32.5f; if (p.y < 466 && p.x > f - 9 && p.x < f + 24) return { Part::flag }; return { Part::box, 0, n }; } return {}; }
    if (p.y > 378) return { Part::tape };
    if (p.getDistanceFrom (personAt().translated (0, -34)) < 32) return { Part::person };
    if (p.getDistanceFrom ({ 560, 338 }) < 34) return { Part::door };
    for (int r = 0; r < 2; ++r)
    {
        const auto s = shape (r);
        for (bool spk : { false, true }) { const float z = s.things * s.size (live (juce::String (spk ? "spkY" : "micY") + juce::String (r + 1)) * 0.01f); if (R (54 * z + 8, 64 * z + 10).withCentre (gearAt (r, spk).translated (0, -28 * z)).contains (p)) return { spk ? Part::speaker : Part::mic, r }; }
        const auto inside = s.front.expanded (9);
        if (! inside.contains (p)) continue;
        if (std::abs (p.x - s.front.getX()) < 9 || std::abs (p.x - s.front.getRight()) < 9) return { Part::sideWall, r };
        if (std::abs (p.y - s.front.getY()) < 9) return { Part::ceiling, r };
        if (std::abs (p.y - s.back.getBottom()) < 7 && p.x > s.back.getX() && p.x < s.back.getRight()) return { Part::backWall, r };
        return { Part::room, r };
    }
    return {};
}

// ---- the mouse
void RoomScene::change (const juce::String& id, float plain)
{
    auto* q = proc.apvts.getParameter (id); if (std::find (gestures.begin(), gestures.end(), q) == gestures.end()) { q->beginChangeGesture(); gestures.push_back (q); }
    q->setValueNotifyingHost (q->convertTo0to1 (q->getNormalisableRange().getRange().clipValue (plain)));
}
void RoomScene::letGo() { for (auto* q : gestures) q->endChangeGesture(); gestures.clear(); }
void RoomScene::mouseMove (const juce::MouseEvent& e)
{
    const auto was = hot; hot = at (e.position);
    if (! (was == hot))
        setMouseCursor (hot.part == Part::sideWall ? juce::MouseCursor::LeftRightResizeCursor : hot.part == Part::ceiling || hot.part == Part::backWall ? juce::MouseCursor::UpDownResizeCursor : hot.part == Part::speaker || hot.part == Part::mic || hot.part == Part::flag ? juce::MouseCursor::DraggingHandCursor
                        : hot.part == Part::none || hot.part == Part::tape ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
}
void RoomScene::mouseDown (const juce::MouseEvent& e)
{
    held = hot = at (e.position); from = e.position; dragged = exporting = false; const juce::String n (held.room + 1);
    if (held.part == Part::box && e.mods.isPopupMenu()) { if (onTakeMenu) onTakeMenu (held.take); held = {}; return; }
    switch (held.part)
    {
        case Part::speaker: startA = live ("spkX" + n); startB = live ("spkY" + n); break;
        case Part::mic:     startA = live ("micX" + n); startB = live ("micY" + n); break;
        case Part::sideWall: startA = live ("width" + n); break;
        case Part::ceiling:  startA = live ("height" + n); break;
        case Part::backWall: startA = live ("depth" + n); break;
        case Part::person: case Part::cat: change ("clap", 1); startled = 1; break;
        case Part::door: proc.setParameter ("route", (float) ((juce::roundToInt (live ("route")) + 1) % 5)); break;
        case Part::box:
            if (live ("pace") < 0.5f || (float) held.take > live ("takes")) change ("takes", (float) held.take);
            proc.engine.jumpTo = (float) held.take; break;
        default: break;
    }
    if ((held.part == Part::room || held.part == Part::speaker || held.part == Part::mic || held.part == Part::sideWall || held.part == Part::ceiling || held.part == Part::backWall) && onRoomPicked) onRoomPicked (held.room);
}
void RoomScene::mouseDrag (const juce::MouseEvent& e)
{
    const auto d = e.position - from; if (d.getDistanceFromOrigin() > 4) dragged = true; if (! dragged) return;
    const juce::String n (held.room + 1); const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f; const auto s = shape (held.room);
    switch (held.part)
    {
        case Part::speaker: case Part::mic:
        {
            const juce::String a (held.part == Part::speaker ? "spk" : "mic"); const float z = s.size (startB * 0.01f);
            change (a + "X" + n, startA + fine * d.x / (s.front.getWidth() * z) * 100); change (a + "Y" + n, startB - fine * d.y / juce::jmax (30.0f, s.front.getBottom() - s.back.getBottom()) * 100); break;
        }
        case Part::sideWall: change ("width" + n, startA * std::exp (fine * (from.x < s.vanish.x ? -d.x : d.x) * 0.018f)); break;
        case Part::ceiling:  change ("height" + n, startA * std::exp (-fine * d.y * 0.022f)); break;
        case Part::backWall: change ("depth" + n, startA * std::exp (-fine * d.y * 0.035f)); break;
        case Part::flag: change ("takes", juce::jlimit (0.0f, (float) again::kMaxTakes, e.mods.isShiftDown() ? (e.position.x - 23.3f) / 32.5f - 1 : std::round ((e.position.x - 23.3f) / 32.5f - 1))); break;
        case Part::box:
            if (exporting) break;
            if (d.y < -70 || d.y > 60)   // pulled off the shelf: it goes wherever it is dropped
            {
                exporting = true; const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Again and Again").getChildFile ("Take " + juce::String (held.take).paddedLeft ('0', 2) + " " + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".wav");
                if (proc.saveTake (held.take, f)) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
                break;
            }
            if (const int t = juce::jlimit (0, again::kMaxTakes, (int) std::floor ((e.position.x - 24) / 32.5f)); std::abs (d.y) < 40)
            {
                if (live ("pace") < 0.5f || (float) t > live ("takes")) change ("takes", (float) t);
                proc.engine.jumpTo = (float) t;
            }
            break;
        default: break;
    }
    repaint();
}
void RoomScene::mouseUp (const juce::MouseEvent&)
{
    if (held.part == Part::person || held.part == Part::cat) change ("clap", 0);
    letGo();
    if (! dragged && (held.part == Part::speaker || held.part == Part::mic) && onGearClicked) onGearClicked (held.room, held.part == Part::speaker, disc (gearAt (held.room, held.part == Part::speaker), 14).toNearestInt());
    held = {};
}
juce::String RoomScene::getTooltip()
{
    switch (hot.part)
    {
        case Part::speaker:  return "The speaker. Drag it about: where it stands decides which notes the room picks up. Click to change it.";
        case Part::mic:      return "The microphone. Drag it about. Close to the speaker the words last longer; far away the room takes over sooner. Click to change it.";
        case Part::sideWall: return "Drag to make the room wider or narrower.";
        case Part::ceiling:  return "Drag to raise or lower the ceiling.";
        case Part::backWall: return "Drag up to make the room deeper, down for shallower.";
        case Part::person:   return "Click to clap. You hear it whatever else is going on, and it can start a recording.";
        case Part::door:     return "The door. Click to choose how the takes are shared between the two rooms.";
        case Part::box:      return hot.take == 0 ? "Take 0: what was said. Click to hear it. Drag it up out of the shelf to keep it as a file." : "Take " + juce::String (hot.take) + ". Click to go to it. Drag it up out of the shelf and drop it in your song.";
        case Part::flag:     return "The last take. Drag to choose how many times this happens. Shift for part of a take.";
        case Part::tape:     return "What is on the tape. Drop a sound file here to use that instead of recording.";
        default: return {};
    }
}

// ---- drawing
juce::Path RoomScene::wavy (const juce::Path& p, float amount) const
{
    if (amount < 0.05f) return p;
    const float t = (float) time; return bent (p, [&] (P q) { return q.translated (amount * std::sin (q.y * 0.16f + t * 3.1f) + amount * 0.3f * std::sin (q.y * 0.37f - t * 4.3f), 0); }, 2.5f);
}
juce::String RoomScene::statusWords() const
{
    const auto& e = proc.engine; if (live ("hold") > 0.5f) return "Somebody is holding the reels.";
    if (live ("how") > 0.5f) return heard < 0.05f ? "Live. The room is waiting its turn." : "Live, through every take at once.";
    switch (e.state.load())
    {
        case again::State::empty:     return "Press RECORD and say something.";
        case again::State::listening: return "Listening. Say something.";
        case again::State::waiting:   return "Waiting for the bar.";
        case again::State::recording: return "Recording. Carry on.";
        case again::State::playing:   return ! e.rolling.load() ? "Stopped. It will go on with the song." : e.made.load() < juce::roundToInt (e.heard.load()) ? "Rewinding..." : heard < 0.5f ? "That is what you said." : heard < 4 ? "Still words, mostly." : heard < 9 ? "The room is joining in." : heard < 18 ? "Mostly the room now." : "Only the room.";
    }
    return {};
}

void RoomScene::paint (juce::Graphics& g)
{
    g.fillAll (night);
    g.setColour (nightDeep); g.fillRect (0, 0, W, 92);
    for (int i = 0; i < 46; ++i) { const float x = std::fmod ((float) i * 197.3f, (float) W), y = 100 + std::fmod ((float) i * 71.7f, 270.0f), z = 1.0f + (float) (i % 3) * 0.5f; g.setColour (cream.withAlpha (0.25f + 0.2f * std::sin ((float) time * 1.3f + (float) i))); g.fillEllipse (disc ({ x, y }, z)); }
    oval (g, disc ({ 560, 178 }, 34), mustard.brighter (0.55f), 2.6f); g.setColour (mustard.withAlpha (0.55f)); for (auto q : { R (548, 160, 13, 11), R (568, 180, 17, 15), R (545, 188, 8, 7) }) g.fillEllipse (q);
    g.setColour (nightDeep); g.fillRect (0, 372, W, H - 372);
    const int route = juce::roundToInt (live ("route"));
    drawRoom (g, 0, true); drawRoom (g, 1, route != 0);

    // The door between them
    {
        const float open = route == 0 ? 0.0f : route == 4 ? 1.0f : 0.55f; const bool over = hot.part == Part::door; const R d (538, 300, 44, 72);
        box (g, d.expanded (5, 5).withTrimmedBottom (5), over ? mustard : brown, 2); g.setColour (open > 0 ? mustard.brighter (0.4f) : ink); g.fillRect (d);
        const float w = 44 * (1 - 0.72f * open), slant = 9 * open; juce::Path leaf; leaf.startNewSubPath (d.getX(), d.getY()); leaf.lineTo (d.getX() + w, d.getY() + slant); leaf.lineTo (d.getX() + w, d.getBottom() - slant * 0.3f); leaf.lineTo (d.getX(), d.getBottom()); leaf.closeSubPath();
        blob (g, leaf, tomato); g.setColour (mustard); g.fillEllipse (disc ({ d.getX() + w - 7, d.getCentreY() + 4 }, 3));
    }
    const auto who = personAt(); const float t = shape (moved > 0.5f ? 1 : 0).things; drawPerson (g, who, juce::jlimit (0.72f, 1.1f, t));
    drawTape (g); drawShelf (g); drawSign (g);
    drawTitle (g, { 28, 20, 0, 33 });
    g.setColour (cream); g.setFont (font (15)); g.drawText (juce::String ("Record it. Play it into a room. Record that.   v") + JucePlugin_VersionString, 24, 64, 480, 20, juce::Justification::centredLeft);
    if (fileOver) { g.setColour (mustard.withAlpha (0.3f)); g.fillAll(); g.setColour (cream); g.setFont (font (30, true)); g.drawText ("Drop it. I will play that instead.", getLocalBounds(), juce::Justification::centred); }
}

void RoomScene::drawRoom (juce::Graphics& g, int room, bool lit)
{
    const auto s = shape (room); const juce::String n (room + 1); const int place = juce::roundToInt (live ("place" + n)); const auto c = paintOf (place); const auto f = s.front, b = s.back;
    const auto quad = [&] (P p1, P p2, P p3, P p4, C col) { juce::Path p; p.startNewSubPath (p1); p.lineTo (p2); p.lineTo (p3); p.lineTo (p4); p.closeSubPath(); blob (g, p, col, 2); };
    juce::Path glow; glow.addRoundedRectangle (f.expanded (12), 14); g.setColour (c.wall.withAlpha (lit ? 0.16f + 0.25f * juce::jmin (1.0f, out) * (room == 0 ? 1 - moved : moved) : 0.05f)); g.fillPath (glow);
    quad (f.getTopLeft(), f.getTopRight(), b.getTopRight(), b.getTopLeft(), c.side.darker (0.2f));
    quad (f.getTopLeft(), b.getTopLeft(), b.getBottomLeft(), f.getBottomLeft(), c.side); quad (f.getTopRight(), b.getTopRight(), b.getBottomRight(), f.getBottomRight(), c.side);
    quad (f.getBottomLeft(), b.getBottomLeft(), b.getBottomRight(), f.getBottomRight(), c.floor);
    g.setColour (c.wall); g.fillRect (b);
    { juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (f.toNearestInt()); drawDecor (g, s, place); }
    g.setColour (ink); g.drawRect (b, 2);

    // The notes the room is keeping, drawn between its walls
    if (lit && notes[0] > 0)
    {
        const std::array<C, 3> cols { tomato, tealDark, night }; const float here = room == 0 ? 1 - moved : moved; const auto sp = proc.readSound(); const float wall = again::wallHz (again::Responses::tuned (sp.room[(size_t) room], sp).w);
        for (size_t i = 0; i < 3; ++i)
        {
            const float humps = juce::jlimit (1.0f, 13.0f, std::round (notes[i] / wall)), a = b.getHeight() * 0.17f * juce::jmin (1.0f, out * 1.8f) * dissolve * here * (float) std::sin (time * (5.0 + (double) i * 1.7)), y = b.getY() + b.getHeight() * (0.3f + 0.2f * (float) i);
            juce::Path w; for (int k = 0; k <= 80; ++k) { const float x = (float) k / 80; const P p (b.getX() + x * b.getWidth(), y + a * std::cos (x * humps * kPi)); if (k == 0) w.startNewSubPath (p); else w.lineTo (p); }
            g.setColour (cols[i].withAlpha (juce::jmin (0.9f, dissolve * here * 1.3f))); g.strokePath (w, pen (3));
        }
    }
    // Furniture, by the amount
    const float soft = live ("sofas" + n) * 0.01f;
    for (int i = 0; i < 4; ++i)
    {
        if (soft < 0.12f + 0.24f * (float) i) break;
        const float x[] { 0.5f, 0.16f, 0.84f, 0.34f }, y[] { 0.9f, 0.82f, 0.82f, 0.68f }; const auto p = s.floor (x[i], y[i]); const float z = s.things * s.size (y[i]) * 1.25f; const C col = i % 2 == 0 ? teal : pink;
        box (g, { p.x - 26 * z, p.y - 32 * z, 52 * z, 24 * z }, col, 5 * z); box (g, { p.x - 32 * z, p.y - 20 * z, 12 * z, 19 * z }, col.brighter (0.15f), 4 * z); box (g, { p.x + 20 * z, p.y - 20 * z, 12 * z, 19 * z }, col.brighter (0.15f), 4 * z); box (g, { p.x - 21 * z, p.y - 14 * z, 42 * z, 11 * z }, col.darker (0.12f), 3 * z);
    }
    if (room == 0) { const auto p = s.floor (0.5f, 0.12f); drawCat (g, p, s.things); }
    const float sy = live ("spkY" + n) * 0.01f, my = live ("micY" + n) * 0.01f; const auto sp = gearAt (room, true), mp = gearAt (room, false);
    const auto speaker = [&] { drawSpeaker (g, sp, s.things * s.size (sy), juce::roundToInt (live ("speaker")), (hot.part == Part::speaker || held.part == Part::speaker) && hot.room == room); };
    const auto mic = [&] { drawMic (g, mp, s.things * s.size (my), juce::roundToInt (live ("mic")), (hot.part == Part::mic || held.part == Part::mic) && hot.room == room); };
    if (sy > my) { speaker(); mic(); } else { mic(); speaker(); }
    if (! lit)
    {
        g.setColour (nightDeep.withAlpha (0.66f)); g.fillRect (f.expanded (1));
        const R sign = R (126, 34).withCentre ({ f.getCentreX(), f.getY() + f.getHeight() * 0.36f }); line (g, { { sign.getX() + 20, sign.getY() }, { sign.getCentreX(), sign.getY() - 16 }, { sign.getRight() - 20, sign.getY() } }, cream, 2);
        box (g, sign, cream); g.setColour (tomato.darker (0.2f)); g.setFont (font (17, true)); g.drawText ("ROOM TO LET", sign, juce::Justification::centred);
    }
    g.setColour (room == selected ? cream : ink); g.drawRoundedRectangle (f.expanded (2), 3, room == selected ? 3.5f : 3.0f);
    const auto lightUp = [&] (Part p, P a, P z) { if ((held.part == p && held.room == room) || (held.part == Part::none && hot.part == p && hot.room == room)) { g.setColour (mustard); g.drawLine ({ a, z }, 6); } };
    lightUp (Part::sideWall, f.getTopLeft(), f.getBottomLeft()); lightUp (Part::sideWall, f.getTopRight(), f.getBottomRight()); lightUp (Part::ceiling, f.getTopLeft(), f.getTopRight()); lightUp (Part::backWall, b.getBottomLeft(), b.getBottomRight());

    // What each pair of walls sings
    const auto sound = proc.readSound(); const auto r = again::Responses::tuned (sound.room[(size_t) room], sound);
    const auto metres = [] (float m) { return juce::String (m, m < 10 ? 2 : 1) + " m"; }; const auto sing = [] (float m) { return again::wallHz (m) < 16 ? juce::String() : "  " + juce::String (again::noteName (again::wallHz (m))); };
    g.setColour (cream); g.setFont (font (14, true));
    g.drawText (metres (r.w) + sing (r.w), R (190, 18).withCentre ({ f.getCentreX(), f.getY() - 12 }), juce::Justification::centred);
    const float edge = room == 0 ? f.getX() - 8 : f.getRight() + 8;
    if (f.getWidth() < 400)
    {
        const R side = room == 0 ? R (edge - 74, f.getCentreY() - 20, 70, 40) : R (edge + 4, f.getCentreY() - 20, 70, 40); const auto just = room == 0 ? juce::Justification::centredRight : juce::Justification::centredLeft;
        g.drawText (metres (r.h), side.withHeight (19), just); g.drawText (sing (r.h).trim(), side.withTrimmedTop (19), just);
    }
    else g.drawText (metres (r.h) + sing (r.h), R (130, 18).withPosition (f.getX() + 6, f.getY() + 6), juce::Justification::centredLeft);
}

void RoomScene::drawDecor (juce::Graphics& g, const Shape& s, int place)
{
    const auto b = s.back, f = s.front; const auto c = paintOf (place); const float u = b.getHeight() / 100;
    const auto in = [&] (float x, float y) { return P (b.getX() + x * b.getWidth(), b.getY() + y * b.getHeight()); };
    const auto tiles = [&] (int across, int down, C col) { g.setColour (col); for (int i = 1; i < across; ++i) g.fillRect (b.getX() + b.getWidth() * (float) i / (float) across, b.getY(), 1.3f, b.getHeight()); for (int i = 1; i < down; ++i) g.fillRect (b.getX(), b.getY() + b.getHeight() * (float) i / (float) down, b.getWidth(), 1.3f); };
    const auto boards = [&] (int n, C col) { for (int i = 1; i < n; ++i) { const float x = (float) i / (float) n; line (g, { s.floor (x, 0), s.floor (x, 1) }, col, 1.4f); } };
    switch (place)
    {
        case 0:
            for (int i = 0; i < 12; i += 2) { g.setColour (c.trim); g.fillRect (b.getX() + b.getWidth() * (float) i / 12, b.getY(), b.getWidth() / 12, b.getHeight()); }
            boards (9, c.floor.darker (0.25f));
            { const auto p = s.floor (0.5f, 0.45f); juce::Path rug; rug.addEllipse (p.x - f.getWidth() * 0.27f, p.y - 13, f.getWidth() * 0.54f, 26); blob (g, rug, tomato); g.setColour (mustard); g.drawEllipse (rug.getBounds().reduced (12, 5), 2); }
            box (g, R (34 * u, 26 * u).withCentre (in (0.24f, 0.32f)), cream); g.setColour (teal); g.fillRect (R (26 * u, 9 * u).withCentre (in (0.24f, 0.37f))); g.setColour (tomato); g.fillEllipse (disc (in (0.24f, 0.29f), 4 * u));
            box (g, R (30 * u, 34 * u).withCentre (in (0.76f, 0.34f)), nightDeep); g.setColour (cream); g.fillEllipse (disc (in (0.79f, 0.28f), 5 * u)); line (g, { in (0.76f, 0.34f).translated (0, -17 * u), in (0.76f, 0.34f).translated (0, 17 * u) }, cream, 2);
            break;
        case 1:
            tiles (12, 7, C (0xffcff0ea)); box (g, R (26 * u, 30 * u).withCentre (in (0.25f, 0.33f)), C (0xffe6f7f7), 12 * u); line (g, { in (0.25f, 0.33f).translated (-6 * u, 5 * u), in (0.25f, 0.33f).translated (4 * u, -7 * u) }, juce::Colours::white, 3);
            { const auto p = in (0.68f, 0.84f); juce::Path tub; tub.startNewSubPath (p.x - 34 * u, p.y - 12 * u); tub.lineTo (p.x + 34 * u, p.y - 12 * u); tub.quadraticTo (p.x + 33 * u, p.y + 14 * u, p.x + 20 * u, p.y + 14 * u); tub.lineTo (p.x - 20 * u, p.y + 14 * u); tub.quadraticTo (p.x - 33 * u, p.y + 14 * u, p.x - 34 * u, p.y - 12 * u);
              oval (g, disc (p.translated (3 * u, -16 * u), 5.5f * u), mustard, 1.8f); oval (g, disc (p.translated (8 * u, -23 * u), 3.6f * u), mustard, 1.8f); blob (g, tub, cream); }
            break;
        case 2:
            line (g, { in (0, 0.12f), in (1, 0.12f) }, grey, 4);
            { const C cols[] { teal, tomato, blue, pink, mustard, tealDark, cream }; for (int i = 0; i < 7; ++i) { const float x = 0.08f + 0.14f * (float) i, sway = std::sin ((float) time * 1.4f + (float) i) * out * 5; const auto t = in (x, 0.12f); juce::Path coat; const float w = b.getWidth() * 0.062f, h = b.getHeight() * (0.5f + 0.08f * (float) (i % 3));
                coat.startNewSubPath (t.x, t.y + 4 * u); coat.lineTo (t.x + w, t.y + 14 * u); coat.lineTo (t.x + w * 1.1f + sway, t.y + h); coat.lineTo (t.x - w * 1.1f + sway, t.y + h); coat.lineTo (t.x - w, t.y + 14 * u); coat.closeSubPath(); blob (g, coat, cols[i], 1.8f); } }
            break;
        case 3:
            { juce::Path st; const int n = 7; for (int fl = 0; fl < 3; ++fl) { const float y0 = b.getBottom() - b.getHeight() * 0.32f * (float) fl, h = b.getHeight() * 0.32f; for (int i = 0; i <= n; ++i) { const float a = 0.12f + 0.76f * (float) i / (float) n, x = b.getX() + b.getWidth() * (fl % 2 == 0 ? a : 1 - a), y = y0 - h * (float) i / (float) n; if (fl == 0 && i == 0) st.startNewSubPath (x, y); else { st.lineTo (x, st.getCurrentPosition().y); st.lineTo (x, y); } } }
              g.setColour (tealDark); g.strokePath (st, pen (6 * juce::jmax (0.5f, u)));  }
            break;
        case 4:
            tiles (18, 8, juce::Colours::white.withAlpha (0.7f));
            for (int i = 1; i < 4; ++i) { const float x = (float) i / 4; line (g, { s.floor (x, 0), s.floor (x, 1) }, i == 2 ? tomato : cream, 3); }
            for (int i = 0; i < 6; ++i) { const float y = 0.1f + 0.15f * (float) i; juce::Path w; for (int k = 0; k <= 30; ++k) { auto p = s.floor (0.06f + 0.88f * (float) k / 30, y); p.y += (1 + 4 * out) * std::sin ((float) k * 1.1f + (float) time * 2 + (float) i); if (k == 0) w.startNewSubPath (p); else w.lineTo (p); } g.setColour (juce::Colours::white.withAlpha (0.45f)); g.strokePath (w, pen (2)); }
            box (g, R (56 * u, 17 * u).withCentre (in (0.5f, 0.24f)), cream); g.setColour (ink); g.setFont (font (juce::jmax (8.0f, 11 * u), true)); g.drawText ("NO DIVING", R (56 * u, 17 * u).withCentre (in (0.5f, 0.24f)), juce::Justification::centred);
            break;
        case 5:
            for (int i = 0; i < 5; ++i) { const auto t = in (0.14f + 0.18f * (float) i, i == 2 ? 0.46f : 0.52f); const float w = b.getWidth() * 0.055f, h = b.getHeight() * (i == 2 ? 0.36f : 0.27f); juce::Path a; a.startNewSubPath (t.x - w, t.y + h); a.lineTo (t.x - w, t.y - h * 0.4f); a.quadraticTo (t.x - w, t.y - h * 0.9f, t.x, t.y - h * 1.15f); a.quadraticTo (t.x + w, t.y - h * 0.9f, t.x + w, t.y - h * 0.4f); a.lineTo (t.x + w, t.y + h); a.closeSubPath();
                const C cols[] { teal, tomato, mustard, blue, pink }; blob (g, a, cols[i], 2); line (g, { { t.x, t.y - h * 1.1f }, { t.x, t.y + h } }, ink, 1.5f); line (g, { { t.x - w, t.y }, { t.x + w, t.y } }, ink, 1.5f); }
            boards (7, c.floor.darker (0.25f));
            break;
        case 6:
            tiles (5, 3, c.wall.darker (0.4f)); g.setColour (c.wall.darker (0.5f)); for (int i = 0; i <= 15; ++i) for (int j = 0; j <= 3; ++j) g.fillEllipse (disc (in ((float) i / 15, 0.04f + 0.305f * (float) j), 1.5f));
            for (float dx : { -6.0f, 6.0f }) line (g, { in (0.82f, 0).translated (dx * u, 0), in (0.82f, 1).translated (dx * u, 0) }, ink, 2.4f); for (int i = 1; i < 10; ++i) line (g, { in (0.82f, 0.1f * (float) i).translated (-6 * u, 0), in (0.82f, 0.1f * (float) i).translated (6 * u, 0) }, ink, 2);
            break;
        case 7:
            { box (g, R (b.getWidth() * 0.86f, b.getHeight() * 0.42f).withCentre (in (0.5f, 0.32f)), nightDeep, 10 * u); juce::Path road; road.startNewSubPath (in (0.47f, 0.3f)); road.lineTo (in (0.53f, 0.3f)); road.lineTo (in (0.72f, 0.52f)); road.lineTo (in (0.28f, 0.52f)); road.closeSubPath(); g.setColour (grey); g.fillPath (road); for (int i = 0; i < 3; ++i) { const float q = std::fmod ((float) i / 3 + (float) time * 0.5f, 1.0f); g.setColour (cream); g.fillRect (R (2 + 3 * q, 3 + 6 * q).withCentre (in (0.5f, 0.31f + 0.2f * q * q))); }
              g.setColour (brownDark); g.fillRect (b.withTrimmedTop (b.getHeight() * 0.56f)); g.setColour (ink); g.drawEllipse (disc (in (0.27f, 0.74f), 15 * u), 5 * u); g.fillEllipse (disc (in (0.27f, 0.74f), 5 * u)); box (g, R (26 * u, 8 * u).withCentre (in (0.5f, 0.13f)), grey, 3); const auto d = in (0.5f, 0.3f).translated (std::sin ((float) time * 2) * 5 * u, 0); line (g, { in (0.5f, 0.17f), d }, cream, 1.4f); box (g, disc (d, 4 * u), tomato, 1, 1.4f); }
            break;
        case 8:
            tiles (6, 4, c.wall.darker (0.2f)); g.setColour (tomato.darker (0.1f)); g.setFont (font (juce::jmax (10.0f, 24 * u), true)); g.drawText ("LEVEL 4", b.withTrimmedTop (b.getHeight() * 0.24f).withHeight (30 * u).withTrimmedRight (b.getWidth() * 0.4f), juce::Justification::centred);
            line (g, { in (0, 0.13f), in (0.72f, 0.13f), in (0.72f, 1) }, grey, 7 * u); line (g, { in (0.5f, 0), in (0.5f, 0.2f) }, ink, 2); oval (g, disc (in (0.5f, 0.25f), 6 * u), mustard.brighter (0.4f), 1.8f);
            break;
        default:
            for (float y : { 0.42f, 0.78f }) line (g, { in (0, y), in (1, y) }, grey, 3);
            box (g, { in (0.1f, 0.42f).x, in (0, 0.42f).y - 28 * u, 14 * u, 28 * u }, juce::Colours::white, 2); g.setColour (blue); g.fillRect (in (0.1f, 0).x + 2, in (0, 0.42f).y - 15 * u, 14 * u - 4, 7 * u);
            { juce::Path ch; const auto p = in (0.5f, 0.42f); ch.startNewSubPath (p); ch.lineTo (p.translated (34 * u, 0)); ch.lineTo (p.translated (34 * u, -15 * u)); ch.closeSubPath(); blob (g, ch, mustard, 1.8f); for (P q : { P (24, -4), P (30, -9), P (16, -3) }) { g.setColour (mustard.darker (0.4f)); g.fillEllipse (disc (p + q * u, 1.8f * u)); } }
            for (int i = 0; i < 4; ++i) oval (g, R (8 * u, 11 * u).withCentre (in (0.2f, 0.78f).translated ((float) i * 9 * u, -5.5f * u)), i == 2 ? C (0xffd9a67a) : cream, 1.6f);
            oval (g, disc (in (0.8f, 0.78f).translated (0, -8 * u), 8 * u), tomato, 1.8f); g.setColour (juce::Colours::white.withAlpha (0.5f)); g.fillRect (f.getX(), f.getY(), f.getWidth(), 4.0f);
            break;
    }
}

void RoomScene::drawSpeaker (juce::Graphics& g, P p, float z, int type, bool over)
{
    const float push = 1 + 0.16f * juce::jmin (1.0f, out * 1.6f) * (0.6f + 0.4f * std::sin ((float) time * 31)); g.setColour (ink.withAlpha (0.3f)); g.fillEllipse (R (56 * z, 12 * z).withCentre (p));
    const auto at = [&] (float x, float y) { return p.translated (x * z, y * z); }; const auto rect = [&] (float x, float y, float w, float h) { return R (p.x + x * z, p.y + y * z, w * z, h * z); };
    const auto cone = [&] (P c, float r) { oval (g, disc (c, r * z), ink, 1); oval (g, disc (c, r * z * 0.82f * push), grey, 1.5f); g.setColour (ink); g.fillEllipse (disc (c, r * z * 0.32f * push)); };
    const float edge = over ? 3.4f : 2.2f; const C body = over ? mustard : brown;
    switch (type)
    {
        case 0: box (g, rect (-18, -58, 36, 57), body, 3, edge); cone (at (0, -19), 13.5f); cone (at (0, -45), 7); break;
        case 1: box (g, rect (-26, -48, 52, 47), over ? mustard : ink.brighter (0.3f), 4, edge); box (g, rect (-22, -36, 44, 32), paper, 2, 1.6f); cone (at (0, -20), 13); for (int i = 0; i < 4; ++i) { g.setColour (mustard); g.fillEllipse (disc (at (-15 + 10 * (float) i, -42), 2.2f * z)); } break;
        case 2: box (g, rect (-27, -36, 54, 35), over ? mustard : teal, 9 * z, edge); cone (at (-11, -18), 11); box (g, rect (5, -28, 17, 9), cream, 2, 1.4f); oval (g, disc (at (13, -9), 4.5f * z), tomato, 1.4f); line (g, { at (18, -36), at (27, -60) }, grey, 2); break;
        case 3: { juce::Path h; h.startNewSubPath (at (-22, -30)); h.quadraticTo (at (0, -52), at (22, -30)); g.setColour (ink); g.strokePath (h, pen (15 * z)); g.setColour (over ? mustard : tomato); g.strokePath (h, pen (11 * z)); oval (g, disc (at (-22, -25), 9 * z), over ? mustard : tomato, edge); oval (g, disc (at (22, -25), 9 * z * push), over ? mustard : tomato, edge); box (g, rect (-18, -17, 36, 16), cream, 3); } break;
        case 4: box (g, rect (-29, -54, 58, 53), over ? mustard : ink.brighter (0.25f), 3, edge); cone (at (0, -28), 22); break;
        case 5: { juce::Path m; m.startNewSubPath (at (-20, -38)); m.lineTo (at (18, -56 * push)); m.lineTo (at (18, -10)); m.lineTo (at (-20, -28)); m.closeSubPath(); line (g, { at (-8, -30), at (-8, -2) }, ink, 5 * z); blob (g, m, over ? mustard : cream, edge); box (g, rect (14, -57, 7, 48), tomato, 3); } break;
        case 6: box (g, rect (-16, -44, 32, 43), over ? mustard : pink, 12 * z, edge); cone (at (0, -17), 9.5f); for (int i = 0; i < 5; ++i) { g.setColour ((float) i / 5 < out ? tomato : cream); g.fillEllipse (disc (at (-10 + 5 * (float) i, -35), 1.9f * z)); } line (g, { at (10, -44), at (14, -58) }, grey, 3); break;
        default: line (g, { at (0, -2), at (0, -30) }, grey, 5 * z); box (g, rect (-20, -50 * push, 40, 22), over ? mustard : grey, 4, edge); for (float x : { -14.0f, 14.0f }) { g.setColour (ink); g.fillEllipse (disc (at (x, -39), 2.5f * z)); } box (g, rect (-15, -5, 30, 5), ink, 2); break;
    }
}
void RoomScene::drawMic (juce::Graphics& g, P p, float z, int type, bool over)
{
    g.setColour (ink.withAlpha (0.3f)); g.fillEllipse (R (40 * z, 9 * z).withCentre (p)); const auto at = [&] (float x, float y) { return p.translated (x * z, y * z); }; const auto rect = [&] (float x, float y, float w, float h) { return R (p.x + x * z, p.y + y * z, w * z, h * z); };
    const float edge = over ? 3.4f : 2.2f;
    if (type != 4 && type != 6) { line (g, { at (0, -2), at (0, -42) }, ink, 4.5f * z); line (g, { at (-13, 0), at (0, -9), at (13, 0) }, ink, 4 * z); }
    switch (type)
    {
        case 0: box (g, rect (-8, -68, 16, 28), over ? mustard : grey, 7 * z, edge); g.setColour (ink); for (int i = 0; i < 3; ++i) g.fillRect (rect (-6, -63 + 4.5f * (float) i, 12, 1.6f)); break;
        case 1: box (g, rect (-5, -52, 10, 16), ink, 3); oval (g, disc (at (0, -57), 9 * z), over ? mustard : grey, edge); box (g, rect (-9, -50, 18, 9), tomato, 2, 1.5f); break;
        case 2: box (g, rect (-11, -70, 22, 31), over ? mustard : cream, 6 * z, edge); g.setColour (ink); for (int i = 0; i < 4; ++i) g.fillRect (rect (-6.5f + 4 * (float) i, -65, 1.6f, 21)); break;
        case 3: oval (g, disc (at (0, -55), 13 * z), over ? mustard : brown, edge); g.setColour (ink); for (int i = 0; i < 6; ++i) g.fillEllipse (disc (at (0, -55).getPointOnCircumference (6.5f * z, (float) i * kPi / 3), 1.8f * z)); break;
        case 4: box (g, rect (-13, -34, 26, 33), over ? mustard : blue, 4, edge); box (g, rect (-7, -46, 14, 26), ink, 3, 1.5f); g.setColour (cream); g.fillRect (rect (-5, -43, 10, 13)); line (g, { at (-13, -23), at (13, -23) }, cream, 1.6f); break;
        case 5: box (g, rect (-5, -54, 10, 18), cream, 3); oval (g, disc (at (0, -60), 10 * z), over ? mustard : pink, edge); g.setColour (tomato); g.fillEllipse (disc (at (0, -46), 2.6f * z)); break;
        default: { juce::Path w; w.startNewSubPath (at (0, -30)); w.cubicTo (at (22, -26), at (-22, -10), at (6, 0)); g.setColour (ink); g.strokePath (w, pen (3)); oval (g, disc (at (0, -38), 12 * z), over ? mustard : mustard.darker (0.15f), edge); oval (g, disc (at (0, -38), 7 * z), cream, 1.5f); for (float s : { -1.0f, 1.0f }) box (g, rect (s * 13 - 4, -43, 8, 10), paper, 1, 1.4f); } break;
    }
}

// Whoever it is, they come apart a little more with every take.
void RoomScene::drawPerson (juce::Graphics& g, P p, float z)
{
    const float wob = 3.6f * dissolve * dissolve * z, nod = std::sin ((float) time * 1.7f) * 1.2f + out * 2; const bool talk = in > 0.03f && proc.engine.state.load() != again::State::playing; const bool clapping = startled > 0.75f, over = hot.part == Part::person;
    const auto T = juce::AffineTransform::scale (z).translated (p); const auto put = [&] (juce::Path q, C c, float w = 2.2f) { q.applyTransform (T); blob (g, wavy (q, wob), c, w); }; const auto stroke = [&] (juce::Path q, C c, float w) { q.applyTransform (T); q = wavy (q, wob); g.setColour (ink); g.strokePath (q, pen ((w + 4) * z)); g.setColour (c); g.strokePath (q, pen (w * z)); };
    g.setColour (ink.withAlpha (0.3f)); g.fillEllipse (R (60 * z, 11 * z).withCentre (p));
    juce::Path q; q.addRoundedRectangle (-20, -50, 34, 34, 5); put (q, brown); q.clear(); for (float x : { -16.0f, 10.0f }) { q.startNewSubPath (x, -14); q.lineTo (x, 0); } stroke (q, brown, 3);
    q.clear(); q.startNewSubPath (0, -18); q.lineTo (20, -17); q.lineTo (21, -2); stroke (q, blue, 9); q.clear(); q.addRoundedRectangle (15, -5, 17, 7, 3); put (q, ink);
    q.clear(); q.addRoundedRectangle (-13, -47, 26, 33, 10); put (q, over ? mustard : tomato);
    q.clear(); if (clapping) { q.startNewSubPath (0, -38); q.lineTo (22, -44); q.startNewSubPath (0, -34); q.lineTo (22, -40); } else { q.startNewSubPath (-1, -38); q.quadraticTo (4, -22, 16, -24); } stroke (q, over ? mustard : tomato, 6);
    if (clapping) for (int i = 0; i < 5; ++i) { const auto c = P (26, -44).transformedBy (T); g.setColour (mustard); const float a = -0.3f + 0.45f * (float) i; g.drawLine ({ c.getPointOnCircumference (9 * z, a), c.getPointOnCircumference (17 * z, a) }, 2.5f); }
    const float y = -62 - nod; q.clear(); q.addEllipse (-14, y - 14, 28, 29); put (q, C (0xffc98d66));
    q.clear(); q.startNewSubPath (-14.5f, y - 1); q.quadraticTo (-15, y - 19, 1, y - 18); q.quadraticTo (15, y - 18, 14.5f, y - 3); q.quadraticTo (6, y - 9, -14.5f, y - 1); q.closeSubPath(); put (q, ink);
    q.clear(); q.addCentredArc (0, y - 1, 16.5f, 17.5f, 0, -kPi * 0.5f, kPi * 0.5f, true); stroke (q, cream, 2); q.clear(); q.addRoundedRectangle (-20, y - 7, 9, 15, 4); put (q, teal); q.clear(); q.addRoundedRectangle (11, y - 7, 9, 15, 4); put (q, teal);
    for (float x : { -5.0f, 6.0f }) { q.clear(); if (blink > 0.4f) { q.startNewSubPath (x - 2, y); q.lineTo (x + 2, y); } else { q.addEllipse (x - 0.8f, y - 1.5f, 1.6f, 3); } q.applyTransform (T); g.setColour (ink); g.strokePath (wavy (q, wob), pen (2.2f * z)); }
    q.clear(); if (talk) { q.addEllipse (-2.5f, y + 5, 6, 2 + 8 * juce::jmin (1.0f, in * 1.6f)); put (q, ink, 1); } else { q.startNewSubPath (-3, y + 7); q.quadraticTo (0.5f, y + 9.5f, 4, y + 7); q.applyTransform (T); g.setColour (ink); g.strokePath (wavy (q, wob), pen (2 * z)); }
}
void RoomScene::drawCat (juce::Graphics& g, P p, float z)
{
    const auto T = juce::AffineTransform::scale (z * 0.92f).translated (p); const float up = startled > 0 ? std::sin (startled * kPi) * 16 : 0, breath = std::sin ((float) time * 1.6f) * 0.9f; const auto put = [&] (juce::Path q, C c) { q.applyTransform (juce::AffineTransform::translation (0, -up).followedBy (T)); blob (g, q, c, 2); };
    juce::Path q; q.startNewSubPath (-19, -5); q.cubicTo (-34, -3, -30, up > 0 ? -34.0f : -14.0f, -22, up > 0 ? -30.0f : -11.0f); q.applyTransform (juce::AffineTransform::translation (0, -up).followedBy (T)); g.setColour (ink); g.strokePath (q, pen (8 * z)); g.setColour (cream); g.strokePath (q, pen (4.5f * z));
    q.clear(); q.addEllipse (-21, -15 - breath, 38, 16 + breath); put (q, cream); q.clear(); q.startNewSubPath (6, -14); q.lineTo (7, -24); q.lineTo (13, -19); q.lineTo (18, -19); q.lineTo (24, -24); q.lineTo (25, -12); q.quadraticTo (24, -3, 15.5f, -3); q.quadraticTo (6, -3, 6, -14); q.closeSubPath(); put (q, cream);
    q.clear(); q.addEllipse (-10, -15 - breath, 12, 7); q.applyTransform (juce::AffineTransform::translation (0, -up).followedBy (T)); g.setColour (mustard); g.fillPath (q);
    q.clear(); if (startled > 0.1f || out > 0.75f) { q.addEllipse (10.5f, -14, 3.4f, 4); q.addEllipse (17.5f, -14, 3.4f, 4); } else { q.startNewSubPath (10, -11.5f); q.quadraticTo (12, -10, 14, -11.5f); q.startNewSubPath (17, -11.5f); q.quadraticTo (19, -10, 21, -11.5f); }
    q.applyTransform (juce::AffineTransform::translation (0, -up).followedBy (T)); g.setColour (ink); g.strokePath (q, pen (1.8f * z));
}

void RoomScene::drawSign (juce::Graphics& g)
{
    const R r (520, 9, 300, 76); box (g, r, cream, 5, 3); const bool on = live ("how") > 0.5f || proc.engine.state.load() == again::State::playing, rec = proc.engine.state.load() == again::State::recording && live ("how") < 0.5f;
    oval (g, disc ({ 542, 30 }, 8), rec && std::fmod (time, 0.8) < 0.5 ? tomato : rec ? pink : on ? teal : grey, 2);
    const float h = proc.engine.heard.load(), last = live ("takes"); g.setColour (ink); g.setFont (font (23, true));
    g.drawText (rec ? juce::String ("TAKE 0") : on ? "TAKE " + count (h) + " of " + count (last) : juce::String ("NO TAKES YET"), 558, 14, 256, 30, juce::Justification::centredLeft);
    g.setFont (font (15)); g.setColour (tomato.darker (0.35f)); g.drawText (statusWords(), 532, 42, 282, 19, juce::Justification::centredLeft);
    juce::String s; for (float n : notes) if (n > 0) s << again::noteName (n) << "  "; g.setColour (ink); g.drawText (s.isNotEmpty() && heard > 0.5f ? "It is singing  " + s : juce::String(), 532, 61, 282, 19, juce::Justification::centredLeft);
}

void RoomScene::drawTape (juce::Graphics& g)
{
    const float y = 414; const auto& e = proc.engine; const float done = e.position.load(); const bool live_ = live ("how") > 0.5f;
    const R band (58, y - 21, 1004, 42); g.setColour (ink); g.fillRect (band.expanded (0, 3)); g.setColour (brown); g.fillRect (band); g.setColour (brown.brighter (0.12f)); g.fillRect (band.withHeight (4)); 
    // The sentence. Every take pulls its letters a little further into the shape of what the tape really has on it.
    const auto t = live_ ? nullptr : e.take (juce::roundToInt (e.heard.load())); const float d = dissolve, w = sentenceWidth, left = 560 - 0.5f * 850, k = 850 / w; float most = 0.02f; if (t) for (float p : t->peaks) most = std::max (most, p);
    const int now = e.scopeAt.load(); const auto loud = [&] (float x) { x = juce::jlimit (0.0f, 0.999f, x); if (t) return t->peaks[(size_t) (x * 599)] / most; return juce::jmin (1.0f, e.scope[(size_t) ((now + (int) (x * 255)) & 255)].load() * 1.6f); };
    const float turn = notes[0] > 0 ? juce::jlimit (14.0f, 60.0f, 9 * std::log2 (notes[0] / 40)) : 26.0f, pull = std::pow (d, 1.6f);
    const auto worn = bent (sentence, [&] (P p) { const float x = p.x / w, wave = 17 * loud (x) * std::sin (x * turn * 2 * kPi + (float) time * (e.reelSpeed.load() > 0 ? 2.0f : 0.0f)); return P (left + p.x * k + d * 4 * std::sin (p.y * 0.5f + x * 40), y + p.y * k * (1 - 0.93f * pull) + wave * pull); }, 2.0f);
    const bool blank = ! live_ && e.state.load() != again::State::playing && e.state.load() != again::State::recording;
    { juce::Graphics::ScopedSaveState clip (g); if (e.state.load() == again::State::recording && ! live_) g.reduceClipRegion (R (left - 10, y - 24, 10 + 850 * done, 48).toNearestInt()); g.setColour (cream.withAlpha (blank ? 0.28f : 1.0f)); g.fillPath (worn); if (d > 0.1f) g.strokePath (worn, pen (1.7f * d)); }
    if (! live_ && ! blank) { const float x = left + 850 * done; juce::Path h; h.addTriangle (x - 8, y - 27, x + 8, y - 27, x, y - 15); g.setColour (ink); g.fillRect (x - 1.5f, y - 21, 3.0f, 42.0f); blob (g, h, tomato, 1.8f); }
    for (int side = 0; side < 2; ++side)
    {
        const P c (side == 0 ? 60.0f : 1060.0f, y); const float full = side == 0 ? 1 - 0.55f * juce::jmin (1.0f, heard / 32) : 0.45f + 0.55f * juce::jmin (1.0f, heard / 32); const float a = (float) std::fmod (reels, 2.0 * kPi);
        oval (g, disc (c, 35), cream, 3); g.setColour (brownDark); g.fillEllipse (disc (c, 14 + 17 * full)); oval (g, disc (c, 12), cream, 2);
        for (int i = 0; i < 3; ++i) { const float q = a + (float) i * 2 * kPi / 3; line (g, { c.getPointOnCircumference (12, q), c.getPointOnCircumference (34, q) }, cream, 6); g.setColour (ink); g.fillEllipse (disc (c.getPointOnCircumference (6.5f, q), 2.2f)); }
        g.setColour (ink); g.drawEllipse (disc (c, 35), 3);
    }
}

void RoomScene::drawShelf (juce::Graphics& g)
{
    g.setColour (brownDark); g.fillRect (0, 452, W, 60); g.setColour (ink); g.fillRect (0, 450, W, 3); g.setColour (brown); g.fillRect (0, 504, W, 8); g.setColour (ink); g.fillRect (0, 503, W, 2);
    const float last = live ("takes"); const bool live_ = live ("how") > 0.5f; const int rev = proc.engine.currentRevision(), now = juce::roundToInt (proc.engine.heard.load()), wanted = (int) std::ceil (last);
    for (int i = 0; i <= again::kMaxTakes; ++i)
    {
        const auto t = proc.engine.take (i); const bool playing = i == now && (live_ || proc.engine.state.load() == again::State::playing), in_ = i <= wanted, ready = live_ ? in_ : t != nullptr && in_; auto r = boxAt (i); if (playing) r.translate (0, -7); else if (hot.part == Part::box && hot.take == i) r.translate (0, -3);
        if (! in_) { g.setColour (cream.withAlpha (0.28f)); g.drawRoundedRectangle (r.reduced (2), 2, 1.3f); g.setColour (cream.withAlpha (0.62f)); g.setFont (font (13)); g.drawText (juce::String (i), r, juce::Justification::centred); continue; }
        const float q = (float) i / 32; const C full = i == 0 ? cream : q < 0.5f ? tomato.interpolatedWith (mustard, q * 2) : mustard.interpolatedWith (teal, q * 2 - 1); const bool stale = t && i > 0 && t->revision != rev && ! live_;
        box (g, r, ready ? (stale ? full.interpolatedWith (brownDark, 0.45f) : full) : brown.darker (0.2f), 2, playing ? 3.0f : 1.8f);
        if (playing) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.reduced (2), 2, 2); }
        const R label = r.reduced (4, 0).withTrimmedTop (5).withHeight (19); g.setColour (cream); g.fillRect (label); g.setColour (ink); g.setFont (font (14, true)); g.drawText (juce::String (i), label, juce::Justification::centred);
        juce::Path w; const auto a = r.reduced (4, 0).withTrimmedTop (28).withTrimmedBottom (4);   // each box has its own waveform on the spine
        if (t && ! live_) { float top = 0.02f; for (float p : t->peaks) top = std::max (top, p); for (int x = 0; x < 12; ++x) { float v = 0; for (int j = 0; j < 50; ++j) v = std::max (v, t->peaks[(size_t) (x * 50 + j)]); const float h = a.getHeight() * 0.5f * v / top; g.fillRect (a.getX() + a.getWidth() * (float) x / 12, a.getCentreY() - h, 1.3f, 2 * h); } }
    }
    const float x = 23.3f + (last + 1) * 32.5f; const bool over = hot.part == Part::flag || held.part == Part::flag; line (g, { { x, 503 }, { x, 446 } }, ink, 3); juce::Path f; f.startNewSubPath (x, 446); f.lineTo (x + (over ? 26.0f : 22.0f), 452); f.lineTo (x, 460); f.closeSubPath(); blob (g, f, over ? juce::Colours::white : mustard, 2);
}

void RoomScene::drawPlaceIcon (juce::Graphics& g, R r, int place)
{
    const auto c = paintOf (place); const auto a = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 44.0f), juce::jmin (r.getHeight(), 36.0f)); const auto m = a.getCentre(); box (g, a, c.wall, 4, 2);
    { juce::Path fl; const auto b = a.reduced (2).removeFromBottom (8); g.setColour (c.floor); g.fillRect (b); }
    switch (place)
    {
        case 0: box (g, R (24, 9).withCentre (m.translated (0, 7)), teal, 3, 1.6f); box (g, R (18, 8).withCentre (m.translated (0, 0)), teal, 3, 1.6f); break;
        case 1: { juce::Path t; t.addPieSegment (R (28, 24).withCentre (m.translated (0, 2)), kPi * 0.5f, kPi * 1.5f, 0); blob (g, t, cream, 1.8f); oval (g, disc (m.translated (4, -3), 4), mustard, 1.4f); } break;
        case 2: { line (g, { m.translated (-15, -11), m.translated (15, -11) }, ink, 2); const C k[] { tomato, blue, mustard }; for (int i = 0; i < 3; ++i) box (g, R (9, 19).withCentre (m.translated (-10 + 10 * (float) i, 0)), k[i], 3, 1.5f); } break;
        case 3: { juce::Path s; s.startNewSubPath (m.translated (-15, 11)); for (int i = 0; i < 5; ++i) { s.lineTo (m.translated (-15 + 6 * (float) i, 7 - 5 * (float) i)); s.lineTo (m.translated (-9 + 6 * (float) i, 7 - 5 * (float) i)); } g.setColour (ink); g.strokePath (s, pen (3)); } break;
        case 4: for (int i = 0; i < 2; ++i) { juce::Path w; w.startNewSubPath (m.translated (-15, 2 + 7 * (float) i)); for (int k = 0; k < 3; ++k) w.quadraticTo (m.translated (-10 + 10 * (float) k, (k % 2 ? 8.0f : -4.0f) + 7 * (float) i), m.translated (-5 + 10 * (float) k, 2 + 7 * (float) i)); g.setColour (tealDark); g.strokePath (w, pen (2.6f)); } break;
        case 5: { juce::Path w; w.startNewSubPath (m.translated (-8, 13)); w.lineTo (m.translated (-8, -3)); w.quadraticTo (m.translated (-7, -11), m.translated (0, -14)); w.quadraticTo (m.translated (7, -11), m.translated (8, -3)); w.lineTo (m.translated (8, 13)); w.closeSubPath(); blob (g, w, tomato, 1.8f); line (g, { m.translated (0, -13), m.translated (0, 12) }, ink, 1.5f); line (g, { m.translated (-8, 0), m.translated (8, 0) }, ink, 1.5f); } break;
        case 6: { box (g, R (24, 24).withCentre (m), C (0xffa66d47), 3, 1.8f); oval (g, R (24, 8).withCentre (m.translated (0, -11)), ink, 1.6f); for (int i = 0; i < 3; ++i) { g.setColour (ink); g.fillEllipse (disc (m.translated (-7 + 7 * (float) i, 5), 1.5f)); } } break;
        case 7: { juce::Path k; k.addRoundedRectangle (R (30, 11).withCentre (m.translated (0, 4)), 4); k.addRoundedRectangle (R (17, 10).withCentre (m.translated (-1, -4)), 4); blob (g, k, tomato, 1.8f); for (float x : { -8.0f, 8.0f }) oval (g, disc (m.translated (x, 10), 3.8f), ink, 1); } break;
        case 8: { line (g, { m.translated (0, -15), m.translated (0, -7) }, ink, 2); oval (g, disc (m.translated (0, -3), 5), mustard.brighter (0.3f), 1.8f); g.setColour (ink); g.setFont (font (12, true)); g.drawText ("L4", R (30, 14).withCentre (m.translated (0, 9)), juce::Justification::centred); } break;
        default: { box (g, R (18, 28).withCentre (m), juce::Colours::white, 3, 1.8f); line (g, { m.translated (-9, -4), m.translated (9, -4) }, ink, 1.6f); line (g, { m.translated (5, 1), m.translated (5, 7) }, ink, 2); } break;
    }
}
