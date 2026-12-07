// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Widgets.h"
#include "loudness/Standards.hpp"

#include <array>
#include <optional>
#include <vector>

namespace lm::ui {

/// How loudness values are shown. LUFS and LKFS are the same quantity
/// (EBU / ITU naming); "LU" shows every loudness relative to the target.
enum class LoudnessUnit { Lufs = 0, Lkfs, Relative };

/// Values that can be placed in the readout column.
enum class ReadoutId {
    None = 0,
    Program,        ///< integrated loudness
    TruePeakMax,
    LoudnessMax,    ///< maximum short-term or momentary loudness (MeterOptions::loudnessMaxMomentary)
    LoudnessRange,
    PeakToLoudness, ///< PLR: true-peak max minus integrated
    ShortTerm,
    Momentary,
    Sliding,        ///< 10 s sliding loudness
    Downmix,        ///< stereo / mono downmix minus source (short-term)
    SuggestedGain,  ///< target minus integrated
    OversUnders     ///< short-term above the upper / below the lower limit
};
inline constexpr int kReadoutIdCount = 12;
inline constexpr int kReadoutSlots = 6;

/// When the "Peak" lamp lights.
enum class PeakAlertMode { Standard = 0, Level, Off };

/// Display options shared by the application and every plug-in instance on
/// this computer (stored in AppSettings).
struct MeterOptions {
    LoudnessUnit unit = LoudnessUnit::Lufs;
    double radarResolutionLu = 6.0;  ///< LU between radar rings (3..12)
    double momentaryRangeLu = 18.0;  ///< momentary dial: LU from the target to 3 o'clock (9 or 18)
    bool loudnessMaxMomentary = false;
    std::array<ReadoutId, kReadoutSlots> slots{ReadoutId::Program,       ReadoutId::TruePeakMax,
                                               ReadoutId::LoudnessMax,   ReadoutId::LoudnessRange,
                                               ReadoutId::PeakToLoudness, ReadoutId::ShortTerm};
    PeakAlertMode peakAlert = PeakAlertMode::Standard;
    double peakAlertDbtp = -1.0;
    double peakAlertHoldSeconds = 2.0; ///< lamp stays lit after the last over; < 0 = until reset
    double peakHoldSeconds = 2.0;      ///< peak meter hold; 0 = off, < 0 = until reset
    bool showShortTermLimits = true;   ///< short-term max / min lines on the graphs
    loudness::DownmixSettings downmix;

    // Analysers
    int spectrumBands = 31;            ///< 31 (1/3 octave) or 10 (octave)
    int spectrumBallistics = 1;        ///< 0 slow (1 s), 1 fast (125 ms), 2 impulse (35 ms / 1.5 s)
    bool spectrumAutoTop = false;      ///< top of the scale follows the highest band
    double spectrumTopDb = 0.0;        ///< top of the scale (manual): 0 .. -24 dB
    double spectrumRangeDb = 84.0;     ///< 48, 60, 72, 84 or 96 dB
    bool spectrumPeakHold = true;
    int vectorscopeAutoGain = 2;       ///< 0 off (fixed scale), 1 slow, 2 fast
    double vectorscopeScaleDb = 0.0;   ///< full scale of the fixed scope: 0 .. -24 dBFS
    bool filmChannelOrder = false;     ///< peak meters: L C R Ls Rs LFE instead of the ITU order
    double logIntervalSeconds = 1.0;   ///< live CSV log: 0.1, 1 or 10 s between rows
    juce::String logFolder;            ///< live CSV log folder (empty = Documents/LOUDNA/Logs)

    // File mode
    int maxAnalyses = 2;               ///< files analysed at the same time (1 .. 8)

    // Standalone application window
    bool trayIcon = false;             ///< icon in the notification area
    bool closeToTray = false;          ///< closing the window keeps the application running (implies trayIcon)
};

/// Current options (message thread). Loaded from AppSettings on first use.
const MeterOptions& meterOptions();
/// Stores new options and bumps the generation, so every open editor
/// re-applies them.
void setMeterOptions(const MeterOptions& options);
int meterOptionsGeneration();

// ---- Units -------------------------------------------------------------------
juce::String loudnessUnitName();
/// Loudness in the chosen unit (relative to `target` when the unit is LU).
double displayLoudness(double lufs, double target);
juce::String formatLoudness(double lufs, double target, int decimals = 1);
/// Whole-number scale label in the chosen unit; relative values carry their sign.
juce::String scaleLabel(double lufs, double target);
/// Signed value ("+1.5", "-3.0"); "—" when not available.
juce::String formatSigned(double value, int decimals = 1);

// ---- Standards ---------------------------------------------------------------
inline constexpr const char* kCustomStandardId = "custom";
/// User-defined standard (target, tolerances, limits) stored in AppSettings.
loudness::LoudnessStandard customStandard();
void setCustomStandard(const loudness::LoudnessStandard& standard);
/// Standards saved by the user (Settings > Custom standard), shown in the
/// standard list with the id "user:<name>".
inline constexpr const char* kUserStandardPrefix = "user:";
std::vector<loudness::LoudnessStandard> userStandards();
void setUserStandards(const std::vector<loudness::LoudnessStandard>& standards);
/// JSON form used for storage, import and export.
juce::var standardToVar(const loudness::LoudnessStandard& standard);
std::optional<loudness::LoudnessStandard> standardFromVar(const juce::var& v);
/// Built-in standard with this id, the custom standard, a saved one, or EBU R 128.
loudness::LoudnessStandard resolveStandard(const juce::String& id);

/// Name and reference of a standard in the interface language (the built-in
/// presets are defined in English in the loudness library; names given by the
/// user are shown as they are).
juce::String standardName(const loudness::LoudnessStandard& s);
juce::String standardReference(const loudness::LoudnessStandard& s);
/// Channel layout name in the interface language ("Stereo", "mono", "5.1", ...).
juce::String layoutDisplayName(const juce::String& name);

// ---- Peak alert ---------------------------------------------------------------
std::optional<double> peakAlertLevel(const loudness::LoudnessStandard& standard);

// ---- Overs / unders -------------------------------------------------------------
/// Counts how many times the short-term loudness rises above the standard's
/// upper limit (overs) and falls below its lower limit (unders). A new event
/// is counted once the value has come back 0.5 LU inside the limit.
class LimitCounter {
public:
    void reset() { *this = {}; }
    void add(double shortTermLufs, const loudness::LoudnessStandard& standard);
    [[nodiscard]] int overs() const noexcept { return overs_; }
    [[nodiscard]] int unders() const noexcept { return unders_; }

private:
    int overs_ = 0, unders_ = 0;
    bool above_ = false, below_ = false;
};

// ---- Readouts -------------------------------------------------------------------
juce::String readoutName(ReadoutId id);

struct ReadoutValues {
    double integrated = loudness::Readings::kNaN;
    double truePeakDb = loudness::Readings::kNaN;
    double maxShortTerm = loudness::Readings::kNaN;
    double maxMomentary = loudness::Readings::kNaN;
    double loudnessRange = loudness::Readings::kNaN;
    double shortTerm = loudness::Readings::kNaN;
    double momentary = loudness::Readings::kNaN;
    double sliding = loudness::Readings::kNaN;
    double downmixLu = loudness::Readings::kNaN;
    int overs = -1, unders = -1; ///< -1: not counted
    bool atCursor = false;       ///< file mode: values at the playback cursor
    bool wholeFile = false;      ///< file mode, no cursor: short-term / momentary / sliding hold their maxima,
                                 ///< downmix the programme deviation
};

/// Rows of the readout column for the slots chosen in the options.
std::vector<ReadoutColumn::Row> buildReadouts(const ReadoutValues& values, const loudness::LoudnessStandard& standard);

} // namespace lm::ui
