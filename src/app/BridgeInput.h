// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "PluginProcessor.h"
#include "lmbridge/AudioBridge.hpp"

#include <atomic>
#include <vector>

namespace lm {

/// Measurement layout of a bridge stream (OBS speaker order).
loudness::ChannelLayout bridgeLayout(lmbridge::SpeakerLayout layout, std::uint32_t channels);

/// Live input from the local audio bridge (the OBS Studio filter). Reads the
/// selected source on a background thread and feeds the processor. If the
/// source disappears (OBS closed, filter removed) it waits and reconnects to
/// a source with the same name.
class BridgeInput final : private juce::Thread {
public:
    enum class State { Off, Waiting, Connected };

    explicit BridgeInput(MeterProcessor& processor);
    ~BridgeInput() override;

    /// Sources currently offered by OBS filters (message thread).
    [[nodiscard]] std::vector<lmbridge::SourceInfo> sources();

    /// Starts measuring the source with this name (message thread).
    void start(const juce::String& sourceName);
    /// Returns to the audio device (message thread).
    void stop();

    [[nodiscard]] bool isRunning() const noexcept { return isThreadRunning(); }
    [[nodiscard]] State state() const noexcept { return state_.load(); }
    [[nodiscard]] juce::String sourceName() const;
    [[nodiscard]] std::uint64_t overruns() const noexcept { return overruns_.load(); }

private:
    void run() override;
    bool connect(lmbridge::Reader& reader);

    MeterProcessor& processor_;
    lmbridge::Reader listing_; // message thread only
    mutable juce::CriticalSection nameLock_;
    juce::String sourceName_;
    std::atomic<State> state_{State::Off};
    std::atomic<std::uint64_t> overruns_{0};
};

} // namespace lm
