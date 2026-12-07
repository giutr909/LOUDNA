// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "../media/MediaPool.h"
#include "Radar.h"
#include "Views.h"
#include "Widgets.h"

namespace lm::ui {

juce::String statusText(media::Status status, double progress);

/// Media pool: list of files with status (pending / analysing / analysed /
/// failed), toolbar to add, remove, clear and re-analyse.
class MediaPoolView final : public juce::Component,
                            private juce::ListBoxModel,
                            private juce::ChangeListener {
public:
    explicit MediaPoolView(media::MediaPool& pool);
    ~MediaPoolView() override;

    std::function<void(int itemId)> onSelectionChanged;
    std::function<void()> onAddFiles;

    [[nodiscard]] int selectedId() const noexcept { return selectedId_; }
    void setStandard(const loudness::LoudnessStandard& standard);
    void retranslate();

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    juce::String getTooltipForRow(int row) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void deleteKeyPressed(int lastRowSelected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;
    void backgroundClicked(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    media::MediaPool& pool_;
    std::vector<media::ItemPtr> items_;
    loudness::LoudnessStandard standard_;
    int selectedId_ = 0;

    juce::ListBox list_;
    IconButton addButton_{Icon::Plus};
    IconButton removeButton_{Icon::Trash};
    IconButton analyseButton_{Icon::Refresh};
    IconButton pauseButton_{Icon::Pause};
    IconButton clearButton_{Icon::Clear};
    juce::String summary_;
    void showAnalyseMenu();
    /// Right-click menu: add, remove, analyse, pause / resume, stop, clear.
    void showContextMenu();
    void runAction(int action);
    void confirmClear();
    void updatePauseButton();
};

/// Monitoring switch (speaker) and volume slider, used in live and file mode.
class MonitorControl final : public juce::Component {
public:
    MonitorControl();
    std::function<void(bool on)> onMonitorChanged;
    std::function<void(float gain)> onVolumeChanged;
    void setState(bool on, float gain);
    void retranslate();
    void resized() override;

private:
    IconButton button_{Icon::SpeakerOff};
    juce::Slider volume_;
};

/// Playback controls of the selected file: play / pause, stop (back to the
/// whole-file results), position, monitoring and volume.
class TransportBar final : public juce::Component {
public:
    TransportBar();
    std::function<void()> onPlayPause;
    std::function<void()> onStop;
    void setState(bool playing, double position, double duration, bool cursorActive, bool enabled);
    void retranslate();
    [[nodiscard]] MonitorControl& monitor() noexcept { return monitor_; }
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    IconButton play_{Icon::Play};
    IconButton stop_{Icon::Stop};
    MonitorControl monitor_;
    juce::String timeText_;
    bool cursorActive_ = false;
};

/// Mini timeline: video thumbnails (or a note symbol and the file format for
/// audio files), waveform, short-term / momentary loudness and target. Shows
/// the part analysed so far while the analysis runs; click or drag to move
/// the playback cursor.
class TimelineView final : public juce::Component {
public:
    void setItem(media::ItemPtr item, const loudness::LoudnessStandard& standard);
    void setPlayhead(double seconds, bool visible);
    std::function<void(double seconds)> onSeek;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void resized() override;

private:
    [[nodiscard]] double durationOf() const;
    [[nodiscard]] double timeAt(float x) const;
    media::ItemPtr item_;
    loudness::LoudnessStandard standard_;
    juce::Rectangle<float> waveArea_;
    float hoverX_ = -1.0f;
    double playhead_ = 0.0;
    bool playheadVisible_ = false;
};

/// Details of the selected file: header, main display (radar or the view the
/// user chose), readouts, true-peak meters, correlation and stereo image,
/// transport and the mini timeline. With a playback cursor the displays and
/// readouts show the file up to that moment; while the file plays the peak,
/// correlation and stereo-image meters follow the audio being played.
class FileDetailView final : public juce::Component, public juce::SettableTooltipClient {
public:
    FileDetailView();

    void setItem(media::ItemPtr item, const loudness::LoudnessStandard& standard);
    void setStandard(const loudness::LoudnessStandard& standard);
    /// Re-applies the display options (radar scale, peak hold, units...).
    void applyMeterOptions();
    void setMainView(MainView view);
    void setCursor(double seconds, bool active);
    void pushAnalyzer(const float* left, const float* right, int frames, double sampleRate);
    void tick(double elapsedSeconds);
    void retranslate();
    void paint(juce::Graphics& g) override;
    void resized() override;

    [[nodiscard]] TransportBar& transport() noexcept { return transport_; }
    [[nodiscard]] TimelineView& timeline() noexcept { return timeline_; }
    [[nodiscard]] media::ItemPtr item() const { return item_; }

    /// Called when the user picks another audio stream of the file.
    std::function<void(int itemId, int stream)> onAudioStreamChanged;

private:
    void refresh();
    void updateStreamBox();
    void updateVisibility();
    void setPeakChannels(const juce::StringArray& labels);
    void showFileMeters();
    void exportFile();
    [[nodiscard]] juce::Component* mainComponent();

    media::ItemPtr item_;
    loudness::LoudnessStandard standard_;
    MainView mainView_ = MainView::Radar;
    Radar radar_;
    HistoryView history_;
    BarsView bars_;
    HistogramView histogram_;
    SpectrumView spectrum_;
    VectorscopeView vectorscope_;
    ReadoutColumn readouts_;
    SegmentedPeakMeter peaks_;
    CorrelationMeter correlation_;
    BalanceMeter balance_;
    loudness::LoudnessMeter playMeter_; ///< stereo meter on the audio being played
    double playMeterRate_ = 0.0;
    double sinceAudio_ = 1.0e9;         ///< seconds since playback audio arrived
    juce::StringArray peakLabels_;
    TimelineView timeline_;
    TransportBar transport_;
    ListComboBox streamBox_;
    IconButton exportButton_{Icon::Export};
    std::unique_ptr<juce::FileChooser> exportChooser_;
    const media::Item* shownItem_ = nullptr;
    int cursorStep_ = -1;
    int shownCursor_ = -2;
    int shownMeterCursor_ = -2; // cursor of the peak values shown when not playing
};

} // namespace lm::ui
