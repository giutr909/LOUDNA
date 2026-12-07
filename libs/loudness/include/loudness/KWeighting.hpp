// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cmath>
#include <numbers>

namespace loudness {

/// Second-order IIR section, transposed direct form II, double precision.
struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    [[nodiscard]] double process(double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1 = z2 = 0.0; }
};

/// K-weighting pre-filter of ITU-R BS.1770 (shelving "pre-filter" followed by
/// the RLB high-pass). Coefficients are derived analytically for any sample
/// rate; at 48 kHz they match the values tabulated in the Recommendation.
class KWeightingFilter {
public:
    void prepare(double sampleRate) noexcept
    {
        // Stage 1: high-frequency shelf (head acoustic effects).
        {
            constexpr double f0 = 1681.974450955533;
            constexpr double gainDb = 3.999843853973347;
            constexpr double q = 0.7071752369554196;
            const double k = std::tan(std::numbers::pi * f0 / sampleRate);
            const double vh = std::pow(10.0, gainDb / 20.0);
            const double vb = std::pow(vh, 0.4996667741545416);
            const double a0 = 1.0 + k / q + k * k;
            shelf_.b0 = (vh + vb * k / q + k * k) / a0;
            shelf_.b1 = 2.0 * (k * k - vh) / a0;
            shelf_.b2 = (vh - vb * k / q + k * k) / a0;
            shelf_.a1 = 2.0 * (k * k - 1.0) / a0;
            shelf_.a2 = (1.0 - k / q + k * k) / a0;
        }
        // Stage 2: RLB high-pass.
        {
            constexpr double f0 = 38.13547087602444;
            constexpr double q = 0.5003270373238773;
            const double k = std::tan(std::numbers::pi * f0 / sampleRate);
            const double a0 = 1.0 + k / q + k * k;
            highPass_.b0 = 1.0;
            highPass_.b1 = -2.0;
            highPass_.b2 = 1.0;
            highPass_.a1 = 2.0 * (k * k - 1.0) / a0;
            highPass_.a2 = (1.0 - k / q + k * k) / a0;
        }
        reset();
    }

    [[nodiscard]] double process(double x) noexcept
    {
        const double y = highPass_.process(shelf_.process(x));
        // Avoid denormals during long silences: a section's state is cleared
        // only when both of its variables are negligible. Clearing them one at
        // a time would perturb the low-frequency high-pass and can sustain a
        // tiny limit cycle.
        flushIfNegligible(shelf_);
        flushIfNegligible(highPass_);
        return y;
    }

    void reset() noexcept
    {
        shelf_.reset();
        highPass_.reset();
    }

    [[nodiscard]] const Biquad& shelf() const noexcept { return shelf_; }
    [[nodiscard]] const Biquad& highPass() const noexcept { return highPass_; }

private:
    static void flushIfNegligible(Biquad& section) noexcept
    {
        constexpr double kTiny = 1.0e-20; // -400 dB: far below any audible or measurable level
        if (std::fabs(section.z1) < kTiny && std::fabs(section.z2) < kTiny)
            section.z1 = section.z2 = 0.0;
    }

    Biquad shelf_;
    Biquad highPass_;
};

} // namespace loudness
