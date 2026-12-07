// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "loudness/Standards.hpp"
#include "media/MediaPool.h"

#include <memory>

namespace lm::report {

/// Folder for logs and reports: Documents/LOUDNA.
juce::File defaultFolder();
/// Folder of the live measurement logs: the one chosen in the settings, or
/// defaultFolder()/Logs.
juce::File logFolder();

/// Every 100 ms step of an analysed file as CSV (machine-readable: '.' as the
/// decimal separator, ',' between fields, header in English).
bool writeStepsCsv(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard);

/// Printable HTML report of an analysed file: format, readings, compliance
/// with the standard, loudness graph, overs / unders. Open it in a browser and
/// print it to PDF if needed. Nothing is loaded from the network.
bool writeHtmlReport(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard);

/// Structured analysis data (JSON, UTF-8): file, standard, readings,
/// compliance verdicts, overs / unders and, optionally, every 100 ms step.
/// Keys are stable English identifiers; numbers use '.'; null = not available.
bool writeJson(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard,
               bool includeSteps = true);

/// Live measurement log (CSV), one row per interval of measured time.
class LiveLogger {
public:
    ~LiveLogger();
    /// Opens a new file in `folder` (created if needed). Returns false on error.
    bool start(const juce::File& folder, const juce::String& standardName, double intervalSeconds);
    void stop();
    [[nodiscard]] bool isRunning() const noexcept { return stream_ != nullptr; }
    [[nodiscard]] juce::File file() const { return file_; }
    /// Called with every reading received; writes a row when an interval has passed.
    void add(const loudness::Readings& r, int overs, int unders);
    /// The measurement was reset: the next rows start from zero again.
    void measurementReset();

private:
    std::unique_ptr<juce::FileOutputStream> stream_;
    juce::File file_;
    double interval_ = 1.0;
    double nextRow_ = 0.0;
    int rowsSinceFlush_ = 0;
};

} // namespace lm::report
