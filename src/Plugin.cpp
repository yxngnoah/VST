#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Panel.h"

namespace {
class Plugin final : public juce::AudioProcessor {
public:
    Plugin() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)),
        state(*this, nullptr, "KerblineParameters", makeLayout()),
        bite(state.getRawParameterValue("bite")), sub(state.getRawParameterValue("sub")),
        length(state.getRawParameterValue("length")), slide(state.getRawParameterValue("slide")),
        level(state.getRawParameterValue("level")), motion(state.getRawParameterValue("motion")),
        body(state.getRawParameterValue("body")), pluck(state.getRawParameterValue("pluck")),
        decay(state.getRawParameterValue("decay")), sweep(state.getRawParameterValue("sweep")), edge(state.getRawParameterValue("edge")),
        width(state.getRawParameterValue("width")), grit(state.getRawParameterValue("grit")),
        rise(state.getRawParameterValue("rise")), model(state.getRawParameterValue("model")),
        rate(state.getRawParameterValue("rate")), talk(state.getRawParameterValue("talk")), drive(state.getRawParameterValue("drive")) {}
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
    juce::AudioProcessorEditor* createEditor() override { return new kerbline::Panel(*this, state, phaseForUi); }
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
        engine.setControls({bite->load(), sub->load(), length->load(), slide->load(), level->load(), motion->load(),
                            body->load(), pluck->load(), decay->load(), sweep->load(), edge->load(), width->load(), grit->load(), rise->load(),
                            static_cast<int>(model->load()), static_cast<int>(rate->load()), talk->load(), drive->load()});
        int last = 0;
        const auto render = [&](int first, int end) {
            auto* const* dest = out.getArrayOfWritePointers();
            for (int sample = first; sample < end; ++sample) {
                const auto value = engine.next();
                for (int channel = 0; channel < out.getNumChannels(); ++channel)
                    dest[channel][sample] = out.getNumChannels() == 1 ? .5f * (value + engine.right())
                                                                   : (channel == 0 ? value : engine.right());
            }
        };
        for (const auto metadata : midi) {
            if (metadata.numBytes != 3) continue;
            // Parse channel MIDI in place; do not allocate a temporary message.
            const auto type = metadata.data[0] & 0xf0;
            if (type != 0x80 && type != 0x90 && type != 0xb0 && type != 0xe0) continue;
            const auto channel = (metadata.data[0] & 15) + 1;
            const auto pos = juce::jlimit(last, out.getNumSamples(), metadata.samplePosition);
            render(last, pos);
            last = pos;
            if (type == 0x90 && metadata.data[2] != 0)
                engine.noteOn(channel, metadata.data[1], metadata.data[2] / 127.f);
            else if (type == 0x80 || type == 0x90) engine.noteOff(channel, metadata.data[1]);
            else if (type == 0xe0) engine.pitchWheel(channel, metadata.data[1] | (metadata.data[2] << 7));
            else if (metadata.data[1] == 64) engine.sustain(channel, metadata.data[2] >= 64);
            else if (metadata.data[1] == 120) engine.allSoundOff(channel);
            else if (metadata.data[1] == 123) engine.allNotesOff(channel);
        }
        render(last, out.getNumSamples());
        phaseForUi.store(engine.visualPhase(), std::memory_order_relaxed);
        midi.clear();
    }
    void getStateInformation(juce::MemoryBlock& out) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, out);
    }
    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(state.state.getType())) {
            auto incoming = juce::ValueTree::fromXml(*xml);
            if (!incoming.isValid()) return;
            const auto restoreDefault = [&](const char* id) {
                if (incoming.getChildWithProperty("id", id).isValid()) return;
                if (auto* param = state.getParameter(id)) {
                    juce::ValueTree fallback("PARAM");
                    fallback.setProperty("id", id, nullptr);
                    fallback.setProperty("value", param->convertFrom0to1(param->getDefaultValue()), nullptr);
                    incoming.appendChild(fallback, nullptr);
                }
            };
            for (const auto& spec : kerbline::knobs) restoreDefault(spec.id);
            restoreDefault("model"); restoreDefault("rate");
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
        add("body", "Body", 0, 1, .01f, 1.f, "");
        add("pluck", "Pluck", 0, 1, .01f, 0.f, "");
        add("decay", "Decay", 30, 550, 1, 150.f, "ms");
        add("sweep", "Sweep", 0, 1, .01f, 0.f, "");
        add("edge", "Edge", 0, 1, .01f, .45f, "");
        add("width", "Width", 0, 1, .01f, 0.f, "");
        add("grit", "Grit", 0, 1, .01f, 0.f, "");
        add("rise", "Attack", 1, 70, 1, 4.f, "ms");
        result.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{"model", 1}, "Bass Voice", juce::StringArray{"Classic", "Reese", "Vowel", "Ripper"}, 0));
        result.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{"rate", 1}, "Motion Rate", juce::StringArray{"1/4", "1/8", "1/16", "1/8 triplet"}, 1));
        add("talk", "Talk", 0, 1, .01f, 0.f, "");
        add("drive", "Drive", 0, 1, .01f, 0.f, "");
        return result;
    }
    kerbline::Engine engine;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> *bite, *sub, *length, *slide, *level, *motion, *body, *pluck, *decay, *sweep;
    std::atomic<float> *edge, *width, *grit, *rise, *model, *rate, *talk, *drive;
    std::atomic<float> phaseForUi{-1.f};
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Plugin(); }
