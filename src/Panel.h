#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace kerbline {
struct KnobSpec {
    const char* id;
    const char* label;
    const char* help;
};
inline constexpr std::array<KnobSpec, 10> knobs {{
    {"bite", "Bite", "Brightness and edge of the upper voice."},
    {"body", "Body", "Amount of the octave harmonic. Turn it off for a pure sub."},
    {"sub", "Sub", "Blend toward the centered fundamental."},
    {"level", "Level", "Overall output level."},
    {"pluck", "Pluck", "Amount of note-triggered tone and volume decay."},
    {"decay", "Decay (ms)", "Time scale of the pluck. Has no effect at Pluck zero."},
    {"length", "Release (ms)", "How long the sound rings after note-off."},
    {"slide", "Glide (ms)", "How quickly overlapping notes slide to the next pitch."},
    {"motion", "Motion", "Depth of the tempo-synced eighth-note movement."},
    {"sweep", "Sweep", "Blend from upper-layer volume pulse to rhythmic tone filtering."}
}};
struct Patch {
    const char* name;
    const char* hint;
    std::array<float, knobs.size()> values;
};
// Values follow knob order above, not host parameter order.
inline constexpr std::array<Patch, 3> factory {{
    {"Garage Pluck", "A bright snap that folds down into a short bass note.",
        {.86f, .7f, .58f, .75f, .89f, 92.f, 80.f, 12.f, .13f, .70f}},
    {"Clean Sub", "A centered sine for holding the bottom under a kick.",
        {0.f, 0.f, 1.f, .65f, 0.f, 150.f, 130.f, 30.f, 0.f, 0.f}},
    {"Rolling Bass", "An eighth-note tone sweep over a steady sub.",
        {.91f, 1.f, .66f, .78f, .15f, 215.f, 155.f, 52.f, .84f, .93f}}
}};
inline void loadPatch(juce::AudioProcessorValueTreeState& params, std::size_t index) {
    if (index >= factory.size()) return;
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
        setResizeLimits(680, 444, 1050, 720);
        for (std::size_t i = 0; i < keys.size(); ++i) {
            auto& key = keys[i];
            key.setButtonText(factory[i].name);
            key.setTooltip(factory[i].hint);
            key.setWantsKeyboardFocus(false);
            key.setMouseClickGrabsKeyboardFocus(false);
            key.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff21323c));
            key.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6f5eb));
            key.onClick = [this, i] {
                loadPatch(state, i);
                hint = factory[i].hint;
                repaint();
            };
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
        setSize(760, 505);
        startTimerHz(24);
    }
    ~Panel() override { stopTimer(); }
    void resized() override {
        auto layout = getLocalBounds().reduced(18);
        layout.removeFromTop(53);
        auto patches = layout.removeFromTop(32);
        const auto patchWidth = patches.getWidth() / 3;
        for (auto& key : keys) key.setBounds(patches.removeFromLeft(patchWidth).reduced(3, 1));
        layout.removeFromTop(27);
        chart = layout.removeFromTop(92);
        layout.removeFromTop(8);
        auto upper = layout.removeFromTop(layout.getHeight() / 2);
        placeRow(upper, {0, 1, 2, 8, 9});
        placeRow(layout, {4, 5, 6, 7, 3});
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111b22));
        g.setColour(juce::Colour(0xffb4f67b));
        g.setFont(juce::Font(juce::FontOptions(29.f, juce::Font::bold)));
        g.drawText("KERBLINE", 21, 13, 210, 36, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9eb8bd));
        g.setFont(juce::Font(juce::FontOptions(12.f)));
        g.drawText("UK GARAGE BASS   /   MONO SYNTH", 218, 20, getWidth() - 240, 25, juce::Justification::centredRight);
        g.drawText(hint, 22, 106, getWidth() - 44, 18, juce::Justification::centredLeft);
        auto panel = chart.toFloat();
        g.setColour(juce::Colour(0xff1a2931));
        g.fillRoundedRectangle(panel, 9.f);
        g.setColour(juce::Colour(0xff9eb8bd));
        g.drawText("MOTION  /  EIGHTH NOTES  /  UPPER LAYER", chart.reduced(12).removeFromTop(16), juce::Justification::centredLeft);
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
    void placeRow(juce::Rectangle<int> row, std::array<std::size_t, 5> indices) {
        const int width = row.getWidth() / 5;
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
    std::array<juce::Slider, knobs.size()> dials;
    std::array<juce::Label, knobs.size()> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, knobs.size()> bindings;
};
}
