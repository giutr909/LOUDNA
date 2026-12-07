// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "loudness/LoudnessMeter.hpp"
#include "loudness/Realtime.hpp"
#include "media/Player.h"

#include <atomic>
#include <functional>
#include <mutex>

namespace lm {

struct HistoryPoint {
    float momentaryLufs;
    float shortTermLufs;
    bool shortTermFull; ///< 3 s window complete: the value counts for LRA (EBU Tech 3342)
};

/// Audio processor shared by the standalone application and the plug-ins.
/// Audio passes through unchanged; the processor only measures.
///
/// Threading: processBlock() runs the meter and publishes results through a
/// lock-free triple buffer (readings) and SPSC queue (history). The message
/// thread consumes them with pullReadings() / popHistory().
class MeterProcessor final : public juce::AudioProcessor, private loudness::StepListener {
public:
    MeterProcessor();
    ~MeterProcessor() override;

    // juce::AudioProcessor
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return LM_PRODUCT_NAME; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Interface for the editor (message thread)
    bool pullReadings(loudness::Readings& out) noexcept { return readingsExchange_.read(out); }
    std::optional<HistoryPoint> popHistory() noexcept { return history_.pop(); }

    void requestReset() noexcept { resetRequested_.store(true, std::memory_order_release); }
    void setPaused(bool shouldPause) noexcept { paused_.store(shouldPause, std::memory_order_release); }
    [[nodiscard]] bool isPaused() const noexcept { return paused_.load(std::memory_order_acquire); }

    /// Copy of the layout currently measured, and a counter that changes
    /// whenever it does.
    [[nodiscard]] loudness::ChannelLayout measuredLayout() const;
    [[nodiscard]] int layoutGeneration() const noexcept { return layoutGeneration_.load(); }
    [[nodiscard]] double measuredSampleRate() const noexcept { return sampleRate_.load(); }

    /// Downmix coefficients for the downmix deviation (any thread).
    void setDownmix(const loudness::DownmixSettings& settings) noexcept { meter_.setDownmix(settings); }

    /// Plug-ins: measure only while the host transport plays, and start a new
    /// measurement each time it starts. Stored with the host project.
    void setFollowTransport(bool on) noexcept { followTransport_.store(on); }
    [[nodiscard]] bool followTransport() const noexcept { return followTransport_.load(); }
    void setResetOnPlay(bool on) noexcept { resetOnPlay_.store(on); }
    [[nodiscard]] bool resetOnPlay() const noexcept { return resetOnPlay_.load(); }
    /// -1: the host does not report its transport; 0: stopped; 1: playing.
    [[nodiscard]] int hostTransport() const noexcept { return hostTransport_.load(); }
    /// Changes whenever the measurement was reset by the transport (the editor
    /// clears its graphs).
    [[nodiscard]] int autoResetCount() const noexcept { return autoResets_.load(); }

    [[nodiscard]] juce::String standardId() const;
    void setStandardId(const juce::String& id);

    /// Number of history points dropped because the UI did not keep up
    /// (e.g. editor closed). Not an audio dropout.
    [[nodiscard]] std::uint64_t droppedHistoryPoints() const noexcept { return droppedHistory_.load(); }

    /// Set by the standalone application: returns the audio device's xrun
    /// (buffer under/overrun) count, or -1 when unknown.
    void setXrunSource(std::function<int()> source);
    [[nodiscard]] int xrunCount() const;

    /// External live input (standalone: audio received from the OBS filter
    /// through the local bridge, or captured from an output by loopback). While active, device audio still passes
    /// through but is not measured; processExternal() feeds the meter instead.
    /// begin/end: message thread. processExternal: one non-real-time thread.
    void beginExternalInput();
    void endExternalInput();
    void processExternal(const float* const* channels, int numChannels, int numSamples, double sampleRate,
                         const loudness::ChannelLayout* newLayout, const char* origin = "OBS") noexcept;
    [[nodiscard]] bool externalInputActive() const noexcept { return external_.load(); }

    // ---- Monitoring and playback (standalone) ---------------------------------
    /// What the outputs carry in the standalone application: the live input or
    /// the file player. Plug-ins always pass the audio through unchanged.
    enum class MonitorSource { Live = 0, File = 1 };
    void setMonitorSource(MonitorSource s) noexcept { monitorSource_.store(static_cast<int>(s)); }
    void setMonitorEnabled(bool on) noexcept { monitor_.store(on); }
    [[nodiscard]] bool monitorEnabled() const noexcept { return monitor_.load(); }
    void setMonitorGain(float gain) noexcept { monitorGain_.store(gain); }
    [[nodiscard]] float monitorGain() const noexcept { return monitorGain_.load(); }
    [[nodiscard]] media::Player& player() noexcept { return player_; }

    /// Stereo samples for the spectrum and vectorscope views (live input, or
    /// the file being played in file mode). Message thread.
    int readAnalyzer(float* left, float* right, int maxFrames) noexcept;
    [[nodiscard]] double analyzerSampleRate() const noexcept { return analyzerRate_.load(); }

    /// Set by the standalone application (null in plug-ins).
    void setDeviceManager(juce::AudioDeviceManager* manager) noexcept { deviceManager_ = manager; }
    [[nodiscard]] juce::AudioDeviceManager* deviceManager() const noexcept { return deviceManager_; }

    /// Set by the standalone application: opens the audio device dialog.
    void setAudioSettingsLauncher(std::function<void()> launcher) { audioSettingsLauncher_ = std::move(launcher); }
    [[nodiscard]] const std::function<void()>& audioSettingsLauncher() const { return audioSettingsLauncher_; }

private:
    void onMeterStep(const loudness::Readings& readings) noexcept override;
    void feedAnalyzer(const float* left, const float* right, int frames, double sampleRate) noexcept;
    void renderOutputs(juce::AudioBuffer<float>& buffer) noexcept;
    void prepareMeter(double sampleRate, loudness::ChannelLayout layout, const juce::String& origin);

    loudness::LoudnessMeter meter_;
    loudness::TripleBuffer<loudness::Readings> readingsExchange_;
    loudness::SpscQueue<HistoryPoint, 8192> history_;

    std::atomic<bool> resetRequested_{false};
    std::atomic<bool> paused_{false};
    std::atomic<std::uint64_t> droppedHistory_{0};
    std::atomic<double> sampleRate_{0.0};
    std::atomic<int> layoutGeneration_{0};

    std::atomic<bool> followTransport_{false};
    std::atomic<bool> resetOnPlay_{false};
    std::atomic<int> hostTransport_{-1};
    std::atomic<int> autoResets_{0};
    bool wasPlaying_ = false; // audio thread

    std::atomic<bool> external_{false};
    std::atomic<bool> deviceBusy_{false};
    double deviceSampleRate_ = 0.0;            // message thread
    loudness::ChannelLayout deviceLayout_;      // message thread

    mutable std::mutex layoutMutex_;
    loudness::ChannelLayout layoutForUi_;

    mutable std::mutex xrunMutex_;
    std::function<int()> xrunSource_;

    // Monitoring / playback
    media::Player player_;
    std::atomic<int> monitorSource_{0};
    std::atomic<bool> monitor_{false};
    std::atomic<float> monitorGain_{0.7f};
    std::atomic<float> appliedGain_{0.0f}; // audio thread: smoothed gain
    juce::AudioBuffer<float> playerScratch_;
    juce::AudioDeviceManager* deviceManager_ = nullptr;

    // Analyzer feed (single producer at a time, guarded by analyzerBusy_)
    static constexpr int kAnalyzerCapacity = 1 << 15;
    juce::AbstractFifo analyzerFifo_{kAnalyzerCapacity};
    std::vector<float> analyzerL_, analyzerR_;
    std::atomic<bool> analyzerBusy_{false};
    std::atomic<double> analyzerRate_{48000.0};

    juce::String standardId_; // message thread only
    std::function<void()> audioSettingsLauncher_; // message thread only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeterProcessor)
};

} // namespace lm
