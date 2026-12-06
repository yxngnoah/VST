#pragma once
#include <algorithm>
#include <cmath>
#include <utility>

namespace kerbline {
struct UpperFrame { double mid = 0, side = 0; };
class ColorVoice {
public:
    void reset() noexcept { leftPhase = rightPhase = 0; }
    void advance(double phaseDelta, double edge) noexcept {
        // Symmetric offset, in units of the carrier increment rather than Hz.
        const auto detune = .004 + .021 * edge;
        leftPhase = wrap(leftPhase + phaseDelta * (1. - detune));
        rightPhase = wrap(rightPhase + phaseDelta * (1. + detune));
    }
    UpperFrame reese(double hz, double fs, double edge, double detuneEdge, double grit, double cutoff) const noexcept {
        const auto detune = .004 + .021 * detuneEdge;
        const auto left = sawBank(leftPhase, hz * (1. - detune), fs, edge, grit, cutoff);
        const auto right = sawBank(rightPhase, hz * (1. + detune), fs, edge, grit, cutoff);
        return { .5 * (left + right), .5 * (left - right) };
    }
    UpperFrame resonant(bool ripper, double phase, double hz, double fs,
                        double edge, double grit, double cutoff) const noexcept {
        const auto middle = resonantBank(ripper, phase, hz, fs, edge, grit, cutoff, false);
        const auto shifted = resonantBank(ripper, phase, hz, fs, edge, grit, cutoff, true);
        return {middle, shifted * .40};
    }

private:
    double leftPhase = 0, rightPhase = 0;
    static constexpr double turn = 6.2831853071795864769;
    static double wrap(double x) noexcept { return x - std::floor(x); }
    static double antialias(double f, double fs) noexcept {
        return std::clamp((.48 - f / fs) / .07, 0., 1.);
    }
    static double lowpass(double f, double cutoff) noexcept {
        const auto r2 = f * f / (cutoff * cutoff);
        return 1. / std::sqrt(1. + r2 * r2);
    }
    static double bow(double f, double center, double width) noexcept {
        const auto d = (f - center) / width;
        return 1. / (1. + d*d);
    }
    static double sawBank(double phase, double hz, double fs, double edge,
                          double grit, double cutoff) noexcept {
        double out = 0;
        for (int n = 2; n <= 14; ++n) {
            const auto f = n * hz, fade = antialias(f, fs);
            if (fade <= 0.) break;
            const auto x = (n - 2.) / 12.;
            const auto weight = ((n % 2 == 0) ? -1. : 1.) / n;
            const auto contour = 1. - (.7 - .56 * edge) * x + .8 * grit * x;
            out += weight * contour * lowpass(f, cutoff) * fade * std::sin(turn * n * phase);
        }
        return .26 * out;
    }
    static double resonantBank(bool ripper, double phase, double hz, double fs,
                               double edge, double grit, double cutoff, bool side) noexcept {
        const auto f1 = (ripper ? 260. : 390.) + edge * (ripper ? 1410. : 480.);
        const auto f2 = (ripper ? 1300. : 790.) + edge * (ripper ? 1900. : 1450.);
        double out = 0;
        for (int n = 2; n <= (ripper ? 24 : 18); ++n) {
            const auto f = n * hz, fade = antialias(f, fs);
            if (fade <= 0.) break;
            const auto peaks = .88 * bow(f, f1, ripper ? 160. : 125.) +
                               .72 * bow(f, f2, ripper ? 240. : 180.);
            const auto odd = n % 2 == 1 ? 1. : (ripper ? .24 : .8);
            const auto slope = 1. / (1. + .14 * (n - 2));
            const auto contour = (.08 + peaks + grit * (ripper ? .28 : .15)) * odd * slope;
            const auto offset = side ? (.069 * n + .031 * (n % 3)) : (ripper ? .055 * (n % 4) : 0.);
            out += contour * fade * lowpass(f, cutoff) * std::sin(turn * (n * phase + offset));
        }
        return (ripper ? .105 : .137) * out;
    }
};
}
