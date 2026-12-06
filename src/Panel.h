#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace kerbline {
struct KnobSpec {
    const char* id;
    const char* label;
    const char* help;
};
inline constexpr std::array<KnobSpec, 14> knobs {{
    {"bite", "Bite", "Brightness and edge of the upper voice."},
    {"body", "Body", "Amount of the octave harmonic. Turn it off for a pure sub."},
    {"sub", "Sub", "Blend toward the centered fundamental."},
    {"level", "Level", "Overall output level."},
    {"pluck", "Pluck", "Amount of note-triggered tone and volume decay."},
    {"decay", "Decay (ms)", "Time scale of the pluck. Has no effect at Pluck zero."},
    {"length", "Release (ms)", "How long the sound rings after note-off."},
    {"slide", "Glide (ms)", "How quickly overlapping notes slide to the next pitch."},
    {"motion", "Motion", "Depth of the tempo-synced eighth-note movement."},
    {"sweep", "Sweep", "Blend from upper-layer volume pulse to rhythmic tone filtering."},
    {"edge", "Edge", "Moves the alternate voice toward its brighter or more resonant shape."},
    {"width", "Width", "Spreads the alternate upper voice across stereo. Sub stays centered."},
    {"grit", "Grit", "Adds upper harmonics to the alternate voice without boosting the sub."},
    {"rise", "Attack (ms)", "Softens the first edge of each note."}
}};
struct Patch {
    const char* name;
    const char* hint;
    std::array<float, knobs.size()> values;
    int model = 0, rate = 1;
};
// Values follow knob order above, not host parameter order.
inline constexpr std::array<Patch, 10> factory {{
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
        {.68f,1,.72f,.77f,.12f,185.f,145.f,70.f,.62f,.66f,.29f,.41f,.25f,5.f},1,3}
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

class Panel final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    Panel(juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& params,
          const std::atomic<float>& phaseIn)
        : AudioProcessorEditor(processor), state(params), phase(phaseIn) {
        setWantsKeyboardFocus(false);
        setResizable(true, true);
        setResizeLimits(775, 494, 1250, 800);
        for (auto* button : {&saveButton, &openButton}) {
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
            button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff21323c));
            button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6f5eb));
            addAndMakeVisible(*button);
        }
        saveButton.onClick = [this] { choosePresetFile(true); };
        openButton.onClick = [this] { choosePresetFile(false); };
        styleCombo(patchMenu);
        styleCombo(voiceMenu);
        styleCombo(rateMenu);
        for (std::size_t i = 0; i < factory.size(); ++i)
            patchMenu.addItem(factory[i].name, static_cast<int>(i + 1));
        patchMenu.setTextWhenNothingSelected("Load any preset...");
        patchMenu.onChange = [this] {
            if (const auto id = patchMenu.getSelectedId(); id > 0) {
                choosePatch(static_cast<std::size_t>(id - 1));
                patchMenu.setSelectedId(0, juce::dontSendNotification);
            }
        };
        voiceMenu.addItemList({"Classic", "Reese", "Vowel", "Ripper"}, 1);
        rateMenu.addItemList({"1/4 note", "1/8 note", "1/16 note", "1/8 triplet"}, 1);
        voiceMenu.setTitle("Bass voice");
        rateMenu.setTitle("Motion rate");
        patchMenu.setTitle("Factory presets");
        voiceBinding = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, "model", voiceMenu);
        rateBinding = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, "rate", rateMenu);
        for (std::size_t i = 0; i < keys.size(); ++i) {
            auto& key = keys[i];
            key.setButtonText(factory[i].name);
            key.setTooltip(factory[i].hint);
            key.setWantsKeyboardFocus(false);
            key.setMouseClickGrabsKeyboardFocus(false);
            key.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff21323c));
            key.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6f5eb));
            key.onClick = [this, i] { choosePatch(i); };
            addAndMakeVisible(key);
        }
        for (std::size_t i = 0; i < dials.size(); ++i) {
            auto& dial = dials[i];
            dial.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            dial.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 68, 23);
            dial.setName(knobs[i].label);
            dial.setTooltip(knobs[i].help);
            dial.setWantsKeyboardFocus(false);
            dial.setMouseClickGrabsKeyboardFocus(false);
            dial.setColour(juce::Slider::rotarySliderFillColourId,
                juce::Colour(i >= 8 ? 0xffffb478 : 0xffb4f67b));
            dial.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff304655));
            dial.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6f5eb));
            dial.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe6f5eb));
            dial.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff142128));
            dial.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(dial);
            auto& label = labels[i];
            label.setText(knobs[i].label, juce::dontSendNotification);
            label.setJustificationType(juce::Justification::centred);
            label.setColour(juce::Label::textColourId, juce::Colour(0xffe6f5eb));
            label.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(label);
            bindings[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, knobs[i].id, dial);
        }
        setSize(900, 554);
        startTimerHz(24);
    }
    ~Panel() override { stopTimer(); }
    void resized() override {
        auto layout = getLocalBounds().reduced(18);
        layout.removeFromTop(53);
        auto patches = layout.removeFromTop(32);
        const auto patchWidth = patches.getWidth() / 4;
        for (auto& key : keys) key.setBounds(patches.removeFromLeft(patchWidth).reduced(3, 1));
        patchMenu.setBounds(patches.reduced(3, 1));
        auto utility = layout.removeFromTop(27).reduced(3, 2);
        saveButton.setBounds(utility.removeFromRight(83).reduced(2, 0));
        openButton.setBounds(utility.removeFromRight(83).reduced(2, 0));
        auto modes = layout.removeFromTop(29);
        voiceMenu.setBounds(modes.removeFromLeft((getWidth() - 36) / 2).withTrimmedLeft(88).reduced(4, 1));
        rateMenu.setBounds(modes.withTrimmedLeft(96).reduced(4, 1));
        layout.removeFromTop(6);
        chart = layout.removeFromTop(92);
        layout.removeFromTop(8);
        auto upper = layout.removeFromTop(layout.getHeight() / 2);
        placeRow(upper, {0, 1, 2, 10, 11, 12, 3});
        placeRow(layout, {13, 4, 5, 6, 7, 8, 9});
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111b22));
        g.setColour(juce::Colour(0xffb4f67b));
        g.setFont(juce::Font(juce::FontOptions(29.f, juce::Font::bold)));
        g.drawText("KERBLINE", 21, 13, 210, 36, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9eb8bd));
        g.setFont(juce::Font(juce::FontOptions(12.f)));
        g.drawText("GARAGE + JUMP-UP   /   MONO BASS SYNTH", 218, 20, getWidth() - 240, 25, juce::Justification::centredRight);
        g.drawText(hint, 22, 106, getWidth() - 220, 18, juce::Justification::centredLeft);
        g.drawText("BASS VOICE", 22, 132, 86, 25, juce::Justification::centredLeft);
        g.drawText("MOTION RATE", getWidth() / 2 + 4, 132, 94, 25, juce::Justification::centredLeft);
        auto panel = chart.toFloat();
        g.setColour(juce::Colour(0xff1a2931));
        g.fillRoundedRectangle(panel, 9.f);
        g.setColour(juce::Colour(0xff9eb8bd));
        g.drawText("MOTION  /  ONE CYCLE  /  UPPER LAYER", chart.reduced(12).removeFromTop(16), juce::Justification::centredLeft);
        auto plot = panel.reduced(15.f, 10.f).withTrimmedTop(23.f).withTrimmedBottom(11.f);
        if (plot.isEmpty()) return;
        const auto depth = static_cast<float>(dials[8].getValue());
        const auto curve = [&](float x) {
            return plot.getY() + 5.f + (1.f - (.5f + .5f * std::cos(x * juce::MathConstants<float>::twoPi)))
                * depth * (plot.getHeight() - 10.f);
        };
        juce::Path wave;
        wave.startNewSubPath(plot.getX(), curve(0));
        for (int i = 1; i <= 100; ++i) {
            const auto x = static_cast<float>(i) / 100.f;
            wave.lineTo(plot.getX() + x * plot.getWidth(), curve(x));
        }
        g.setColour(juce::Colour(0xff678d70));
        g.drawHorizontalLine(chart.getBottom() - 11, plot.getX(), plot.getRight());
        g.setColour(juce::Colour(0xffffb478));
        g.strokePath(wave, juce::PathStrokeType(2.2f));
        const auto position = phase.load(std::memory_order_relaxed);
        if (position >= 0.f && position <= 1.f)
            g.fillEllipse(plot.getX() + position * plot.getWidth() - 3.f, curve(position) - 3.f, 6.f, 6.f);
    }
private:
    void choosePatch(std::size_t i) {
        loadPatch(state, i);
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
        box.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff21323c));
        box.setColour(juce::ComboBox::textColourId, juce::Colour(0xffe6f5eb));
        box.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff526a70));
        addAndMakeVisible(box);
    }
    void placeRow(juce::Rectangle<int> row, std::array<std::size_t, 7> indices) {
        const int width = row.getWidth() / 7;
        for (const auto i : indices) {
            auto cell = row.removeFromLeft(width).reduced(7, 2);
            labels[i].setBounds(cell.removeFromTop(19));
            dials[i].setBounds(cell.reduced(3, 0));
        }
    }
    void timerCallback() override { repaint(chart.expanded(1)); }
    juce::AudioProcessorValueTreeState& state;
    const std::atomic<float>& phase;
    juce::Rectangle<int> chart;
    juce::String hint = "Choose a starting sound, or shape the patch by hand.";
    std::array<juce::TextButton, 3> keys;
    juce::ComboBox patchMenu, voiceMenu, rateMenu;
    juce::TextButton saveButton{"Save patch"}, openButton{"Open patch"};
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceBinding, rateBinding;
    std::array<juce::Slider, knobs.size()> dials;
    std::array<juce::Label, knobs.size()> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, knobs.size()> bindings;
};
}
