#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace kerbline {
struct Controls {
    float bite = .48f, sub = .68f, length = 180.f, slide = 55.f, level = .72f, motion = 0.f;
    float body = 1.f, pluck = 0.f, decay = 150.f, sweep = 0.f;
};

class Engine {
public:
    void prepare(double rate) noexcept {
        fs = std::max(8000., rate);
        smooth = coef(.012);
        attack = coef(.004);
        if (!configured) current = Controls{};
        reset();
    }
    void reset() noexcept {
        count = 0; envelope = 0; accent = 0; target = pitch = 45;
        phase = 0; pulsePhase = 0; velocity = 0; desiredVelocity = 0; pluckTarget = 0; pluckShape = 0;
    }
    void setTempo(double bpm) noexcept {
        tempo = std::isfinite(bpm) && bpm > 0. ? std::clamp(bpm, 1., 480.) : 120.;
    }
    void setControls(Controls c) noexcept {
        settings = c;
        if (!configured) { current = c; configured = true; }
    }
    void noteOn(int channel, int note, float vel) noexcept {
        if (vel <= 0) { noteOff(channel, note); return; }
        if (note < 0 || note > 127 || channel < 1 || channel > 16) return;
        const bool legato = count > 0;
        remove(channel, note);
        held[count++] = {channel, note, std::clamp(vel, 0.f, 1.f)};
        target = note;
        desiredVelocity = .25 + .75 * held[count - 1].velocity;
        if (!legato) {
            pitch = target; accent = 1; pluckTarget = 1;
            if (envelope < 1e-5) { phase = 0; pulsePhase = 0; }
        }
    }
    void noteOff(int channel, int note) noexcept {
        if (!remove(channel, note)) return;
        retarget();
    }
    void allNotesOff(int channel) noexcept {
        for (std::size_t i = count; i > 0; --i)
            if (held[i - 1].channel == channel) remove(channel, held[i - 1].note);
        retarget();
    }
    float visualPhase() const noexcept { return envelope > 1e-5 ? static_cast<float>(pulsePhase) : -1.f; }
    float next() noexcept {
        approach(current.bite, settings.bite);
        approach(current.sub, settings.sub);
        approach(current.length, settings.length);
        approach(current.slide, settings.slide);
        approach(current.level, settings.level);
        approach(current.motion, settings.motion);
        approach(current.body, settings.body);
        approach(current.pluck, settings.pluck);
        approach(current.decay, settings.decay);
        approach(current.sweep, settings.sweep);
        const bool gate = count != 0;
        const auto base = 1. - envelope;
        if (gate) envelope += attack * base;
        else envelope *= 1. - coef(.001 * current.length / 6.);
        if (envelope < 1e-6) { envelope = 0; if (!gate) return 0; }
        velocity += smooth * (desiredVelocity - velocity);
        pitch += (current.slide < .01f ? 1. : coef(.001 * current.slide)) * (target - pitch);
        const auto hz = std::min(.43 * fs, 440. * std::exp2((pitch - 69.) / 12.));
        const auto rad = phase * 6.283185307179586;
        phase += hz / fs;
        phase -= std::floor(phase);
        accent *= 1. - coef(.041);
        const auto pulse = .5 + .5 * std::cos(pulsePhase * 6.283185307179586);
        pulsePhase += tempo / (30. * fs);
        pulsePhase -= std::floor(pulsePhase);
        // Scale only Bite harmonics. Start bright; leave sub and lower body intact.
        const auto depth = static_cast<double>(current.motion);
        const auto bite = static_cast<double>(current.bite);
        // Fades the bright harmonics without modulating the fundamental.
        // The spectrum filter applies a two-pole low-pass magnitude response
        // directly to generated harmonics, so it introduces no filter-state tails.
        const auto sweep = static_cast<double>(current.sweep);
        const auto pluck = static_cast<double>(current.pluck);
        pluckShape += attack * (pluckTarget - pluckShape);
        pluckTarget *= 1. - coef(.001 * current.decay);
        const auto envelopeClosure = pluck * (1. - pluckShape);
        const auto shapeAmount = std::clamp(depth * sweep, 0., 1.);
        const auto pulseGain = 1. - depth * (1. - sweep) * (1. - pulse);
        const auto closure = 1. - (1. - envelopeClosure) * (1. - shapeAmount * (1. - pulse));
        const auto cutoff = closure > 0. ? 4800. * std::exp2(-6.2 * closure) : 4800.;
        const auto toneGain = [&](int harmonic) {
            if (closure <= 0.) return 1.;
            const auto ratio = harmonic * hz / cutoff;
            const auto ratio2 = ratio * ratio;
            const auto response = 1. / std::sqrt(1. + ratio2 * ratio2);
            // Wet amount is zero at legacy settings and smoothly enters at the bright end.
            return 1. - std::min(1., 3. * closure) * (1. - response);
        };
        const auto body = .35 * std::sin(rad)
                        + (.11 + .16 * accent) * partial(rad, hz, 2) * current.body * toneGain(2)
                        + bite * pulseGain * (.22 + .26 * accent) * partial(rad, hz, 3) * toneGain(3)
                        + bite * pulseGain * (.10 + .17 * accent) * partial(rad, hz, 5) * toneGain(5)
                        + bite * bite * pulseGain * (.09 + .11 * accent) * partial(rad, hz, 7) * toneGain(7);
        // Fundamental stays centered and is not sent through brightness shaping.
        const auto c = static_cast<double>(current.sub);
        const auto signal = (.48 - .22 * c) * body + .56 * c * std::sin(rad);
        return static_cast<float>(signal * envelope * velocity * current.level * (1. - .83 * envelopeClosure));
    }
private:
    struct Note { int channel, note; float velocity; };
    std::array<Note, 16u * 128u> held{};
    std::size_t count = 0;
    bool configured = false;
    double fs = 48000., smooth = .001, attack = .005;
    double envelope = 0, accent = 0, pitch = 45, target = 45, phase = 0;
    double velocity = 0, desiredVelocity = 0, pulsePhase = 0, tempo = 120.;
    double pluckTarget = 0, pluckShape = 0;
    Controls current{}, settings{};
    double coef(double seconds) const noexcept { return 1. - std::exp(-1. / (seconds * fs)); }
    void approach(float& value, float end) const noexcept {
        value += static_cast<float>(smooth) * (end - value);
    }
    bool remove(int channel, int note) noexcept {
        for (std::size_t i = 0; i < count; ++i) {
            if (held[i].channel != channel || held[i].note != note) continue;
            for (auto j = i + 1; j < count; ++j) held[j - 1] = held[j];
            --count;
            return true;
        }
        return false;
    }
    void retarget() noexcept {
        if (count == 0) return;
        target = held[count - 1].note;
        desiredVelocity = .25 + .75 * held[count - 1].velocity;
    }
    double partial(double rad, double hz, int order) const noexcept {
        const auto gain = std::clamp((.48 - order * hz / fs) / .06, 0., 1.);
        return gain * std::sin(order * rad);
    }
};
}
