#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace kerbline {
struct KnobSpec {
    const char* id;
    const char* label;
    const char* help;
};
inline constexpr std::array<KnobSpec, 16> knobs {{
    {"bite", "Bite", "Brightness and edge of the upper voice."},
    {"body", "Body", "Amount of the octave harmonic. Turn it off for a pure sub."},
    {"sub", "Sub", "Blend toward the centered fundamental."},
    {"level", "Level", "Overall output level."},
    {"pluck", "Pluck", "Amount of note-triggered tone and volume decay."},
    {"decay", "Decay (ms)", "Time scale of the pluck. Has no effect at Pluck zero."},
    {"length", "Release (ms)", "How long the sound rings after note-off."},
    {"slide", "Glide (ms)", "How quickly overlapping notes slide to the next pitch."},
    {"motion", "Depth", "Depth of the tempo-synced upper-layer movement."},
    {"sweep", "Sweep", "Blend from upper-layer volume pulse to rhythmic tone filtering."},
    {"edge", "Edge", "Moves the alternate voice toward its brighter or more resonant shape."},
    {"width", "Width", "Spreads the alternate upper voice across stereo. Sub stays centered."},
    {"grit", "Grit", "Adds upper harmonics to the alternate voice without boosting the sub."},
    {"rise", "Attack (ms)", "Softens the first edge of each note."},
    {"talk", "Talk", "Vowel and Ripper only: starts tight and opens on held notes. Zero leaves the old tone alone."},
    {"drive", "Drive", "Saturates the upper voice while leaving the sub clean."}
}};
struct Patch {
    const char* name;
    const char* hint;
    std::array<float, knobs.size()> values;
    int model = 0, rate = 1;
};
// Values follow knob order above, not host parameter order.
inline constexpr std::array<Patch, 20> factory {{
    {"Garage Pluck", "Bright snap, quick decay, steady low end.",
        {.86f,.70f,.58f,.75f,.89f,92.f,80.f,12.f,.13f,.70f,.45f,0,0,4.f},0,1},
    {"Clean Sub", "A centered sine for holding the bottom under a kick.",
        {0,0,1,.65f,0,150.f,130.f,30.f,0,0,.45f,0,0,4.f},0,1},
    {"Rolling Bass", "An eighth-note filter sweep over a steady sub.",
        {.91f,1,.66f,.78f,.15f,215.f,155.f,52.f,.84f,.93f,.45f,0,0,4.f},0,1},
    {"Wide Reese", "Detuned upper bass that moves on a long note.",
        {.94f,1,.60f,.77f,.05f,250.f,190.f,41.f,.35f,.32f,.66f,.88f,.48f,5.f},1,1},
    {"Rubber Talk", "A rounded vowel movement for a call-and-response line.",
        {.89f,1,.57f,.73f,.22f,145.f,105.f,30.f,.78f,.26f,.46f,.36f,.16f,4.f},2,1},
    {"Jump Stab", "Short, biting vowel bass for syncopated hits.",
        {1,1,.55f,.74f,.54f,67.f,60.f,6.f,.41f,.54f,.70f,.20f,.47f,3.f},2,2},
    {"Steel Ripper", "Bright odd harmonics and a sharper moving resonance.",
        {1,1,.51f,.72f,.24f,116.f,95.f,15.f,.82f,.24f,.78f,.49f,.78f,4.f},3,2},
    {"Room Ripper", "Longer and wider, with a slower movement for contrast.",
        {.95f,1,.59f,.72f,.08f,300.f,235.f,45.f,.72f,.15f,.61f,.88f,.58f,9.f},3,0},
    {"Glass Pluck", "A light resonant hit with a softer body.",
        {.92f,1,.42f,.71f,.78f,110.f,92.f,9.f,.14f,.37f,.85f,.4f,.12f,6.f},2,1},
    {"Backroom Reese", "Dark, less wide Reese with a triplet lilt.",
        {.68f,1,.72f,.77f,.12f,185.f,145.f,70.f,.62f,.66f,.29f,.41f,.25f,5.f},1,3},
    {"Gutter Bark", "Short hits bark; let one ring to open the vowel.",
        {.92f,1,.61f,.73f,.22f,112.f,75.f,18.f,.03f,.35f,.51f,.24f,.41f,4.f,.94f},2,2},
    {"Callbox Ripper", "Bright held answers under fast drums, with a narrow start.",
        {.94f,1,.60f,.70f,.07f,170.f,140.f,48.f,.10f,.55f,.53f,.44f,.62f,8.f,.82f},3,1},

    {"Basement Sub", "Rounded garage low end that leaves room for a heavy kick.",
        {.18f,.29f,.90f,.69f,.13f,138.f,66.f,34.f,0,0,.28f,0,.08f,6.f,0,.09f},0,1},
    {"Skip Pluck", "Short, hard garage notes that step around the drums.",
        {.97f,.79f,.51f,.73f,.97f,49.f,45.f,7.f,.04f,.25f,.47f,0,.13f,3.f,0,.31f},0,2},
    {"Tunnel Reese", "Low, narrow and nearly still. Try a sparse long-note groove.",
        {.49f,.75f,.72f,.75f,.03f,290.f,165.f,89.f,.08f,.38f,.23f,.19f,.19f,18.f,0,.17f},1,0},
    {"Zircon Reese", "Wide bright overtones and faster movement for a short answer.",
        {.91f,.92f,.53f,.69f,.18f,103.f,62.f,21.f,.43f,.71f,.85f,.96f,.47f,5.f,0,.58f},1,3},
    {"Taxi Mouth", "Fast, pinched vowel hits that open if you hold them.",
        {.81f,.85f,.62f,.69f,.47f,88.f,51.f,7.f,.10f,.37f,.30f,.11f,.31f,4.f,.89f,.24f},2,2},
    {"Pressure Siren", "A rising, wider vowel for a long response in a drop.",
        {.96f,.77f,.58f,.65f,.02f,345.f,201.f,50.f,.37f,.72f,.78f,.73f,.37f,24.f,1.f,.49f},2,0},
    {"Tar Ripper", "Hard, close-up odd harmonics for clipped rhythmic stabs.",
        {1,.97f,.52f,.64f,.52f,58.f,48.f,4.f,.08f,.27f,.92f,.10f,.73f,3.f,.47f,.82f},3,2},
    {"Relay Ripper", "A wide triplet pulse over a steady low end.",
        {.81f,.93f,.69f,.67f,.06f,258.f,169.f,55.f,.91f,.74f,.54f,.69f,.42f,11.f,.73f,.39f},3,3}
}};
inline void loadPatch(juce::AudioProcessorValueTreeState& params, std::size_t index) {
    if (index >= factory.size()) return;
    const auto setChoice = [&](const char* id, int choice) {
        if (auto* p = params.getParameter(id)) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(choice)));
            p->endChangeGesture();
        }
    };
    setChoice("model", factory[index].model);
    setChoice("rate", factory[index].rate);
    for (std::size_t i = 0; i < knobs.size(); ++i)
        if (auto* p = params.getParameter(knobs[i].id)) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(factory[index].values[i]));
            p->endChangeGesture();
        }
}


namespace panelStyle {
inline const juce::Colour frame {0xff282333}, metal {0xff35303e}, well {0xff201b29},
    line {0xff17131e}, light {0xff53505e}, text {0xfff6efdb},
    muted {0xffc1b6c3}, accent {0xffeadc6b}, purple {0xff8556bc};
}
class ConsoleLook final : public juce::LookAndFeel_V4 {
public:
    ConsoleLook() {
        setColour(juce::PopupMenu::backgroundColourId, panelStyle::well);
        setColour(juce::PopupMenu::textColourId, panelStyle::text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, panelStyle::accent);
        setColour(juce::PopupMenu::highlightedTextColourId, panelStyle::line);
    }
    juce::Font getTextButtonFont(juce::TextButton&, int) override {
        return juce::Font(juce::FontOptions(13.f, juce::Font::bold));
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(juce::FontOptions(13.f));
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                              bool over, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(.5f);
        const auto top = over ? panelStyle::light.brighter(.17f) : panelStyle::light;
        g.setGradientFill(juce::ColourGradient(top, 0.f, r.getY(),
            down ? panelStyle::line : panelStyle::frame, 0.f, r.getBottom(), false));
        g.fillRoundedRectangle(r, 2.f);
        g.setColour(panelStyle::line);
        g.drawRoundedRectangle(r, 2.f, 1.f);
        g.setColour((over ? panelStyle::accent : panelStyle::muted).withAlpha(over ? .8f : .22f));
        g.drawHorizontalLine(1, 3.f, r.getRight() - 2.f);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float position, float start, float end, juce::Slider&) override {
        const float radius = juce::jmin(24.f, static_cast<float>(juce::jmin(width, height)) * .5f - 5.f);
        if (radius < 4.f) return;
        const auto centre = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(width), static_cast<float>(height)).getCentre();
        const auto cx = centre.x, cy = centre.y;
        const auto angle = start + position * (end - start);
        for (int n = 0; n <= 10; ++n) {
            const float p = static_cast<float>(n) / 10.f;
            const float a = start + p * (end - start);
            g.setColour(p <= position ? panelStyle::accent : panelStyle::light.brighter(.35f));
            const auto inside = centre.getPointOnCircumference(radius + (n % 5 == 0 ? 1.f : 3.f), a);
            const auto outside = centre.getPointOnCircumference(radius + 5.f, a);
            g.drawLine({inside, outside}, 1.f);
        }
        auto cap = juce::Rectangle<float>(2.f * radius, 2.f * radius).withCentre(centre);
        g.setColour(panelStyle::line);
        g.fillEllipse(cap.translated(0.f, 2.f));
        g.setGradientFill(juce::ColourGradient(panelStyle::light.brighter(.36f), cx, cap.getY(),
            panelStyle::line, cx, cap.getBottom(), false));
        g.fillEllipse(cap);
        g.setColour(panelStyle::line);
        g.drawEllipse(cap, 1.f);
        cap = cap.reduced(3.f);
        g.setGradientFill(juce::ColourGradient(panelStyle::light, cx, cap.getY(),
            panelStyle::frame, cx, cap.getBottom(), false));
        g.fillEllipse(cap);
        g.setColour(panelStyle::accent);
        g.drawLine({centre.getPointOnCircumference(radius * .44f, angle),
                    centre.getPointOnCircumference(radius * .81f, angle)}, 2.f);
    }
};

class ToneMap final : public juce::Component {
public:
    explicit ToneMap(juce::AudioProcessorValueTreeState& state)
        : edge(*state.getParameter("edge"), [this](float v) { point.x = v; repaint(); }),
          talk(*state.getParameter("talk"), [this](float v) { point.y = v; repaint(); }),
          model(*state.getParameter("model"), [this](float v) { voice = juce::roundToInt(v); repaint(); }) {
        setName("Tone map: Edge and Talk");
        setWantsKeyboardFocus(false);
        setMouseClickGrabsKeyboardFocus(false);
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        edge.sendInitialUpdate();
        talk.sendInitialUpdate();
        model.sendInitialUpdate();
    }
    ~ToneMap() override { finish(); }
    juce::Point<float> getPositionInAxes() const noexcept { return point; }

    void paint(juce::Graphics& g) override {
        using namespace panelStyle;
        const auto bounds = getLocalBounds();
        g.fillAll(well);
        g.setColour(line);
        g.drawRect(bounds);
        const auto area = plot();
        if (area.isEmpty()) return;
        g.setFont(juce::Font(juce::FontOptions(11.f, juce::Font::bold)));
        g.setColour(text);
        g.drawText("TONE MAP", bounds.reduced(11, 0).withHeight(21), juce::Justification::centredLeft);
        g.setColour(light);
        for (int tick = 0; tick <= 4; ++tick) {
            g.drawVerticalLine(juce::roundToInt(area.getX() + area.getWidth() * tick / 4.f), area.getY(), area.getBottom());
            g.drawHorizontalLine(juce::roundToInt(area.getY() + area.getHeight() * tick / 4.f), area.getX(), area.getRight());
        }
        const auto marker = juce::Point<float>(area.getX() + point.x * area.getWidth(),
                                               area.getBottom() - point.y * area.getHeight());
        const auto xColour = voice == 0 ? muted : accent, yColour = voice < 2 ? muted : accent;
        g.setColour(xColour.withAlpha(.45f));
        g.drawVerticalLine(juce::roundToInt(marker.x), area.getY(), area.getBottom());
        g.setColour(yColour.withAlpha(.45f));
        g.drawHorizontalLine(juce::roundToInt(marker.y), area.getX(), area.getRight());
        auto dot = juce::Rectangle<float>(10.f, 10.f).withCentre(marker);
        g.setColour(well);
        g.fillEllipse(dot.expanded(1.f));
        g.setColour(xColour);
        g.fillEllipse(dot);
        g.setColour(well);
        g.fillEllipse(dot.reduced(3.f));
        g.setFont(juce::Font(juce::FontOptions(9.5f)));
        g.setColour(yColour);
        g.drawText("Talk", juce::Rectangle<int>(11, juce::roundToInt(area.getY()) - 12, 30, 12), juce::Justification::centredLeft);
        g.setColour(xColour);
        g.drawText("Edge", bounds.reduced(11, 0).removeFromBottom(15), juce::Justification::centredRight);
        g.setColour(muted);
        const char* hint = voice == 0 ? "Classic: inactive" : voice == 1 ? "Reese: Edge only" : "Drag to shape";
        g.drawText(hint, bounds.reduced(11, 0).removeFromBottom(15), juce::Justification::centredLeft);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (e.mods.isPopupMenu() || dragging || !plot().contains(e.position)) return;
        dragging = true;
        edge.beginGesture();
        talk.beginGesture();
        apply(e.position);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (dragging) apply(e.position); }
    void mouseUp(const juce::MouseEvent&) override { finish(); }
private:
    juce::Rectangle<float> plot() const {
        return getLocalBounds().toFloat().reduced(12.f, 0.f).withTrimmedTop(36.f).withTrimmedBottom(20.f);
    }
    void apply(juce::Point<float> p) {
        const auto area = plot();
        if (area.isEmpty()) return;
        edge.setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, (p.x - area.getX()) / area.getWidth()));
        talk.setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, (area.getBottom() - p.y) / area.getHeight()));
    }
    void finish() {
        if (!dragging) return;
        dragging = false;
        edge.endGesture();
        talk.endGesture();
    }
    juce::Point<float> point;
    int voice = 0;
    bool dragging = false;
    juce::ParameterAttachment edge, talk, model;
};
class Panel final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    Panel(juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& params,
          const std::atomic<float>& phaseIn)
        : AudioProcessorEditor(processor), state(params), phase(phaseIn), toneMap(params) {
        setLookAndFeel(&consoleLook);
        setWantsKeyboardFocus(false);
        setResizable(true, true);
        setResizeLimits(775, 494, 1250, 800);
        for (auto* button : {&saveButton, &openButton, &previous, &next}) {
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
            button->setColour(juce::TextButton::buttonColourId, panelStyle::metal);
            button->setColour(juce::TextButton::textColourOffId, panelStyle::text);
            addAndMakeVisible(*button);
        }
        saveButton.setTooltip("Save a local Kerbline patch.");
        openButton.setTooltip("Open a local Kerbline patch.");
        previous.setTitle("Previous factory preset");
        next.setTitle("Next factory preset");
        previous.setTooltip("Load the previous preset in this category.");
        next.setTooltip("Load the next preset in this category.");
        saveButton.onClick = [this] { choosePresetFile(true); };
        openButton.onClick = [this] { choosePresetFile(false); };
        previous.onClick = [this] { stepPatch(-1); };
        next.onClick = [this] { stepPatch(1); };
        styleCombo(patchMenu);
        styleCombo(categoryMenu);
        styleCombo(voiceMenu);
        styleCombo(rateMenu);
        categoryMenu.setTitle("Preset category");
        categoryMenu.addItemList({"All styles", "Sub & Garage", "Reese", "Vowel", "Ripper"}, 1);
        categoryMenu.setSelectedId(1, juce::dontSendNotification);
        categoryMenu.onChange = [this] { refreshPresets(); };
        patchMenu.setTitle("Factory presets");
        patchMenu.setTextWhenNothingSelected("Choose a preset");
        patchMenu.onChange = [this] {
            if (const auto id = patchMenu.getSelectedId(); id > 0) {
                choosePatch(static_cast<std::size_t>(id - 1));
                patchMenu.setSelectedId(0, juce::dontSendNotification);
            }
        };
        patchCount.setJustificationType(juce::Justification::centredLeft);
        patchCount.setColour(juce::Label::textColourId, panelStyle::muted);
        patchCount.setInterceptsMouseClicks(false, false);
        patchCount.setWantsKeyboardFocus(false);
        addAndMakeVisible(patchCount);
        refreshPresets();
        voiceMenu.addItemList({"Classic", "Reese", "Vowel", "Ripper"}, 1);
        rateMenu.addItemList({"1/4 note", "1/8 note", "1/16 note", "1/8 triplet"}, 1);
        voiceMenu.setTitle("Bass voice");
        rateMenu.setTitle("Motion rate");
        voiceBinding = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, "model", voiceMenu);
        rateBinding = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, "rate", rateMenu);
        addAndMakeVisible(toneMap);
        for (std::size_t i = 0; i < dials.size(); ++i) {
            auto& dial = dials[i];
            dial.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            dial.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 68, 23);
            dial.setName(knobs[i].label);
            dial.setTooltip(knobs[i].help);
            dial.setWantsKeyboardFocus(false);
            dial.setMouseClickGrabsKeyboardFocus(false);
            dial.setColour(juce::Slider::rotarySliderFillColourId,
                panelStyle::accent);
            dial.setColour(juce::Slider::rotarySliderOutlineColourId, panelStyle::light);
            dial.setColour(juce::Slider::thumbColourId, panelStyle::text);
            dial.setColour(juce::Slider::textBoxTextColourId, panelStyle::text);
            dial.setColour(juce::Slider::textBoxBackgroundColourId, panelStyle::well);
            dial.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(dial);
            auto& label = labels[i];
            label.setText(knobs[i].label, juce::dontSendNotification);
            label.setFont(juce::Font(juce::FontOptions(13.f, juce::Font::bold)));
            label.setJustificationType(juce::Justification::centred);
            label.setColour(juce::Label::textColourId, panelStyle::text);
            label.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(label);
            bindings[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, knobs[i].id, dial);
        }
        setSize(900, 554);
        startTimerHz(24);
    }
    ~Panel() override { stopTimer(); setLookAndFeel(nullptr); }

    void resized() override {
        auto layout = getLocalBounds().reduced(14);
        header = layout.removeFromTop(56);
        auto utility = header.withTrimmedLeft(229).reduced(12, 14);
        saveButton.setBounds(utility.removeFromRight(58));
        utility.removeFromRight(5);
        openButton.setBounds(utility.removeFromRight(58));
        layout.removeFromTop(6);
        presetStrip = layout.removeFromTop(36);
        auto strip = presetStrip.reduced(10, 5);
        strip.removeFromLeft(73);
        categoryMenu.setBounds(strip.removeFromLeft(132));
        strip.removeFromLeft(6);
        patchMenu.setBounds(strip.removeFromLeft(juce::jmin(250, (getWidth() - 360) / 2)));
        strip.removeFromLeft(6);
        previous.setBounds(strip.removeFromLeft(28));
        strip.removeFromLeft(3);
        next.setBounds(strip.removeFromLeft(28));
        strip.removeFromLeft(10);
        patchCount.setBounds(strip.removeFromLeft(92));
        layout.removeFromTop(8);
        status = layout.removeFromBottom(22).reduced(7, 0);
        layout.removeFromBottom(4);
        tonePanel = layout.removeFromTop((layout.getHeight() - 8) / 2);
        layout.removeFromTop(8);

        auto tone = tonePanel.reduced(10);
        auto toneBar = tone.removeFromTop(25);
        voiceMenu.setBounds(toneBar.removeFromRight(124));
        tone.removeFromTop(4);
        toneMap.setBounds(tone.removeFromLeft(juce::roundToInt(tone.getWidth() * .245f)));
        tone.removeFromLeft(8);
        placeDials(tone, std::array<std::size_t, 9>{0, 1, 2, 10, 14, 11, 12, 15, 3});

        motionPanel = layout.removeFromRight(juce::roundToInt(layout.getWidth() * .37f));
        layout.removeFromRight(8);
        shapePanel = layout;
        auto shape = shapePanel.reduced(10);
        shape.removeFromTop(25);
        placeDials(shape, std::array<std::size_t, 5>{13, 4, 5, 6, 7});

        auto motion = motionPanel.reduced(10);
        auto motionBar = motion.removeFromTop(25);
        rateMenu.setBounds(motionBar.removeFromRight(98));
        motion.removeFromTop(4);
        chart = motion.removeFromLeft(juce::roundToInt(motion.getWidth() * .51f)).withTrimmedRight(6);
        placeDials(motion, std::array<std::size_t, 2>{8, 9});
    }
    void paint(juce::Graphics& g) override {
        using namespace panelStyle;
        g.fillAll(frame);
        g.setColour(line);
        g.drawRect(getLocalBounds());
        fillSection(g, header, well);
        drawIdentity(g);
        fillSection(g, presetStrip, metal);
        g.setFont(juce::Font(juce::FontOptions(11.f, juce::Font::bold)));
        g.setColour(accent);
        g.drawText("FACTORY", presetStrip.reduced(10, 0).removeFromLeft(73), juce::Justification::centredLeft);

        paintSection(g, tonePanel, "01", "Voice");
        paintSection(g, shapePanel, "02", "Envelope");
        paintSection(g, motionPanel, "03", "Motion");
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(12.f)));
        g.drawFittedText(hint, status, juce::Justification::centredLeft, 1);
        drawMotion(g);
    }
private:
    void refreshPresets() {
        patchMenu.clear(juce::dontSendNotification);
        const auto category = categoryMenu.getSelectedId();
        int count = 0;
        for (std::size_t i = 0; i < factory.size(); ++i)
            if (category <= 1 || factory[i].model == category - 2) {
                patchMenu.addItem(factory[i].name, static_cast<int>(i + 1));
                ++count;
            }
        patchCount.setText(juce::String(count) + " presets", juce::dontSendNotification);
        previous.setEnabled(count > 0);
        next.setEnabled(count > 0);
    }
    void stepPatch(int direction) {
        const auto count = patchMenu.getNumItems();
        if (count <= 0) return;
        int offset = -1;
        for (int i = 0; i < count; ++i)
            if (patchMenu.getItemId(i) == lastFactoryId) {
                offset = i;
                break;
            }
        if (offset < 0) offset = direction > 0 ? -1 : 0;
        const auto id = patchMenu.getItemId((offset + direction + count) % count);
        if (id > 0) choosePatch(static_cast<std::size_t>(id - 1));
    }
    void choosePatch(std::size_t i) {
        if (i >= factory.size()) return;
        loadPatch(state, i);
        lastFactoryId = static_cast<int>(i + 1);
        patchMenu.setTextWhenNothingSelected(factory[i].name);
        hint = juce::String(factory[i].name) + "  /  " + factory[i].hint;
        repaint();
    }
    void choosePresetFile(bool save) {
        if (fileChooser) return;
        const auto start = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
        fileChooser = std::make_unique<juce::FileChooser>(
            save ? "Save Kerbline preset" : "Open Kerbline preset",
            save ? start.getChildFile("Kerbline.kerbline") : start, "*.kerbline");
        using Browser = juce::FileBrowserComponent;
        const auto flags = Browser::canSelectFiles | (save ? (Browser::saveMode | Browser::warnAboutOverwriting)
                                                              : Browser::openMode);
        fileChooser->launchAsync(flags, [safe = juce::Component::SafePointer<Panel>(this), save](const juce::FileChooser& chosen) {
            if (safe == nullptr) return;
            auto file = chosen.getResult();
            juce::MessageManager::callAsync([safe] { if (safe != nullptr) safe->fileChooser.reset(); });
            if (file == juce::File()) return;
            if (save) {
                if (!file.hasFileExtension("kerbline")) {
                    file = file.withFileExtension(".kerbline");
                    if (file.exists()) {
                        safe->hint = "Choose the existing .kerbline file explicitly to replace it.";
                        safe->repaint();
                        return;
                    }
                }
                juce::MemoryBlock payload;
                safe->getAudioProcessor()->getStateInformation(payload);
                safe->hint = file.replaceWithData(payload.getData(), payload.getSize())
                    ? "Preset saved: " + file.getFileNameWithoutExtension()
                    : "Could not save the preset.";
            } else {
                juce::MemoryBlock payload;
                const auto size = file.getSize();
                if (size < 8 || size > 65536 || !file.loadFileAsData(payload)) {
                    safe->hint = "This file is not a valid Kerbline preset.";
                } else {
                    auto xml = juce::AudioProcessor::getXmlFromBinary(payload.getData(), static_cast<int>(payload.getSize()));
                    if (xml && xml->hasTagName(safe->state.state.getType())) {
                        safe->getAudioProcessor()->setStateInformation(payload.getData(), static_cast<int>(payload.getSize()));
                        safe->lastFactoryId = 0;
                        safe->patchMenu.setTextWhenNothingSelected("Choose a preset");
                        safe->hint = "Preset loaded: " + file.getFileNameWithoutExtension();
                    } else safe->hint = "This file is not a valid Kerbline preset.";
                }
            }
            safe->repaint();
        });
    }
    void styleCombo(juce::ComboBox& box) {
        box.setWantsKeyboardFocus(false);
        box.setMouseClickGrabsKeyboardFocus(false);
        box.setColour(juce::ComboBox::backgroundColourId, panelStyle::metal);
        box.setColour(juce::ComboBox::textColourId, panelStyle::text);
        box.setColour(juce::ComboBox::outlineColourId, panelStyle::line);
        addAndMakeVisible(box);
    }

    template <std::size_t N>
    void placeDials(juce::Rectangle<int> row, const std::array<std::size_t, N>& indices) {
        row.removeFromTop(4);
        for (std::size_t i = 0; i < N; ++i) {
            auto cell = row.removeFromLeft(row.getWidth() / static_cast<int>(N - i)).reduced(2, 0);
            const auto bodyHeight = juce::jmin(cell.getHeight(), 108);
            cell = cell.withSizeKeepingCentre(cell.getWidth(), bodyHeight);
            auto label = cell.removeFromTop(18);
            labels[indices[i]].setBounds(label);
            dials[indices[i]].setBounds(cell);
        }
    }

    void drawIdentity(juce::Graphics& g) const {
        using namespace panelStyle;
        auto ticket = header.withWidth(227).reduced(7, 6);
        // An inset record label, drawn with original shapes rather than image assets.
        g.setColour(accent);
        g.fillRect(ticket);
        g.setColour(line);
        g.drawRect(ticket);
        g.setColour(purple);
        g.fillRect(ticket.getX() + 1, ticket.getY() + 1, 49, ticket.getHeight() - 2);
        auto disc = juce::Rectangle<float>(33.f, 33.f)
            .withCentre({static_cast<float>(ticket.getX() + 25), static_cast<float>(ticket.getCentreY())});
        g.setColour(well);
        g.fillEllipse(disc);
        g.setColour(text.withAlpha(.55f));
        for (const float inset : {2.5f, 5.f})
            g.drawEllipse(disc.reduced(inset), .75f);
        g.setColour(accent);
        g.fillEllipse(disc.reduced(10.f));
        g.setColour(well);
        g.fillEllipse(disc.reduced(15.f));
        g.setColour(well);
        g.setFont(juce::Font(juce::FontOptions(26.f, juce::Font::bold | juce::Font::italic)));
        g.drawText("Kerbline", ticket.getX() + 56, ticket.getY(), 134, 28, juce::Justification::centredLeft);
        g.setFont(juce::Font(juce::FontOptions(9.f, juce::Font::bold)));
        g.drawText("MONO BASS SYNTH", ticket.getX() + 57, ticket.getY() + 27, 125, 10, juce::Justification::centredLeft);
        for (int i = 0; i < 3; ++i) {
            // Small diagonal print registration bars, kept inside the label block.
            const auto x = static_cast<float>(ticket.getRight() - 26 + 5 * i);
            const auto y = static_cast<float>(ticket.getY() + 9);
            g.setColour(i == 1 ? purple : well);
            g.drawLine(x, y + 12.f, x + 7.f, y, 2.5f);
        }
        g.setColour(well);
        g.setFont(juce::Font(juce::FontOptions(7.5f, juce::Font::bold)));
        g.drawText("KBL", ticket.getRight() - 28, ticket.getBottom() - 15, 22, 9, juce::Justification::centred);
    }

    static void fillSection(juce::Graphics& g, juce::Rectangle<int> r, juce::Colour face) {
        g.setColour(face);
        g.fillRect(r);
        g.setColour(panelStyle::line);
        g.drawRect(r);
        g.setColour(panelStyle::light);
        g.drawHorizontalLine(r.getY() + 1, static_cast<float>(r.getX() + 1), static_cast<float>(r.getRight() - 1));
    }
    static void paintSection(juce::Graphics& g, juce::Rectangle<int> r, const char* number, const char* title) {
        fillSection(g, r, panelStyle::metal);
        auto bar = r.reduced(10).removeFromTop(25);
        auto tab = bar.removeFromLeft(20).withSizeKeepingCentre(17, 15);
        g.setColour(panelStyle::purple);
        g.fillRect(tab);
        g.setColour(panelStyle::text);
        g.setFont(juce::Font(juce::FontOptions(10.f, juce::Font::bold)));
        g.drawText(number, tab, juce::Justification::centred);
        bar.removeFromLeft(5);
        g.setColour(panelStyle::text);
        g.setFont(juce::Font(juce::FontOptions(15.f, juce::Font::bold)));
        g.drawText(title, bar, juce::Justification::centredLeft);
        g.setColour(panelStyle::light);
        g.drawHorizontalLine(r.getY() + 36, static_cast<float>(r.getX() + 10), static_cast<float>(r.getRight() - 10));
    }
    void drawMotion(juce::Graphics& g) {
        using namespace panelStyle;
        fillSection(g, chart, well);
        auto plot = chart.reduced(9, 8);
        auto legend = plot.removeFromTop(13);
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(10.f)));
        g.drawText("Upper layer", legend, juce::Justification::centredLeft);
        plot.removeFromTop(5);
        plot.removeFromBottom(3);
        if (plot.isEmpty()) return;
        const auto area = plot.toFloat().reduced(1.f);
        const auto depth = static_cast<float>(dials[8].getValue());
        const auto y = [&](float x) {
            return area.getY() + (1.f - (.5f + .5f * std::cos(x * juce::MathConstants<float>::twoPi)))
                * depth * area.getHeight();
        };
        g.setColour(light.withAlpha(.65f));
        for (int i = 0; i <= 4; ++i) {
            const auto x = juce::roundToInt(area.getX() + area.getWidth() * i / 4.f);
            g.drawVerticalLine(x, area.getY(), area.getBottom());
        }
        for (int i = 0; i <= 3; ++i)
            g.drawHorizontalLine(juce::roundToInt(area.getY() + area.getHeight() * i / 3.f),
                                 area.getX(), area.getRight());
        juce::Path wave;
        wave.startNewSubPath(area.getX(), y(0));
        for (int i = 1; i <= 80; ++i) {
            const auto x = static_cast<float>(i) / 80.f;
            wave.lineTo(area.getX() + x * area.getWidth(), y(x));
        }
        g.setColour(accent);
        g.strokePath(wave, juce::PathStrokeType(1.3f));
        const auto position = phase.load(std::memory_order_relaxed);
        if (position >= 0.f && position <= 1.f)
            g.fillEllipse(area.getX() + position * area.getWidth() - 2.f, y(position) - 2.f, 4.f, 4.f);
    }
    void timerCallback() override { repaint(chart.expanded(1)); }
    juce::AudioProcessorValueTreeState& state;
    const std::atomic<float>& phase;
    ConsoleLook consoleLook;
    juce::Rectangle<int> header, presetStrip, tonePanel, shapePanel, motionPanel, chart, status;
    juce::String hint = "Pick a preset to start, then shape it with Voice, Envelope and Motion.";
    int lastFactoryId = 0;
    ToneMap toneMap;
    juce::ComboBox patchMenu, categoryMenu, voiceMenu, rateMenu;
    juce::Label patchCount;
    juce::TextButton saveButton{"Save"}, openButton{"Open"}, previous{"<"}, next{">"};
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceBinding, rateBinding;
    std::array<juce::Slider, knobs.size()> dials;
    std::array<juce::Label, knobs.size()> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, knobs.size()> bindings;
};
}
