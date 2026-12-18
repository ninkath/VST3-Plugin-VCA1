#include "Vca1Components.h"
#include "StompLookAndFeel.h"

#include <cmath>

using namespace juce;

namespace
{
    constexpr float scaleTop = 1.4125f;   // +3 VU in voltage terms
    constexpr float halfSweep = 0.82f;    // radians either side of centre
    constexpr float referenceDbfs = -18.0f;
    const Colour ink   { 0xff2a1d0c };
    const Colour vuRed { 0xffb8261a };
}

//==============================================================================
Rectangle<float> WarmVU::faceArea() const
{
    auto b = getLocalBounds().toFloat();
    return b.reduced (b.getWidth() * 0.05f, b.getHeight() * 0.07f);
}

float WarmVU::radius() const { return faceArea().getWidth() * 0.47f; }

Point<float> WarmVU::pivot() const
{
    const auto f = faceArea();
    return { f.getCentreX(), f.getY() + f.getHeight() * 0.30f + radius() };
}

float WarmVU::positionForVU (float vu) { return std::pow (10.0f, vu / 20.0f) / scaleTop; }
float WarmVU::angleFor (float p)       { return -halfSweep + 2.0f * halfSweep * p; }

void WarmVU::update (Mode newMode, float level, float grDb, float dt)
{
    float target;
    if (newMode == gainReduction)
        target = positionForVU (-jmax (0.0f, grDb));
    else
        target = level * MathConstants<float>::halfPi / Decibels::decibelsToGain (referenceDbfs) / scaleTop;
    target = jlimit (0.0f, 1.12f, target);

    if (newMode != mode) { mode = newMode; face = {}; }

    constexpr float omega = 13.42f, zeta = 0.81f;
    const int steps = 10;
    const float h = jlimit (0.0f, 0.1f, dt) / (float) steps;
    for (int i = 0; i < steps; ++i)
    {
        vel += (omega * omega * (target - pos) - 2.0f * zeta * omega * vel) * h;
        pos += vel * h;
    }
    if (pos < -0.02f) { pos = -0.02f; vel = 0.0f; }
    if (pos >  1.13f) { pos =  1.13f; vel = 0.0f; }
    repaint();
}

void WarmVU::renderStatic()
{
    face = Image (Image::ARGB, getWidth() * 2, getHeight() * 2, true);
    Graphics g (face);
    g.addTransform (AffineTransform::scale (2.0f));

    const auto b = getLocalBounds().toFloat();
    const auto f = faceArea();

    // Black bezel with a chrome edge
    g.setGradientFill (ColourGradient (Colour (0xff2a2a2c), 0.0f, b.getY(), Colour (0xff060606), 0.0f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 7.0f);
    g.setGradientFill (ColourGradient (Colour (0xffe8eaee), 0.0f, b.getY(), Colour (0xff5d6066), 0.0f, b.getBottom(), false));
    g.drawRoundedRectangle (b.reduced (1.0f), 7.0f, 1.6f);

    // Warm yellow backlit face, brightest low in the middle where the lamp sits
    g.setGradientFill (ColourGradient (Colour (0xffffe39a), f.getCentreX(), f.getBottom() - f.getHeight() * 0.1f,
                                       Colour (0xffd9982e), f.getX() - f.getWidth() * 0.1f, f.getY(), true));
    g.fillRoundedRectangle (f, 4.0f);

    const auto pv = pivot();
    const float R = radius();
    auto onArc = [pv] (float a, float r) { return Point<float> (pv.x + r * std::sin (a), pv.y - r * std::cos (a)); };

    {
        const float a20 = angleFor (positionForVU (-20.0f)), a0 = angleFor (positionForVU (0.0f)), a3 = angleFor (1.0f);
        Path black, red, band;
        black.addCentredArc (pv.x, pv.y, R, R, 0.0f, a20, a0, true);
        red.addCentredArc (pv.x, pv.y, R, R, 0.0f, a0, a3, true);
        band.addCentredArc (pv.x, pv.y, R + 3.0f, R + 3.0f, 0.0f, a0, a3, true);
        g.setColour (ink);
        g.strokePath (black, PathStrokeType (1.5f));
        g.setColour (vuRed);
        g.strokePath (band, PathStrokeType (6.0f));
        g.strokePath (red, PathStrokeType (1.5f));
    }

    struct Mark { float vu; const char* t; };
    const Mark marks[] = { { -20, "20" }, { -10, "10" }, { -7, "7" }, { -5, "5" }, { -3, "3" }, { -2, "2" }, { -1, "1" },
                           { 0, "0" }, { 1, "1" }, { 2, "2" }, { 3, "3" } };
    const float fontH = jmax (9.0f, f.getHeight() * 0.085f);
    g.setFont (Stomp::font (fontH));
    for (const auto& m : marks)
    {
        const float a = angleFor (positionForVU (m.vu));
        g.setColour (m.vu > 0 ? vuRed : ink);
        g.drawLine (Line<float> (onArc (a, R), onArc (a, R + 9.0f)), 1.5f);
        g.drawText (m.t, Rectangle<float> (fontH * 2.0f, fontH).withCentre (onArc (a, R + 9.0f + fontH * 0.75f)), Justification::centred, false);
    }
    for (float vu : { -15.0f, -6.0f, -4.0f, -0.5f, 0.5f })
    {
        const float a = angleFor (positionForVU (vu));
        g.setColour (vu > 0 ? vuRed : ink);
        g.drawLine (Line<float> (onArc (a, R), onArc (a, R + 5.0f)), 1.0f);
    }

    // Minus and plus at the scale ends
    g.setFont (Stomp::font (fontH * 1.3f));
    g.setColour (ink);
    g.drawText ("-", Rectangle<float> (fontH * 2.0f, fontH * 1.3f).withCentre (onArc (angleFor (0.0f) - 0.12f, R * 0.86f)), Justification::centred, false);
    g.setColour (vuRed);
    g.drawText ("+", Rectangle<float> (fontH * 2.0f, fontH * 1.3f).withCentre (onArc (angleFor (1.0f) + 0.12f, R * 0.86f)), Justification::centred, false);

    g.setColour (ink);
    g.setFont (Stomp::font (f.getHeight() * 0.16f));
    g.drawText ("VU", Rectangle<float> (f.getWidth(), f.getHeight() * 0.18f).withCentre ({ f.getCentreX(), f.getY() + f.getHeight() * 0.58f }),
                Justification::centred, false);
    g.setFont (Stomp::font (f.getHeight() * 0.068f));
    const char* modeText = mode == input ? "INPUT" : mode == output ? "OUTPUT" : "GAIN REDUCTION";
    g.drawText (modeText, Rectangle<float> (f.getWidth(), f.getHeight() * 0.1f)
                    .withCentre ({ f.getCentreX(), f.getY() + f.getHeight() * 0.71f }), Justification::centred, false);
}

void WarmVU::paint (Graphics& g)
{
    if (face.isNull())
        renderStatic();
    g.drawImage (face, getLocalBounds().toFloat());

    const auto f = faceArea();
    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (f.toNearestInt());
        const auto pv = pivot();
        const float a = angleFor (pos), R = radius();
        const Point<float> tip  { pv.x + (R + 12.0f) * std::sin (a), pv.y - (R + 12.0f) * std::cos (a) };
        const Point<float> base { pv.x + R * 0.3f * std::sin (a), pv.y - R * 0.3f * std::cos (a) };
        g.setColour (Colours::black.withAlpha (0.2f));
        g.drawLine (Line<float> (base.translated (2.5f, 3.0f), tip.translated (2.5f, 3.0f)), 2.0f);
        g.setColour (Colour (0xff141008));
        g.drawLine (Line<float> (base, tip), 1.7f);
    }

    // Lower cover over the pivot, glass sheen and inner shadow
    auto cover = f.withTop (f.getBottom() - f.getHeight() * 0.15f);
    g.setGradientFill (ColourGradient (Colour (0xff2e2e2e), 0.0f, cover.getY(), Colour (0xff0e0e0e), 0.0f, cover.getBottom(), false));
    g.fillRect (cover);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.14f), f.getX(), f.getY(),
                                       Colours::transparentWhite, f.getX() + f.getWidth() * 0.5f, f.getBottom(), false));
    g.fillRoundedRectangle (f, 4.0f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (f, 4.0f, 2.0f);
}

//==============================================================================
void drawPanelLed (Graphics& g, Point<float> c, float r, Colour colour, bool lit)
{
    if (lit)
    {
        g.setGradientFill (ColourGradient (colour.withAlpha (0.55f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 3.2f, c.y, true));
        g.fillEllipse (Rectangle<float> (r * 6.4f, r * 6.4f).withCentre (c));
    }
    // Chrome ring
    g.setGradientFill (ColourGradient (Colour (0xffeef0f3), c.x, c.y - r * 1.4f, Colour (0xff50535a), c.x, c.y + r * 1.4f, false));
    g.fillEllipse (Rectangle<float> (r * 2.7f, r * 2.7f).withCentre (c));

    const auto body = lit ? colour : colour.withMultipliedBrightness (0.28f).withMultipliedSaturation (0.7f);
    g.setGradientFill (ColourGradient (body.brighter (lit ? 0.6f : 0.15f), c.x - r * 0.3f, c.y - r * 0.4f,
                                       body.darker (0.5f), c.x + r, c.y + r, true));
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (Colours::white.withAlpha (lit ? 0.75f : 0.25f));
    g.fillEllipse (Rectangle<float> (r * 0.7f, r * 0.45f).withCentre (c.translated (-r * 0.3f, -r * 0.45f)));
}

//==============================================================================
ChromeButton::ChromeButton (String l, Colour led, Colour legendCol)
    : legend (std::move (l)), ledColour (led), legendColour (legendCol)
{
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void ChromeButton::mouseUp (const MouseEvent& e)
{
    pressed = false;
    repaint();
    if (contains (e.getPosition()) && onClick)
        onClick();
}

void ChromeButton::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float ledR = 4.2f;
    drawPanelLed (g, { b.getCentreX(), b.getY() + 8.0f }, ledR, ledColour, lit);

    // Chrome bezel
    auto capArea = Rectangle<float> (b.getX() + 4.0f, b.getY() + 19.0f, b.getWidth() - 8.0f, b.getHeight() - 38.0f);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (capArea.translated (0.0f, 2.5f).expanded (1.0f), 4.0f);
    g.setGradientFill (ColourGradient (Colour (0xfffafbfc), capArea.getX(), capArea.getY(),
                                       Colour (0xff4b4e55), capArea.getRight(), capArea.getBottom(), false));
    g.fillRoundedRectangle (capArea, 4.0f);
    g.setColour (Colour (0xff9da1a8));
    g.drawRoundedRectangle (capArea.reduced (0.5f), 4.0f, 0.8f);

    // Black cap, sunk a little when pressed
    auto cap = capArea.reduced (4.0f);
    if (pressed) cap = cap.reduced (0.8f).translated (0.0f, 1.0f);
    g.setGradientFill (ColourGradient (Colour (0xff34363b), cap.getX(), cap.getY(),
                                       Colour (0xff050506), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.5f);
    g.setColour (Colours::white.withAlpha (pressed ? 0.06f : 0.14f));
    g.fillRoundedRectangle (cap.withHeight (cap.getHeight() * 0.42f).reduced (2.0f, 1.5f), 2.0f);
    g.setColour (Colours::black);
    g.drawRoundedRectangle (cap, 2.5f, 1.0f);

    g.setColour (legendColour);
    g.setFont (Stomp::font (13.5f));
    g.drawText (legend, Rectangle<float> (b.getX() - 6.0f, capArea.getBottom() + 3.0f, b.getWidth() + 12.0f, 15.0f),
                Justification::centred, false);
}
