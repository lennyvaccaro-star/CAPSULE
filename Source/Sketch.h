#pragma once
// Dessin facon "feutre noir epais" : contours trembles + aplats pastel decales qui debordent.
#include <JuceHeader.h>

namespace sketch
{
using Pts = std::vector<juce::Point<float>>;

Pts roundRect (juce::Rectangle<float> r, float radius, int n = 72);
Pts ellipse (juce::Rectangle<float> r, int n = 64);
Pts line (juce::Point<float> a, juce::Point<float> b, float overshoot = 2.0f);
Pts densify (const Pts& pts, bool closed, float step = 6.0f);

// Tremblement stable (meme graine = meme dessin a chaque rafraichissement)
juce::Path wobbly (const Pts& pts, bool closed, float amp, int seed);

// Aplat decale + contour noir tremble
void shape (juce::Graphics& g, const Pts& pts, bool closed, juce::Colour fill, float stroke, int seed,
            juce::Colour ink = juce::Colour (0xFF111111), juce::Point<float> offset = { 3.0f, 2.5f });

void strokeLine (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, float w, int seed,
                 juce::Colour ink = juce::Colour (0xFF111111));

struct Fonts
{
    juce::Typeface::Ptr marker, hand;
    static Fonts& get();
    juce::Font m (float h) const { return juce::Font (juce::FontOptions (marker).withHeight (h)); }
    juce::Font h (float hgt) const { return juce::Font (juce::FontOptions (hand).withHeight (hgt)); }
};

const juce::Colour ink { 0xFF111111 };
const juce::Colour pink { 0xFFF7B8C8 }, mint { 0xFFB8EBD0 }, lavender { 0xFFCDBEF2 }, peach { 0xFFFFCFA8 },
                   sky { 0xFFB5DDF7 }, lemon { 0xFFF9EFA0 }, coral { 0xFFFFB3A7 }, sage { 0xFFCFE3B5 },
                   lilac { 0xFFE9C2EC }, glacier { 0xFFC3E7EC };
} // namespace sketch
