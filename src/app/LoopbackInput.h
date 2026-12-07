// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "PluginProcessor.h"

#include <atomic>
#include <vector>

namespace lm {

/// Live input that captures what an output device plays (WASAPI loopback,
/// Windows): browsers, players, streaming apps, the whole system mix. Runs on
/// a background thread and feeds the processor like the OBS input. While the
/// output is idle Windows delivers no packets; silence is then fed so the
/// measurement time keeps running. If the device goes away it retries.
class LoopbackInput final : private juce::Thread {
public:
    enum class State { Off, Waiting, Running, Silent };

    struct Endpoint {
        juce::String name; ///< friendly name of the output device
        bool isDefault = false;
    };

    explicit LoopbackInput(MeterProcessor& processor);
    ~LoopbackInput() override;

    /// True where loopback capture exists (Windows).
    [[nodiscard]] static bool supported() noexcept;
    /// Active output devices (message thread).
    [[nodiscard]] static std::vector<Endpoint> endpoints();

    /// Starts capturing the output with this name; empty = the default output,
    /// following it when the user changes the default device (message thread).
    void start(const juce::String& endpointName);
    /// Returns to the audio device (message thread).
    void stop();

    [[nodiscard]] bool isRunning() const noexcept { return isThreadRunning(); }
    [[nodiscard]] State state() const noexcept { return state_.load(); }
    [[nodiscard]] juce::String endpointName() const;

private:
    void run() override;
    bool captureSession(); ///< false: device missing or failed, retry later

    MeterProcessor& processor_;
    mutable juce::CriticalSection nameLock_;
    juce::String endpointName_;
    std::atomic<State> state_{State::Off};
};

} // namespace lm
