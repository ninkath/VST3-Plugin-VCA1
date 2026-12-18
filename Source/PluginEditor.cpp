#include "PluginEditor.h"

#include <cmath>

using namespace juce;

namespace
{
    constexpr float pi = MathConstants<float>::pi;
    constexpr float knobStart = pi * 1.25f, knobEnd = pi * 2.75f;
    constexpr float knobSize = 104.0f, knobY = 186.0f;

    Point<float> polar (Point<float> c, float angle, float r) { return { c.x + r * std::sin (angle), c.y - r * std::cos (angle) }; }

    // Layout (design pixels)
    const Rectangle<int> vuBounds { 62, 84, 262, 208 };
    constexpr float ledColumnX = 366.0f;
    const float ledY[3] = { 128.0f, 186.0f, 244.0f };           // ABOVE, OVER EASY, BELOW
    const Colour ledColours[3] = { Colour (0xffff3b30), Colour (0xffffb020), Colour (0xff3ddc5a) };
    const char* ledNames[3] = { "ABOVE", "OVER EASY", "BELOW" };
    constexpr int rightX = 926, labelW = 58, buttonW = 56, buttonH = 70, buttonGap = 4;
    const int rowY[3] = { 82, 154, 226 };

    const char* voiceHints[3][3] = {
        { "CLEAN: smooth, even cleans. Soft knee, gentle VCA colour.",
          "RHYTHM: slower attack lets each strum through, then glues the chords.",
          "LEAD: fast and firm for long, singing sustain." },
        { "FINGER: round and even fingerstyle. Soft knee, full lows in the detector.",
          "PICK: tames the pick attack and keeps the notes level.",
          "SLAP: fast and firm on pops and thumbs." },
        { "PUNCH: slow attack keeps the stick hit, then pulls the drum forward.",
          "ROOM: soft knee for overheads and room mics, cymbals don't pump.",
          "SMASH: parallel crush, about half compressed and half dry." } };

    void drawRackSlot (Graphics& g, Point<float> c)
    {
        auto r = Rectangle<float> (26.0f, 13.0f).withCentre (c);
        g.setColour (Colours::black.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 6.5f);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (r.translated (0.0f, 1.0f), 6.5f, 1.0f);
    }
}

//==============================================================================
Vca1Panel::Vca1Panel (Vca1Processor& p) : processor (p)
{
    setLookAndFeel (&lookAndFeel);
    const auto& theme = getVariant().theme;

    setUpKnob (threshold,   ParamIDs::threshold, "THRESHOLD",   "Level where compression starts. Watch the LEDs: green below, amber in the soft knee, red above.", { 486.0f, knobY });
    setUpKnob (compression, ParamIDs::ratio,     "COMPRESSION", "Ratio, from 1:1 (none) to infinity:1 (limiting)", { 658.0f, knobY });
    setUpKnob (output,      ParamIDs::output,    "OUTPUT GAIN", "Make-up gain after the compressor", { 830.0f, knobY });

    auto at = [this] (const char* id, float v) { return processor.apvts.getParameter (id)->convertTo0to1 (v); };
    threshold.scale   = { { 0.0f, "-50" }, { 0.2f, "-40" }, { 0.4f, "-30" }, { 0.6f, "-20" }, { 0.8f, "-10" }, { 1.0f, "0" } };
    compression.scale = { { 0.0f, "1" }, { at (ParamIDs::ratio, 1.5f), "1.5" }, { at (ParamIDs::ratio, 2.0f), "2" }, { at (ParamIDs::ratio, 3.0f), "3" },
                          { at (ParamIDs::ratio, 4.0f), "4" }, { at (ParamIDs::ratio, 6.0f), "6" }, { at (ParamIDs::ratio, 10.0f), "10" },
                          { 1.0f, String::fromUTF8 ("\xe2\x88\x9e") } };
    output.scale      = { { 0.0f, "-20" }, { 0.25f, "-10" }, { 0.5f, "0" }, { 0.75f, "+10" }, { 1.0f, "+20" } };

    // VOICE: picking one moves the knobs to its starting point
    for (int i = 0; i < 3; ++i)
    {
        auto& b = voiceButtons[(size_t) i];
        b = std::make_unique<ChromeButton> (getVariant().voices[(size_t) i].name, theme.led, theme.legend);
        b->setTooltip (voiceHints[VCA1_VARIANT][i]);
        b->onClick = [this, i] { processor.loadVoice (i); };
        addAndMakeVisible (*b);
    }
    voiceAttachment = std::make_unique<ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::voice), [this] (float v)
    {
        for (int i = 0; i < 3; ++i) voiceButtons[(size_t) i]->setLit (roundToInt (v) == i);
    });

    const char* meterNames[3] = { "IN", "OUT", "GR" };
    const char* meterTips[3] = { "VU shows the input level", "VU shows the output level", "VU shows gain reduction" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = meterButtons[(size_t) i];
        b = std::make_unique<ChromeButton> (meterNames[i], theme.led, theme.legend);
        b->setTooltip (meterTips[i]);
        b->onClick = [this, i] { meterAttachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (*b);
    }
    meterAttachment = std::make_unique<ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::meter), [this] (float v)
    {
        meterMode = jlimit (0, 2, roundToInt (v));
        for (int i = 0; i < 3; ++i) meterButtons[(size_t) i]->setLit (meterMode == i);
    });

    overEasyButton = std::make_unique<ChromeButton> ("OVER EASY", theme.led, theme.legend);
    overEasyButton->setTooltip ("Soft knee: compression fades in gradually around the threshold");
    overEasyButton->onClick = [this] { overEasyAttachment->setValueAsCompleteGesture (overEasyButton->isLit() ? 0.0f : 1.0f); };
    addAndMakeVisible (*overEasyButton);
    overEasyAttachment = std::make_unique<ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::overEasy),
                                                                [this] (float v) { overEasyButton->setLit (v > 0.5f); });

    bypassButton = std::make_unique<ChromeButton> ("BYPASS", Colour (0xffff3b30), theme.legend);
    bypassButton->setTooltip ("Bypass the compressor (lit = bypassed)");
    bypassButton->onClick = [this] { bypassAttachment->setValueAsCompleteGesture (bypassButton->isLit() ? 0.0f : 1.0f); };
    addAndMakeVisible (*bypassButton);
    bypassAttachment = std::make_unique<ParameterAttachment> (*processor.apvts.getParameter (ParamIDs::bypass),
                                                              [this] (float v) { bypassed = v > 0.5f; bypassButton->setLit (bypassed); });

    voiceAttachment->sendInitialUpdate();
    meterAttachment->sendInitialUpdate();
    overEasyAttachment->sendInitialUpdate();
    bypassAttachment->sendInitialUpdate();

    addAndMakeVisible (vu);
    setSize (designWidth, designHeight);
}

Vca1Panel::~Vca1Panel()
{
    setLookAndFeel (nullptr);
}

void Vca1Panel::setUpKnob (Knob& k, const char* id, const String& title, const String& tooltip, Point<float> centre)
{
    k.title = title;
    k.centre = centre;
    k.param = processor.apvts.getParameter (id);
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k.slider.setRotaryParameters (knobStart, knobEnd, true);
    k.slider.setPopupDisplayEnabled (true, false, this);
    k.slider.setTooltip (tooltip);
    k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, k.slider);
    addAndMakeVisible (k.slider);
}

void Vca1Panel::resized()
{
    for (auto* k : { &threshold, &compression, &output })
        k->slider.setBounds (Rectangle<float> (knobSize, knobSize).withCentre (k->centre).toNearestInt());

    vu.setBounds (vuBounds);

    for (int i = 0; i < 3; ++i)
    {
        const int x = rightX + labelW + i * (buttonW + buttonGap);
        voiceButtons[(size_t) i]->setBounds (x, rowY[0], buttonW, buttonH);
        meterButtons[(size_t) i]->setBounds (x, rowY[1], buttonW, buttonH);
    }
    const int x0 = rightX + labelW;
    overEasyButton->setBounds (x0 - 6, rowY[2], buttonW + 24, buttonH);
    bypassButton->setBounds (x0 + 2 * (buttonW + buttonGap) - 8, rowY[2], buttonW + 16, buttonH);
}

void Vca1Panel::drawKnobLegend (Graphics& g, const Knob& k) const
{
    const auto& theme = getVariant().theme;
    const auto c = k.centre;
    const float R = knobSize * 0.5f;

    g.setColour (theme.legend);
    g.setFont (Stomp::font (17.0f));
    g.drawText (k.title, Rectangle<float> (170.0f, 20.0f).withCentre ({ c.x, 92.0f }), Justification::centred, false);

    for (int i = 0; i <= 30; ++i)
    {
        const float ang = knobStart + (knobEnd - knobStart) * (float) i / 30.0f;
        const bool major = i % 5 == 0;
        g.setColour (theme.legend.withAlpha (major ? 0.8f : 0.35f));
        g.drawLine (Line<float> (polar (c, ang, R * 1.02f), polar (c, ang, R * (major ? 1.13f : 1.08f))), 1.1f);
    }

    g.setFont (Stomp::font (12.5f));
    g.setColour (theme.legend.withAlpha (0.9f));
    for (const auto& [pos, text] : k.scale)
    {
        const float ang = knobStart + pos * (knobEnd - knobStart);
        g.drawLine (Line<float> (polar (c, ang, R * 1.02f), polar (c, ang, R * 1.15f)), 1.6f);
        g.drawText (text, Rectangle<float> (36.0f, 14.0f).withCentre (polar (c, ang, R * 1.32f + 3.0f)), Justification::centred, false);
    }
}

void Vca1Panel::renderStatic()
{
    const auto& v = getVariant();
    const auto& theme = v.theme;
    const int W = designWidth * 2, H = designHeight * 2;
    background = Image (Image::ARGB, W, H, true);

    // Painted steel faceplate with a fine brushed grain
    {
        Image::BitmapData px (background, Image::BitmapData::writeOnly);
        Random rng (160);
        std::vector<float> rows ((size_t) H);
        for (auto& r : rows) r = rng.nextFloat() - 0.5f;
        for (int y = 0; y < H; ++y)
        {
            const auto base = theme.panelTop.interpolatedWith (theme.panelBottom, (float) y / (float) H);
            for (int x = 0; x < W; ++x)
            {
                const float n = 0.025f * rows[(size_t) y] + 0.018f * (rng.nextFloat() - 0.5f);
                px.setPixelColour (x, y, n >= 0 ? base.brighter (n * 4.0f) : base.darker (-n * 2.0f));
            }
        }
    }

    Graphics g (background);
    g.addTransform (AffineTransform::scale (2.0f));
    const auto plate = Rectangle<float> (0.0f, 0.0f, (float) designWidth, (float) designHeight);

    // Bevelled edges and rack ears
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawLine (0.0f, 1.0f, plate.getWidth(), 1.0f, 2.0f);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawLine (0.0f, plate.getBottom() - 1.0f, plate.getWidth(), plate.getBottom() - 1.0f, 2.0f);
    for (float x : { 44.0f, plate.getWidth() - 44.0f })
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawLine (x, 0.0f, x, plate.getBottom(), 1.5f);
        g.setColour (Colours::white.withAlpha (0.07f));
        g.drawLine (x + 1.5f, 0.0f, x + 1.5f, plate.getBottom(), 1.0f);
    }
    for (float x : { 22.0f, plate.getWidth() - 22.0f })
        for (float y : { 44.0f, plate.getBottom() - 44.0f })
            drawRackSlot (g, { x, y });

    // Title band and colour stripe
    g.setColour (theme.legend);
    g.setFont (Stomp::font (34.0f, true, 0.8f));
    g.drawText ("VCA1", Rectangle<float> (62.0f, 16.0f, 120.0f, 40.0f), Justification::centredLeft, false);
    g.setColour (theme.accent);
    g.setFont (Stomp::font (34.0f, true, 0.8f));
    g.drawText (v.instrument, Rectangle<float> (148.0f, 16.0f, 200.0f, 40.0f), Justification::centredLeft, false);
    g.setColour (theme.legend.withAlpha (0.75f));
    g.setFont (Stomp::font (14.0f, false, 0.95f));
    g.drawText (v.tagline, Rectangle<float> (346.0f, 26.0f, 400.0f, 22.0f), Justification::centredLeft, false);
    g.setFont (Stomp::font (14.0f, true, 0.9f));
    g.drawText ("COMPRESSOR / LIMITER", Rectangle<float> (900.0f, 26.0f, 240.0f, 22.0f), Justification::centredRight, false);

    g.setColour (theme.stripe);
    g.fillRect (Rectangle<float> (46.0f, 62.0f, plate.getWidth() - 92.0f, 5.0f));
    g.setColour (Colours::black.withAlpha (0.3f));
    g.drawLine (46.0f, 67.5f, plate.getWidth() - 46.0f, 67.5f, 1.0f);

    // Threshold LEDs: labels (the LEDs themselves are drawn live)
    g.setFont (Stomp::font (11.5f));
    g.setColour (theme.legend);
    for (int i = 0; i < 3; ++i)
        g.drawText (ledNames[i], Rectangle<float> (80.0f, 13.0f).withCentre ({ ledColumnX, ledY[i] + 19.0f }), Justification::centred, false);

    // Knob legends
    for (auto* k : { &threshold, &compression, &output })
        drawKnobLegend (g, *k);

    // Divider before the switch section, and row labels
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawLine ((float) rightX - 14.0f, 80.0f, (float) rightX - 14.0f, 300.0f, 1.5f);
    g.setColour (Colours::white.withAlpha (0.07f));
    g.drawLine ((float) rightX - 12.5f, 80.0f, (float) rightX - 12.5f, 300.0f, 1.0f);

    g.setColour (theme.legend);
    g.setFont (Stomp::font (15.0f));
    g.drawText ("VOICE", Rectangle<float> ((float) rightX, (float) rowY[0] + 22.0f, (float) labelW, 26.0f), Justification::centredLeft, false);
    g.drawText ("METER", Rectangle<float> ((float) rightX, (float) rowY[1] + 22.0f, (float) labelW, 26.0f), Justification::centredLeft, false);

    // Footer
    g.setColour (theme.legend.withAlpha (0.55f));
    g.setFont (Stomp::font (12.0f, false, 0.95f));
    g.drawText (String::fromUTF8 ("TRUE RMS DETECTION  \xc2\xb7  PROGRAM-DEPENDENT ATTACK & RELEASE  \xc2\xb7  FEED-FORWARD VCA"),
                Rectangle<float> (62.0f, 318.0f, 640.0f, 18.0f), Justification::centredLeft, false);
    g.drawText ("HOMEBREW AUDIO", Rectangle<float> (900.0f, 318.0f, 240.0f, 18.0f), Justification::centredRight, false);

}

void Vca1Panel::paint (Graphics& g)
{
    if (background.isNull())
        renderStatic();
    g.drawImage (background, getLocalBounds().toFloat());

    // Threshold LEDs: ABOVE / OVER EASY / BELOW
    const int litIndex = thresholdState > 0 ? 0 : thresholdState == 0 ? 1 : 2;
    for (int i = 0; i < 3; ++i)
        drawPanelLed (g, { ledColumnX, ledY[i] }, 6.0f, ledColours[i], ! bypassed && i == litIndex);

    // Value readouts under the knobs
    g.setFont (Stomp::font (14.0f, false, 0.95f));
    for (auto* k : { &threshold, &compression, &output })
    {
        auto r = Rectangle<float> (78.0f, 20.0f).withCentre ({ k->centre.x, 276.0f });
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
        g.setColour (getVariant().theme.legend);
        g.drawText (k->shownValue, r, Justification::centred, false);
    }
}

void Vca1Panel::tick (float dt)
{
    const auto& c = processor.getCompressor();
    const auto mode = (WarmVU::Mode) meterMode;
    vu.update (mode, mode == WarmVU::input ? c.getInputLevel() : c.getOutputLevel(), bypassed ? 0.0f : c.getGainReductionDb(), dt);

    bool dirty = false;
    const int state = c.getThresholdState();
    if (state != thresholdState) { thresholdState = state; dirty = true; }
    for (auto* k : { &threshold, &compression, &output })
    {
        const auto text = k->param->getCurrentValueAsText();
        if (text != k->shownValue) { k->shownValue = text; dirty = true; }
    }
    if (dirty)
        repaint (300, 80, 600, 220);
}

//==============================================================================
Vca1Editor::Vca1Editor (Vca1Processor& p)
    : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, Vca1Panel::designWidth, Vca1Panel::designHeight);

    setResizable (true, false);
    setResizeLimits (Vca1Panel::designWidth * 6 / 10, Vca1Panel::designHeight * 6 / 10, Vca1Panel::designWidth * 2, Vca1Panel::designHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) Vca1Panel::designWidth / (double) Vca1Panel::designHeight);
    setSize (Vca1Panel::designWidth * 9 / 10, Vca1Panel::designHeight * 9 / 10);

    lastTick = Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

void Vca1Editor::paint (Graphics& g)
{
    g.fillAll (getVariant().theme.panelBottom);
}

void Vca1Editor::resized()
{
    panel.setTransform (AffineTransform::scale ((float) getWidth() / (float) Vca1Panel::designWidth));
}

void Vca1Editor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = (float) ((now - lastTick) * 0.001);
    lastTick = now;
    panel.tick (dt);
}
