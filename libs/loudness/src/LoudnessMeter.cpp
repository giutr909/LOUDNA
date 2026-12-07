// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/LoudnessMeter.hpp"

#include <algorithm>
#include <cmath>

namespace loudness {

void LoudnessMeter::prepare(double sampleRate, const ChannelLayout& layout, bool enableTruePeak)
{
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
    layout_ = layout;
    numChannels_ = std::min(layout.size(), kMaxChannels);
    truePeakEnabled_ = enableTruePeak;
    subBlockLength_ = std::max(1, static_cast<int>(std::lround(sampleRate_ / 10.0)));

    weights_.fill(0.0);
    const auto w = layout.weights();
    for (std::size_t c = 0; c < numChannels_; ++c) {
        weights_[c] = w[c];
        filters_[c].prepare(sampleRate_);
    }

    // Surround pair for the second correlation meter: the first left / right
    // feeds at ear height between 90 and 150 degrees.
    surroundLeft_ = surroundRight_ = -1;
    for (std::size_t c = 0; c < numChannels_; ++c) {
        const auto& ch = layout.channels()[c];
        if (ch.isLfe || std::fabs(ch.elevationDeg) >= 30.0)
            continue;
        if (surroundLeft_ < 0 && ch.azimuthDeg >= 90.0 && ch.azimuthDeg <= 150.0)
            surroundLeft_ = static_cast<int>(c);
        if (surroundRight_ < 0 && ch.azimuthDeg <= -90.0 && ch.azimuthDeg >= -150.0)
            surroundRight_ = static_cast<int>(c);
    }
    if (surroundLeft_ < 0 || surroundRight_ < 0)
        surroundLeft_ = surroundRight_ = -1;

    const auto maxBlock = static_cast<std::size_t>(subBlockLength_);
    scratch_.assign(maxBlock, 0.0);
    downmixA_.assign(maxBlock, 0.0);
    downmixB_.assign(maxBlock, 0.0);
    downmixDirty_.store(true);
    updateDownmixGains();

    truePeak_.assign(numChannels_, TruePeakDetector{});
    if (truePeakEnabled_)
        for (auto& detector : truePeak_)
            detector.prepare(sampleRate_);

    reset();
}

void LoudnessMeter::reset() noexcept
{
    for (std::size_t c = 0; c < numChannels_; ++c) {
        filters_[c].reset();
        if (truePeakEnabled_)
            truePeak_[c].reset();
    }
    channelEnergy_.fill(0.0);
    stepPeak_.fill(0.0f);
    stepSamplePeak_.fill(0.0f);
    pairLL_ = pairRR_ = pairLR_ = 0.0;
    surLL_ = surRR_ = surLR_ = 0.0;
    downmixEnergy_ = 0.0;
    downmixBlocks_.fill(0.0);
    downmixHistogram_.clear();
    slidingBlocks_.fill(0.0);
    subBlocks_.fill(0.0);
    subBlockIndex_ = 0;
    subBlocksSeen_ = 0;
    subBlockFill_ = 0;
    integratedHistogram_.clear();
    rangeHistogram_.clear();

    readings_ = Readings{};
    readings_.numChannels = static_cast<std::uint32_t>(numChannels_);
}

void LoudnessMeter::setDownmix(const DownmixSettings& settings) noexcept
{
    downmixCentreDb_.store(settings.centreDb);
    downmixSurroundDb_.store(settings.surroundDb);
    downmixMonoCompensated_.store(settings.monoCompensated);
    downmixDirty_.store(true);
}

void LoudnessMeter::updateDownmixGains() noexcept
{
    if (!downmixDirty_.exchange(false))
        return;
    downmixGainA_.fill(0.0);
    downmixGainB_.fill(0.0);
    downmixActive_ = false;
    const auto dbToGain = [](double db) { return std::pow(10.0, db / 20.0); };
    const auto& ch = layout_.channels();
    if (numChannels_ == 2) {
        // Stereo -> mono.
        const double g = downmixMonoCompensated_.load() ? std::sqrt(0.5) : 1.0;
        downmixGainA_[0] = downmixGainA_[1] = g;
        downmixActive_ = true;
    } else if (numChannels_ > 2) {
        // Multichannel -> stereo (Lo / Ro), by position: front feeds at unity,
        // centre feeds with c to both sides, side / rear / height feeds with s.
        const double c = dbToGain(downmixCentreDb_.load());
        const double s = dbToGain(downmixSurroundDb_.load());
        for (std::size_t i = 0; i < numChannels_; ++i) {
            if (ch[i].isLfe)
                continue;
            const double az = ch[i].azimuthDeg;
            const bool front = std::fabs(az) < 80.0 && std::fabs(ch[i].elevationDeg) < 30.0;
            if (std::fabs(az) < 1.0) {
                const double g = front ? c : c * s;
                downmixGainA_[i] = downmixGainB_[i] = g;
            } else {
                const double g = front ? 1.0 : s;
                (az > 0.0 ? downmixGainA_ : downmixGainB_)[i] = g;
            }
        }
        downmixActive_ = true;
    }
}

void LoudnessMeter::process(const float* const* channels, int numChannels, int numSamples) noexcept
{
    const auto active = std::min(numChannels_, static_cast<std::size_t>(std::max(0, numChannels)));
    updateDownmixGains();
    int pos = 0;
    while (pos < numSamples) {
        const int todo = std::min(numSamples - pos, subBlockLength_ - subBlockFill_);
        if (downmixActive_) {
            std::fill(downmixA_.begin(), downmixA_.begin() + todo, 0.0);
            std::fill(downmixB_.begin(), downmixB_.begin() + todo, 0.0);
        }

        for (std::size_t c = 0; c < active; ++c) {
            const float* in = channels[c];
            if (in == nullptr)
                continue;
            auto& filter = filters_[c];
            double energy = 0.0;
            float peak = stepPeak_[c];
            float samplePeak = stepSamplePeak_[c];

            if (truePeakEnabled_) {
                auto& detector = truePeak_[c];
                for (int i = 0; i < todo; ++i) {
                    const float x = in[pos + i];
                    const double y = filter.process(x);
                    scratch_[static_cast<std::size_t>(i)] = y;
                    energy += y * y;
                    samplePeak = std::max(samplePeak, std::fabs(x));
                    peak = std::max(peak, detector.process(x));
                }
            } else {
                for (int i = 0; i < todo; ++i) {
                    const float x = in[pos + i];
                    const double y = filter.process(x);
                    scratch_[static_cast<std::size_t>(i)] = y;
                    energy += y * y;
                    samplePeak = std::max(samplePeak, std::fabs(x));
                }
                peak = samplePeak;
            }

            channelEnergy_[c] += energy;
            stepPeak_[c] = peak;
            stepSamplePeak_[c] = samplePeak;

            // Downmix of the K-weighted signals (the filter is linear, so this
            // equals K-weighting the downmix).
            if (downmixActive_) {
                const double ga = downmixGainA_[c], gb = downmixGainB_[c];
                if (ga != 0.0)
                    for (int i = 0; i < todo; ++i)
                        downmixA_[static_cast<std::size_t>(i)] += ga * scratch_[static_cast<std::size_t>(i)];
                if (gb != 0.0)
                    for (int i = 0; i < todo; ++i)
                        downmixB_[static_cast<std::size_t>(i)] += gb * scratch_[static_cast<std::size_t>(i)];
            }
        }
        if (downmixActive_) {
            double e = 0.0;
            for (int i = 0; i < todo; ++i)
                e += downmixA_[static_cast<std::size_t>(i)] * downmixA_[static_cast<std::size_t>(i)] +
                     downmixB_[static_cast<std::size_t>(i)] * downmixB_[static_cast<std::size_t>(i)];
            downmixEnergy_ += e;
        }

        if (surroundLeft_ >= 0 && static_cast<std::size_t>(surroundRight_) < active &&
            static_cast<std::size_t>(surroundLeft_) < active && channels[surroundLeft_] != nullptr &&
            channels[surroundRight_] != nullptr) {
            const float* l = channels[surroundLeft_] + pos;
            const float* r = channels[surroundRight_] + pos;
            double ll = 0.0, rr = 0.0, lr = 0.0;
            for (int i = 0; i < todo; ++i) {
                ll += static_cast<double>(l[i]) * l[i];
                rr += static_cast<double>(r[i]) * r[i];
                lr += static_cast<double>(l[i]) * r[i];
            }
            surLL_ += ll;
            surRR_ += rr;
            surLR_ += lr;
        }

        if (active >= 2 && channels[0] != nullptr && channels[1] != nullptr) {
            const float* l = channels[0] + pos;
            const float* r = channels[1] + pos;
            double ll = 0.0, rr = 0.0, lr = 0.0;
            for (int i = 0; i < todo; ++i) {
                ll += static_cast<double>(l[i]) * l[i];
                rr += static_cast<double>(r[i]) * r[i];
                lr += static_cast<double>(l[i]) * r[i];
            }
            pairLL_ += ll;
            pairRR_ += rr;
            pairLR_ += lr;
        }

        subBlockFill_ += todo;
        pos += todo;
        if (subBlockFill_ >= subBlockLength_)
            finishSubBlock();
    }
}

void LoudnessMeter::finishSubBlock() noexcept
{
    double weighted = 0.0;
    for (std::size_t c = 0; c < numChannels_; ++c) {
        weighted += weights_[c] * channelEnergy_[c];
        channelEnergy_[c] = 0.0;
    }
    weighted /= static_cast<double>(subBlockLength_);
    subBlockFill_ = 0;

    subBlocks_[static_cast<std::size_t>(subBlockIndex_)] = weighted;
    downmixBlocks_[static_cast<std::size_t>(subBlockIndex_)] = downmixEnergy_ / static_cast<double>(subBlockLength_);
    downmixEnergy_ = 0.0;
    slidingBlocks_[static_cast<std::size_t>(subBlocksSeen_ % kSlidingSubBlocks)] = weighted;
    subBlockIndex_ = (subBlockIndex_ + 1) % kShortTermSubBlocks;
    ++subBlocksSeen_;

    // Momentary: mean of the last 4 sub-blocks; short-term: mean of all 30.
    // Before a window is full the missing part counts as silence.
    double momentary = 0.0;
    for (int k = 1; k <= kMomentarySubBlocks; ++k)
        momentary += subBlocks_[static_cast<std::size_t>((subBlockIndex_ - k + kShortTermSubBlocks) % kShortTermSubBlocks)];
    momentary /= kMomentarySubBlocks;

    double shortTerm = 0.0;
    for (double e : subBlocks_)
        shortTerm += e;
    shortTerm /= kShortTermSubBlocks;

    // Gating blocks: 400 ms with 75 % overlap (BS.1770), and short-term
    // values at 10 Hz for loudness range (Tech 3342).
    double downmixMomentary = 0.0, downmixShort = 0.0;
    for (int k = 1; k <= kMomentarySubBlocks; ++k)
        downmixMomentary += downmixBlocks_[static_cast<std::size_t>((subBlockIndex_ - k + kShortTermSubBlocks) % kShortTermSubBlocks)];
    downmixMomentary /= kMomentarySubBlocks;
    for (double e : downmixBlocks_)
        downmixShort += e;
    downmixShort /= kShortTermSubBlocks;

    double sliding = 0.0;
    for (double e : slidingBlocks_)
        sliding += e;
    sliding /= kSlidingSubBlocks;

    if (subBlocksSeen_ >= kMomentarySubBlocks) {
        integratedHistogram_.add(momentary);
        if (downmixActive_)
            downmixHistogram_.add(downmixMomentary);
    }
    if (subBlocksSeen_ >= kShortTermSubBlocks)
        rangeHistogram_.add(shortTerm);

    auto& r = readings_;
    r.momentaryLufs = energyToLufs(momentary);
    r.shortTermLufs = energyToLufs(shortTerm);
    r.maxMomentaryLufs = std::max(r.maxMomentaryLufs, r.momentaryLufs);
    if (subBlocksSeen_ >= kShortTermSubBlocks)
        r.maxShortTermLufs = std::max(r.maxShortTermLufs, r.shortTermLufs);
    r.integratedLufs = integratedHistogram_.gatedLoudness(10.0);
    r.loudnessRangeLu = rangeHistogram_.loudnessRange();
    r.slidingLufs = energyToLufs(sliding);
    if (subBlocksSeen_ >= kSlidingSubBlocks)
        r.maxSlidingLufs = std::max(r.maxSlidingLufs, r.slidingLufs);

    if (downmixActive_) {
        const double source = r.shortTermLufs;
        const double down = energyToLufs(downmixShort);
        r.downmixShortTermLu = std::isfinite(source) && std::isfinite(down) && subBlocksSeen_ >= kShortTermSubBlocks
                                   ? down - source
                                   : Readings::kNaN;
        const double downProgramme = downmixHistogram_.gatedLoudness(10.0);
        r.downmixProgramLu = std::isfinite(r.integratedLufs) && std::isfinite(downProgramme)
                                 ? downProgramme - r.integratedLufs
                                 : Readings::kNaN;
    } else {
        r.downmixShortTermLu = r.downmixProgramLu = Readings::kNaN;
    }

    for (std::size_t c = 0; c < numChannels_; ++c) {
        r.channelTruePeak[c] = stepPeak_[c];
        r.channelTruePeakMax[c] = std::max(r.channelTruePeakMax[c], stepPeak_[c]);
        r.truePeakMax = std::max(r.truePeakMax, stepPeak_[c]);
        r.channelSamplePeakMax[c] = std::max(r.channelSamplePeakMax[c], stepSamplePeak_[c]);
        r.samplePeakMax = std::max(r.samplePeakMax, stepSamplePeak_[c]);
        stepPeak_[c] = 0.0f;
        stepSamplePeak_[c] = 0.0f;
    }

    // Stereo image of the first pair over this 100 ms step.
    if (numChannels_ >= 2 && pairLL_ + pairRR_ > 1.0e-12) {
        const double denom = std::sqrt(pairLL_ * pairRR_);
        r.correlation = denom > 1.0e-15 ? static_cast<float>(std::clamp(pairLR_ / denom, -1.0, 1.0)) : 0.0f;
        r.balance = static_cast<float>((pairLL_ - pairRR_) / (pairLL_ + pairRR_));
        const double mid = 0.25 * (pairLL_ + pairRR_ + 2.0 * pairLR_);
        const double side = 0.25 * (pairLL_ + pairRR_ - 2.0 * pairLR_);
        r.midRatio = static_cast<float>(mid / std::max(1.0e-15, mid + side));
    } else {
        r.correlation = std::numeric_limits<float>::quiet_NaN();
        r.balance = 0.0f;
        r.midRatio = 0.5f;
    }
    pairLL_ = pairRR_ = pairLR_ = 0.0;

    if (surroundLeft_ >= 0 && surLL_ + surRR_ > 1.0e-12) {
        const double denom = std::sqrt(surLL_ * surRR_);
        r.surroundCorrelation = denom > 1.0e-15 ? static_cast<float>(std::clamp(surLR_ / denom, -1.0, 1.0)) : 0.0f;
    } else {
        r.surroundCorrelation = std::numeric_limits<float>::quiet_NaN();
    }
    surLL_ = surRR_ = surLR_ = 0.0;

    r.step = subBlocksSeen_;
    r.measuredSeconds = static_cast<double>(subBlocksSeen_) * subBlockLength_ / sampleRate_;

    if (listener_ != nullptr)
        listener_->onMeterStep(r);
}

} // namespace loudness
