// SPDX-License-Identifier: AGPL-3.0-or-later
// EBU Tech 3341 (loudness metering, "EBU Mode") and EBU Tech 3342 (loudness
// range) minimum requirements, using synthetically generated test signals.
#include "TestSignals.hpp"

#include "loudness/LoudnessMeter.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using Catch::Approx;
using loudness::ChannelLayout;
using loudness::LoudnessMeter;
using testsignals::feedStereoSine;

namespace {
constexpr double kSilence = -300.0;
}

TEST_CASE("Tech 3341 case 1: stereo sine -23 dBFS reads -23 LUFS", "[tech3341]")
{
    const double fs = GENERATE(44100.0, 48000.0, 96000.0, 192000.0);
    LoudnessMeter meter;
    meter.prepare(fs, ChannelLayout::stereo());
    feedStereoSine(meter, {{-23.0, 20.0}});

    const auto& r = meter.readings();
    INFO("sample rate " << fs);
    CHECK(r.momentaryLufs == Approx(-23.0).margin(0.1));
    CHECK(r.shortTermLufs == Approx(-23.0).margin(0.1));
    CHECK(r.integratedLufs == Approx(-23.0).margin(0.1));
}

TEST_CASE("Tech 3341 case 2: stereo sine -33 dBFS reads -33 LUFS", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-33.0, 20.0}});
    const auto& r = meter.readings();
    CHECK(r.momentaryLufs == Approx(-33.0).margin(0.1));
    CHECK(r.shortTermLufs == Approx(-33.0).margin(0.1));
    CHECK(r.integratedLufs == Approx(-33.0).margin(0.1));
}

TEST_CASE("Tech 3341 case 3: relative gate (-36 / -23 / -36)", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-36.0, 10.0}, {-23.0, 60.0}, {-36.0, 10.0}});
    CHECK(meter.readings().integratedLufs == Approx(-23.0).margin(0.1));
}

TEST_CASE("Tech 3341 case 4: absolute and relative gate (-72 / -36 / -23 / -36 / -72)", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-72.0, 10.0}, {-36.0, 10.0}, {-23.0, 60.0}, {-36.0, 10.0}, {-72.0, 10.0}});
    CHECK(meter.readings().integratedLufs == Approx(-23.0).margin(0.1));
}

TEST_CASE("Tech 3341 case 5: -26 / -20 / -26 dBFS reads -23 LUFS", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-26.0, 20.0}, {-20.0, 20.1}, {-26.0, 20.0}});
    CHECK(meter.readings().integratedLufs == Approx(-23.0).margin(0.1));
}

TEST_CASE("Integrated loudness ignores leading and trailing digital silence", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{kSilence, 5.0}, {-23.0, 20.0}, {kSilence, 5.0}});
    CHECK(meter.readings().integratedLufs == Approx(-23.0).margin(0.1));
    CHECK(std::isinf(meter.readings().momentaryLufs));
}

TEST_CASE("Maximum momentary and short-term are tracked", "[tech3341]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-30.0, 10.0}, {-20.0, 5.0}, {-30.0, 10.0}});
    const auto& r = meter.readings();
    CHECK(r.maxMomentaryLufs == Approx(-20.0).margin(0.1));
    CHECK(r.maxShortTermLufs == Approx(-20.0).margin(0.1));
}

TEST_CASE("Tech 3342 loudness range cases 1-4", "[tech3342]")
{
    struct Case {
        std::vector<testsignals::Segment> segments;
        double expected;
    };
    const auto c = GENERATE(Case{{{-20.0, 20.0}, {-30.0, 20.0}}, 10.0},
                            Case{{{-20.0, 20.0}, {-15.0, 20.0}}, 5.0},
                            Case{{{-40.0, 20.0}, {-20.0, 20.0}}, 20.0},
                            Case{{{-50.0, 20.0}, {-35.0, 20.0}, {-20.0, 20.0}, {-35.0, 20.0}, {-50.0, 20.0}}, 15.0});

    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, c.segments);
    CHECK(meter.readings().loudnessRangeLu == Approx(c.expected).margin(1.0));
}

TEST_CASE("Values are unavailable before enough audio has been measured", "[meter]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    CHECK(std::isnan(meter.readings().integratedLufs));
    CHECK(std::isnan(meter.readings().loudnessRangeLu));
    feedStereoSine(meter, {{-23.0, 0.3}});
    CHECK(std::isnan(meter.readings().integratedLufs)); // < 400 ms
    feedStereoSine(meter, {{-23.0, 0.2}});
    CHECK_FALSE(std::isnan(meter.readings().integratedLufs));
}

TEST_CASE("Reset clears every measurement", "[meter]")
{
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(meter, {{-10.0, 5.0}});
    meter.reset();
    const auto& r = meter.readings();
    CHECK(std::isnan(r.integratedLufs));
    CHECK(r.truePeakMax == 0.0f);
    CHECK(r.step == 0);
    feedStereoSine(meter, {{-23.0, 10.0}});
    CHECK(meter.readings().integratedLufs == Approx(-23.0).margin(0.1));
}

TEST_CASE("Block size does not change the result", "[meter]")
{
    const std::vector<testsignals::Segment> program{{-26.0, 4.0}, {-20.0, 4.0}};
    LoudnessMeter reference;
    reference.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedSine(reference, program, {true, true}, 1000.0, 512);

    const int blockSize = GENERATE(1, 7, 64, 480, 4800, 48000);
    LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedSine(meter, program, {true, true}, 1000.0, blockSize);
    INFO("block size " << blockSize);
    const auto& r = meter.readings();
    const auto& ref = reference.readings();
    CHECK(r.step == ref.step);
    CHECK(r.integratedLufs == Approx(ref.integratedLufs).margin(1e-6));
    CHECK(r.loudnessRangeLu == Approx(ref.loudnessRangeLu).margin(1e-6));
    CHECK(r.truePeakMax == Approx(ref.truePeakMax).margin(1e-6));
}

TEST_CASE("Stereo image: correlation, balance and mid ratio", "[image]")
{
    // Identical channels: mono.
    LoudnessMeter mono;
    mono.prepare(48000.0, ChannelLayout::stereo());
    feedStereoSine(mono, {{-20.0, 1.0}});
    CHECK(mono.readings().correlation == Approx(1.0).margin(1e-3));
    CHECK(mono.readings().balance == Approx(0.0).margin(1e-3));
    CHECK(mono.readings().midRatio == Approx(1.0).margin(1e-3));

    // Left only: full left balance, correlation undefined -> 0.
    LoudnessMeter left;
    left.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedSine(left, {{-20.0, 1.0}}, {true, false});
    CHECK(left.readings().balance == Approx(1.0).margin(1e-3));
    CHECK(left.readings().midRatio == Approx(0.5).margin(1e-3));

    // Mono meter: no stereo image.
    LoudnessMeter single;
    single.prepare(48000.0, ChannelLayout::mono());
    testsignals::feedSine(single, {{-20.0, 1.0}}, {true});
    CHECK(std::isnan(single.readings().correlation));
}
