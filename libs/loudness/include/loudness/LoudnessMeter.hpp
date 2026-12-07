// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "loudness/ChannelLayout.hpp"
#include "loudness/GatedHistogram.hpp"
#include "loudness/KWeighting.hpp"
#include "loudness/TruePeak.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <limits>
#include <vector>

namespace loudness {

/// Snapshot of every measurement, refreshed every 100 ms of audio.
/// Loudness values are LUFS; -inf means digital silence; NaN means "not
/// available yet" (e.g. integrated loudness before the first gated block).
/// Peaks are linear (1.0 = 0 dBFS / 0 dBTP).
struct Readings {
    static constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

    double momentaryLufs = -std::numeric_limits<double>::infinity();
    double shortTermLufs = -std::numeric_limits<double>::infinity();
    double integratedLufs = kNaN;
    double loudnessRangeLu = kNaN;
    double maxMomentaryLufs = -std::numeric_limits<double>::infinity();
    double maxShortTermLufs = -std::numeric_limits<double>::infinity();
    /// Loudness over the last 10 s (sliding window of 100 blocks of 100 ms) and
    /// its maximum since reset (from the first full window).
    double slidingLufs = -std::numeric_limits<double>::infinity();
    double maxSlidingLufs = -std::numeric_limits<double>::infinity();

    /// Downmix deviation: loudness of the downmix minus loudness of the source
    /// (stereo -> mono, or multichannel -> stereo; see DownmixSettings), over
    /// the short-term window and over the programme (gated). NaN for mono.
    double downmixShortTermLu = kNaN;
    double downmixProgramLu = kNaN;

    float truePeakMax = 0.0f;   ///< highest true peak of any channel since reset
    float samplePeakMax = 0.0f; ///< highest sample peak of any channel since reset

    std::uint32_t numChannels = 0;
    std::array<float, kMaxChannels> channelTruePeak{};    ///< peak during the last 100 ms
    std::array<float, kMaxChannels> channelTruePeakMax{}; ///< peak since reset
    std::array<float, kMaxChannels> channelSamplePeakMax{}; ///< sample peak since reset

    /// Stereo image of the first channel pair (L/R) over the last 100 ms.
    /// NaN when fewer than two channels or silence.
    float correlation = std::numeric_limits<float>::quiet_NaN(); ///< -1 (out of phase) .. +1 (mono)
    float balance = 0.0f;   ///< -1 (right only) .. +1 (left only), energy based
    float midRatio = 0.5f;  ///< mid energy / (mid + side): 1 = mono, 0.5 = wide, 0 = side only
    /// Correlation of the surround pair (Ls/Rs) when the layout has one, else NaN.
    float surroundCorrelation = std::numeric_limits<float>::quiet_NaN();

    double measuredSeconds = 0.0; ///< duration of audio measured since reset
    std::uint64_t step = 0;       ///< number of 100 ms steps since reset
};

[[nodiscard]] inline double linearToDb(double linear) noexcept
{
    return linear > 0.0 ? 20.0 * std::log10(linear) : -std::numeric_limits<double>::infinity();
}

/// Receives a copy of the readings at every 100 ms step. Called on the thread
/// that runs LoudnessMeter::process(), so implementations must be real-time safe.
class StepListener {
public:
    virtual ~StepListener() = default;
    virtual void onMeterStep(const Readings& readings) noexcept = 0;
};

/// Downmix used for the deviation readings.
///  - stereo source: mono = (L + R) x gain, gain 0 dB ("sum") or -3 dB (compensated);
///  - multichannel source: Lo = L + c.C + s.Ls (and the other left-side feeds),
///    Ro = R + c.C + s.Rs; LFE is not used; c and s in dB.
struct DownmixSettings {
    double centreDb = -3.0;
    double surroundDb = -3.0;
    bool monoCompensated = true; ///< true: -3 dB, false: plain sum (+3 dB on a mono-compatible mix)
};

/// Multi-channel loudness meter implementing ITU-R BS.1770-5 (momentary,
/// short-term, integrated, true peak) and EBU Tech 3342 (loudness range),
/// with the time scales of EBU Tech 3341.
///
/// prepare() allocates; reset() and process() are real-time safe.
class LoudnessMeter {
public:
    void prepare(double sampleRate, const ChannelLayout& layout, bool enableTruePeak = true);
    void reset() noexcept;

    /// Measures `numSamples` samples of up to layout.size() channels.
    /// Extra channels are ignored; missing channels are treated as silence.
    void process(const float* const* channels, int numChannels, int numSamples) noexcept;

    void setStepListener(StepListener* listener) noexcept { listener_ = listener; }

    /// Downmix coefficients for the deviation readings. Real-time safe: the new
    /// values are taken at the next process() call.
    void setDownmix(const DownmixSettings& settings) noexcept;

    [[nodiscard]] const Readings& readings() const noexcept { return readings_; }
    [[nodiscard]] double sampleRate() const noexcept { return sampleRate_; }
    [[nodiscard]] const ChannelLayout& layout() const noexcept { return layout_; }

private:
    void finishSubBlock() noexcept;

    static constexpr int kShortTermSubBlocks = 30; // 3 s
    static constexpr int kMomentarySubBlocks = 4;  // 400 ms
    static constexpr int kSlidingSubBlocks = 100;  // 10 s

    void updateDownmixGains() noexcept;

    double sampleRate_ = 48000.0;
    ChannelLayout layout_;
    std::size_t numChannels_ = 0;
    bool truePeakEnabled_ = true;
    int subBlockLength_ = 4800;
    int subBlockFill_ = 0;

    std::array<double, kMaxChannels> weights_{};
    std::array<KWeightingFilter, kMaxChannels> filters_{};
    std::vector<TruePeakDetector> truePeak_;
    std::array<double, kMaxChannels> channelEnergy_{};
    std::array<float, kMaxChannels> stepPeak_{};
    std::array<float, kMaxChannels> stepSamplePeak_{};
    double pairLL_ = 0.0, pairRR_ = 0.0, pairLR_ = 0.0; // stereo image accumulators
    int surroundLeft_ = -1, surroundRight_ = -1;          // Ls / Rs indices, -1 if none
    double surLL_ = 0.0, surRR_ = 0.0, surLR_ = 0.0;

    // Downmix (deviation). Gains per channel into the two downmix outputs
    // (A only for stereo -> mono), applied to the K-weighted signals.
    std::atomic<double> downmixCentreDb_{-3.0};
    std::atomic<double> downmixSurroundDb_{-3.0};
    std::atomic<bool> downmixMonoCompensated_{true};
    std::atomic<bool> downmixDirty_{true};
    std::array<double, kMaxChannels> downmixGainA_{};
    std::array<double, kMaxChannels> downmixGainB_{};
    bool downmixActive_ = false;
    std::vector<double> scratch_, downmixA_, downmixB_;
    double downmixEnergy_ = 0.0;
    std::array<double, kShortTermSubBlocks> downmixBlocks_{};
    GatedHistogram downmixHistogram_;

    std::array<double, kSlidingSubBlocks> slidingBlocks_{};

    std::array<double, kShortTermSubBlocks> subBlocks_{};
    int subBlockIndex_ = 0;
    std::uint64_t subBlocksSeen_ = 0;

    GatedHistogram integratedHistogram_;
    GatedHistogram rangeHistogram_;

    Readings readings_;
    StepListener* listener_ = nullptr;
};

} // namespace loudness
