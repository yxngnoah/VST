#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "ColorVoice.h"

namespace kerbline {
struct Controls {
    float bite = .48f, sub = .68f, length = 180.f, slide = 55.f, level = .72f, motion = 0.f;
    float body = 1.f, pluck = 0.f, decay = 150.f, sweep = 0.f;
    float edge = .45f, width = 0.f, grit = 0.f, rise = 4.f;
    int model = 0, rate = 1;
    float talk = 0.f, drive = 0.f;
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
        talkAge = 0.; talkShape = -1.;
        color.reset(); pedal.fill(false); bend.fill(0.); bent = 0.; lastRight = 0.f;
    }
    void setTempo(double bpm) noexcept {
        tempo = std::isfinite(bpm) && bpm > 0. ? std::clamp(bpm, 1., 480.) : 120.;
    }
    void setControls(Controls c) noexcept {
        settings = c;
        if (!configured) {
            current = c;
            for (std::size_t i = 0; i < weights.size(); ++i)
                weights[i] = (c.model == static_cast<int>(i + 1)) ? 1. : 0.;
            configured = true;
        }
    }
    void noteOn(int channel, int note, float vel) noexcept {
        if (vel <= 0) { noteOff(channel, note); return; }
        if (note < 0 || note > 127 || channel < 1 || channel > 16) return;
        const bool legato = count > 0;
        remove(channel, note);
        held[count++] = {channel, note, std::clamp(vel, 0.f, 1.f), true};
        target = note;
        desiredVelocity = .25 + .75 * held[count - 1].velocity;
        if (!legato) {
            pitch = target; accent = 1; pluckTarget = 1;
            // A fresh note starts at this channel's current wheel value.
            // While legato, keep smoothing bend across retargets.
            bent = bend[static_cast<std::size_t>(channel - 1)];
            talkAge = 0.;
            if (envelope < 1e-5) { phase = 0; pulsePhase = 0; talkShape = -1.; color.reset(); }
        }
    }
    void noteOff(int channel, int note) noexcept {
        if (channel < 1 || channel > 16) return;
        if (pedal[static_cast<std::size_t>(channel - 1)]) {
            for (std::size_t i = 0; i < count; ++i)
                if (held[i].channel == channel && held[i].note == note) { held[i].pressed = false; break; }
            return;
        }
        if (remove(channel, note)) retarget();
    }
    void sustain(int channel, bool down) noexcept {
        if (channel < 1 || channel > 16) return;
        pedal[static_cast<std::size_t>(channel - 1)] = down;
        if (!down) discard(channel, true);
    }
    void pitchWheel(int channel, int value) noexcept {
        if (channel < 1 || channel > 16) return;
        bend[static_cast<std::size_t>(channel - 1)] =
            2. * static_cast<double>(std::clamp(value, 0, 16383) - 8192) / 8192.;
    }
    void allNotesOff(int channel) noexcept {
        if (channel < 1 || channel > 16) return;
        if (!pedal[static_cast<std::size_t>(channel - 1)]) {
            discard(channel, false);
            return;
        }
        // CC123 acts like releasing the keys, not lifting the damper.
        // Keep sounding notes held until this channel receives pedal-up.
        for (std::size_t i = 0; i < count; ++i)
            if (held[i].channel == channel) held[i].pressed = false;
    }
    void allSoundOff(int channel) noexcept {
        if (channel < 1 || channel > 16) return;
        pedal[static_cast<std::size_t>(channel - 1)] = false;
        discard(channel, false);
        if (count == 0) { envelope = 0; lastRight = 0; velocity = 0; }
    }
    float right() const noexcept { return lastRight; }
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
        approach(current.edge, settings.edge);
        approach(current.width, settings.width);
        approach(current.grit, settings.grit);
        const auto previousRise = current.rise;
        approach(current.rise, settings.rise);
        // Single-precision smoothing can stall just short of the target.
        // Finish only when the next step can no longer change the float.
        if (current.rise == previousRise) current.rise = settings.rise;
        const auto previousTalk = current.talk;
        approach(current.talk, settings.talk);
        if (current.talk == previousTalk) current.talk = settings.talk;
        const auto previousDrive = current.drive;
        approach(current.drive, settings.drive);
        if (current.drive == previousDrive) current.drive = settings.drive;
        double modelMix = 0;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            const auto goal = (settings.model == static_cast<int>(i + 1)) ? 1. : 0.;
            weights[i] += smooth * (goal - weights[i]);
            if (weights[i] < 1e-9) weights[i] = 0.;
            modelMix += weights[i];
        }
        const bool gate = count != 0;
        // A fresh note starts tight and opens over 280 ms. Legato continues
        // the gesture; release sustains the last target instead of advancing it.
        if (gate) talkAge = std::min(1., talkAge + 1. / (.28 * fs));
        const auto progress = std::clamp((talkAge - .09) / .91, 0., 1.);
        const auto talkTarget = 2. * progress * progress * (3. - 2. * progress) - 1.;
        talkShape += attack * (talkTarget - talkShape);
        const auto base = 1. - envelope;
        if (gate) envelope += (current.rise == 4.f ? attack : coef(.001 * current.rise)) * base;
        else envelope *= 1. - coef(.001 * current.length / 6.);
        if (envelope < 1e-6) { envelope = 0; if (!gate) { lastRight = 0.f; return 0.f; } }
        velocity += smooth * (desiredVelocity - velocity);
        pitch += (current.slide < .01f ? 1. : coef(.001 * current.slide)) * (target - pitch);
        if (gate) bent += smooth * (bend[static_cast<std::size_t>(held[count - 1].channel - 1)] - bent);
        const auto hz = std::min(.43 * fs, 440. * std::exp2((pitch + bent - 69.) / 12.));
        const auto carrierPhase = phase;
        const auto rad = phase * 6.283185307179586;
        phase += hz / fs;
        phase -= std::floor(phase);
        accent *= 1. - coef(.041);
        const auto pulse = .5 + .5 * std::cos(pulsePhase * 6.283185307179586);
        static constexpr double pulseDivisor[]{60., 30., 15., 20.};
        pulsePhase += tempo / (pulseDivisor[std::clamp(settings.rate, 0, 3)] * fs);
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
        // Parallel, band-limited saturation; no fundamental or DC in this path.
        const auto drive = static_cast<double>(current.drive);
        const auto driven = drive == 0. ? 0.
            : driveLayer(rad, hz, current.drive, current.edge) * pulseGain * (.46 + .54 * bite);
        const auto fundamental = std::sin(rad);
        const auto foundation = (.48 - .22 * c) * .35 * fundamental + .56 * c * fundamental;
        // Make space for added harmonics without compressing the sub.
        const auto upperHeadroom = 1. - .47 * drive * drive;
        if (modelMix == 0.) {
            lastRight = static_cast<float>((drive == 0. ? signal : foundation + (signal - foundation) * upperHeadroom + driven) * envelope * velocity * current.level * (1. - .83 * envelopeClosure));
            return lastRight;
        }
        // The alternate engines generate only upper partials. The same centered
        // fundamental stays outside the width, drive voicing, and Motion paths.

        const auto morph = std::clamp(static_cast<double>(current.edge) + depth * .57 * (pulse - .5)
                                       + .26 * pluck * pluckShape, 0., 1.);
        const auto grit = static_cast<double>(current.grit);
        const auto openness = std::max(330., cutoff);
        UpperFrame upper{};
        const auto add = [&](std::size_t index, UpperFrame frame) {
            upper.mid += weights[index] * frame.mid;
            upper.side += weights[index] * frame.side;
        };
        if (weights[0] > 0) add(0, color.reese(hz, fs, morph, current.edge, grit, openness));
        // Talk moves only the formant banks, never the carrier or the sub.
        const auto talkMorph = current.talk == 0.f ? morph
            : std::clamp(morph + .59 * current.talk * talkShape, 0., 1.);
        if (weights[1] > 0) add(1, color.resonant(false, carrierPhase, hz, fs, talkMorph, grit, openness));
        if (weights[2] > 0) add(2, color.resonant(true, carrierPhase, hz, fs, talkMorph, grit, openness));
        color.advance(hz / fs, static_cast<double>(current.edge));
        const auto tone = (.55 + .45 * bite) * (.98 - .48 * c);
        const auto dryMid = signal * (1. - modelMix) + foundation * modelMix + tone * upper.mid;
        const auto mid = drive == 0. ? dryMid : foundation + (dryMid - foundation) * upperHeadroom + driven;
        const auto side = tone * current.width * upper.side * upperHeadroom;
        const auto level = envelope * velocity * current.level * (1. - .83 * envelopeClosure);
        lastRight = static_cast<float>((mid - side) * level);
        return static_cast<float>((mid + side) * level);
    }
private:
    struct Note { int channel, note; float velocity; bool pressed; };
    std::array<bool, 16> pedal{};
    std::array<double, 16> bend{};
    std::array<double, 3> weights{};
    double bent = 0;
    float lastRight = 0.f;
    ColorVoice color;
    void discard(int channel, bool releasedOnly) noexcept {
        std::size_t kept = 0;
        for (std::size_t i = 0; i < count; ++i)
            if (held[i].channel != channel || (releasedOnly && held[i].pressed)) held[kept++] = held[i];
        count = kept;
        retarget();
    }
    std::array<Note, 16u * 128u> held{};
    std::size_t count = 0;
    bool configured = false;
    double fs = 48000., smooth = .001, attack = .005;
    double envelope = 0, accent = 0, pitch = 45, target = 45, phase = 0;
    double velocity = 0, desiredVelocity = 0, pulsePhase = 0, tempo = 120.;
    double pluckTarget = 0, pluckShape = 0;
    double talkAge = 0., talkShape = -1.;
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
    double driveLayer(double rad, double hz, double amount, double edge) const noexcept {
        // atan(k*sin(x)) has odd Fourier coefficients 2*q^n/n.
        // Synthesize its distortion products directly, omitting the carrier
        // and tapering each harmonic before Nyquist rather than hard-clipping.
        const auto k = 1.5 + 18. * amount;
        const auto q = k / (1. + std::sqrt(1. + k * k));
        const auto q2 = q * q;
        double power = q * q2, value = 0.;
        for (int n = 3; n <= 25 && n * hz < .48 * fs; n += 2) {
            const auto harmonic = 2. * power / n;
            value += harmonic * (.85 * partial(rad, hz, n)
                       + (.10 + .70 * edge) * partial(rad, hz, 2 * n));
            power *= q2;
        }
        return .38 * amount * value;
    }
    double partial(double rad, double hz, int order) const noexcept {
        const auto gain = std::clamp((.48 - order * hz / fs) / .06, 0., 1.);
        return gain * std::sin(order * rad);
    }
};
}
