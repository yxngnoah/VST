#include "Engine.h"
#include <cstdlib>
#include <iostream>
#include <limits>

static void check(bool ok, const char* label) {
    if (!ok) { std::cerr << label << '\n'; std::exit(1); }
}
static double sample(kerbline::Engine& e, int n) {
    double energy = 0;
    for (int i = 0; i < n; ++i) {
        const auto s = e.next();
        check(std::isfinite(s) && std::abs(s) <= 1, "non-finite or clipped sample");
        energy += s * s;
    }
    return energy / n;
}
static int rises(kerbline::Engine& e, int n) {
    float prev = e.next();
    int count = 0;
    for (int i = 1; i < n; ++i) {
        auto now = e.next();
        if (prev < 0 && now >= 0) ++count;
        prev = now;
    }
    return count;
}
static std::pair<double, double> spectrum(float bite) {
    kerbline::Engine e;
    constexpr double rate = 48000;
    e.prepare(rate);
    e.setControls({bite, .68f, 180, 0, .72f});
    e.noteOn(1, 45, 1);
    sample(e, 24000);
    double cosine[2]{}, sine[2]{};
    for (int i = 0; i < 48000; ++i) {
        const auto s = e.next();
        for (int j = 0; j < 2; ++j) {
            const auto a = i * 6.283185307179586 * 110 * (1 + 2*j) / rate;
            cosine[j] += s * std::cos(a);
            sine[j] += s * std::sin(a);
        }
    }
    return {std::hypot(sine[0], cosine[0]), std::hypot(sine[1], cosine[1])};
}
static void checkContinuity(int rate) {
    double largestJump = 0, cutoffJump = 0;
    for (float bite : {0.f, 1.f}) for (float glide : {0.f, 55.f, 180.f}) {
        for (int offset : {0, 29, 96, 333}) {
            kerbline::Engine e;
            e.prepare(rate);
            e.setControls({bite, 1, 45, glide, 1});
            e.noteOn(1, 43, 1);
            sample(e, rate / 16);
            e.noteOn(2, 52, 1);
            sample(e, rate / 8 + offset);
            auto previous = e.next();
            auto heldReference = e;
            e.noteOff(2, 52);
            auto now = e.next();
            // Same phase, envelope, and velocity at the boundary; only the
            // pitch trajectory from this point should differ.
            check(std::abs(now - heldReference.next()) < 1e-5f,
                  "retarget resets phase or amplitude at the MIDI boundary");
            for (int i = 0; i < 9 * rate / 10; ++i) {
                largestJump = std::max(largestJump, static_cast<double>(std::abs(now - previous)));
                previous = now;
                now = e.next();
            }
            e.noteOff(1, 43);
            int silentSamples = 0;
            double candidateCutoffJump = 0;
            for (int i = 0; i < rate / 4; ++i) {
                previous = now;
                now = e.next();
                const auto delta = static_cast<double>(std::abs(now - previous));
                largestJump = std::max(largestJump, delta);
                // Exact silence persisting across more than a waveform
                // zero crossing establishes an actual tail cutoff.
                if (now == 0.f) {
                    if (silentSamples == 0) candidateCutoffJump = delta;
                    if (++silentSamples == 32) {
                        cutoffJump = std::max(cutoffJump, candidateCutoffJump);
                        break;
                    }
                } else {
                    silentSamples = 0;
                }
            }
            check(silentSamples == 32, "short release did not reach stable silence");
        }
    }
    // Keep margin over the measured slope of the fixed test tone.
    check(largestJump < .04 * 44100. / rate, "large step during low-note retarget or release");
    check(cutoffJump < 1e-6, "release cutoff has a residual step");
    std::cout << rate << " Hz: largest low-note transition step " << largestJump
              << ", largest cutoff step " << cutoffJump << '\n';
}
static void checkMotion() {
    for (double bpm : {60., 120., 180.}) {
        kerbline::Engine dry, wet, dark, darkWet;
        for (auto* e : {&dry, &wet, &dark, &darkWet}) {
            e->prepare(48000);
            e->setTempo(bpm);
        }
        dry.setControls({1, .68f, 180, 55, .72f, 0});
        wet.setControls({1, .68f, 180, 55, .72f, 1});
        dark.setControls({0, .68f, 180, 55, .72f, 0});
        darkWet.setControls({0, .68f, 180, 55, .72f, 1});
        for (auto* e : {&dry, &wet, &dark, &darkWet}) {
            e->noteOn(1, 45, 1);
            sample(*e, 48000);
        }
        const double f[] = {110., 330. - bpm / 30., 330. - (bpm / 30. + 1.)};
        double sine[3]{}, cosine[3]{};
        for (int i = 0; i < 48000; ++i) {
            const auto diff = wet.next() - dry.next();
            check(dark.next() == darkWet.next(), "Motion changes the dark (no Bite) voice");
            for (int j = 0; j < 3; ++j) {
                const auto angle = 6.283185307179586 * f[j] * i / 48000.;
                sine[j] += diff * std::sin(angle);
                cosine[j] += diff * std::cos(angle);
            }
        }
        check(std::hypot(sine[0], cosine[0]) < .01, "Motion alters the fundamental");
        check(std::hypot(sine[1], cosine[1]) > 10, "Missing eighth-note sideband");
        check(std::hypot(sine[2], cosine[2]) < .01, "Motion is not locked to the tested tempo");
    }
}
static void checkPluckAndSweep() {
    constexpr int rate = 48000;
    kerbline::Engine pluck, flat;
    for (auto* e : {&pluck, &flat}) { e->prepare(rate); e->setTempo(120); }
    pluck.setControls({.86f, .58f, 80, 12, .75f, 0, .7f, .89f, 92, 0});
    flat.setControls({.86f, .58f, 80, 12, .75f, 0, .7f, 0, 92, 0});
    for (auto* e : {&pluck, &flat}) e->noteOn(1, 45, 1);
    sample(pluck, 900);
    const auto early = sample(pluck, 1800);
    sample(pluck, 25000); sample(flat, 27700);
    const auto late = sample(pluck, 2400);
    const auto sustained = sample(flat, 2400);
    check(early > late * 3. && late < sustained * .12, "Pluck does not articulate a held note");
    pluck.noteOff(1, 45);
    sample(pluck, 20000);
    pluck.noteOn(1, 45, 1);
    sample(pluck, 900);
    check(sample(pluck, 1800) > late * 3., "Pluck does not retrigger after silence");

    kerbline::Engine dry, sweep;
    for (auto* e : {&dry, &sweep}) { e->prepare(rate); e->setTempo(120); }
    dry.setControls({1, .68f, 180, 55, .72f, 0, 1, 0, 150, 1});
    sweep.setControls({1, .68f, 180, 55, .72f, 1, 1, 0, 150, 1});
    for (auto* e : {&dry, &sweep}) { e->noteOn(1, 45, 1); sample(*e, rate); }
    double cosines[2]{}, sines[2]{};
    const double hz[] = {110, 216}; // Sub fundamental and 220 Hz - 4 Hz sideband.
    for (int n = 0; n < rate; ++n) {
        const auto delta = sweep.next() - dry.next();
        for (int j = 0; j < 2; ++j) {
            const auto a = n * hz[j] * 6.283185307179586 / rate;
            cosines[j] += delta * std::cos(a);
            sines[j] += delta * std::sin(a);
        }
    }
    check(std::hypot(cosines[0], sines[0]) < .01, "Filter sweep alters sub fundamental");
    check(std::hypot(cosines[1], sines[1]) > 5, "Sweep does not include the octave harmonic");
}
int main() {
    checkPluckAndSweep();
    checkMotion();
    const auto dark = spectrum(0);
    const auto bright = spectrum(1);
    check(std::abs(dark.first - bright.first) < .001 * dark.first, "Bite changes sub fundamental");
    check(bright.second > dark.second + 100, "Bite does not add its third harmonic");
    for (auto rate : {44100, 48000, 96000}) {
        checkContinuity(rate);
        kerbline::Engine e;
        e.prepare(rate);
        e.setControls({0, 1, 180, 0, .8f});
        check(sample(e, 64) == 0, "not silent at startup");
        e.noteOn(1, 45, 1);
        sample(e, rate / 8);
        check(std::abs(rises(e, rate / 2) - 55) <= 1, "wrong A2 fundamental");
        e.noteOn(2, 57, 1);
        check(std::abs(rises(e, rate / 2) - 110) <= 1, "wrong A3 fundamental");
        e.noteOff(1, 57); // wrong channel should not release it
        check(std::abs(rises(e, rate / 2) - 110) <= 1, "wrong channel retriggers priority");
        e.noteOff(2, 57);
        check(std::abs(rises(e, rate / 2) - 55) <= 1, "no legato fallback to first note");
        e.allNotesOff(1);
        check(sample(e, 128) > 0, "release abruptly chopped");
        sample(e, rate);
        check(sample(e, 128) == 0, "all-notes-off stuck");
        e.noteOn(1, 45, .2f);
        sample(e, rate / 8);
        const auto soft = sample(e, rate / 8);
        e.reset();
        e.noteOn(1, 45, 1.f);
        sample(e, rate / 8);
        check(sample(e, rate / 8) > 2 * soft, "no velocity contour");
        e.setControls({1, 1, 440, 180, 1});
        for (int i = 21; i < 128; ++i) {
            e.noteOn(1, i, 1);
            sample(e, 1024);
            e.noteOff(1, i);
        }
        e.reset();
        check(sample(e, 128) == 0, "reset stuck");
    }
    std::cout << "Engine OK: pitch, MIDI channels, fallback, release, velocity, finite output at 44.1/48/96 kHz\n";
}
