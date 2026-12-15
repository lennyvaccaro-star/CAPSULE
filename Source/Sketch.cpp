#include "Sketch.h"

namespace sketch
{
using P = juce::Point<float>;

Pts densify (const Pts& pts, bool closed, float step)
{
    Pts out;
    const size_t n = pts.size();
    if (n < 2) return pts;
    const size_t segs = closed ? n : n - 1;
    for (size_t i = 0; i < segs; ++i)
    {
        const P a = pts[i], b = pts[(i + 1) % n];
        const int k = juce::jmax (1, (int) (a.getDistanceFrom (b) / step));
        for (int j = 0; j < k; ++j) out.push_back (a + (b - a) * ((float) j / (float) k));
    }
    if (! closed) out.push_back (pts.back());
    return out;
}

Pts roundRect (juce::Rectangle<float> r, float radius, int n)
{
    radius = juce::jmin (radius, r.getWidth() / 2, r.getHeight() / 2);
    const float cx = r.getCentreX(), cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight();
    const float corners[4][3] = { { cx + w / 2 - radius, cy - h / 2 + radius, -90 }, { cx + w / 2 - radius, cy + h / 2 - radius, 0 },
                                  { cx - w / 2 + radius, cy + h / 2 - radius, 90 }, { cx - w / 2 + radius, cy - h / 2 + radius, 180 } };
    Pts pts;
    const int q = n / 4;
    for (auto& c : corners)
        for (int k = 0; k <= q; ++k)
        {
            const float a = juce::degreesToRadians (c[2] + 90.0f * (float) k / (float) q);
            pts.push_back ({ c[0] + radius * std::cos (a), c[1] + radius * std::sin (a) });
        }
    return densify (pts, true);
}

Pts ellipse (juce::Rectangle<float> r, int n)
{
    Pts pts;
    for (int k = 0; k < n; ++k)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) k / (float) n;
        pts.push_back ({ r.getCentreX() + r.getWidth() / 2 * std::cos (a), r.getCentreY() + r.getHeight() / 2 * std::sin (a) });
    }
    return pts;
}

Pts line (P a, P b, float over)
{
    const float L = juce::jmax (1.0f, a.getDistanceFrom (b));
    const P u = (b - a) / L;
    return densify ({ a - u * over, b + u * over }, false);
}

juce::Path wobbly (const Pts& pts, bool closed, float amp, int seed)
{
    juce::Random rng (seed * 7919 + 17);
    float ph[3], fr[3];
    const float am[3] = { 1.3f, 0.7f, 0.35f };
    const float lo[3] = { 1.2f, 3.0f, 7.0f }, hi[3] = { 2.2f, 5.0f, 11.0f };
    for (int i = 0; i < 3; ++i) { ph[i] = rng.nextFloat() * 6.283f; fr[i] = lo[i] + rng.nextFloat() * (hi[i] - lo[i]); }

    juce::Path p;
    const size_t n = pts.size();
    for (size_t i = 0; i < n; ++i)
    {
        const P a = (closed || i > 0) ? pts[(i + n - 1) % n] : pts[i];
        const P b = (closed || i < n - 1) ? pts[(i + 1) % n] : pts[i];
        P d = b - a;
        const float L = juce::jmax (1e-3f, d.getDistanceFromOrigin());
        const P nrm { -d.y / L, d.x / L };
        const float t = (float) i / (float) n;
        float off = 0;
        for (int k = 0; k < 3; ++k) off += am[k] * std::sin (fr[k] * t * 6.283f + ph[k]);
        const P q = pts[i] + nrm * (off * amp);
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    if (closed) p.closeSubPath();
    return p;
}

void shape (juce::Graphics& g, const Pts& pts, bool closed, juce::Colour fill, float stroke, int seed, juce::Colour inkC, P offset)
{
    if (! fill.isTransparent())
    {
        Pts shifted;
        shifted.reserve (pts.size());
        for (auto& p : pts) shifted.push_back (p + offset);
        g.setColour (fill);
        g.fillPath (wobbly (shifted, true, 1.8f, seed + 101));
    }
    if (stroke > 0)
    {
        g.setColour (inkC);
        g.strokePath (wobbly (pts, closed, 1.1f, seed),
                      juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void strokeLine (juce::Graphics& g, P a, P b, float w, int seed, juce::Colour inkC)
{
    shape (g, line (a, b), false, juce::Colours::transparentBlack, w, seed, inkC);
}

Fonts& Fonts::get()
{
    static Fonts f = []
    {
        Fonts x;
        x.marker = juce::Typeface::createSystemTypefaceFor (BinaryData::PermanentMarkerRegular_ttf, BinaryData::PermanentMarkerRegular_ttfSize);
        x.hand = juce::Typeface::createSystemTypefaceFor (BinaryData::PatrickHandRegular_ttf, BinaryData::PatrickHandRegular_ttfSize);
        return x;
    }();
    return f;
}
} // namespace sketch
