// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/KWeighting.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;

TEST_CASE("K-weighting coefficients at 48 kHz match ITU-R BS.1770 tables", "[kweighting]")
{
    loudness::KWeightingFilter filter;
    filter.prepare(48000.0);

    const auto& s = filter.shelf();
    CHECK(s.b0 == Approx(1.53512485958697).margin(1e-9));
    CHECK(s.b1 == Approx(-2.69169618940638).margin(1e-9));
    CHECK(s.b2 == Approx(1.19839281085285).margin(1e-9));
    CHECK(s.a1 == Approx(-1.69065929318241).margin(1e-9));
    CHECK(s.a2 == Approx(0.73248077421585).margin(1e-9));

    const auto& h = filter.highPass();
    CHECK(h.b0 == Approx(1.0));
    CHECK(h.b1 == Approx(-2.0));
    CHECK(h.b2 == Approx(1.0));
    CHECK(h.a1 == Approx(-1.99004745483398).margin(1e-9));
    CHECK(h.a2 == Approx(0.99007225036621).margin(1e-9));
}

TEST_CASE("K-weighting stays finite and decays to zero on silence", "[kweighting]")
{
    loudness::KWeightingFilter filter;
    filter.prepare(44100.0);
    (void)filter.process(1.0);
    double y = 1.0;
    for (int i = 0; i < 44100 * 10; ++i)
        y = filter.process(0.0);
    CHECK(y == 0.0);
}
