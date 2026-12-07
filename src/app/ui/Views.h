// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "../media/MediaPool.h"
#include "loudness/Standards.hpp"

#include <deque>
#include <limits>
#include <vector>

namespace lm::ui {

/// Main display of the meter, chosen by the user.
enum class MainView { Radar = 0, History, Bars, Histogram, Spectrum, Vectorscope };
inline constexpr int kMainViewCount = 6;
juce::String mainViewName(MainView view);
juce::String mainViewDescription(MainView view);

/// Loudness history graph: short-term (bold) and momentary (thin) loudness
/// over time, target line and tolerance band, integrated loudness.
/// Live: scrolls over a time span. File: whole file, cursor optional.
class HistoryView final : public juce::Component {
public:
    void setStandard(const loudness::LoudnessStandard& standard);
    void setSpanSeconds(double seconds);
    void push(float momentary, float shortTerm);
    void setIntegrated(double lufs);
    void clear();
    void setFile(media::ItemPtr item, int cursorStep);
    void paint(juce::Graphics& g) override;

private:
    struct Point {
        float momentary, shortTerm;
    };
    loudness::LoudnessStandard standard_ = *loudness::findStandard("ebu-r128");
    double spanSeconds_ = 300.0;
    std::deque<Point> points_;
    double integrated_ = std::numeric_limits<double>::quiet_NaN();
    media::ItemPtr item_;
    int cursorStep_ = -1;
};

/// Vertical bar meters: momentary, short-term and integrated loudness on a
/// common scale, plus the maximum true peak on its own scale.
class BarsView final : public juce::Component {
public:
    void setStandard(const loudness::LoudnessStandard& standard);
    void setValues(double momentary, double shortTerm, double integrated, double loudnessRange, double truePeakDb);
    void paint(juce::Graphics& g) override;

private:
    loudness::LoudnessStandard standard_ = *loudness::findStandard("ebu-r128");
    double m_ = -1000.0, s_ = -1000.0, i_ = std::numeric_limits<double>::quiet_NaN();
    double lra_ = std::numeric_limits<double>::quiet_NaN(), tp_ = -1000.0;
};

/// Loudness distribution: share of time spent at each short-term loudness
/// (1 LU classes), the loudness-range region and time within tolerance.
class HistogramView final : public juce::Component {
public:
    void setStandard(const loudness::LoudnessStandard& standard);
    void add(float shortTerm);
    /// LRA shown in the summary: the meter's own value, so the histogram never
    /// disagrees with the readouts (the classes are 1 LU wide).
    void setLoudnessRange(double lu);
    void clear();
    void setFile(media::ItemPtr item, int cursorStep);
    void paint(juce::Graphics& g) override;

private:
    void rebuildFromFile();
    loudness::LoudnessStandard standard_ = *loudness::findStandard("ebu-r128");
    std::vector<double> counts_; // absolute classes from -80 to +5 LUFS, 1 LU each
    double total_ = 0.0;
    double loudnessRange_ = std::numeric_limits<double>::quiet_NaN();
    media::ItemPtr item_;
    int cursorStep_ = -1;
    const media::Step* builtFrom_ = nullptr;
    size_t builtSize_ = 0;
    int builtCursor_ = -2;
};

/// Real-time analyser: 1/3-octave (31) or octave (10) bands, 20 Hz - 20 kHz,
/// of the left/right sum, with slow / fast / impulse ballistics, optional
/// peak hold, manual or automatic scale and a band readout under the mouse.
class SpectrumView final : public juce::Component {
public:
    SpectrumView();
    void push(const float* left, const float* right, int frames, double sampleRate);
    void tick(double elapsedSeconds);
    void reset();
    void setIdleText(juce::String text);
    /// Re-reads the analyser options (MeterOptions).
    void applyOptions();
    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

private:
    void analyse(double sampleRate);
    [[nodiscard]] int bandCount() const noexcept;
    [[nodiscard]] float bandLevel(const std::array<float, 31>& thirds, int band) const;
    [[nodiscard]] juce::String bandName(int band) const;
    static constexpr int kOrder = 12;
    static constexpr int kSize = 1 << kOrder;
    static constexpr int kBands = 31;
    juce::dsp::FFT fft_{kOrder};
    juce::dsp::WindowingFunction<float> window_{kSize, juce::dsp::WindowingFunction<float>::hann, false};
    std::vector<float> fifo_, work_;
    int fifoFill_ = 0;
    int sinceLast_ = 0;
    std::array<float, kBands> current_{}, level_{}, hold_{}, holdAge_{};
    double lastInputMs_ = 0.0;
    juce::String idleText_;
    int bands_ = 31;
    float autoTop_ = 0.0f;
    float hoverX_ = -1.0f;
    juce::Rectangle<float> plot_;
};

/// Vectorscope (goniometer): left/right samples drawn rotated by 45 degrees
/// (mono on the vertical axis, out-of-phase on the horizontal one).
class VectorscopeView final : public juce::Component {
public:
    VectorscopeView();
    void push(const float* left, const float* right, int frames);
    void tick(double elapsedSeconds);
    void reset();
    void setIdleText(juce::String text);
    void paint(juce::Graphics& g) override;

private:
    static constexpr int kPoints = 2048;
    std::vector<float> l_, r_;
    int head_ = 0;
    float gain_ = 1.0f;
    double lastInputMs_ = 0.0;
    juce::String idleText_;
};

} // namespace lm::ui
