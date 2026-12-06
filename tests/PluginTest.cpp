#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "../src/Panel.h"

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static void check(bool ok, const char* label) {
    if (!ok) { std::cerr << label << '\n'; std::exit(1); }
}
int main(int argc, char** argv) {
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
    check(p->getParameters().size() == 18, "missing Motion parameter");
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
    oldState.removeChild(oldState.getChildWithProperty("id", "talk"), nullptr);
    oldState.removeChild(oldState.getChildWithProperty("id", "drive"), nullptr);
    reloaded->getParameters()[17]->setValueNotifyingHost(.95f);
    reloaded->getParameters()[16]->setValueNotifyingHost(.94f);
    juce::MemoryBlock legacy;
    juce::AudioProcessor::copyXmlToBinary(*oldState.createXml(), legacy);
    reloaded->setStateInformation(legacy.getData(), static_cast<int>(legacy.getSize()));
    check(reloaded->getParameters()[5]->getValue() == 0, "legacy state does not clear Motion");
    check(reloaded->getParameters()[16]->getValue() == 0, "legacy state does not clear Talk");
    check(reloaded->getParameters()[17]->getValue() == 0.f, "legacy state does not clear Drive");
    // A v0.2 project has no Body/Pluck/Decay/Sweep fields. Simulate loading
    // one into a previously edited v0.3 instance.
    for (int i = 6; i < 10; ++i) reloaded->getParameters()[i]->setValueNotifyingHost(.75f);
    for (const char* id : {"body", "pluck", "decay", "sweep"}) {
        const auto node = oldState.getChildWithProperty("id", id);
        check(node.isValid(), "missing preview parameter in state");
        oldState.removeChild(node, nullptr);
    }
    juce::AudioProcessor::copyXmlToBinary(*oldState.createXml(), legacy);
    reloaded->setStateInformation(legacy.getData(), static_cast<int>(legacy.getSize()));
    for (int i = 6; i < 10; ++i) {
        auto* value = reloaded->getParameters()[i];
        check(std::abs(value->getValue() - value->getDefaultValue()) < .004f, "legacy sound control not neutral");
    }
    std::unique_ptr<juce::AudioProcessorEditor> ui(p->createEditorIfNeeded());
    check(ui != nullptr && ui->isResizable(), "missing resizable custom editor");
    check(!ui->getWantsKeyboardFocus(), "editor requests keyboard focus");
    juce::ComboBox *factory = nullptr, *category = nullptr;
    juce::TextButton* next = nullptr;
    juce::Slider* edge = nullptr;
    kerbline::ToneMap* map = nullptr;
    for (auto* child : ui->getChildren()) {
        if (auto* c = dynamic_cast<juce::ComboBox*>(child)) {
            if (c->getTitle() == "Factory presets") factory = c;
            if (c->getTitle() == "Preset category") category = c;
        }
        if (auto* b = dynamic_cast<juce::TextButton*>(child); b && b->getTitle() == "Next factory preset") next = b;
        if (auto* d = dynamic_cast<juce::Slider*>(child); d && d->getName() == "Edge") edge = d;
        if (auto* m = dynamic_cast<kerbline::ToneMap*>(child)) map = m;
    }
    check(factory && category && next && edge && map && factory->getNumItems() == 20, "new browser/map missing");
    factory->setSelectedId(1, juce::sendNotificationSync);
    const auto unfilteredVoice = p->getParameters()[14]->getValue();
    category->setSelectedId(4, juce::sendNotificationSync);
    check(factory->getNumItems() > 1 && factory->getNumItems() < 20, "preset filter did not narrow the list");
    check(p->getParameters()[14]->getValue() == unfilteredVoice, "filter changed the current patch");
    next->onClick();
    check(std::abs(p->getParameters()[14]->getValue() - 2.f / 3.f) < .001f, "filtered next chose the wrong voice");
    const juce::Point<float> middle{map->getWidth() * .5f, map->getHeight() * .5f};
    const auto mouse = [&](juce::Point<float> point) {
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), point,
            juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 0.f, 0.f, 0.f, 0.f,
            0.f, map, map, juce::Time{}, middle, juce::Time{}, 1, true);
    };
    map->mouseDown(mouse(middle));
    map->mouseDrag(mouse({10000.f, -10000.f}));
    map->mouseUp(mouse(middle));
    check(p->getParameters()[10]->getValue() == 1.f && p->getParameters()[16]->getValue() == 1.f
          && edge->getValue() == 1.f, "Tone Map drag did not move Edge and Talk");
    edge->setValue(.25f, juce::sendNotificationSync);
    check(std::abs(map->getPositionInAxes().x - .25f) < .001f, "Edge knob did not update the map");
    p->getParameters()[16]->setValueNotifyingHost(.30f);
    check(std::abs(map->getPositionInAxes().y - .30f) < .001f, "Talk parameter did not update the map");
    category->setSelectedId(1, juce::sendNotificationSync);
    check(factory->getNumItems() == 20, "All styles did not restore the factory list");
    p->getParameters()[17]->setValueNotifyingHost(.81f);
    p->getStateInformation(saved);
    reloaded->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(std::abs(reloaded->getParameters()[17]->getValue() - .81f) < .001f, "Drive did not save and restore");
    factory->setSelectedId(7, juce::sendNotificationSync); // Steel Ripper
    check(p->getParameters()[14]->getValue() == 1.f, "factory Ripper voice not selected");
    check(p->getParameters()[11]->getValue() > .4f, "factory Ripper width not loaded");
    p->getStateInformation(saved);
    reloaded->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(reloaded->getParameters()[14]->getValue() == 1.f && reloaded->getParameters()[11]->getValue() > .4f,
          "expanded sound controls did not restore");
    factory->setSelectedId(11, juce::sendNotificationSync);
    check(p->getParameters()[16]->getValue() > .9f, "Gutter Bark did not load Talk");
    p->getStateInformation(saved);
    reloaded->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(reloaded->getParameters()[16]->getValue() > .9f, "Talk did not recall");
    factory->setSelectedId(7, juce::sendNotificationSync);
    check(p->getParameters()[16]->getValue() == 0, "old presets must clear Talk");
    juce::AudioBuffer<float> stereo(2, 1024);
    p->prepareToPlay(48000, 1024);
    midi.addEvent(juce::MidiMessage::noteOn(1, 42, .9f), 0);
    p->processBlock(stereo, midi);
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
    midi.addEvent(juce::MidiMessage::noteOff(1, 42), 5);
    p->processBlock(stereo, midi);
    for (int i = 0; i < 15; ++i) p->processBlock(stereo, midi);
    check(stereo.getMagnitude(0, 1024) > .01f, "wrapper sustain did not hold the note");
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 0);
    p->processBlock(stereo, midi);
    for (int i = 0; i < 44; ++i) p->processBlock(stereo, midi);
    check(stereo.getMagnitude(0, 1024) == 0.f, "wrapper pedal-up stuck a note");
    factory->setSelectedId(11, juce::sendNotificationSync);
    const auto firstPaint = ui->createComponentSnapshot(ui->getLocalBounds());
    check(firstPaint.isValid() && firstPaint.getWidth() == ui->getWidth(), "editor snapshot failed");
    const auto verifyLayout = [&] {
        juce::Array<juce::Rectangle<int>> used;
        for (auto* child : ui->getChildren()) {
            if (dynamic_cast<juce::Slider*>(child) == nullptr
                && dynamic_cast<juce::Label*>(child) == nullptr
                && dynamic_cast<juce::TextButton*>(child) == nullptr
                && dynamic_cast<juce::ComboBox*>(child) == nullptr && child != map) continue;
            const auto bounds = child->getBounds();
            check(!bounds.isEmpty() && ui->getLocalBounds().contains(bounds),
                  "editor control is clipped");
            for (const auto& other : used)
                check(!other.intersects(bounds), "editor controls overlap");
            used.add(bounds);
            check(!child->getWantsKeyboardFocus(), "editor control requests keyboard focus");
        }
        check(used.size() == 42, "editor control missing");
    };
    const auto savePng = [&](const char* arg, const juce::Image& picture) {
        auto target = juce::File(juce::String::fromUTF8(arg));
        juce::FileOutputStream png(target);
        check(png.openedOk() && png.setPosition(0), "could not open preview PNG");
        check(png.truncate().wasOk() && juce::PNGImageFormat().writeImageToStream(picture, png), "could not write preview PNG");
    };
    verifyLayout();
    if (argc >= 2) savePng(argv[1], firstPaint);
    ui->setSize(775, 494);
    factory->setSelectedId(7, juce::sendNotificationSync); // Steel Ripper
    verifyLayout();
    factory->setSelectedId(11, juce::sendNotificationSync); // Gutter Bark
    const auto minPaint = ui->createComponentSnapshot(ui->getLocalBounds());
    check(minPaint.isValid() && minPaint.getWidth() == 775, "small editor did not paint");
    if (argc >= 3) savePng(argv[2], minPaint);
    ui->setSize(1250, 800);
    verifyLayout();
    std::cout << "Plugin OK: sample-offset MIDI, clean stop, dual mono, state restore\n";
}
