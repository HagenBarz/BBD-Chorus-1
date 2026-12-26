/*
  ==============================================================================

    BBD Chorus 1 | PluginEditor.cpp
    GUI im Stil des "Bulb Phaser"

  ==============================================================================
*/

#include "PluginEditor.h"

//==============================================================================
namespace BBDChorus1Colours
{
    const juce::Colour chassis      { 0xffb8b8b8 };
    const juce::Colour chassisDark  { 0xff9a9a9a };
    const juce::Colour knobBody     { 0xff3a3a3a };
    const juce::Colour knobEdge     { 0xff1a1a1a };
    const juce::Colour knobPointer  { 0xffe0e0e0 };
    const juce::Colour labelText    { 0xff1a1a1a };
    const juce::Colour accent       { 0xffb71c1c };
    const juce::Colour toggleBg     { 0xff2a2a2a };
    const juce::Colour toggleTextOn { 0xffe0e0e0 };
    const juce::Colour ledLit       { 0xffff3020 };
    const juce::Colour ledDim       { 0xff501010 };

    // Modus-Farben: Chorus = kraeftiges Blau, Vibrato = etwas dunkleres Blau (Zeiger/Ring der Regler;
    // der MODE-Button nutzt eigene, dunklere Farben, damit die weisse Schrift lesbar bleibt)
    const juce::Colour chorus       { 0xff3d8bf0 };
    const juce::Colour vibrato      { 0xff2f68d6 };

    // Eigene, dunklere Button-Hintergruende (weisse Schrift bleibt gut lesbar)
    const juce::Colour chorusButton { 0xff2a5fb5 };   // mittleres, dunkles Blau
    const juce::Colour vibratoButton{ 0xff1a3d80 };   // dunkleres Marineblau
    const juce::Colour bypassLit    { 0xff3d8bf0 };   // blaue Bypass-LED
    const juce::Colour bypassDim    { 0xff12284a };
    constexpr float inactiveAlpha   = 0.40f;   // Deckkraft der gerade unwirksamen Regler
}

// Farben werden als Component-Property (int64) an Regler/Buttons gehaengt
static void setColourProperty (juce::Component& c, const juce::String& key, juce::Colour col)
{
    c.getProperties().set (key, (juce::int64) col.getARGB());
}

static bool getColourProperty (const juce::Component& c, const juce::String& key, juce::Colour& out)
{
    if (! c.getProperties().contains (key))
        return false;

    out = juce::Colour (static_cast<juce::uint32> (static_cast<juce::int64> (c.getProperties()[key])));
    return true;
}

// Gemeinsame LED-Darstellung (gleiche Optik wie die LED des Bulb Phaser).
// level: 0 = aus, 1 = voll leuchtend (auch Zwischenwerte moeglich).
static void drawPanelLed (juce::Graphics& g, juce::Rectangle<float> area, float level,
                         juce::Colour lit = BBDChorus1Colours::ledLit,
                         juce::Colour dim = BBDChorus1Colours::ledDim)
{
    const float glow = juce::jlimit (0.0f, 1.0f, level);
    const float d = juce::jmin (area.getWidth(), area.getHeight()) * 0.70f;
    const auto circle = juce::Rectangle<float> (d, d).withCentre (area.getCentre());

    if (glow > 0.01f)
    {
        g.setColour (lit.withAlpha (0.35f * glow));
        g.fillEllipse (circle.expanded (d * 0.18f));
    }

    g.setColour (dim.interpolatedWith (lit, glow));
    g.fillEllipse (circle);

    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (circle, juce::jmax (1.0f, d * 0.07f));

    g.setColour (juce::Colours::white.withAlpha (0.15f + 0.35f * glow));
    g.fillEllipse (circle.getX() + circle.getWidth()  * 0.25f,
                   circle.getY() + circle.getHeight() * 0.20f,
                   circle.getWidth()  * 0.30f,
                   circle.getHeight() * 0.30f);
}

//==============================================================================
BBDChorus1LookAndFeel::BBDChorus1LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, BBDChorus1Colours::chassis);
    setColour (juce::Label::textColourId,                 BBDChorus1Colours::labelText);
}

void BBDChorus1LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float startAngle, float endAngle,
                                              juce::Slider& slider)
{
    juce::Colour accent;
    const bool hasAccent = getColourProperty (slider, "accent", accent);

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle  = startAngle + sliderPos * (endAngle - startAngle);

    juce::ColourGradient grad (BBDChorus1Colours::knobEdge, centre.x - radius * 0.4f, centre.y - radius * 0.4f,
                               BBDChorus1Colours::knobBody, centre.x + radius * 0.4f, centre.y + radius * 0.4f,
                               false);
    g.setGradientFill (grad);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Rand: schwarz, bzw. in der Modus-Farbe als duenner Ring
    g.setColour (hasAccent ? accent.withAlpha (0.9f) : juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f,
                   juce::jmax (1.0f, radius * (hasAccent ? 0.07f : 0.05f)));

    juce::Path pointer;
    const float innerR = radius * 0.35f;
    const float outerR = radius * 0.92f;
    pointer.startNewSubPath (centre.x + innerR * std::sin (angle), centre.y - innerR * std::cos (angle));
    pointer.lineTo          (centre.x + outerR * std::sin (angle), centre.y - outerR * std::cos (angle));

    g.setColour (hasAccent ? accent : BBDChorus1Colours::knobPointer);
    g.strokePath (pointer, juce::PathStrokeType (juce::jmax (1.0f, radius * 0.12f),
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
}

void BBDChorus1LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);

    auto bg = BBDChorus1Colours::toggleBg;

    // Optional: Hintergrundfarbe je nach Zustand (Properties "onColour"/"offColour")
    juce::Colour stateColour;
    if (getColourProperty (button, button.getToggleState() ? "onColour" : "offColour", stateColour))
        bg = stateColour;

    if (shouldDrawButtonAsDown)             bg = bg.darker (0.15f);
    else if (shouldDrawButtonAsHighlighted) bg = bg.brighter (0.10f);

    const float corner = 4.0f;
    g.setColour (bg);
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (bounds, corner, 1.2f);

    // Der Text haengt direkt am Toggle-Zustand (auch bei Host-Automation korrekt).
    const auto& props = button.getProperties();
    juce::String text = button.getButtonText();
    if (props.contains ("textOn") && props.contains ("textOff"))
        text = props[button.getToggleState() ? "textOn" : "textOff"].toString();

    g.setColour (BBDChorus1Colours::toggleTextOn);
    g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.50f).withStyle ("Bold")));
    g.drawFittedText (text, bounds.toNearestInt(), juce::Justification::centred, 1);
}

//==============================================================================
BBDChorus1Editor::BBDChorus1Editor (BBDChorus1Processor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    // ---- Hilfsfunktionen ---------------------------------------------------
    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, BBDChorus1Colours::labelText);
        addAndMakeVisible (l);
    };

    auto setupKnob = [this, &setupLabel] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, true, this);   // Wert beim Ziehen anzeigen
        addAndMakeVisible (s);
        setupLabel (l, text);
    };

    auto setupToggle = [this, &setupLabel] (juce::ToggleButton& b, juce::Label& l, const juce::String& caption,
                                            const juce::String& textOff, const juce::String& textOn)
    {
        b.setButtonText (textOff);
        b.getProperties().set ("textOff", textOff);
        b.getProperties().set ("textOn",  textOn);
        addAndMakeVisible (b);
        setupLabel (l, caption);
    };

    // ---- Drehregler --------------------------------------------------------
    setupKnob (levelSlider,        levelLabel,        "LEVEL");
    setupKnob (chorusSlider,       chorusLabel,       "INTENSITY");
    setupKnob (vibratoDepthSlider, vibratoDepthLabel, "DEPTH");
    setupKnob (vibratoRateSlider,  vibratoRateLabel,  "RATE");

    levelAttachment        = std::make_unique<SliderAttachment> (processor.parameters, "level",           levelSlider);
    chorusAttachment       = std::make_unique<SliderAttachment> (processor.parameters, "chorusIntensity", chorusSlider);
    vibratoDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "vibratoDepth",    vibratoDepthSlider);
    vibratoRateAttachment  = std::make_unique<SliderAttachment> (processor.parameters, "vibratoRate",     vibratoRateSlider);

    // Modus-Farben: Intensity = Chorus, Depth/Rate = Vibrato
    setColourProperty (chorusSlider,       "accent", BBDChorus1Colours::chorus);
    setColourProperty (vibratoDepthSlider, "accent", BBDChorus1Colours::vibrato);
    setColourProperty (vibratoRateSlider,  "accent", BBDChorus1Colours::vibrato);

    // Zweite Beschriftungsreihe (Gruppen)
    setupLabel (chorusGroupLabel,  "CHORUS");
    setupLabel (vibratoGroupLabel, "VIBRATO");

    // Wertanzeige (unveraendert uebernommen)
    levelSlider.textFromValueFunction = [] (double value) { return juce::String (value * 10.0, 1); };
    levelSlider.valueFromTextFunction = [] (const juce::String& text) { return text.getDoubleValue() * 0.1; };

    chorusSlider.textFromValueFunction = [] (double value)
    {
        const double rate = juce::jmap (value, 0.0, 1.0,
                                        static_cast<double> (BBDChorus1Processor::chorusRateMinHz),
                                        static_cast<double> (BBDChorus1Processor::chorusRateMaxHz));
        return juce::String (rate, 2) + " Hz";
    };

    vibratoDepthSlider.textFromValueFunction = [] (double value) { return juce::String (value * 10.0, 1); };
    vibratoDepthSlider.valueFromTextFunction = [] (const juce::String& text) { return text.getDoubleValue() * 0.1; };

    vibratoRateSlider.textFromValueFunction = [] (double value) { return juce::String (value, 2) + " Hz"; };

    levelSlider.updateText();
    chorusSlider.updateText();
    vibratoDepthSlider.updateText();
    vibratoRateSlider.updateText();

    // ---- Schalter (frueher ComboBoxen) ------------------------------------
    // Index 0 = Aus-Text, Index 1 = An-Text (gleiche Reihenfolge wie die frueheren Combo-Eintraege)
    setupToggle (preampButton, preampLabel, "PREAMP", "LOW",     "HIGH");
    setupToggle (modeButton,   modeLabel,   "MODE",   "VIBRATO", "CHORUS");
    setupToggle (outputButton, outputLabel, "OUTPUT", "STEREO",  "MONO");

    // MODE-Button: Hintergrund zeigt den aktiven Modus (an = CHORUS, aus = VIBRATO)
    setColourProperty (modeButton, "onColour",  BBDChorus1Colours::chorusButton);
    setColourProperty (modeButton, "offColour", BBDChorus1Colours::vibratoButton);

    modeAttachment   = std::make_unique<ButtonAttachment> (processor.parameters, "mode",       modeButton);
    preampAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "preampMode", preampButton);
    outputAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "outputMode", outputButton);

    // ---- LEDs --------------------------------------------------------------
    addAndMakeVisible (peakLed);
    addAndMakeVisible (vibratoRateLed);
    setupLabel (peakLabel, "PEAK");
    setupLabel (rateLabel, "RATE");

    // Bypass-LED, gebunden an den JUCE-Bypass-Parameter des Processors
    setupLabel (bypassLabel, "ON");
    addAndMakeVisible (bypassLed);

    if (auto* bypassParam = dynamic_cast<juce::RangedAudioParameter*> (processor.getBypassParameter()))
    {
        bypassAttachment = std::make_unique<juce::ParameterAttachment> (
            *bypassParam,
            [this] (float v) { bypassLed.setToggleState (v >= 0.5f, juce::dontSendNotification); });
        bypassAttachment->sendInitialUpdate();

        bypassLed.onClick = [this]
        {
            bypassAttachment->setValueAsCompleteGesture (bypassLed.getToggleState() ? 1.0f : 0.0f);
        };
    }
    else
    {
        // Processor stellt keinen Bypass-Parameter bereit
        bypassLed.setVisible (false);
        bypassLabel.setVisible (false);
    }

    // ---- Titel -------------------------------------------------------------
    titleLabel.setText ("BBD Chorus/Vibrato 1", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, BBDChorus1Colours::accent);
    addAndMakeVisible (titleLabel);

    // ---- Groesse / Skalierung ---------------------------------------------
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (designW * minScale), juce::roundToInt (designH * minScale),
                     juce::roundToInt (designW * maxScale), juce::roundToInt (designH * maxScale));
    getConstrainer()->setFixedAspectRatio (designW / designH);
    setSize (juce::roundToInt (designW), juce::roundToInt (designH));

    updateModeAppearance (processor.parameters.getRawParameterValue ("mode")->load() >= 0.5f);

    startTimerHz (30);
}

void BBDChorus1Editor::updateModeAppearance (bool chorusActive)
{
    // Nur optisches Dimmen, die Regler bleiben bedienbar
    chorusSlider.setAlpha       (chorusActive ? 1.0f : BBDChorus1Colours::inactiveAlpha);
    vibratoDepthSlider.setAlpha (chorusActive ? BBDChorus1Colours::inactiveAlpha : 1.0f);
    vibratoRateSlider.setAlpha  (chorusActive ? BBDChorus1Colours::inactiveAlpha : 1.0f);
}

BBDChorus1Editor::~BBDChorus1Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void BBDChorus1Editor::timerCallback()
{
    peakLed.setLevel (processor.getPeakLedLevel());

    const int mode = static_cast<int> (processor.parameters.getRawParameterValue ("mode")->load());
    updateModeAppearance (mode == 1);

    // Synchronize the RATE LED directly with the audio-thread LFO brightness
    vibratoRateLed.setLevel (processor.getRateLedLevel());
}

void BBDChorus1Editor::PeakLedComponent::paint (juce::Graphics& g)
{
    drawPanelLed (g, getLocalBounds().toFloat(), level);
}

void BBDChorus1Editor::VibratoRateLedComponent::paint (juce::Graphics& g)
{
    drawPanelLed (g, getLocalBounds().toFloat(), level);
}

void BBDChorus1Editor::BypassLedButton::paintButton (juce::Graphics& g, bool, bool)
{
    // Toggle-Zustand = "bypassed"; LED leuchtet, wenn der Effekt aktiv ist
    drawPanelLed (g, getLocalBounds().toFloat(), getToggleState() ? 0.0f : 1.0f,
                  BBDChorus1Colours::bypassLit, BBDChorus1Colours::bypassDim);
}

//==============================================================================
void BBDChorus1Editor::paint (juce::Graphics& g)
{
    juce::ColourGradient grad (BBDChorus1Colours::chassis.brighter (0.10f), 0.0f, 0.0f,
                               BBDChorus1Colours::chassisDark,             0.0f, (float) getHeight(),
                               false);
    g.setGradientFill (grad);
    g.fillAll();
}

void BBDChorus1Editor::resized()
{
    const float scale = juce::jmin ((float) getWidth()  / designW,
                                    (float) getHeight() / designH);
    auto area = getLocalBounds().reduced (juce::roundToInt (14.0f * scale));

    const auto smallFont = juce::Font (juce::FontOptions (11.0f * scale).withStyle ("Bold"));

    // Spaltenbreite des 4er-Rasters (gilt fuer LED-Zeile und Reglerreihe)
    const int quarterW = area.getWidth() / 4;

    // Kopfzeile: Titel
    titleLabel.setBounds (area.removeFromTop (juce::roundToInt (26.0f * scale)));
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f * scale).withStyle ("Bold")));

    // LED-Zeile: PEAK mittig ueber Spalte 1 (LEVEL), RATE mittig ueber Spalte 4 (RATE), Bypass in der Mitte
    auto ledRow = area.removeFromTop (juce::roundToInt (36.0f * scale));
    const int ledSize   = juce::roundToInt (20.0f * scale);
    const int ledLabelH = juce::roundToInt (13.0f * scale);

    auto placeLed = [&] (juce::Rectangle<int> r, juce::Component& led, juce::Label& label)
    {
        label.setBounds (r.removeFromBottom (ledLabelH));
        label.setFont (smallFont);
        led.setBounds (r.withSizeKeepingCentre (ledSize, ledSize));
    };

    placeLed (ledRow.removeFromLeft  (quarterW), peakLed,        peakLabel);
    placeLed (ledRow.removeFromRight (quarterW), vibratoRateLed, rateLabel);
    placeLed (ledRow,                            bypassLed,      bypassLabel);   // Mitte, unter dem Titel

    area.removeFromTop (juce::roundToInt (8.0f * scale));

    // Reglerreihe (4 Spalten) + zweite Beschriftungsreihe
    auto knobRow  = area.removeFromTop (juce::roundToInt (96.0f * scale));
    auto groupRow = area.removeFromTop (juce::roundToInt (16.0f * scale));

    // Gruppenlabels: CHORUS unter Spalte 2, VIBRATO mittig unter Spalte 3 + 4
    auto groupCols = groupRow;
    groupCols.removeFromLeft (quarterW);                                   // Spalte 1 bleibt leer
    chorusGroupLabel.setBounds  (groupCols.removeFromLeft (quarterW));     // Spalte 2
    vibratoGroupLabel.setBounds (groupCols.removeFromLeft (quarterW * 2)); // Spalte 3 + 4
    chorusGroupLabel.setFont  (smallFont);
    vibratoGroupLabel.setFont (smallFont);

    auto placeKnob = [scale] (juce::Rectangle<int> r, juce::Slider& s, juce::Label& l)
    {
        l.setBounds (r.removeFromBottom (juce::roundToInt (18.0f * scale)));
        l.setFont (juce::Font (juce::FontOptions (12.0f * scale).withStyle ("Bold")));

        auto knobArea = r.reduced (juce::roundToInt (6.0f * scale));
        const int size = juce::jmin (knobArea.getWidth(), knobArea.getHeight());
        s.setBounds (knobArea.withSizeKeepingCentre (size, size));
    };

    placeKnob (knobRow.removeFromLeft (quarterW), levelSlider,        levelLabel);
    placeKnob (knobRow.removeFromLeft (quarterW), chorusSlider,       chorusLabel);
    placeKnob (knobRow.removeFromLeft (quarterW), vibratoDepthSlider, vibratoDepthLabel);
    placeKnob (knobRow,                           vibratoRateSlider,  vibratoRateLabel);

    area.removeFromTop (juce::roundToInt (10.0f * scale));

    // Schalterreihe (3 Spalten, niedrigere Buttons, Beschriftung darunter)
    // Reihenfolge: PREAMP | MODE | OUTPUT
    auto toggleRow = area.removeFromTop (juce::roundToInt (42.0f * scale));
    const int thirdW = toggleRow.getWidth() / 3;

    auto placeToggle = [&] (juce::Rectangle<int> r, juce::ToggleButton& b, juce::Label& l)
    {
        l.setBounds (r.removeFromBottom (juce::roundToInt (14.0f * scale)));
        l.setFont (smallFont);
        b.setBounds (r.reduced (juce::roundToInt (6.0f * scale), juce::roundToInt (2.0f * scale)));
    };

    placeToggle (toggleRow.removeFromLeft (thirdW), preampButton, preampLabel);
    placeToggle (toggleRow.removeFromLeft (thirdW), modeButton,   modeLabel);
    placeToggle (toggleRow,                         outputButton, outputLabel);
}
