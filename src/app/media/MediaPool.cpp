// SPDX-License-Identifier: AGPL-3.0-or-later
#include "MediaPool.h"

#include "../Log.h"

namespace lm::media {

namespace {
constexpr int kThumbnailCount = 8;
constexpr int kThumbnailWidth = 160;
} // namespace

class MediaPool::Worker final : public juce::Thread {
public:
    Worker(MediaPool& pool, int index) : juce::Thread("Media analysis " + juce::String(index + 1)), pool_(pool), index_(index) {}
    void run() override { pool_.work(*this, index_); }

private:
    MediaPool& pool_;
    int index_;
};

MediaPool::MediaPool()
{
    for (int i = 0; i < kMaxWorkers; ++i) {
        workers_.push_back(std::make_unique<Worker>(*this, i));
        workers_.back()->startThread(juce::Thread::Priority::low);
    }
}

MediaPool::~MediaPool()
{
    exiting_.store(true);
    for (auto& w : workers_)
        w->signalThreadShouldExit();
    wake_.signal();
    for (auto& w : workers_)
        w->stopThread(8000);
}

void MediaPool::setPaused(bool paused)
{
    paused_.store(paused);
    wake_.signal();
    sendChangeMessage();
}

void MediaPool::setMaxConcurrent(int count)
{
    maxConcurrent_.store(juce::jlimit(1, kMaxWorkers, count));
    wake_.signal();
}

bool MediaPool::runIsCurrent(int run) const
{
    const juce::ScopedLock sl(lock_);
    if (std::find(cancelledRuns_.begin(), cancelledRuns_.end(), run) != cancelledRuns_.end())
        return false;
    for (const auto& i : items_)
        if (i->run == run)
            return i->status == Status::Analysing;
    return false; // removed or cleared
}

void MediaPool::setTools(const ffmpeg::Tools& tools)
{
    const juce::ScopedLock sl(lock_);
    tools_ = tools;
}

ffmpeg::Tools MediaPool::tools() const
{
    const juce::ScopedLock sl(lock_);
    return tools_;
}

void MediaPool::addFiles(const juce::Array<juce::File>& files)
{
    {
        const juce::ScopedLock sl(lock_);
        for (const auto& f : files) {
            if (!f.existsAsFile())
                continue;
            auto item = std::make_shared<Item>();
            item->id = nextId_++;
            item->file = f;
            item->result.fileName = f.getFileName();
            items_.push_back(item);
        }
    }
    wake_.signal();
    sendChangeMessage();
}

void MediaPool::remove(int id)
{
    {
        const juce::ScopedLock sl(lock_);
        std::erase_if(items_, [id](const ItemPtr& i) { return i->id == id; });
    }
    sendChangeMessage();
}

void MediaPool::clear()
{
    {
        const juce::ScopedLock sl(lock_);
        items_.clear();
    }
    sendChangeMessage();
}

void MediaPool::reanalyse(int id)
{
    ItemPtr item = find(id);
    setAudioStream(id, item != nullptr ? item->audioStream : 0);
}

void MediaPool::setAudioStream(int id, int stream)
{
    {
        const juce::ScopedLock sl(lock_);
        for (auto& i : items_) {
            if (i->id == id) { // a running analysis stops: its run is no longer current
                auto copy = std::make_shared<Item>();
                copy->id = i->id;
                copy->file = i->file;
                copy->audioStream = juce::jmax(0, stream);
                copy->result.fileName = i->file.getFileName();
                copy->result.audioStreams = i->result.audioStreams; // keep the stream list visible
                i = copy;
            }
        }
    }
    wake_.signal();
    sendChangeMessage();
}

void MediaPool::cancelCurrent()
{
    const juce::ScopedLock sl(lock_);
    for (const auto& i : items_)
        if (i->status == Status::Analysing)
            cancelledRuns_.push_back(i->run);
}

void MediaPool::analyseAll()
{
    std::vector<std::pair<int, int>> ids;
    {
        const juce::ScopedLock sl(lock_);
        for (const auto& i : items_)
            if (i->status == Status::Failed || i->status == Status::Cancelled)
                ids.emplace_back(i->id, i->audioStream);
    }
    for (const auto& [id, stream] : ids)
        setAudioStream(id, stream);
}

std::vector<ItemPtr> MediaPool::snapshot() const
{
    const juce::ScopedLock sl(lock_);
    return items_;
}

ItemPtr MediaPool::find(int id) const
{
    const juce::ScopedLock sl(lock_);
    for (const auto& i : items_)
        if (i->id == id)
            return i;
    return nullptr;
}

int MediaPool::count(Status status) const
{
    const juce::ScopedLock sl(lock_);
    return static_cast<int>(std::count_if(items_.begin(), items_.end(),
                                          [status](const ItemPtr& i) { return i->status == status; }));
}

void MediaPool::publish(const std::shared_ptr<Item>& item)
{
    {
        const juce::ScopedLock sl(lock_);
        // Only the run that owns the file may update it (not one that was
        // re-queued or replaced meanwhile).
        for (auto& i : items_)
            if (i->id == item->id && i->run == item->run && i->status == Status::Analysing)
                i = item;
    }
    sendChangeMessage();
}

std::shared_ptr<Item> MediaPool::claimPending()
{
    const juce::ScopedLock sl(lock_);
    for (auto& i : items_) {
        if (i->status == Status::Pending) {
            auto working = std::make_shared<Item>(*i);
            working->status = Status::Analysing;
            working->progress = 0.0;
            working->run = ++runCounter_;
            i = working;
            return working;
        }
    }
    return nullptr;
}

void MediaPool::work(Worker& worker, int index)
{
    while (!worker.threadShouldExit()) {
        // Workers above the chosen number stay idle; none starts while paused.
        if (index >= maxConcurrent_.load() || paused_.load()) {
            wake_.wait(250);
            continue;
        }
        auto working = claimPending();
        if (working == nullptr) {
            wake_.wait(250);
            continue;
        }
        sendChangeMessage();

        const int run = working->run;
        const auto tools = this->tools();
        auto lastPublish = juce::Time::getMillisecondCounter();
        // Own copies: the progress callback replaces `working`, so nothing may
        // refer into it during the analysis.
        const juce::File file = working->file;
        const int audioStream = working->audioStream;
        auto stop = [&] { return worker.threadShouldExit() || exiting_.load() || !runIsCurrent(run); };
        auto result = analyse(file, tools, audioStream, [&](double progress, const AnalysisResult& partial) {
            // Pause: the decoder simply waits here (FFmpeg blocks on its pipe).
            while (paused_.load() && !stop())
                juce::Thread::sleep(100);
            if (stop())
                return false;
            const auto now = juce::Time::getMillisecondCounter();
            if (now - lastPublish > 200) {
                // Partial result: the timeline shows the waveform and the
                // loudness curves while the file is being analysed.
                lastPublish = now;
                auto update = std::make_shared<Item>(*working);
                update->progress = progress;
                update->result = partial;
                working = update;
                publish(update);
            }
            return true;
        });

        if (!runIsCurrent(run) && !result.cancelled)
            continue; // removed, cleared or re-queued while analysing

        auto done = std::make_shared<Item>(*working);
        done->progress = 1.0;
        done->status = result.cancelled ? Status::Cancelled : (result.ok ? Status::Analysed : Status::Failed);

        // Thumbnails for the timeline of video files.
        if (result.ok && result.hasVideo && tools.valid() && result.durationSeconds > 0.0) {
            for (int k = 0; k < kThumbnailCount && !stop(); ++k) {
                const double t = result.durationSeconds * (k + 0.5) / kThumbnailCount;
                const auto png = ffmpeg::extractFramePng(tools, file, t, kThumbnailWidth);
                if (png.getSize() > 0) {
                    auto image = juce::ImageFileFormat::loadFrom(png.getData(), png.getSize());
                    if (image.isValid())
                        done->thumbnails.push_back(image);
                }
            }
        }

        done->result = std::move(result);
        publish(done);
    }
}

} // namespace lm::media
