// SPDX-License-Identifier: AGPL-3.0-or-later
#include "TestSignals.hpp"

#include "loudness/ChannelLayout.hpp"
#include "loudness/Standards.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <set>

using Catch::Approx;
using loudness::ChannelLayout;

TEST_CASE("BS.1770 channel weights for 5.1", "[layout]")
{
    const auto w = ChannelLayout::surround51().weights();
    REQUIRE(w.size() == 6);
    CHECK(w[0] == 1.0);  // L
    CHECK(w[1] == 1.0);  // R
    CHECK(w[2] == 1.0);  // C
    CHECK(w[3] == 0.0);  // LFE excluded
    CHECK(w[4] == 1.41); // Ls
    CHECK(w[5] == 1.41); // Rs
}

TEST_CASE("Height channels and rear surrounds use weight 1.0", "[layout]")
{
    const auto layout = ChannelLayout::immersive714();
    const auto w = layout.weights();
    REQUIRE(w.size() == 12);
    CHECK(w[4] == 1.41); // Lss at 90 deg
    CHECK(w[6] == 1.0);  // Lrs at 135 deg
    CHECK(w[8] == 1.0);  // Ltf elevated
}

TEST_CASE("Weight override is honoured", "[layout]")
{
    loudness::ChannelInfo info{"X", 110.0, 0.0, false, 0.5};
    CHECK(loudness::bs1770Weight(info) == 0.5);
}

TEST_CASE("Surround channel at -23 dBFS reads 1.5 dB louder; LFE is ignored", "[layout]")
{
    loudness::LoudnessMeter meter;
    meter.prepare(48000.0, ChannelLayout::surround51());
    // Only Ls carries signal: mono sine -> -23 - 3.01 (one channel) + 1.49 (weight 1.41).
    testsignals::feedSine(meter, {{-23.0, 10.0}}, {false, false, false, false, true, false});
    CHECK(meter.readings().integratedLufs == Approx(-23.0 - 3.01 + 1.49).margin(0.1));

    loudness::LoudnessMeter lfeOnly;
    lfeOnly.prepare(48000.0, ChannelLayout::surround51());
    testsignals::feedSine(lfeOnly, {{-10.0, 5.0}}, {false, false, false, true, false, false}, 60.0);
    CHECK(std::isnan(lfeOnly.readings().integratedLufs));
}

TEST_CASE("Built-in standards have unique ids and sane values", "[standards]")
{
    std::set<std::string> ids;
    for (const auto& s : loudness::builtInStandards()) {
        CHECK(ids.insert(s.id).second);
        CHECK(s.targetLufs < 0.0);
        CHECK(s.toleranceAboveLu >= 0.0);
        CHECK(s.toleranceBelowLu >= 0.0);
        CHECK_FALSE(s.reference.empty());
    }
    CHECK(loudness::findStandard("ebu-r128") != nullptr);
    CHECK(loudness::findStandard("does-not-exist") == nullptr);

    // Categories are contiguous: the standard list shows one heading per category.
    std::set<int> seen;
    int last = -1;
    for (const auto& s : loudness::builtInStandards()) {
        const int c = static_cast<int>(s.category);
        if (c != last) {
            CHECK(seen.insert(c).second);
            last = c;
        }
    }
}

TEST_CASE("Streaming platform presets", "[standards]")
{
    struct Expected { const char* id; double target; double truePeak; };
    for (const auto& e : {Expected{"spotify", -14.0, -1.0}, Expected{"spotify-loud", -11.0, -2.0},
                          Expected{"apple-podcasts", -16.0, -1.0}, Expected{"netflix", -27.0, -2.0},
                          Expected{"hbo-max", -24.0, -2.0}, Expected{"prime-video", -24.0, -2.0},
                          Expected{"youtube", -14.0, -1.0}, Expected{"deezer", -15.0, -1.0}}) {
        const auto* s = loudness::findStandard(e.id);
        REQUIRE(s != nullptr);
        CHECK(s->targetLufs == e.target);
        REQUIRE(s->maxTruePeakDbtp.has_value());
        CHECK(*s->maxTruePeakDbtp == e.truePeak);
    }
}

TEST_CASE("Compliance evaluation", "[standards]")
{
    const auto* r128 = loudness::findStandard("ebu-r128");
    REQUIRE(r128 != nullptr);

    loudness::Readings r;
    CHECK(loudness::evaluate(r, *r128).overall == loudness::Verdict::NotAvailable);

    // Silence measured: true peak is fine but there is no programme loudness yet.
    r.step = 50;
    CHECK(loudness::evaluate(r, *r128).truePeak == loudness::Verdict::Pass);
    CHECK(loudness::evaluate(r, *r128).overall == loudness::Verdict::NotAvailable);

    r.step = 100;
    r.integratedLufs = -23.1;
    r.truePeakMax = static_cast<float>(std::pow(10.0, -3.0 / 20.0));
    auto report = loudness::evaluate(r, *r128);
    CHECK(report.integrated == loudness::Verdict::Pass);
    CHECK(report.truePeak == loudness::Verdict::Pass);
    CHECK(report.overall == loudness::Verdict::Pass);

    r.integratedLufs = -21.0;
    r.truePeakMax = 1.0f;
    report = loudness::evaluate(r, *r128);
    CHECK(report.integrated == loudness::Verdict::Fail);
    CHECK(report.truePeak == loudness::Verdict::Fail);
    CHECK(report.overall == loudness::Verdict::Fail);

    const auto* br = loudness::findStandard("br-portaria-354");
    REQUIRE(br != nullptr);
    r.integratedLufs = -23.0;
    r.loudnessRangeLu = 16.0;
    CHECK(loudness::evaluate(r, *br).loudnessRange == loudness::Verdict::Fail);
}

TEST_CASE("Sliding 10 s loudness", "[meter]")
{
    loudness::LoudnessMeter m;
    m.prepare(48000.0, ChannelLayout::stereo());
    // 12 s at -20 dBFS: once the 10 s window is full it reads like the short-term value.
    testsignals::feedStereoSine(m, {{-20.0, 12.0}});
    const auto& r = m.readings();
    CHECK(r.slidingLufs == Catch::Approx(r.shortTermLufs).margin(0.05));
    CHECK(r.maxSlidingLufs == Catch::Approx(r.slidingLufs).margin(0.05));
    // 5 s of silence: half the window is silent -> 3 dB lower.
    testsignals::feedStereoSine(m, {{-300.0, 5.0}});
    CHECK(m.readings().slidingLufs == Catch::Approx(r.maxSlidingLufs - 3.01).margin(0.1));
}

TEST_CASE("Downmix deviation", "[meter]")
{
    // Identical L and R (mono-compatible): compensated mono reads 0 LU, plain sum +3 LU.
    loudness::LoudnessMeter m;
    m.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedStereoSine(m, {{-20.0, 6.0}});
    CHECK(m.readings().downmixShortTermLu == Catch::Approx(0.0).margin(0.05));
    CHECK(m.readings().downmixProgramLu == Catch::Approx(0.0).margin(0.05));

    m.setDownmix({-3.0, -3.0, false});
    m.reset();
    testsignals::feedStereoSine(m, {{-20.0, 6.0}});
    CHECK(m.readings().downmixShortTermLu == Catch::Approx(3.01).margin(0.05));

    // One channel only: the compensated mono is 3 dB below the source.
    loudness::LoudnessMeter one;
    one.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedSine(one, {{-20.0, 6.0}}, {true, false});
    CHECK(one.readings().downmixShortTermLu == Catch::Approx(-3.01).margin(0.05));

    // 5.1 with the centre only, centre gain -3 dB: Lo = Ro = C/sqrt2 -> stereo equals the source.
    loudness::LoudnessMeter s;
    s.prepare(48000.0, ChannelLayout::surround51());
    testsignals::feedSine(s, {{-20.0, 6.0}}, {false, false, true, false, false, false});
    CHECK(s.readings().downmixShortTermLu == Catch::Approx(0.0).margin(0.05));
    CHECK(std::isnan(s.readings().surroundCorrelation)); // silent surrounds

    // Mono source: no downmix.
    loudness::LoudnessMeter mono;
    mono.prepare(48000.0, ChannelLayout::mono());
    testsignals::feedSine(mono, {{-20.0, 4.0}}, {true});
    CHECK(std::isnan(mono.readings().downmixShortTermLu));
}

TEST_CASE("Surround correlation", "[meter]")
{
    loudness::LoudnessMeter s;
    s.prepare(48000.0, ChannelLayout::surround51());
    testsignals::feedSine(s, {{-20.0, 1.0}}, {false, false, false, false, true, true});
    CHECK(s.readings().surroundCorrelation == Catch::Approx(1.0).margin(0.01));
    loudness::LoudnessMeter st;
    st.prepare(48000.0, ChannelLayout::stereo());
    testsignals::feedStereoSine(st, {{-20.0, 1.0}});
    CHECK(std::isnan(st.readings().surroundCorrelation));
}
