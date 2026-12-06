#include "Engine.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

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
static void checkNewVoices() {
    std::array<std::vector<float>, 4> rendered;
    for (int mode = 0; mode < 4; ++mode) {
        kerbline::Engine e;
        kerbline::Controls c;
        c.model = mode; c.bite = .95f; c.edge = .66f; c.width = .8f; c.grit = .68f;
        e.prepare(48000); e.setControls(c); e.setTempo(174);
        e.noteOn(1, 45, 1);
        sample(e, 12000);
        double signal = 0, side = 0, subSideRe = 0, subSideIm = 0;
        for (int i = 0; i < 48000; ++i) {
            const auto l = e.next(), r = e.right();
            check(std::isfinite(l) && std::isfinite(r), "new voice produced non-finite output");
            const auto mid = .5f * (l+r), diff = .5f * (l-r);
            rendered[mode].push_back(mid);
            signal += mid * mid; side += diff * diff;
            const auto a = 6.283185307179586 * 110. * i / 48000.;
            subSideRe += diff * std::cos(a); subSideIm += diff * std::sin(a);
        }
        check(signal > 50., "voice output is too weak");
        if (mode) {
            check(side > .05, "alternate voice width does not produce stereo upper content");
            check(std::hypot(subSideRe, subSideIm) < 3., "stereo width leaks into the root note");
        } else check(side == 0., "Classic must remain mono");
        // Remove the intentional common sub before comparing the upper engines.
        double rootRe = 0., rootIm = 0.;
        for (std::size_t i = 0; i < rendered[mode].size(); ++i) {
            const auto a = 6.283185307179586 * 110. * i / 48000.;
            rootRe += rendered[mode][i] * std::cos(a);
            rootIm += rendered[mode][i] * std::sin(a);
        }
        for (std::size_t i = 0; i < rendered[mode].size(); ++i) {
            const auto a = 6.283185307179586 * 110. * i / 48000.;
            rendered[mode][i] -= static_cast<float>((rootRe * std::cos(a) + rootIm * std::sin(a)) / 24000.);
        }
        for (int j = 0; j < mode; ++j) {
            double aa = 0, bb = 0, dot = 0;
            for (std::size_t i = 0; i < rendered[mode].size(); ++i) {
                const auto a = rendered[mode][i], b = rendered[j][i];
                aa += a*a; bb += b*b; dot += a*b;
            }
            check(aa > .3 && bb > .3 && std::abs(dot) / std::sqrt(aa*bb) < .97, "two voice engines render essentially the same sound");
        }
        c.width = 0;
        e.setControls(c);
        sample(e, 48000);
        const auto monoLeft = e.next();
        check(std::abs(monoLeft - e.right()) < 1e-6, "zero width did not collapse stereo");
    }

    for (int rate : {44100, 48000, 96000}) {
        for (int model = 1; model < 4; ++model) {
            kerbline::Engine e;
            e.prepare(rate);
            kerbline::Controls c{1, .4f, 100, 0, 1, 1, 1, .5f, 90, 1, 1, 1, 1, 1, model, 2};
            e.setControls(c);
            e.noteOn(1, 24, 1);
            for (int note : {24, 29, 36, 45, 57, 72, 96, 108, 120, 127}) {
                e.noteOn(1, note, 1);
                for (int i = 0; i < rate / 30; ++i) {
                    const auto left = e.next(), right = e.right();
                    check(std::isfinite(left) && std::isfinite(right)
                        && std::abs(left) <= 1.f && std::abs(right) <= 1.f, "alternate voice clipped under stress");
                }
                e.noteOff(1, note);
            }
            e.allSoundOff(1);
            check(e.next() == 0 && e.right() == 0, "stereo silence after panic");
        }
    }
}
static void checkMidiExpression() {
    kerbline::Engine e;
    e.prepare(48000);
    e.setControls({0, 1, 75, 0, .75f, 0, 0});
    e.noteOn(1, 45, 1);
    sample(e, 6000);
    check(std::abs(rises(e, 24000) - 55) <= 1, "MIDI center bend wrong pitch");
    e.pitchWheel(1, 16383);
    sample(e, 9000);
    check(std::abs(rises(e, 24000) - 62) <= 1, "pitch wheel does not reach plus two semitones");
    e.sustain(1, true);
    e.noteOff(1, 45);
    check(sample(e, 24000) > .005, "pedal did not hold the note");
    e.sustain(1, false);
    sample(e, 30000);
    check(sample(e, 500) == 0 && e.right() == 0, "note stuck after pedal was lifted");
    e.noteOn(1, 45, 1);
    e.sustain(1, true);
    e.noteOn(2, 48, 1);
    e.noteOff(1, 45);
    e.allSoundOff(2);
    check(sample(e, 15000) > .003, "channel two panic killed held channel one note");
    e.sustain(1, false);
    sample(e, 30000);
    check(sample(e, 500) == 0, "channel one remained stuck");
}
static void checkIdleBend(int rate, int nextChannel, int previousBend, int newBend) {
    kerbline::Engine moved, reference;
    const kerbline::Controls controls{0, 1, 75, 0, .75f, 0, 0};
    for (auto* e : {&moved, &reference}) {
        e->prepare(rate);
        e->setControls(controls);
    }
    for (auto* e : {&moved, &reference}) {
        e->pitchWheel(1, e == &moved ? previousBend : newBend);
        e->noteOn(1, 80, 1);
        sample(*e, rate / 4);
        e->noteOff(1, 80);
        sample(*e, rate);
        e->pitchWheel(nextChannel, newBend);
        e->noteOn(nextChannel, 84, 1);
    }
    float worst = 0;
    for (int i = 0; i < rate / 200; ++i)
        worst = std::max(worst, std::abs(moved.next() - reference.next()));
    if (worst >= 1e-7f) std::cerr << "Start bend peak difference at " << rate << ": " << worst << '\n';
    check(worst < 1e-7f, "a fresh note inherits stale pitch bend");
}

static void checkAttackReturnsToDefault(int rate) {
    kerbline::Engine moved, reference;
    kerbline::Controls patch{.86f, .58f, 80, 12, .75f, .13f, .70f, .89f, 92, .70f};
    for (auto* e : {&moved, &reference}) {
        e->prepare(rate);
        e->setControls(patch);
    }
    patch.rise = 9.f;
    moved.setControls(patch);
    sample(moved, rate);
    patch.rise = 4.f;
    moved.setControls(patch);
    sample(moved, rate);
    moved.noteOn(1, 45, 1);
    reference.noteOn(1, 45, 1);
    int mismatches = 0;
    for (int i = 0; i < rate / 20; ++i)
        if (moved.next() != reference.next()) ++mismatches;
    if (mismatches) std::cerr << "Default Attack differs on " << mismatches << " samples at " << rate << '\n';
    check(mismatches == 0, "settled default Attack differs from an untouched default");
}

static void checkAllNotesOffWithPedal() {
    kerbline::Engine e;
    e.prepare(48000);
    e.setControls({0, 1, 75, 0, .75f, 0, 0});
    e.noteOn(2, 57, 1);
    e.noteOn(1, 45, 1);
    e.sustain(1, true);
    sample(e, 8000);
    e.allNotesOff(1);
    sample(e, 8000);
    check(std::abs(rises(e, 24000) - 55) <= 1, "All Notes Off ignored the held pedal");
    e.sustain(1, false);
    sample(e, 8000);
    check(std::abs(rises(e, 24000) - 110) <= 1, "pedal up did not return to channel two");
    e.allNotesOff(2);
    sample(e, 48000);
    check(sample(e, 200) == 0, "notes stuck after pedal and keys were released");
}


static void checkTalk(int rate, int voice) {
    kerbline::Engine dry, talk;
    kerbline::Controls c{.94f, .60f, 115, 0, .73f, 0, 1, 0, 150, 0, .5f, .55f, .6f, 4.f, voice, 1};
    for (auto* e : {&dry, &talk}) {
        e->prepare(rate);
        c.talk = e == &talk ? 1.f : 0.f;
        e->setControls(c);
        e->noteOn(1, 45, 1);
    }
    double early = 0;
    for (int i = 0; i < rate / 20; ++i) {
        const double change = talk.next() - dry.next();
        early += change * change;
    }
    sample(talk, rate / 2);
    sample(dry, rate / 2);
    double dSin = 0, dCos = 0, rSin = 0, rCos = 0, rms = 0;
    for (int i = 0; i < rate / 5; ++i) {
        const auto t = 6.283185307179586 * 110. * i / rate;
        const auto a = talk.next(), b = dry.next();
        check(std::isfinite(a) && std::abs(a) <= 1 && std::abs(talk.right()) <= 1,
              "Talk sample out of range");
        const double change = .5 * ((static_cast<double>(a) - b) + (static_cast<double>(talk.right()) - dry.right()));
        dSin += change * std::sin(t); dCos += change * std::cos(t);
        rSin += b * std::sin(t); rCos += b * std::cos(t);
        rms += change * change;
    }
    if (voice < 2) {
        check(early == 0 && rms == 0, "Talk changes Classic or Reese");
        return;
    }
    check(std::sqrt(early / (rate / 20)) > .008, "Talk does not shape the attack");
    check(std::sqrt(rms / (rate / 5)) > .008, "Talk did not change the held tone");
    check(std::hypot(dSin, dCos) < .002 * std::hypot(rSin, rCos), "Talk changes the held fundamental");
    talk.noteOff(1, 45);
    sample(talk, rate);
    check(sample(talk, 100) == 0, "Talk prevented note release");
}

static void checkDrive(int rate, int voice) {
    kerbline::Engine clean, drive;
    kerbline::Controls c{.94f, .60f, 115, 0, .73f, 0, 1, 0, 150, 0, .5f, .55f, .6f, 4.f, voice, 1};
    for (auto* e : {&clean, &drive}) {
        e->prepare(rate);
        c.drive = e == &drive ? 1.f : 0.f;
        e->setControls(c);
        e->noteOn(1, 45, 1);
        sample(*e, rate / 2);
    }
    double subSin = 0., subCos = 0., gritSin = 0., gritCos = 0., total = 0.;
    const auto frames = rate / 5;
    for (int i = 0; i < frames; ++i) {
        const auto t = 6.283185307179586 * 110. * i / rate;
        const double a = drive.next(), b = clean.next();
        check(std::isfinite(a) && std::abs(a) <= 1 && std::abs(drive.right()) <= 1,
              "Drive sample out of range");
        const auto d = .5 * ((a - b) + (static_cast<double>(drive.right()) - clean.right()));
        subSin += d * std::sin(t); subCos += d * std::cos(t);
        gritSin += d * std::sin(3 * t); gritCos += d * std::cos(3 * t);
        total += d * d;
    }
    check(std::hypot(gritSin, gritCos) * 2. / frames > .035, "Drive lacks distortion harmonics");
    check(std::hypot(subSin, subCos) * 2. / frames < .0005, "Drive changes the sub fundamental");
    check(std::sqrt(total / frames) > .035, "Drive does not change the upper tone");
    for (int note : {21, 36, 57, 84, 110, 127}) {
        c.bite = c.grit = c.drive = c.width = c.edge = c.talk = c.level = 1.f;
        c.sub = note % 2 == 0 ? 1.f : 0.f;
        drive.setControls(c);
        drive.noteOn(1, note, 1);
        for (int i = 0; i < rate / 12; ++i) {
            const auto a = drive.next(), b = drive.right();
            if (std::abs(a) > 1.f || std::abs(b) > 1.f)
                std::cerr << "Drive peak " << a << "/" << b << " voice " << voice << " note " << note << " rate " << rate << std::endl;
            check(std::isfinite(a) && std::isfinite(b) && std::abs(a) <= 1.f && std::abs(b) <= 1.f,
                  "Drive stress samples out of range");
        }
        drive.noteOff(1, note);
    }
    drive.allSoundOff(1);
    check(drive.next() == 0.f && drive.right() == 0.f, "Drive left an audible tail after panic");
}

int main(int argc, char** argv) {
    if (argc == 2) {
        const std::string_view mode = argv[1];
        if (mode == "pedal") { checkAllNotesOffWithPedal(); return 0; }
        if (mode == "bend") { checkIdleBend(48000, 1, 16383, 8192); return 0; }
        if (mode == "attack") { checkAttackReturnsToDefault(48000); return 0; }
        return 2;
    }
    checkNewVoices();
    checkMidiExpression();
    checkAllNotesOffWithPedal();
    checkPluckAndSweep();
    checkMotion();
    const auto dark = spectrum(0);
    const auto bright = spectrum(1);
    check(std::abs(dark.first - bright.first) < .001 * dark.first, "Bite changes sub fundamental");
    check(bright.second > dark.second + 100, "Bite does not add its third harmonic");
    for (auto rate : {44100, 48000, 96000}) {
        checkIdleBend(rate, 1, 16383, 8192);
        checkIdleBend(rate, 2, 0, 16383);
        checkAttackReturnsToDefault(rate);
        for (int voice = 0; voice < 4; ++voice) checkTalk(rate, voice);
        for (int voice = 0; voice < 4; ++voice) checkDrive(rate, voice);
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
