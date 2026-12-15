#include "PluginEditor.h"

using namespace sketch;
using namespace capsule;
using juce::Point;
using juce::Rectangle;

static constexpr int kW = 1040, kH = 700;
static constexpr float kRowY = 618.0f;

// ======================================================================== LookAndFeel
SketchLNF::SketchLNF()
{
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour (juce::PopupMenu::textColourId, ink);
}

void SketchLNF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto col = juce::Colour ((juce::uint32) (juce::int64) s.getProperties().getWithDefault ("col", (juce::int64) 0xFFF7B8C8));
    const int seed = (int) s.getProperties().getWithDefault ("seed", 3);
    const float r = juce::jmin (w, h) / 2.0f - 6.0f;
    const Point<float> c (x + w / 2.0f, y + h / 2.0f);
    shape (g, ellipse ({ c.x - r, c.y - r, 2 * r, 2 * r }), true, col, r > 26 ? 5.0f : 4.5f, seed);
    const float a = start + pos * (end - start);
    const Point<float> tip (c.x + (r - 7) * std::sin (a), c.y - (r - 7) * std::cos (a));
    strokeLine (g, c, tip, 5.0f, seed + 7);
}

void SketchLNF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    shape (g, roundRect ({ 3.0f, 3.0f, w - 8.0f, h - 7.0f }, 10), true, juce::Colour (0xFFF4F4F4), 4.0f, 55);
    const float ax = w - 30.0f, ay = h / 2.0f - 4.0f;
    shape (g, densify ({ { ax, ay }, { ax + 9, ay + 10 }, { ax + 18, ay } }, false, 3), false, juce::Colours::transparentBlack, 3.5f, 56);
}

juce::Font SketchLNF::getComboBoxFont (juce::ComboBox&) { return Fonts::get().h (22.0f); }

void SketchLNF::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 2, box.getWidth() - 50, box.getHeight() - 6);
    label.setFont (getComboBoxFont (box));
}

void SketchLNF::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (juce::Colours::white);
    g.setColour (ink);
    g.drawRect (0, 0, w, h, 3);
}

void SketchLNF::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool, bool active, bool highlighted, bool ticked,
                                   bool, const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    auto r = area.toFloat().reduced (4, 1);
    if (highlighted && active) { g.setColour (lavender); g.fillRoundedRectangle (r, 8); }
    if (ticked) { g.setColour (mint); g.fillRoundedRectangle (r.withWidth (8), 4); }
    g.setColour (active ? ink : juce::Colours::grey);
    g.setFont (Fonts::get().h (19.0f));
    g.drawText (text, r.withTrimmedLeft (16), juce::Justification::centredLeft);
}

juce::Font SketchLNF::getPopupMenuFont() { return Fonts::get().h (19.0f); }

void SketchLNF::getIdealPopupMenuItemSize (const juce::String&, bool, int, int& w, int& h) { w = 270; h = 28; }

// ======================================================================== PillGroup
PillGroup::PillGroup (juce::RangedAudioParameter& p, juce::StringArray l, juce::Colour on, float w, float h, float f, int s)
    : param (p), att (p, [this] (float v) { index = juce::roundToInt (v); repaint(); }), labels (std::move (l)),
      onColour (on), pw (w), ph (h), fh (f), seed (s)
{
    att.sendInitialUpdate();
    setSize ((int) (labels.size() * (pw + 6) + 8), (int) ph + 8);
}

PillGroup::~PillGroup() = default;

Rectangle<float> PillGroup::pillBounds (int i) const { return { 3.0f + i * (pw + 6), 3.0f, pw, ph }; }

void PillGroup::paint (juce::Graphics& g)
{
    const int shown = displayed ? displayed (index) : index;
    for (int i = 0; i < labels.size(); ++i)
    {
        const bool ok = ! available || available (i);
        const auto b = pillBounds (i);
        const auto inkC = ok ? ink : juce::Colour (0xFFBDBDBD);
        shape (g, roundRect (b, 8), true, i == shown && ok ? onColour : juce::Colours::white, 3.0f, seed + i * 13, inkC, { 2.5f, 2.0f });
        g.setColour (inkC);
        g.setFont (Fonts::get().h (fh));
        g.drawText (labels[i], b.translated (0, 1), juce::Justification::centred);
    }
}

void PillGroup::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < labels.size(); ++i)
        if (pillBounds (i).expanded (2).contains (e.position) && (! available || available (i)))
            att.setValueAsCompleteGesture ((float) i);
}

// ======================================================================== A/B
ABButton::ABButton (juce::RangedAudioParameter& p)
    : att (p, [this] (float v) { isB = v > 0.5f; repaint(); })
{
    att.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ABButton::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (6);
    shape (g, ellipse (b), true, isB ? juce::Colour (0xFFE6E6E6) : coral, 5.0f, 777);
    juce::AttributedString s;
    const auto on = ink, off = juce::Colour (0xFF9A9A9A);
    s.append ("A", Fonts::get().m (30), isB ? off : on);
    s.append ("/", Fonts::get().m (30), off);
    s.append ("B", Fonts::get().m (30), isB ? on : off);
    s.setJustification (juce::Justification::centred);
    s.draw (g, b.translated (0, 2));
}

void ABButton::mouseUp (const juce::MouseEvent&) { att.setValueAsCompleteGesture (isB ? 0.0f : 1.0f); }

// ======================================================================== Carousel
Carousel::Carousel (juce::RangedAudioParameter& target)
    : att (target, [this] (float v) { targetIndex = juce::roundToInt (v); startTimerHz (60); })
{
    for (int i = 0; i < kNumTargets; ++i)
    {
        int size = 0;
        const auto name = juce::String (kTargets[i].id) + "_svg";
        const char* data = BinaryData::getNamedResource (name.toRawUTF8(), size);
        std::unique_ptr<juce::Drawable> d;
        if (data != nullptr)
            if (auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (data, size)))
                d = juce::Drawable::createFromSVG (*xml);
        mics.push_back (std::move (d));
    }
    att.sendInitialUpdate();
    pos = (float) targetIndex;
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

float Carousel::wrapDiff (float d) const
{
    const float n = (float) kNumTargets;
    while (d > n / 2) d -= n;
    while (d < -n / 2) d += n;
    return d;
}

static float interp (const float* table, float a)
{
    a = juce::jlimit (0.0f, 3.0f, a);
    const int i = juce::jmin (2, (int) a);
    const float f = a - i;
    return table[i] + (table[i + 1] - table[i]) * f;
}
static const float kXoff[4] = { 0, 173, 298, 390 }, kScale[4] = { 1.0f, 0.72f, 0.62f, 0.5f },
                   kTop[4] = { 10, 55, 50, 60 }, kAlpha[4] = { 1.0f, 0.75f, 0.45f, 0.0f };

void Carousel::paint (juce::Graphics& g)
{
    std::vector<std::pair<float, int>> order;
    for (int i = 0; i < kNumTargets; ++i)
    {
        const float d = wrapDiff ((float) i - pos);
        if (std::abs (d) < 2.9f) order.push_back ({ d, i });
    }
    std::sort (order.begin(), order.end(), [] (auto& a, auto& b) { return std::abs (a.first) > std::abs (b.first); });
    for (auto& [d, i] : order)
    {
        if (mics[(size_t) i] == nullptr) continue;
        const float a = std::abs (d), sc = interp (kScale, a);
        const float cx = centreX() + (d < 0 ? -1.0f : 1.0f) * interp (kXoff, a);
        mics[(size_t) i]->draw (g, interp (kAlpha, a),
                                juce::AffineTransform::scale (sc).translated (cx - 100.0f * sc, interp (kTop, a)));
    }
    // fleches
    shape (g, densify ({ { 50, 180 }, { 28, 200 }, { 50, 220 } }, false, 4), false, juce::Colours::transparentBlack, 6, 901);
    shape (g, densify ({ { 870, 180 }, { 892, 200 }, { 870, 220 } }, false, 4), false, juce::Colours::transparentBlack, 6, 902);
}

int Carousel::hitMic (Point<float> p) const
{
    for (int k : { -2, -1, 1, 2 })
    {
        const float a = (float) std::abs (k), sc = interp (kScale, a);
        const float cx = centreX() + (k < 0 ? -1.0f : 1.0f) * interp (kXoff, a);
        if (Rectangle<float> (cx - 70 * sc, interp (kTop, a), 140 * sc, 320 * sc).contains (p)) return k;
    }
    return 0;
}

void Carousel::select (int index)
{
    index = ((index % kNumTargets) + kNumTargets) % kNumTargets;
    att.setValueAsCompleteGesture ((float) index);
}

void Carousel::mouseDown (const juce::MouseEvent&) { dragStartPos = pos; dragging = true; dragged = false; }

void Carousel::mouseDrag (const juce::MouseEvent& e)
{
    if (std::abs (e.getDistanceFromDragStartX()) > 6) dragged = true;
    if (! dragged) return;
    pos = dragStartPos - e.getDistanceFromDragStartX() / 173.0f;
    pos = std::fmod (pos + kNumTargets * 10.0f, (float) kNumTargets);
    repaint();
}

void Carousel::mouseUp (const juce::MouseEvent& e)
{
    dragging = false;
    if (dragged) { select (juce::roundToInt (pos)); startTimerHz (60); return; }
    if (leftArrow.contains (e.position)) { select (targetIndex - 1); return; }
    if (rightArrow.contains (e.position)) { select (targetIndex + 1); return; }
    if (const int k = hitMic (e.position)) select (targetIndex + k);
}

void Carousel::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    wheelAcc += (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : -w.deltaY);
    if (std::abs (wheelAcc) > 0.12f) { select (targetIndex + (wheelAcc > 0 ? 1 : -1)); wheelAcc = 0; }
}

void Carousel::timerCallback()
{
    if (dragging) return;
    const float d = wrapDiff ((float) targetIndex - pos);
    if (std::abs (d) < 0.002f) { pos = (float) targetIndex; stopTimer(); }
    else pos = std::fmod (pos + d * 0.2f + (float) kNumTargets, (float) kNumTargets);
    repaint();
}

// ======================================================================== ToneCurve
void ToneCurve::update (const Settings& s, double fs)
{
    db.resize (90);
    for (size_t i = 0; i < db.size(); ++i)
    {
        const double f = 20.0 * std::pow (1000.0, (double) i / (db.size() - 1));
        db[i] = (float) juce::Decibels::gainToDecibels (Engine::displayMagnitude (s, fs, std::min (f, fs * 0.49)), -60.0);
    }
    repaint();
}

void ToneCurve::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (5);
    shape (g, roundRect (b, 10), true, juce::Colours::white, 3.0f, 404, ink, { 0, 0 });
    const auto plot = b.reduced (10, 9).withTrimmedBottom (12);
    g.setColour (juce::Colour (0xFFD0D0D0));
    const float zero = plot.getCentreY();
    for (float x = plot.getX(); x < plot.getRight(); x += 8) g.drawLine (x, zero, x + 4, zero, 1.2f);
    if (db.empty()) return;
    Pts pts;
    for (size_t i = 0; i < db.size(); ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (db.size() - 1);
        const float y = zero - juce::jlimit (-12.0f, 12.0f, db[i]) / 12.0f * plot.getHeight() / 2;
        pts.push_back ({ x, y });
    }
    g.setColour (ink);
    g.strokePath (wobbly (pts, false, 0.35f, 405), juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xFF777777));
    g.setFont (Fonts::get().h (13));
    g.drawText ("tone curve", b.withTrimmedTop (b.getHeight() - 20), juce::Justification::centred);
}

// ======================================================================== Easter egg
EasterOverlay::EasterOverlay()
{
    photo = juce::ImageCache::getFromMemory (BinaryData::easter_jpg, BinaryData::easter_jpgSize);
    setVisible (false);
    setInterceptsMouseClicks (true, false);
}

void EasterOverlay::show()
{
    t0 = juce::Time::getMillisecondCounterHiRes();
    setVisible (true);
    toFront (false);
    startTimerHz (60);
}

void EasterOverlay::finish() { stopTimer(); setVisible (false); }

void EasterOverlay::timerCallback()
{
    if (juce::Time::getMillisecondCounterHiRes() - t0 > 3300) finish();
    else repaint();
}

void EasterOverlay::paint (juce::Graphics& g)
{
    const double t = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;
    float scale, alpha = 1.0f;
    if (t < 0.5)
    {
        // rebond cartoon (easeOutBack amplifie)
        const double u = t / 0.5, c1 = 2.6, c3 = c1 + 1;
        scale = (float) (1 + c3 * std::pow (u - 1, 3) + c1 * std::pow (u - 1, 2));
    }
    else if (t < 3.0) scale = 1.0f;
    else { const float u = (float) juce::jlimit (0.0, 1.0, (t - 3.0) / 0.3); scale = 1.0f + 0.25f * u; alpha = 1.0f - u; }

    g.fillAll (juce::Colours::white.withAlpha (0.55f * alpha));
    const float side = 600.0f * juce::jmax (0.01f, scale);
    const auto r = Rectangle<float> (side, side).withCentre (getLocalBounds().toFloat().getCentre());
    g.setOpacity (alpha);
    g.drawImage (photo, r, juce::RectanglePlacement::stretchToFit);
    g.setColour (ink.withAlpha (alpha));
    g.strokePath (wobbly (roundRect (r.expanded (4), 6), true, 1.2f, 99),
                  juce::PathStrokeType (7.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ======================================================================== Editeur
CapsuleEditor::Knob& CapsuleEditor::addKnob (const juce::String& id, const juce::String& name, juce::Colour c, float cx, float cy, float r)
{
    auto k = std::make_unique<Knob>();
    k->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox);
    k->slider->setLookAndFeel (&lnf);
    k->slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k->slider->getProperties().set ("col", (juce::int64) c.getARGB());
    k->slider->getProperties().set ("seed", (int) knobs.size() * 31 + 5);
    k->slider->setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    k->slider->setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (*k->slider);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *k->slider);
    k->name = name; k->paramId = id; k->cx = cx; k->cy = cy; k->r = r;
    knobs.push_back (std::move (k));
    return *knobs.back();
}

CapsuleEditor::CapsuleEditor (CapsuleProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& ap = proc.apvts;

    for (int i = 0; i < kNumSources; ++i) sourceBox.addItem (kSources[i].name, i + 1);
    sourceBox.setLookAndFeel (&lnf);
    addAndMakeVisible (sourceBox);
    sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (ap, "source", sourceBox);

    carousel = std::make_unique<Carousel> (*ap.getParameter ("target"));
    addAndMakeVisible (*carousel);
    addAndMakeVisible (toneCurve);

    kDist = &addKnob ("distance", "DISTANCE", peach, 117, kRowY, 30);
    kYour = &addKnob ("yourDist", "YOUR DIST", peach, 72, kRowY, 24);
    kMic = &addKnob ("micDist", "MIC DIST", mint, 162, kRowY, 24);
    addKnob ("drive", "DRIVE", pink, 680, kRowY, 30);
    addKnob ("lowcut", "LOW CUT", glacier, 770, kRowY, 30);
    addKnob ("output", "OUTPUT", lemon, 860, kRowY, 30);

    modePills = std::make_unique<PillGroup> (*ap.getParameter ("pro"), juce::StringArray { "simple", "pro" }, peach, 50, 20, 14, 300);
    patternPills = std::make_unique<PillGroup> (*ap.getParameter ("pattern"), juce::StringArray { "cardio", "omni", "fig-8" }, lavender, 46, 26, 15, 310);
    preampPills = std::make_unique<PillGroup> (*ap.getParameter ("preamp"), juce::StringArray { "clean", "tube", "brit", "US" }, mint, 46, 26, 15, 320);
    for (auto* c : { modePills.get(), patternPills.get(), preampPills.get() }) addAndMakeVisible (*c);

    abButton = std::make_unique<ABButton> (*ap.getParameter ("ab"));
    addAndMakeVisible (*abButton);

    addChildComponent (easter);

    setSize (kW, kH);
    timerCallback();
    startTimerHz (30);
}

CapsuleEditor::~CapsuleEditor()
{
    for (auto& k : knobs) k->slider->setLookAndFeel (nullptr);
    sourceBox.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CapsuleEditor::resized()
{
    sourceBox.setBounds (700, 44, 280, 38);
    carousel->setBounds (60, 120, 920, 335);
    toneCurve.setBounds (825, 445, 150, 72);
    for (auto& k : knobs)
    {
        const int s = (int) (2 * k->r + 12);
        k->slider->setBounds ((int) (k->cx - s / 2.0f), (int) (k->cy - s / 2.0f), s, s);
    }
    modePills->setTopLeftPosition (117 - modePills->getWidth() / 2, 548);
    patternPills->setTopLeftPosition (300 - patternPills->getWidth() / 2, (int) kRowY - 17);
    preampPills->setTopLeftPosition (510 - preampPills->getWidth() / 2, (int) kRowY - 17);
    abButton->setBounds (962 - 42, (int) kRowY - 45, 84, 84);
    easter.setBounds (getLocalBounds());
    layoutDistance();
}

void CapsuleEditor::layoutDistance()
{
    const bool pro = last.pro;
    kDist->slider->setVisible (! pro);
    kYour->slider->setVisible (pro);
    kMic->slider->setVisible (pro);
}

void CapsuleEditor::paint (juce::Graphics& g)
{
    auto& F = Fonts::get();
    g.fillAll (juce::Colours::white);
    const auto txt = [&] (const juce::String& t, float x, float y, const juce::Font& f, juce::Justification j = juce::Justification::centred,
                          juce::Colour c = ink)
    {
        g.setColour (c); g.setFont (f);
        const float w = 600;
        const float left = j.testFlags (juce::Justification::left) ? x : x - w / 2;
        g.drawText (t, Rectangle<float> (left, y - f.getAscent(), w, f.getHeight()), j);
    };

    // titre
    txt ("CAPSULE", 34, 62, F.m (46), juce::Justification::left);
    const float titleW = juce::GlyphArrangement::getStringWidth (F.m (46), "CAPSULE");
    txt ("by LE2NY", 34 + titleW + 1, 62, F.h (20), juce::Justification::left, juce::Colour (0xFF555555));
    txt ("MY MIC", 700, 40, F.m (16), juce::Justification::left);

    // onglets de familles
    const Settings& s = last;
    const MicModel& tgt = kTargets[s.target];
    const juce::Colour tabCols[4] = { pink, sky, sage, lavender };
    for (int i = 0; i < NumFamilies; ++i)
    {
        const float x = 340.0f + i * 120.0f;
        const bool on = tgt.family == i;
        if (on) shape (g, roundRect ({ x - 50, 97, 100, 30 }, 12), true, tabCols[i], 3.5f, 200 + i);
        txt (familyName (i), x, 119, on ? F.m (20) : F.h (20));
    }

    // nom du micro + sous-titre
    txt (tgt.name, 520, 470, F.m (30));
    const MicModel& src = kSources[s.source];
    const juce::String removed = src.numBands == 0 ? juce::String ("nothing removed") : "your " + juce::String (src.name) + " removed first";
    txt (juce::String (familyName (tgt.family)) + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + patternName (effectivePattern (tgt, s.pattern))
             + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  ")) + removed, 520, 495, F.h (16), juce::Justification::centred, juce::Colour (0xFF666666));

    // separateur
    shape (g, densify ({ { 40, 536 }, { 1000, 540 } }, false, 8), false, juce::Colours::transparentBlack, 3.0f, 500);

    // libelles des reglages
    txt ("PATTERN", 300, 597, F.m (17));
    txt ("PREAMP", 510, 597, F.m (17));
    for (auto& k : knobs)
    {
        if (! k->slider->isVisible()) continue;
        const bool small = k->r < 28;
        txt (k->name, k->cx, k->cy + 52, F.m (small ? 15.0f : 17.0f));
        if (auto* prm = proc.apvts.getParameter (k->paramId))
            txt (prm->getCurrentValueAsText(), k->cx, k->cy + 71, F.h (16), juce::Justification::centred, juce::Colour (0xFF555555));
    }
    txt ("B = raw mic", 962, 664, F.h (14), juce::Justification::centred, juce::Colour (0xFF777777));
    txt ("same loudness", 962, 680, F.h (14), juce::Justification::centred, juce::Colour (0xFF777777));
}

void CapsuleEditor::mouseUp (const juce::MouseEvent& e)
{
    if (titleArea.contains (e.position)) { easter.show(); return; }
    for (int i = 0; i < NumFamilies; ++i)
        if (Rectangle<float> (340.0f + i * 120.0f - 55, 95, 110, 34).contains (e.position))
            for (int t = 0; t < kNumTargets; ++t)
                if (kTargets[t].family == i) { carousel->select (t); return; }
}

void CapsuleEditor::timerCallback()
{
    const Settings s = proc.readSettings();
    const bool changed = firstTick || s.source != last.source || s.target != last.target || s.pattern != last.pattern || s.pro != last.pro
                      || s.distCm != last.distCm || s.yourCm != last.yourCm || s.micCm != last.micCm || s.lowcutHz != last.lowcutHz
                      || s.preamp != last.preamp || s.drive != last.drive || s.outDb != last.outDb || s.b != last.b;
    if (! changed) return;
    const bool proChanged = firstTick || s.pro != last.pro;
    last = s;
    firstTick = false;
    if (proChanged) layoutDistance();

    const MicModel& tgt = kTargets[s.target];
    patternPills->setAvailable ([&tgt] (int i) { return (tgt.patterns & (1 << i)) != 0; });
    patternPills->setDisplayed ([&tgt] (int i) { return effectivePattern (tgt, i); });
    toneCurve.update (s, proc.getCurrentSampleRate());
    repaint();
}
