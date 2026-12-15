#include "PluginEditor.h"
#include "Presets.h"

namespace Pastel
{
    const juce::Colour bg       { 0xfffff4f8 };
    const juce::Colour panel    { 0xffffffff };
    const juce::Colour ink      { 0xff5b4b6b };
    const juce::Colour inkSoft  { 0xff9a8aa8 };
    const juce::Colour pink     { 0xffff8fb8 };
    const juce::Colour mint     { 0xff6fd3bd };
    const juce::Colour lavender { 0xffae98ff };
    const juce::Colour sky      { 0xff7cc3ff };
    const juce::Colour peach    { 0xffffb37a };
    const juce::Colour track    { 0xfff1e4ee };
}

//==============================================================================
KumoLookAndFeel::KumoLookAndFeel()
{
    using namespace Pastel;
    setColour (juce::Label::textColourId, ink);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::outlineColourId, lavender.withAlpha (0.6f));
    setColour (juce::ComboBox::arrowColourId, lavender);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pink.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, pink);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, panel);
    setColour (juce::TooltipWindow::textColourId, ink);
}

void KumoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float lineW = juce::jmax (3.0f, radius * 0.18f);
    const float arcR = radius - lineW * 0.5f;

    juce::Path trackArc, valueArc;
    trackArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (Pastel::track);
    g.strokePath (trackArc, stroke);
    g.setColour (accent);
    g.strokePath (valueArc, stroke);

    // Soft round "mochi" body
    const float bodyR = arcR - lineW * 1.1f;
    g.setColour (juce::Colours::white);
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (accent.withAlpha (0.25f));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    const juce::Point<float> tip (centre.x + (bodyR - 4.0f) * std::sin (angle),
                                  centre.y - (bodyR - 4.0f) * std::cos (angle));
    g.setColour (accent);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (tip));
}

void KumoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    auto fill = on ? accent : Pastel::panel;
    if (down)
        fill = accent.darker (0.1f);
    else if (highlighted)
        fill = on ? accent.brighter (0.1f) : accent.withAlpha (0.18f).overlaidWith (Pastel::panel.withAlpha (0.6f));

    g.setColour (fill);
    g.fillRoundedRectangle (r, r.getHeight() * 0.45f);
    g.setColour (accent.withAlpha (on ? 0.0f : 0.55f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.45f, 1.2f);
}

juce::Font KumoLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions (juce::jmin (14.0f, (float) buttonHeight * 0.45f), juce::Font::bold));
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const char* paramId, const juce::String& caption, juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxTextColourId, Pastel::ink);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.3f));
    if (auto* p = state.getParameter (paramId))
        slider.setTooltip (p->getName (64));
    addAndMakeVisible (slider);

    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

Choice::Choice (juce::AudioProcessorValueTreeState& state, const char* paramId, const juce::String& caption)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
        box.addItemList (p->choices, 1);
    addAndMakeVisible (box);

    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramId, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    box.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (26, r.getHeight())));
}

void HoldButton::mouseDown (const juce::MouseEvent& e)
{
    juce::TextButton::mouseDown (e);
    if (! held && onPress) { held = true; onPress(); }
}

void HoldButton::mouseUp (const juce::MouseEvent& e)
{
    juce::TextButton::mouseUp (e);
    if (held && onRelease) { held = false; onRelease(); }
}

//==============================================================================
KumoSynthEditor::KumoSynthEditor (KumoSynthProcessor& p)
    : juce::AudioProcessorEditor (p), kumo (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    using namespace ParamID;
    using namespace Pastel;
    setLookAndFeel (&lnf);
    auto& st = kumo.state;

    title.setText ("Kumo Synth", juce::dontSendNotification);
    title.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, pink.darker (0.15f));
    addAndMakeVisible (title);

    subtitle.setText ("sparkly plucks, bells and pads + one-click chords", juce::dontSendNotification);
    subtitle.setFont (juce::FontOptions (14.0f));
    subtitle.setColour (juce::Label::textColourId, inkSoft);
    addAndMakeVisible (subtitle);

    for (int i = 0; i < kumo.getNumPrograms(); ++i)
        presetBox.addItem (kumo.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != kumo.getCurrentProgram())
            kumo.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    auto knob = [&] (std::vector<std::unique_ptr<Knob>>& into, const char* id, const char* caption, juce::Colour c)
    {
        into.push_back (std::make_unique<Knob> (st, id, caption, c));
        addAndMakeVisible (*into.back());
    };

    knob (oscKnobs, uniVoices, "Voices", pink);
    knob (oscKnobs, detune, "Detune", pink);
    knob (oscKnobs, shape, "Saw/Sqr", pink);
    knob (oscKnobs, oscALevel, "Level", pink);
    knob (oscKnobs, subLevel, "Sub", pink);

    knob (fmKnobs, fmLevel, "Bell", sky);
    knob (fmKnobs, fmAmount, "Amount", sky);
    knob (fmKnobs, fmDecay, "Decay", sky);
    fmRatio = std::make_unique<Choice> (st, ParamID::fmRatio, "Ratio");
    addAndMakeVisible (*fmRatio);

    knob (filterKnobs, cutoff, "Cutoff", lavender);
    knob (filterKnobs, resonance, "Reso", lavender);
    knob (filterKnobs, fltEnvAmt, "Env Amt", lavender);
    knob (filterKnobs, fltAttack, "Attack", lavender);
    knob (filterKnobs, fltDecay, "Decay", lavender);
    knob (filterKnobs, fltSustain, "Sustain", lavender);
    knob (filterKnobs, fltRelease, "Release", lavender);

    knob (ampKnobs, attack, "Attack", mint);
    knob (ampKnobs, decay, "Decay", mint);
    knob (ampKnobs, sustain, "Sustain", mint);
    knob (ampKnobs, release, "Release", mint);
    knob (ampKnobs, velSens, "Velocity", mint);

    knob (fxKnobs, chorusMix, "Chorus", peach);
    knob (fxKnobs, chorusRate, "Rate", peach);
    knob (fxKnobs, chorusDepth, "Depth", peach);
    knob (fxKnobs, delayMix, "Delay", peach);
    knob (fxKnobs, delayFb, "Feedbk", peach);
    knob (fxKnobs, reverbMix, "Reverb", peach);
    knob (fxKnobs, reverbSize, "Size", peach);
    knob (fxKnobs, reverbDamp, "Damp", peach);
    knob (fxKnobs, master, "Master", peach);
    delayTime = std::make_unique<Choice> (st, ParamID::delayTime, "Time");
    addAndMakeVisible (*delayTime);

    chordMode = std::make_unique<Choice> (st, ParamID::chordMode, "Chord Mode");
    keyChoice = std::make_unique<Choice> (st, ParamID::key, "Key / Root");
    voicingChoice = std::make_unique<Choice> (st, ParamID::voicing, "Voicing");
    progressionChoice = std::make_unique<Choice> (st, ParamID::progression, "Progression");
    for (auto* c : { chordMode.get(), keyChoice.get(), voicingChoice.get(), progressionChoice.get() })
        addAndMakeVisible (*c);

    knob (chordKnobs, inversion, "Inversion", pink);
    knob (chordKnobs, chordOctave, "Octave", pink);
    knob (chordKnobs, strum, "Strum", pink);

    const auto& types = Chords::types();
    for (int i = 0; i < (int) types.size(); ++i)
    {
        auto b = std::make_unique<HoldButton>();
        b->setButtonText (types[(size_t) i].name);
        b->setColour (juce::TextButton::buttonOnColourId, pink);
        b->setTooltip ("Click to hear it and make it the chord for Chord mode");
        b->onPress = [this, i] { playChordButton (i); };
        b->onRelease = [this, i] { releaseSlot (i); };
        addAndMakeVisible (*b);
        chordButtons.push_back (std::move (b));
    }

    for (int i = 0; i < 7; ++i)
    {
        auto b = std::make_unique<HoldButton>();
        b->setColour (juce::TextButton::buttonOnColourId, lavender);
        b->onPress = [this, i] { playStepButton (i); };
        b->onRelease = [this, i] { releaseSlot (stepSlotOffset + i); };
        addChildComponent (*b);
        stepButtons.push_back (std::move (b));
    }

    chordHint.setFont (juce::FontOptions (13.0f));
    chordHint.setColour (juce::Label::textColourId, inkSoft);
    chordHint.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (chordHint);

    progressionLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    progressionLabel.setText ("Click to play:", juce::dontSendNotification);
    addAndMakeVisible (progressionLabel);

    keyboard.setAvailableRange (24, 107);
    keyboard.setOctaveForMiddleC (5); // FL Studio names middle C "C5"
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, pink.withAlpha (0.6f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, lavender.withAlpha (0.3f));
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    setSize (1100, 610);
    refreshChordUi();
    startTimerHz (15);
}

KumoSynthEditor::~KumoSynthEditor()
{
    stopTimer();
    for (int i = 0; i < (int) slotHeld.size(); ++i)
        releaseSlot (i);
    setLookAndFeel (nullptr);
}

int KumoSynthEditor::previewRoot (int pitchClass) const
{
    // Keep button previews around middle C: F#3 .. F4.
    pitchClass = ((pitchClass % 12) + 12) % 12;
    return 60 + pitchClass - (pitchClass >= 6 ? 12 : 0);
}

void KumoSynthEditor::playChordButton (int typeIndex)
{
    // Clicking a chord means "I want this chord": if chords are off, turn Chord mode on,
    // so the keys you play next use it. (Progression mode is left alone.)
    if (auto* m = kumo.state.getParameter (ParamID::chordMode))
    {
        if (kumo.currentChordSettings().mode == Chords::Mode::off)
        {
            m->beginChangeGesture();
            m->setValueNotifyingHost (m->convertTo0to1 ((float) Chords::Mode::chord));
            m->endChangeGesture();
        }
    }

    if (auto* p = kumo.state.getParameter (ParamID::chordType))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) typeIndex));
        p->endChangeGesture();
    }

    auto s = kumo.currentChordSettings();
    s.mode = Chords::Mode::chord;
    s.chordType = typeIndex;
    const auto notes = ChordEngine::notesForInput (previewRoot (s.key), s);

    slotHeld[(size_t) typeIndex] = kumo.sendUiChord (typeIndex, true, notes);
    refreshChordUi();
}

void KumoSynthEditor::playStepButton (int stepIndex)
{
    auto s = kumo.currentChordSettings();
    const auto& progs = Chords::progressions();
    const auto& prog = progs[(size_t) juce::jlimit (0, (int) progs.size() - 1, s.progression)];
    if (stepIndex >= (int) prog.steps.size())
        return;

    const auto& step = prog.steps[(size_t) stepIndex];
    const int root = previewRoot (s.key + step.degree);
    const auto notes = Chords::buildChord (root, Chords::types()[(size_t) step.type].intervals,
                                           s.voicing, s.inversion, s.octaveShift);

    const int slot = stepSlotOffset + stepIndex;
    slotHeld[(size_t) slot] = kumo.sendUiChord (slot, true, notes);
}

void KumoSynthEditor::releaseSlot (int slot)
{
    if (juce::isPositiveAndBelow (slot, (int) slotHeld.size()) && slotHeld[(size_t) slot])
    {
        // If the queue is full, keep it marked so the destructor tries again.
        if (kumo.sendUiChord (slot, false, {}))
            slotHeld[(size_t) slot] = false;
    }
}

void KumoSynthEditor::timerCallback()
{
    refreshChordUi();
}

void KumoSynthEditor::refreshChordUi()
{
    const auto s = kumo.currentChordSettings();
    const int mode = (int) s.mode;

    if (s.chordType != lastChordType || mode != lastMode)
    {
        for (int i = 0; i < (int) chordButtons.size(); ++i)
            chordButtons[(size_t) i]->setToggleState (mode == (int) Chords::Mode::chord && i == s.chordType,
                                                      juce::dontSendNotification);
    }

    if (s.key != lastKey || s.progression != lastProgression || mode != lastMode)
    {
        const auto& progs = Chords::progressions();
        const auto& prog = progs[(size_t) juce::jlimit (0, (int) progs.size() - 1, s.progression)];
        static const char* whiteKeys[] { "C", "D", "E", "F", "G", "A", "B" };

        for (int i = 0; i < (int) stepButtons.size(); ++i)
        {
            auto& b = *stepButtons[(size_t) i];
            const bool used = i < (int) prog.steps.size();
            b.setVisible (used);
            if (used)
            {
                const auto& st = prog.steps[(size_t) i];
                b.setButtonText (juce::String (st.roman) + "  " + Chords::chordSymbol (s.key + st.degree, st.type));
                b.setTooltip (juce::String ("Progression mode: play the ") + whiteKeys[i] + " key (any octave)");
            }
        }

        juce::String hint;
        if (s.mode == Chords::Mode::off)
            hint = "Chord Mode is Off: keys play single notes. Click a chord below to hear it and turn Chord mode on.";
        else if (s.mode == Chords::Mode::chord)
            hint = "Chord mode: every key you play becomes a " + juce::String (Chords::types()[(size_t) s.chordType].name)
                 + " chord on that note.";
        else
            hint = "Progression mode: white keys C D E F G play the steps below (in "
                 + ParamChoices::keys[s.key] + " major). Other keys play single notes.";
        chordHint.setText (hint, juce::dontSendNotification);
    }

    const int program = kumo.getCurrentProgram();
    if (program != lastProgram)
        presetBox.setSelectedItemIndex (program, juce::dontSendNotification);

    lastChordType = s.chordType;
    lastKey = s.key;
    lastProgression = s.progression;
    lastMode = mode;
    lastProgram = program;
}

//==============================================================================
void KumoSynthEditor::paint (juce::Graphics& g)
{
    using namespace Pastel;
    g.fillAll (bg);

    // A few soft "clouds" in the header.
    g.setColour (pink.withAlpha (0.12f));
    g.fillEllipse (760.0f, -40.0f, 180.0f, 100.0f);
    g.setColour (sky.withAlpha (0.12f));
    g.fillEllipse (860.0f, -20.0f, 220.0f, 90.0f);
    g.setColour (lavender.withAlpha (0.12f));
    g.fillEllipse (300.0f, -50.0f, 200.0f, 90.0f);

    for (auto& s : sections)
    {
        auto r = s.area.toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 16.0f);
        g.setColour (s.colour.withAlpha (0.35f));
        g.drawRoundedRectangle (r, 16.0f, 1.5f);

        g.setColour (s.colour.darker (0.25f));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (s.title, s.area.getX() + 14, s.area.getY() + 6, 300, 16, juce::Justification::centredLeft);
    }
}

void KumoSynthEditor::resized()
{
    using namespace Pastel;
    sections.clear();

    auto area = getLocalBounds().reduced (12);

    auto header = area.removeFromTop (44);
    title.setBounds (header.removeFromLeft (170));
    presetBox.setBounds (header.removeFromRight (220).withSizeKeepingCentre (220, 28));
    subtitle.setBounds (header);
    area.removeFromTop (6);

    constexpr int knobW = 62, gap = 8, titleH = 24;

    auto layoutKnobs = [&] (juce::Rectangle<int> r, std::vector<juce::Component*> comps)
    {
        r = r.reduced (8, 0);
        r.removeFromTop (titleH);
        r.removeFromBottom (6);
        const int w = r.getWidth() / juce::jmax (1, (int) comps.size());
        for (auto* c : comps)
            c->setBounds (r.removeFromLeft (w));
    };
    auto comps = [] (std::vector<std::unique_ptr<Knob>>& v)
    {
        std::vector<juce::Component*> out;
        for (auto& k : v) out.push_back (k.get());
        return out;
    };

    // Row 1: oscillators, FM, filter
    {
        auto row = area.removeFromTop (118);
        auto osc = row.removeFromLeft (5 * knobW + 16);  row.removeFromLeft (gap);
        auto fm  = row.removeFromLeft (4 * knobW + 16); row.removeFromLeft (gap);
        auto flt = row;
        sections.push_back ({ "OSC  -  detuned saw / square", osc, pink });
        sections.push_back ({ "FM BELL", fm, sky });
        sections.push_back ({ "FILTER", flt, lavender });
        layoutKnobs (osc, comps (oscKnobs));
        auto fmC = comps (fmKnobs);
        fmC.insert (fmC.begin() + 1, fmRatio.get());
        layoutKnobs (fm, fmC);
        fmRatio->setBounds (fmRatio->getBounds().reduced (2, 0).withTrimmedBottom (40));
        layoutKnobs (flt, comps (filterKnobs));
    }
    area.removeFromTop (gap);

    // Row 2: amp + effects
    {
        auto row = area.removeFromTop (118);
        auto amp = row.removeFromLeft (5 * knobW + 16); row.removeFromLeft (gap);
        auto fx = row;
        sections.push_back ({ "AMP", amp, mint });
        sections.push_back ({ "FX  -  chorus / delay / reverb", fx, peach });
        layoutKnobs (amp, comps (ampKnobs));
        auto fxC = comps (fxKnobs);
        fxC.insert (fxC.begin() + 4, delayTime.get());
        layoutKnobs (fx, fxC);
        delayTime->setBounds (delayTime->getBounds().reduced (2, 0).withTrimmedBottom (40));
    }
    area.removeFromTop (gap);

    // Keyboard at the bottom
    auto kb = area.removeFromBottom (74);
    keyboard.setBounds (kb);
    keyboard.setKeyWidth ((float) kb.getWidth() / 49.0f); // 7 octaves of white keys
    area.removeFromBottom (gap);

    // Row 3: chords
    {
        auto chords = area;
        sections.push_back ({ "CHORDS", chords, pink });
        auto r = chords.reduced (12, 0);
        r.removeFromTop (titleH);
        r.removeFromBottom (8);

        auto left = r.removeFromLeft (320);
        auto line1 = left.removeFromTop (46);
        chordMode->setBounds (line1.removeFromLeft (124));
        line1.removeFromLeft (8);
        keyChoice->setBounds (line1.removeFromLeft (70));
        line1.removeFromLeft (8);
        voicingChoice->setBounds (line1);
        left.removeFromTop (8);
        const int kw = left.getWidth() / (int) chordKnobs.size();
        for (auto& k : chordKnobs)
            k->setBounds (left.removeFromLeft (kw).withTrimmedRight (10));

        r.removeFromLeft (12);
        chordHint.setBounds (r.removeFromTop (20));
        r.removeFromTop (4);

        // 20 chord buttons: 2 rows of 10
        const int cols = 10;
        auto grid = r.removeFromTop (76);
        const int bw = grid.getWidth() / cols;
        const int bh = grid.getHeight() / 2;
        for (int i = 0; i < (int) chordButtons.size(); ++i)
            chordButtons[(size_t) i]->setBounds (grid.getX() + (i % cols) * bw, grid.getY() + (i / cols) * bh, bw, bh);

        r.removeFromTop (10);
        auto progRow = r.removeFromTop (48);
        progressionChoice->setBounds (progRow.removeFromLeft (260));
        progRow.removeFromLeft (12);
        auto stepsArea = progRow.withTrimmedTop (16);
        const int sw = stepsArea.getWidth() / 5;
        for (int i = 0; i < (int) stepButtons.size(); ++i)
            stepButtons[(size_t) i]->setBounds (stepsArea.getX() + juce::jmin (i, 4) * sw, stepsArea.getY(), sw, stepsArea.getHeight());
        progressionLabel.setBounds (progRow.getX(), progRow.getY(), 200, 16);
    }

    repaint();
}
