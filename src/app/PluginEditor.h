// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "BridgeInput.h"
#include "LoopbackInput.h"
#include "PluginProcessor.h"
#include "Reports.h"
#include "media/MediaPool.h"
#include "ui/FileViews.h"
#include "ui/MeterOptions.h"
#include "ui/Radar.h"
#include "ui/Theme.h"
#include "ui/Views.h"
#include "ui/Widgets.h"

namespace lm {

/// Input selector: asks for a fresh list just before it opens (onBeforePopup:
/// new drivers or devices appear immediately) and reports the chosen item at
/// once (onItemChosen), so a list refresh that happens before an asynchronous
/// change notification can never undo the choice.
using RefreshingComboBox = ui::ListComboBox;

/// Main window. Two modes:
///  - Live: measures the audio input (any device of any driver type found on
///    the system, or an OBS source, in the standalone application; the host
///    track in a plug-in) with the main display chosen by the user, readouts,
///    true-peak meters, correlation and stereo image.
///  - File (standalone only): media pool, analysis of audio/video files,
///    playback with a cursor that replays the analysis.
class MeterEditor final : public juce::AudioProcessorEditor,
                          public juce::FileDragAndDropTarget,
                          private juce::ChangeListener,
                          private juce::Timer {
public:
    explicit MeterEditor(MeterProcessor& processor);
    ~MeterEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    /// Programmatic control (used by the UI snapshot tool).
    void showLiveMode() { setMode(Mode::Live); }
    void showFileMode() { setMode(Mode::File); }
    void addFiles(const juce::Array<juce::File>& files) { pool_.addFiles(files); }
    void setFfmpegTools(const ffmpeg::Tools& tools);
    void useObsInput(const juce::String& sourceName) { selectInput(sourceName); }
    [[nodiscard]] bool fileAnalysisBusy() const;
    void showMainView(ui::MainView view) { setMainView(view); }
    void openStandardList() { standardBox_.showPopup(); }
    void closeLists() { standardBox_.dismissList(); }
    void seekFile(double seconds) { seekTo(seconds); }
    void playFile() { playPause(); }
    void useLoopbackInput(const juce::String& outputName) { selectLoopback(outputName); }
    /// Writes the report, the CSV and the JSON data of every analysed file into `folder`.
    void exportReports(const juce::File& folder) const
    {
        for (const auto& item : pool_.snapshot())
            if (item->status == media::Status::Analysed) {
                report::writeHtmlReport(folder.getChildFile(item->file.getFileNameWithoutExtension() + "-report.html"), *item, standard_);
                report::writeStepsCsv(folder.getChildFile(item->file.getFileNameWithoutExtension() + ".csv"), *item, standard_);
                report::writeJson(folder.getChildFile(item->file.getFileNameWithoutExtension() + ".json"), *item, standard_, true);
            }
    }

private:
    enum class Mode { Live, File };

    struct InputChoice {
        bool obs = false;
        juce::String type; ///< device type name (devices)
        juce::String name; ///< device, OBS source or output device name (loopback; empty = default output)
        bool loopback = false;
        bool operator==(const InputChoice& o) const
        {
            return obs == o.obs && loopback == o.loopback && type == o.type && name == o.name;
        }
    };

    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void retranslate();
    void populateStandards();
    void populateViews();
    void applyStandard(const juce::String& id);
    void setMode(Mode mode);
    void setMainView(ui::MainView view);
    void refreshLayout();
    void updateLiveReadouts();
    void resetMeasurement();
    void openSettings();
    void addFilesWithChooser();
    void applyRadarPreferences();
    void applyMeterOptions();
    void refreshFfmpeg();
    void showSelectedFile();
    void refreshInputs(bool rescan);
    void onInputChosen(int itemId);
    void selectInput(const juce::String& obsSourceName); ///< empty = audio device
    void selectDevice(const juce::String& type, const juce::String& name);
    void selectLoopback(const juce::String& outputName); ///< empty = default output
    void clearLiveDisplays();
    void attachDeviceManager();
    void pumpAnalyzer();
    void updateTransport();
    void playPause();
    void stopPlayback();
    void seekTo(double seconds);
    bool loadSelectedIntoPlayer();
    void setMonitor(bool on);
    void setMonitorGain(float gain);
    [[nodiscard]] bool fileModeAvailable() const;
    [[nodiscard]] juce::Component* liveMainComponent();

    MeterProcessor& processor_;
    theme::LookAndFeel lookAndFeel_;
    juce::TooltipWindow tooltips_{this, 600};
    float scale_ = 1.0f;

    // Header
    juce::TextButton liveButton_, fileButton_;
    ui::ListComboBox viewBox_;
    ui::ListComboBox standardBox_;
    RefreshingComboBox inputBox_; ///< live input: devices of every driver type, OBS sources (standalone)
    std::vector<InputChoice> inputChoices_; ///< per inputBox_ item (index = id - 1)
    std::unique_ptr<BridgeInput> bridge_;
    std::unique_ptr<LoopbackInput> loopback_;
    std::vector<LoopbackInput::Endpoint> loopbackOutputs_; ///< refreshed when the list opens
    juce::AudioDeviceManager* listenedManager_ = nullptr;
    double lastInputScanMs_ = 0.0;
    ui::IconButton settingsButton_{ui::Icon::Gear};

    // Live view
    ui::MainView mainView_ = ui::MainView::Radar;
    ui::Radar radar_;
    ui::HistoryView history_;
    ui::BarsView bars_;
    ui::HistogramView histogram_;
    ui::SpectrumView spectrum_;
    ui::VectorscopeView vectorscope_;
    ui::ReadoutColumn readouts_;
    ui::SegmentedPeakMeter peaks_;
    ui::CorrelationMeter correlation_;
    ui::BalanceMeter balance_;

    // File view
    media::MediaPool pool_;
    ui::MediaPoolView poolView_{pool_};
    ui::FileDetailView detail_;
    std::unique_ptr<juce::FileChooser> chooser_;
    int playerItemId_ = 0;
    bool liveMonitorOn_ = false; ///< live input to the outputs (off: no feedback by default)
    bool fileMonitorOn_ = true;  ///< file playback to the outputs
    bool cursorActive_ = false;

    // Footer
    ui::IconButton pauseButton_{ui::Icon::Pause};
    ui::IconButton resetButton_{ui::Icon::Reset};
    juce::TextButton followButton_, resetOnPlayButton_; ///< plug-ins: host transport
    juce::TextButton logButton_;                        ///< live CSV log on / off
    report::LiveLogger logger_;
    ui::MonitorControl liveMonitor_;

    Mode mode_ = Mode::Live;
    loudness::LoudnessStandard standard_;
    loudness::Readings latest_;
    ffmpeg::Tools ffmpegTools_;
    double loudOffsetLu_ = 8.0;
    ui::LimitCounter limits_;     ///< overs / unders since the last reset
    int optionsGeneration_ = -1;
    int autoResets_ = 0;
    double peakLampAge_ = 1.0e9;  ///< seconds since the true peak last exceeded the alert level
    int layoutGeneration_ = -1;
    int lastXruns_ = 0;
    int xrunsSinceOpen_ = 0;
    double lastTickMs_ = 0.0;
    double lastXrunPollMs_ = 0.0;
    juce::String statusText_;
    std::vector<float> analyzerL_, analyzerR_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeterEditor)
};

} // namespace lm
