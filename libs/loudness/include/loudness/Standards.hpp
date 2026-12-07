// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "loudness/LoudnessMeter.hpp"

#include <optional>
#include <span>
#include <string>

namespace loudness {

/// AudioPlatform / VideoPlatform: delivery or normalisation levels of named
/// streaming services (values from each service's public documentation).
enum class StandardCategory { Broadcast, Streaming, AudioPlatform, VideoPlatform, Music, Cinema, Custom };

/// Delivery target. Optional limits are not checked when empty.
/// Values are taken from the public text of each standard; see
/// docs/STANDARDS.md for the exact source and revision of every preset.
struct LoudnessStandard {
    std::string id;           ///< stable identifier, stored in settings
    std::string name;         ///< display name (not translated: proper names)
    StandardCategory category = StandardCategory::Custom;
    double targetLufs = -23.0;
    double toleranceAboveLu = 1.0; ///< allowed deviation above the target
    double toleranceBelowLu = 1.0; ///< allowed deviation below the target
    std::optional<double> maxTruePeakDbtp;
    std::optional<double> maxLoudnessRangeLu;
    std::optional<double> maxShortTermLufs;
    std::optional<double> maxMomentaryLufs;
    std::string reference;    ///< document the values come from
    /// Lower short-term limit (programme too quiet); counted as "unders", not
    /// part of the compliance verdict. Kept last so the list initialisers stay short.
    std::optional<double> minShortTermLufs;
};

[[nodiscard]] std::span<const LoudnessStandard> builtInStandards();
[[nodiscard]] const LoudnessStandard* findStandard(std::string_view id);

enum class Verdict { NotAvailable, Pass, Warning, Fail };

struct ComplianceReport {
    Verdict integrated = Verdict::NotAvailable;
    Verdict truePeak = Verdict::NotAvailable;
    Verdict loudnessRange = Verdict::NotAvailable;
    Verdict shortTerm = Verdict::NotAvailable;
    Verdict momentary = Verdict::NotAvailable;
    Verdict overall = Verdict::NotAvailable;
};

/// Compares readings with a standard. A value within 0.5 LU / dB of a limit
/// (but still inside it) is reported as Warning. The overall verdict stays
/// NotAvailable until integrated loudness can be computed.
[[nodiscard]] ComplianceReport evaluate(const Readings& readings, const LoudnessStandard& standard) noexcept;

} // namespace loudness
