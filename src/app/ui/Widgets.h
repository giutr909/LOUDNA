// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "loudness/LoudnessMeter.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace lm::ui {

enum class Icon { Gear, Plus, Trash, Clear, Refresh, Pause, Play, Reset, Folder, Stop, Speaker, SpeakerOff, Export };

/// Flat button with a vector icon and optional text.
class IconButton final : public juce::Button {
public:
    IconButton(Icon icon, juce::String text = {});
    void setIcon(Icon icon);
    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    Icon icon_;
};

/// Vertical list of labelled readouts: caption, large value, unit.
class ReadoutColumn final : public juce::Component {
public:
    struct Row {
        juce::String caption;
        juce::String value;
        juce::String unit;
        juce::Colour valueColour;
        juce::Colour markerColour; ///< compliance marker (transparent = none)
    };

    void setRows(std::vector<Row> rows);
    void paint(juce::Graphics& g) override;

private:
    std::vector<Row> rows_;
};

/// Segmented true-peak bar meters, one per channel, with peak hold.
class SegmentedPeakMeter final : public juce::Component {
public:
    void setChannels(const juce::StringArray& labels);
    /// Display order: ITU (as measured: L R C LFE Ls Rs ...) or film (L C R Ls Rs LFE ...).
    void setFilmOrder(bool film);
    void setLimitDbtp(std::optional<double> limit);
    /// Peak hold: seconds before the hold mark falls; 0 = no hold, < 0 = until reset.
    void setHoldSeconds(double seconds) { holdSeconds_ = seconds; }
    void update(const loudness::Readings& readings);
    void tick(double elapsedSeconds);
    void resetHolds();
    void paint(juce::Graphics& g) override;

private:
    struct Channel {
        juce::String label;
        size_t source = 0; ///< index in the measured layout
        double level = -100.0;
        double hold = -100.0;
        double holdAge = 0.0;
        double max = -100.0;
    };
    [[nodiscard]] static float position(double db); // 0 (bottom) .. 1 (top)

    std::vector<Channel> channels_;
    std::optional<double> limit_;
    double holdSeconds_ = 2.0;
    bool filmOrder_ = false;
    juce::StringArray labels_;
};

/// Phase correlation of the first channel pair (-1 .. +1) and, for surround
/// layouts, of the surround pair (Ls/Rs) on a second row.
class CorrelationMeter final : public juce::Component {
public:
    void setValue(float correlation);
    /// Shows the Ls/Rs row (surround layouts); NaN = no signal.
    void setSurround(bool present, float correlation = std::numeric_limits<float>::quiet_NaN());
    [[nodiscard]] bool hasSurroundRow() const noexcept { return surroundPresent_; }
    void paint(juce::Graphics& g) override;

private:
    void paintBar(juce::Graphics& g, juce::Rectangle<float> bar, float value, float smoothed) const;
    float value_ = std::numeric_limits<float>::quiet_NaN();
    float smoothed_ = 0.0f;
    bool surroundPresent_ = false;
    float surround_ = std::numeric_limits<float>::quiet_NaN();
    float surroundSmoothed_ = 0.0f;
};

/// Stereo image triangle: apex follows the L/R balance, its height the
/// mid/side ratio (tall = mono, flat = wide).
class BalanceMeter final : public juce::Component {
public:
    void setValues(float balance, float midRatio, bool valid);
    void paint(juce::Graphics& g) override;

private:
    float balance_ = 0.0f;
    float midRatio_ = 0.5f;
    bool valid_ = false;
};

/// Small round "?" next to a setting: the explanation appears as a tooltip on
/// hover and in a call-out bubble on click.
class HelpBadge final : public juce::Button {
public:
    explicit HelpBadge(juce::String help = {});
    void setHelp(const juce::String& help);
    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;
    void clicked() override;
};

/// Combo box whose list opens in a scrollable panel inside the window: a
/// visible scroll bar when the list is longer than the space, section
/// headings, keyboard (arrows, Return, Escape), rows sized for the interface
/// scale. Replaces the menu-style popup, which only scrolled with the wheel.
class ListComboBox : public juce::ComboBox {
public:
    ListComboBox();
    ~ListComboBox() override;

    /// Called before the list opens (to refresh the items).
    std::function<void()> onBeforePopup;
    /// When set, a chosen item is selected without notification and passed
    /// here; otherwise the box is changed normally (onChange is called).
    std::function<void(int itemId)> onItemChosen;

    [[nodiscard]] bool popupOpen() const noexcept { return popup_ != nullptr; }
    void showPopup() override;
    /// Closes the list (result 0 = nothing chosen). Asynchronous: safe from
    /// inside the list's own mouse and key handlers.
    void closeList(int result);
    /// Closes the list at once, choosing nothing (not from inside the list).
    void dismissList();

private:
    class Popup;
    std::unique_ptr<Popup> popup_;
};

} // namespace lm::ui
