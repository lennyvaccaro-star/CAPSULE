#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Sketch.h"

// ---------------------------------------------------------------- look & feel "feutre"
class SketchLNF : public juce::LookAndFeel_V4
{
public:
    SketchLNF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool sep, bool active, bool highlighted, bool ticked,
                            bool hasSub, const juce::String& text, const juce::String& shortcut, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;
    void getIdealPopupMenuItemSize (const juce::String&, bool sep, int standardHeight, int& w, int& h) override;
};

// ---------------------------------------------------------------- pastilles (choix exclusifs)
class PillGroup : public juce::Component
{
public:
    PillGroup (juce::RangedAudioParameter& p, juce::StringArray labels, juce::Colour on, float pillW, float pillH, float fontH, int seed);
    ~PillGroup() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void setAvailable (std::function<bool (int)> f) { available = std::move (f); repaint(); }
    void setDisplayed (std::function<int (int)> f) { displayed = std::move (f); repaint(); }
    int getIndex() const { return index; }

private:
    juce::Rectangle<float> pillBounds (int i) const;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    juce::StringArray labels;
    juce::Colour onColour;
    float pw, ph, fh;
    int seed, index = 0;
    std::function<bool (int)> available;
    std::function<int (int)> displayed;
};

// ---------------------------------------------------------------- bouton A/B
class ABButton : public juce::Component
{
public:
    explicit ABButton (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::ParameterAttachment att;
    bool isB = false;
};

// ---------------------------------------------------------------- carrousel de micros
class Carousel : public juce::Component, private juce::Timer
{
public:
    explicit Carousel (juce::RangedAudioParameter& target);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void select (int index);
    float centreX() const { return 460.0f; }

private:
    void timerCallback() override;
    float wrapDiff (float d) const;
    int hitMic (juce::Point<float>) const;
    juce::ParameterAttachment att;
    std::vector<std::unique_ptr<juce::Drawable>> mics;
    float pos = 0, dragStartPos = 0, wheelAcc = 0;
    int targetIndex = 0;
    bool dragging = false, dragged = false;
    juce::Rectangle<float> leftArrow { 20, 170, 40, 60 }, rightArrow { 860, 170, 40, 60 };
};

// ---------------------------------------------------------------- courbe de tonalite
class ToneCurve : public juce::Component
{
public:
    void update (const capsule::Settings&, double fs);
    void paint (juce::Graphics&) override;
private:
    std::vector<float> db;
};

// ---------------------------------------------------------------- surprise du titre
class EasterOverlay : public juce::Component, private juce::Timer
{
public:
    EasterOverlay();
    void show();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override { finish(); }
private:
    void timerCallback() override;
    void finish();
    juce::Image photo;
    double t0 = 0;
};

// ---------------------------------------------------------------- editeur
class CapsuleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CapsuleEditor (CapsuleProcessor&);
    ~CapsuleEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void layoutDistance();

    struct Knob
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::String name, paramId;
        float cx, cy, r;
    };
    Knob& addKnob (const juce::String& id, const juce::String& name, juce::Colour c, float cx, float cy, float r);

    CapsuleProcessor& proc;
    SketchLNF lnf;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* kDist = nullptr; Knob* kYour = nullptr; Knob* kMic = nullptr;
    juce::ComboBox sourceBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt;
    std::unique_ptr<PillGroup> patternPills, preampPills, modePills;
    std::unique_ptr<ABButton> abButton;
    std::unique_ptr<Carousel> carousel;
    ToneCurve toneCurve;
    EasterOverlay easter;
    capsule::Settings last;
    bool firstTick = true;

    juce::Rectangle<float> titleArea { 28, 18, 215, 58 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CapsuleEditor)
};
