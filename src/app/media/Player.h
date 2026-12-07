// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "Ffmpeg.h"

#include <atomic>
#include <mutex>
#include <vector>

namespace lm::media {

/// Plays a media file (stereo downmix at the output sample rate) so the user
/// can listen to it and follow the analysis at the playback position.
///
/// A decoder thread (FFmpeg when available, built-in decoders otherwise)
/// fills a lock-free ring buffer; the audio thread only reads from it.
/// Seeking restarts the decoder at the new position.
///
/// Threads: load / unload / play / pause / seek / setOutputSampleRate on the
/// message thread; render() on the audio thread; position() anywhere.
class Player final : private juce::Thread {
public:
    Player();
    ~Player() override;

    void setOutputSampleRate(double sampleRate);

    void load(const juce::File& file, const ffmpeg::Tools& tools, int audioStream, double durationSeconds);
    void unload();
    [[nodiscard]] juce::File file() const;
    [[nodiscard]] int audioStream() const;
    [[nodiscard]] bool isLoaded() const noexcept { return loaded_.load(); }

    void play();
    void pause();
    void seek(double seconds);
    [[nodiscard]] bool isPlaying() const noexcept { return playing_.load(); }
    [[nodiscard]] double position() const noexcept;
    [[nodiscard]] double duration() const noexcept { return duration_.load(); }

    /// Audio thread: writes `frames` samples to left/right (silence when
    /// stopped or starved). Returns true when audio was produced.
    bool render(float* left, float* right, int frames) noexcept;

private:
    void run() override;
    void restartDecoder(double seconds);
    bool decodeWithFfmpeg(const juce::File& file, const ffmpeg::Tools& tools, int stream, double start, double rate,
                          int generation);
    bool decodeBuiltIn(const juce::File& file, double start, double rate, int generation);
    /// Pushes stereo frames into the ring, waiting while it is full. False
    /// when the request changed or the thread must exit.
    bool push(const float* left, const float* right, int frames, int generation);

    static constexpr int kCapacity = 1 << 17; // ~2.7 s at 48 kHz

    juce::AbstractFifo fifo_{kCapacity};
    std::vector<float> ringL_, ringR_;

    mutable std::mutex sourceMutex_; // file / tools / stream (message + decoder threads)
    juce::File file_;
    ffmpeg::Tools tools_;
    int stream_ = 0;

    std::atomic<bool> loaded_{false};
    std::atomic<bool> playing_{false};
    std::atomic<double> duration_{0.0};
    std::atomic<double> outputRate_{48000.0};

    // Seek protocol: the message thread bumps requestGeneration_; the decoder
    // thread sets flushing_, waits until the audio thread is out of render(),
    // resets the ring and the position, then decodes from the new position.
    std::atomic<int> requestGeneration_{0};
    std::atomic<int> appliedGeneration_{-1}; ///< last generation whose position is in basePosition_
    std::atomic<double> requestPosition_{0.0};
    std::atomic<bool> flushing_{false};
    std::atomic<bool> inRender_{false};
    std::atomic<bool> decoderDone_{false};
    std::atomic<double> basePosition_{0.0};
    std::atomic<std::int64_t> framesPlayed_{0};
    juce::WaitableEvent wake_;
};

} // namespace lm::media
