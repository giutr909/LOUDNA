// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

namespace loudness {

/// True-peak detector following ITU-R BS.1770 Annex 2: the signal is
/// oversampled so that the effective rate is at least 176.4 kHz
/// (x4 below 88.2 kHz, x2 below 176.4 kHz, x1 above), and the absolute
/// maximum of the interpolated signal is reported.
///
/// The interpolator is a polyphase, Kaiser-windowed sinc whose response
/// meets or exceeds the example filter given in the Recommendation.
/// Phase 0 is the identity, so the true peak is never below the sample peak.
class TruePeakDetector {
public:
    /// Allocates; call from a non-real-time thread.
    void prepare(double sampleRate, int tapsPerPhase = 24);
    void reset() noexcept;

    /// Processes one sample and returns the largest absolute value among the
    /// input sample and its interpolated neighbours. Real-time safe.
    [[nodiscard]] float process(float x) noexcept;

    [[nodiscard]] int oversamplingFactor() const noexcept { return factor_; }

private:
    int factor_ = 1;
    int taps_ = 0;
    std::vector<float> coeffs_;  // [phase][tap], phases 1..factor-1
    std::vector<float> history_; // circular, doubled to avoid wrap in the inner loop
    int writePos_ = 0;
};

} // namespace loudness
