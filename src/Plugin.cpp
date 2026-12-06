#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace {
class Plugin final : public juce::AudioProcessor {
public:
    Plugin() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)),
        state(*this, nullptr, "KerblineParameters", makeLayout()),
        bite(state.getRawParameterValue("bite")), sub(state.getRawParameterValue("sub")),
        length(state.getRawParameterValue("length")), slide(state.getRawParameterValue("slide")),
        level(state.getRawParameterValue("level")), motion(state.getRawParameterValue("motion")) {}
    const juce::String getName() const override { return "Kerbline"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor(*this); }
    void prepareToPlay(double rate, int) override { engine.prepare(rate); }
    void releaseResources() override { engine.reset(); }
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        return layout.getMainInputChannelSet().isDisabled()
            && (layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
             || layout.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
    }
    void processBlock(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals denormals;
        double tempo = 120.;
        if (auto* playhead = getPlayHead())
            if (auto pos = playhead->getPosition())
                if (auto bpm = pos->getBpm()) tempo = *bpm;
        engine.setTempo(tempo);
        engine.setControls({bite->load(), sub->load(), length->load(), slide->load(), level->load(), motion->load()});
        int last = 0;
        const auto render = [&](int first, int end) {
            auto* const* dest = out.getArrayOfWritePointers();
            for (int sample = first; sample < end; ++sample) {
                const auto value = engine.next();
                for (int channel = 0; channel < out.getNumChannels(); ++channel)
                    dest[channel][sample] = value;
            }
        };
        for (const auto metadata : midi) {
            if (metadata.numBytes != 3) continue;
            // Parse channel MIDI in place; do not allocate a temporary message.
            const auto type = metadata.data[0] & 0xf0;
            if (type != 0x80 && type != 0x90 && type != 0xb0) continue;
            const auto channel = (metadata.data[0] & 15) + 1;
            const auto pos = juce::jlimit(last, out.getNumSamples(), metadata.samplePosition);
            render(last, pos);
            last = pos;
            if (type == 0x90 && metadata.data[2] != 0)
                engine.noteOn(channel, metadata.data[1], metadata.data[2] / 127.f);
            else if (type == 0x80 || type == 0x90) engine.noteOff(channel, metadata.data[1]);
            else if (metadata.data[1] == 120) engine.reset();
            else if (metadata.data[1] == 123) engine.allNotesOff(channel);
        }
        render(last, out.getNumSamples());
        midi.clear();
    }
    void getStateInformation(juce::MemoryBlock& out) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, out);
    }
    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType())) {
            auto incoming = juce::ValueTree::fromXml(*xml);
            if (!incoming.isValid()) return;
            if (!incoming.getChildWithProperty("id", "motion").isValid()) {
                // A v0.1 project must reload dry, even into a live wet instance.
                juce::ValueTree legacyMotion("PARAM");
                legacyMotion.setProperty("id", "motion", nullptr);
                legacyMotion.setProperty("value", 0.0f, nullptr);
                incoming.appendChild(legacyMotion, nullptr);
            }
            state.replaceState(incoming);
        }
    }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
        juce::AudioProcessorValueTreeState::ParameterLayout result;
        const auto add = [&](const char* id, const char* name, float lo, float hi, float step, float value, const char* units) {
            result.add(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>{lo, hi, step}, value, juce::AudioParameterFloatAttributes{}.withLabel(units)));
        };
        add("bite", "Bite", 0, 1, .01f, .48f, "");
        add("sub", "Sub", 0, 1, .01f, .68f, "");
        add("length", "Release", 45, 440, 1, 180, "ms");
        add("slide", "Glide", 0, 180, 1, 55, "ms");
        add("level", "Level", 0, 1, .01f, .72f, "");
        add("motion", "Motion", 0, 1, .01f, 0.f, "");
        return result;
    }
    kerbline::Engine engine;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> *bite, *sub, *length, *slide, *level, *motion;
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Plugin(); }
