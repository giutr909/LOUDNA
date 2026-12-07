// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../media/MediaAnalysis.h"
#include "loudness/Standards.hpp"

#include <optional>
#include <vector>

namespace lm::ui {

/// Circular loudness history.
///
/// - The sweep turns clockwise from 12 o'clock; each revolution covers a
///   configurable time span (live) or the whole file (file mode).
/// - The radius of each slice is the short-term loudness relative to the
///   target; slices are coloured in bands (below / around / above target).
/// - The outer dial shows momentary loudness (target at 12 o'clock, 5 deg/LU).
/// - Lamps: "Peak" (true peak over the limit) and "Loud" (momentary above
///   target + threshold).
///
/// Slices are rendered into a cached image and only new slices are drawn,
/// so the cost per frame stays constant whatever the history length.
class Radar final : public juce::Component {
public:
    Radar();

    void setStandard(const loudness::LoudnessStandard& standard);
    void setCaption(juce::String caption);
    /// Ring spacing (LU between rings, 3..12: the data area spans 8 rings) and
    /// momentary dial range (LU from the target at 12 o'clock to 3 o'clock).
    void setScale(double ringLu, double momentaryRangeLu);
    /// Short-term limits drawn as rings (empty = none).
    void setShortTermLimits(std::optional<double> maxLufs, std::optional<double> minLufs);

    // Live mode
    void setRevolutionSeconds(double seconds);
    void pushShortTerm(double lufs);
    void setMomentary(double lufs);
    void setElapsed(double seconds);
    void setLamps(bool peak, bool loud);
    void clear();

    // File mode: whole file on one revolution. `cursorStep` >= 0 shows the
    // file only up to that 100 ms step (playback / seek position); steps not
    // analysed yet (partial result) leave the rest of the ring empty.
    void showFile(const std::vector<media::Step>& steps, double durationSeconds, double maxMomentary,
                  int cursorStep = -1);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Geometry {
        juce::Point<float> centre;
        float hole = 0, data = 0, dial = 0;
    };

    [[nodiscard]] Geometry geometry() const;
    [[nodiscard]] float radiusFor(double lufs, const Geometry& geo) const;
    void rebuildLayer();
    void drawSlot(juce::Graphics& g, int slot, const Geometry& geo) const;
    void eraseSlot(juce::Graphics& g, int slot, const Geometry& geo) const;
    void setSlotCount(int slots);

    [[nodiscard]] float dialAngle(double rel) const;

    double ringLu_ = 6.0;
    double minRel_ = -36.0; // at the inner hole (6 rings below the target)
    double maxRel_ = 12.0;  // at the outer data radius (2 rings above)
    double dialMinRel_ = -36.0, dialMaxRel_ = 24.0;
    double dialRadPerLu_ = juce::MathConstants<double>::pi / 36.0;
    double dialLabelStep_ = 6.0;
    std::optional<double> limitMax_, limitMin_;

    loudness::LoudnessStandard standard_;
    juce::String caption_;
    bool fileMode_ = false;

    double revolutionSeconds_ = 300.0;
    int slots_ = 720;
    std::vector<float> slotValues_; // short-term LUFS per slot (max), -inf = empty
    std::int64_t stepCounter_ = 0;
    int currentSlot_ = 0;

    double momentary_ = -1000.0;
    double maxMomentary_ = -1000.0;
    double elapsed_ = 0.0;
    bool peakLamp_ = false;
    bool loudLamp_ = false;

    const media::Step* fileData_ = nullptr; // identity of the data shown (skip identical updates)
    size_t fileSize_ = 0;
    int fileLimit_ = -1;
    double fileDuration_ = 0.0;

    juce::Image layer_;
    std::vector<int> dirtySlots_;
    bool layerValid_ = false;
};

} // namespace lm::ui
