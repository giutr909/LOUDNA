// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/GatedHistogram.hpp"

#include <algorithm>

namespace loudness {

namespace {
constexpr std::size_t kBins = static_cast<std::size_t>(
    (GatedHistogram::kMaxLufs - GatedHistogram::kAbsoluteGateLufs) / GatedHistogram::kResolutionLu + 0.5);
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

GatedHistogram::GatedHistogram() : counts_(kBins, 0), energies_(kBins, 0.0) {}

void GatedHistogram::clear() noexcept
{
    std::fill(counts_.begin(), counts_.end(), 0);
    std::fill(energies_.begin(), energies_.end(), 0.0);
    total_ = 0;
    totalEnergy_ = 0.0;
}

void GatedHistogram::add(double energy) noexcept
{
    const double lufs = energyToLufs(energy);
    if (!(lufs > kAbsoluteGateLufs))
        return;
    const double pos = (lufs - kAbsoluteGateLufs) / kResolutionLu;
    const auto index = std::min(static_cast<std::size_t>(pos), kBins - 1);
    ++counts_[index];
    energies_[index] += energy;
    ++total_;
    totalEnergy_ += energy;
}

double GatedHistogram::binLoudness(std::size_t i) const noexcept
{
    return energyToLufs(energies_[i] / static_cast<double>(counts_[i]));
}

std::size_t GatedHistogram::firstBinAbove(double lufs) const noexcept
{
    if (lufs <= kAbsoluteGateLufs)
        return 0;
    const double pos = (lufs - kAbsoluteGateLufs) / kResolutionLu;
    return std::min(static_cast<std::size_t>(pos), kBins);
}

double GatedHistogram::gatedLoudness(double relativeGateLu) const noexcept
{
    if (total_ == 0)
        return kNaN;
    const double threshold = energyToLufs(totalEnergy_ / static_cast<double>(total_)) - relativeGateLu;

    std::uint64_t n = 0;
    double sum = 0.0;
    for (std::size_t i = firstBinAbove(threshold); i < kBins; ++i) {
        if (counts_[i] == 0)
            continue;
        // The bin containing the threshold is decided on its mean loudness.
        if (binLoudness(i) <= threshold)
            continue;
        n += counts_[i];
        sum += energies_[i];
    }
    return n > 0 ? energyToLufs(sum / static_cast<double>(n)) : kNaN;
}

double GatedHistogram::loudnessRange() const noexcept
{
    if (total_ == 0)
        return kNaN;
    const double threshold = energyToLufs(totalEnergy_ / static_cast<double>(total_)) - 20.0;

    const std::size_t first = firstBinAbove(threshold);
    std::uint64_t n = 0;
    for (std::size_t i = first; i < kBins; ++i)
        if (counts_[i] != 0 && binLoudness(i) > threshold)
            n += counts_[i];
    if (n == 0)
        return kNaN;

    // Percentile ranks as in the EBU Tech 3342 reference algorithm.
    const auto rankLow = static_cast<std::uint64_t>(std::llround(static_cast<double>(n - 1) * 0.10));
    const auto rankHigh = static_cast<std::uint64_t>(std::llround(static_cast<double>(n - 1) * 0.95));

    double low = kNaN;
    double high = kNaN;
    std::uint64_t seen = 0;
    for (std::size_t i = first; i < kBins; ++i) {
        if (counts_[i] == 0 || !(binLoudness(i) > threshold))
            continue;
        const std::uint64_t next = seen + counts_[i];
        if (std::isnan(low) && rankLow < next)
            low = binLoudness(i);
        if (rankHigh < next) {
            high = binLoudness(i);
            break;
        }
        seen = next;
    }
    return high - low;
}

} // namespace loudness
