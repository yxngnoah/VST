#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <cstdlib>
#include <iostream>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static void check(bool ok, const char* label) {
    if (!ok) { std::cerr << label << '\n'; std::exit(1); }
}
int main() {
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    juce::AudioBuffer<float> audio(2, 256);
    juce::MidiBuffer midi;
    p->prepareToPlay(48000, 256);
    midi.addEvent(juce::MidiMessage::noteOn(1, 45, .9f), 64);
    p->processBlock(audio, midi);
    check(audio.getMagnitude(0, 64) == 0, "MIDI note started too early");
    check(audio.getMagnitude(64, 192) > .01f, "no plugin audio after MIDI note");
    for (int i = 0; i < 256; ++i)
        check(audio.getSample(0, i) == audio.getSample(1, i), "unexpected stereo phase mismatch");
    midi.addEvent(juce::MidiMessage::allSoundOff(1), 64);
    p->processBlock(audio, midi);
    check(audio.getMagnitude(64, 192) == 0, "MIDI all sound off did not stop");
    auto* param = p->getParameters()[0];
    param->setValueNotifyingHost(.87f);
    check(p->getParameters().size() == 6, "missing Motion parameter");
    check(p->getParameters()[5]->getValue() == 0, "Motion default must be zero");
    p->getParameters()[5]->setValueNotifyingHost(.79f);
    juce::MemoryBlock saved;
    p->getStateInformation(saved);
    std::unique_ptr<juce::AudioProcessor> reloaded(createPluginFilter());
    reloaded->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(std::abs(reloaded->getParameters()[0]->getValue() - .87f) < .011f, "Bite state not restored");
    check(std::abs(reloaded->getParameters()[5]->getValue() - .79f) < .011f, "Motion state not restored");
    auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
    check(xml != nullptr, "invalid saved XML");
    auto oldState = juce::ValueTree::fromXml(*xml);
    const auto motionNode = oldState.getChildWithProperty("id", "motion");
    check(motionNode.isValid(), "missing saved Motion node");
    oldState.removeChild(motionNode, nullptr);
    juce::MemoryBlock legacy;
    juce::AudioProcessor::copyXmlToBinary(*oldState.createXml(), legacy);
    reloaded->setStateInformation(legacy.getData(), static_cast<int>(legacy.getSize()));
    check(reloaded->getParameters()[5]->getValue() == 0, "legacy state does not clear Motion");
    std::cout << "Plugin OK: sample-offset MIDI, clean stop, dual mono, state restore\n";
}
