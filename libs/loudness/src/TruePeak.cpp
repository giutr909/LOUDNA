// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/TruePeak.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace loudness {

namespace {

double besselI0(double x) noexcept
{
    double sum = 1.0;
    double term = 1.0;
    const double halfX = x * 0.5;
    for (int k = 1; k < 64; ++k) {
        term *= (halfX / k) * (halfX / k);
        sum += term;
        if (term < sum * 1.0e-16)
            break;
    }
    return sum;
}

double sinc(double x) noexcept
{
    if (std::fabs(x) < 1.0e-12)
        return 1.0;
    const double px = std::numbers::pi * x;
    return std::sin(px) / px;
}

} // namespace

void TruePeakDetector::prepare(double sampleRate, int tapsPerPhase)
{
    factor_ = sampleRate < 88200.0 ? 4 : (sampleRate < 176400.0 ? 2 : 1);
    taps_ = std::max(4, tapsPerPhase + (tapsPerPhase % 2)); // even
    coeffs_.assign(static_cast<std::size_t>(std::max(0, factor_ - 1) * taps_), 0.0f);

    constexpr double beta = 8.0;
    const double halfSpan = taps_ * 0.5;
    const double i0Beta = besselI0(beta);

    for (int p = 1; p < factor_; ++p) {
        const double frac = static_cast<double>(p) / factor_;
        double sum = 0.0;
        std::vector<double> phase(static_cast<std::size_t>(taps_));
        for (int j = 0; j < taps_; ++j) {
            // Window holds x[n - taps + 1 .. n]; interpolate between
            // index (taps/2 - 1) and (taps/2).
            const double tau = (halfSpan - 1.0 + frac) - j;
            const double r = tau / halfSpan;
            const double w = std::fabs(r) < 1.0 ? besselI0(beta * std::sqrt(1.0 - r * r)) / i0Beta : 0.0;
            phase[static_cast<std::size_t>(j)] = sinc(tau) * w;
            sum += phase[static_cast<std::size_t>(j)];
        }
        for (int j = 0; j < taps_; ++j)
            coeffs_[static_cast<std::size_t>((p - 1) * taps_ + j)] =
                static_cast<float>(phase[static_cast<std::size_t>(j)] / sum);
    }

    history_.assign(static_cast<std::size_t>(2 * taps_), 0.0f);
    writePos_ = 0;
}

void TruePeakDetector::reset() noexcept
{
    std::fill(history_.begin(), history_.end(), 0.0f);
    writePos_ = 0;
}

float TruePeakDetector::process(float x) noexcept
{
    float peak = std::fabs(x);
    if (factor_ == 1 || taps_ == 0)
        return peak;

    history_[static_cast<std::size_t>(writePos_)] = x;
    history_[static_cast<std::size_t>(writePos_ + taps_)] = x;
    writePos_ = (writePos_ + 1) % taps_;

    const float* window = history_.data() + writePos_; // oldest .. newest
    for (int p = 0; p < factor_ - 1; ++p) {
        const float* c = coeffs_.data() + static_cast<std::size_t>(p * taps_);
        float acc = 0.0f;
        for (int j = 0; j < taps_; ++j)
            acc += c[j] * window[j];
        peak = std::max(peak, std::fabs(acc));
    }
    return peak;
}

} // namespace loudness
