// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>

#include "MediaAnalysis.h"

#include <memory>
#include <vector>

namespace lm::media {

enum class Status { Pending, Analysing, Analysed, Failed, Cancelled };

/// One file of the media pool. Items are immutable snapshots: the worker
/// publishes a new copy on every change, so the UI can hold them safely.
struct Item {
    int id = 0;
    juce::File file;
    Status status = Status::Pending;
    double progress = 0.0;
    int audioStream = 0; ///< audio stream to measure (index among the audio streams)
    int run = 0;         ///< analysis run that produced this copy (0 = not started)
    AnalysisResult result;
    std::vector<juce::Image> thumbnails; ///< video files only
};

using ItemPtr = std::shared_ptr<const Item>;

/// List of files to analyse, processed by up to kMaxWorkers background
/// threads (the number running at once is set with setMaxConcurrent).
/// Analyses can be paused: decoding stops where it is and resumes later.
/// Change notifications are delivered on the message thread.
class MediaPool final : public juce::ChangeBroadcaster {
public:
    static constexpr int kMaxWorkers = 8;

    MediaPool();
    ~MediaPool() override;

    void setTools(const ffmpeg::Tools& tools);
    [[nodiscard]] ffmpeg::Tools tools() const;

    void addFiles(const juce::Array<juce::File>& files);
    void remove(int id);
    void clear();
    void reanalyse(int id);
    /// Queues every file that is not analysed yet (failed, cancelled).
    void analyseAll();
    /// Measures another audio stream of the file (re-analyses it).
    void setAudioStream(int id, int stream);
    void cancelCurrent();

    /// Pause: running analyses stop where they are, no new one starts.
    void setPaused(bool paused);
    [[nodiscard]] bool isPaused() const noexcept { return paused_.load(); }
    /// Number of files analysed at the same time (1 .. kMaxWorkers).
    void setMaxConcurrent(int count);
    [[nodiscard]] int maxConcurrent() const noexcept { return maxConcurrent_.load(); }

    [[nodiscard]] std::vector<ItemPtr> snapshot() const;
    [[nodiscard]] ItemPtr find(int id) const;
    [[nodiscard]] int count(Status status) const;

private:
    class Worker;
    void work(Worker& worker, int index);
    void publish(const std::shared_ptr<Item>& item);
    /// Takes the next pending file (marks it as analysing). Thread-safe.
    std::shared_ptr<Item> claimPending();
    /// False once the run was removed, re-queued, cleared or cancelled.
    [[nodiscard]] bool runIsCurrent(int run) const;

    mutable juce::CriticalSection lock_;
    std::vector<ItemPtr> items_;
    std::vector<int> cancelledRuns_;
    int runCounter_ = 0;
    ffmpeg::Tools tools_;
    int nextId_ = 1;
    std::atomic<bool> paused_{false};
    std::atomic<int> maxConcurrent_{2};
    std::atomic<bool> exiting_{false};
    juce::WaitableEvent wake_; // workers also poll, so a missed signal only delays a start
    std::vector<std::unique_ptr<Worker>> workers_;
};

} // namespace lm::media
