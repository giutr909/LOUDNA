// SPDX-License-Identifier: AGPL-3.0-or-later
#include "TestSignals.hpp"

#include "loudness/LoudnessMeter.hpp"
#include "loudness/TruePeak.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <numbers>

using Catch::Approx;

namespace {

double measureTruePeakDb(double fs, double frequency, double phase, double amplitude = 1.0)
{
    loudness::TruePeakDetector detector;
    detector.prepare(fs);
    float peak = 0.0f;
    const int n = static_cast<int>(fs); // 1 s
    for (int i = 0; i < n; ++i) {
        const auto x = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * frequency * i / fs + phase));
        peak = std::max(peak, detector.process(x));
    }
    return loudness::linearToDb(peak);
}

} // namespace

TEST_CASE("Oversampling factor reaches at least 176.4 kHz", "[truepeak]")
{
    loudness::TruePeakDetector d;
    d.prepare(44100.0);
    CHECK(d.oversamplingFactor() == 4);
    d.prepare(48000.0);
    CHECK(d.oversamplingFactor() == 4);
    d.prepare(96000.0);
    CHECK(d.oversamplingFactor() == 2);
    d.prepare(192000.0);
    CHECK(d.oversamplingFactor() == 1);
}

TEST_CASE("Inter-sample peak of fs/4 sine at 45 degrees is recovered", "[truepeak]")
{
    // Samples land at +/-0.707 (-3.01 dBFS) while the waveform reaches 0 dBFS.
    const double fs = GENERATE(44100.0, 48000.0);
    const double tp = measureTruePeakDb(fs, fs / 4.0, std::numbers::pi / 4.0);
    INFO("fs " << fs);
    // EBU Tech 3341 true-peak tolerance: +0.2 / -0.4 dB.
    CHECK(tp <= 0.2);
    CHECK(tp >= -0.4);
}

TEST_CASE("True peak of low and mid frequency sines equals their amplitude", "[truepeak]")
{
    const double frequency = GENERATE(100.0, 997.0, 5000.0, 12000.0);
    const double tp = measureTruePeakDb(48000.0, frequency, 0.3, std::pow(10.0, -6.0 / 20.0));
    INFO("frequency " << frequency);
    CHECK(tp == Approx(-6.0).margin(0.2));
}

TEST_CASE("High frequency sine within tolerance", "[truepeak]")
{
    const double tp = measureTruePeakDb(48000.0, 19000.0, 0.7, 0.5);
    CHECK(tp <= -6.02 + 0.2);
    CHECK(tp >= -6.02 - 0.4);
}

TEST_CASE("True peak is never below sample peak", "[truepeak]")
{
    loudness::LoudnessMeter meter;
    meter.prepare(48000.0, loudness::ChannelLayout::stereo());
    testsignals::feedStereoSine(meter, {{-1.0, 2.0}});
    const auto& r = meter.readings();
    CHECK(r.truePeakMax >= r.samplePeakMax);
    CHECK(loudness::linearToDb(r.truePeakMax) == Approx(-1.0).margin(0.2));
}
