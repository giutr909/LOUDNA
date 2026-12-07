// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace loudness {

/// Converts a weighted mean-square value to LUFS (ITU-R BS.1770: -0.691 + 10 log10).
[[nodiscard]] inline double energyToLufs(double energy) noexcept
{
    return energy > 0.0 ? -0.691 + 10.0 * std::log10(energy) : -std::numeric_limits<double>::infinity();
}

[[nodiscard]] inline double lufsToEnergy(double lufs) noexcept
{
    return std::pow(10.0, (lufs + 0.691) / 10.0);
}

/// Fixed-memory store of gating-block energies used for programme loudness
/// (BS.1770 two-stage gating) and loudness range (EBU Tech 3342).
///
/// Blocks are binned by loudness at 0.01 LU resolution between the absolute
/// gate (-70 LUFS) and +30 LUFS. Each bin keeps the exact count and energy
/// sum, so results stay within a few thousandths of a LU of an unbinned
/// computation while memory stays constant for measurements of any length
/// (24/7 operation). All methods are real-time safe after construction.
class GatedHistogram {
public:
    static constexpr double kAbsoluteGateLufs = -70.0;
    static constexpr double kMaxLufs = 30.0;
    static constexpr double kResolutionLu = 0.01;

    GatedHistogram();

    void clear() noexcept;

    /// Adds one block; blocks at or below the absolute gate are discarded.
    void add(double energy) noexcept;

    [[nodiscard]] std::uint64_t count() const noexcept { return total_; }

    /// Loudness of the blocks above (ungated mean - relativeGateLu).
    /// For programme loudness use relativeGateLu = 10. NaN when no block passes.
    [[nodiscard]] double gatedLoudness(double relativeGateLu) const noexcept;

    /// Loudness range per EBU Tech 3342 (relative gate 20 LU, 10th to 95th
    /// percentile). NaN when no block passes.
    [[nodiscard]] double loudnessRange() const noexcept;

private:
    [[nodiscard]] std::size_t firstBinAbove(double lufs) const noexcept;
    [[nodiscard]] double binLoudness(std::size_t i) const noexcept;

    std::vector<std::uint64_t> counts_;
    std::vector<double> energies_;
    std::uint64_t total_ = 0;
    double totalEnergy_ = 0.0;
};

} // namespace loudness
