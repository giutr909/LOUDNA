// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Player.h"

#include "../Log.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <thread>

namespace lm::media {

namespace {

constexpr int kBlock = 4096;

/// Stereo downmix for listening: L/R kept, centre and surrounds folded in at
/// -3 dB, LFE left out. Mono goes to both sides.
void downmix(const juce::AudioBuffer<float>& in, int frames, float* left, float* right)
{
    const int channels = in.getNumChannels();
    if (channels == 1) {
        std::copy_n(in.getReadPointer(0), frames, left);
        std::copy_n(in.getReadPointer(0), frames, right);
        return;
    }
    std::copy_n(in.getReadPointer(0), frames, left);
    std::copy_n(in.getReadPointer(1), frames, right);
    constexpr float k = 0.7071f;
    for (int c = 2; c < channels; ++c) {
        if (c == 3)
            continue; // LFE in the usual orders
        const float* src = in.getReadPointer(c);
        if (c == 2) {
            for (int i = 0; i < frames; ++i) {
                left[i] += k * src[i];
                right[i] += k * src[i];
            }
        } else {
            float* dst = (c % 2 == 0) ? left : right;
            for (int i = 0; i < frames; ++i)
                dst[i] += k * src[i];
        }
    }
    if (channels > 2) {
        const float norm = 1.0f / (1.0f + k * static_cast<float>(channels - 2) * 0.5f);
        juce::FloatVectorOperations::multiply(left, norm, frames);
        juce::FloatVectorOperations::multiply(right, norm, frames);
    }
}

} // namespace

Player::Player() : juce::Thread("Media playback")
{
    ringL_.assign(static_cast<size_t>(kCapacity), 0.0f);
    ringR_.assign(static_cast<size_t>(kCapacity), 0.0f);
}

Player::~Player()
{
    playing_.store(false);
    loaded_.store(false);
    signalThreadShouldExit();
    ++requestGeneration_;
    wake_.signal();
    stopThread(4000);
}

void Player::setOutputSampleRate(double sampleRate)
{
    if (sampleRate <= 0.0 || std::abs(sampleRate - outputRate_.load()) < 0.5)
        return;
    const double pos = position();
    outputRate_.store(sampleRate);
    if (loaded_.load())
        restartDecoder(pos);
}

void Player::load(const juce::File& file, const ffmpeg::Tools& tools, int audioStream, double durationSeconds)
{
    playing_.store(false);
    {
        const std::scoped_lock lock(sourceMutex_);
        file_ = file;
        tools_ = tools;
        stream_ = audioStream;
    }
    duration_.store(juce::jmax(0.0, durationSeconds));
    loaded_.store(true);
    if (!isThreadRunning())
        startThread(juce::Thread::Priority::high);
    restartDecoder(0.0);
}

void Player::unload()
{
    playing_.store(false);
    loaded_.store(false);
    {
        const std::scoped_lock lock(sourceMutex_);
        file_ = juce::File{};
    }
    restartDecoder(0.0);
}

juce::File Player::file() const
{
    const std::scoped_lock lock(sourceMutex_);
    return file_;
}

int Player::audioStream() const
{
    const std::scoped_lock lock(sourceMutex_);
    return stream_;
}

void Player::play()
{
    if (!loaded_.load())
        return;
    if (duration_.load() > 0.0 && position() >= duration_.load() - 0.05)
        restartDecoder(0.0);
    playing_.store(true);
}

void Player::pause() { playing_.store(false); }

void Player::seek(double seconds) { restartDecoder(seconds); }

void Player::restartDecoder(double seconds)
{
    const double d = duration_.load();
    requestPosition_.store(juce::jlimit(0.0, d > 0.0 ? d : 1.0e9, seconds));
    ++requestGeneration_;
    wake_.signal();
}

double Player::position() const noexcept
{
    // A seek not yet applied by the decoder: report where it will start.
    if (flushing_.load() || appliedGeneration_.load() != requestGeneration_.load())
        return requestPosition_.load();
    const double rate = outputRate_.load();
    const double pos = basePosition_.load() + (rate > 0.0 ? static_cast<double>(framesPlayed_.load()) / rate : 0.0);
    const double d = duration_.load();
    return d > 0.0 ? juce::jmin(pos, d) : pos;
}

bool Player::render(float* left, float* right, int frames) noexcept
{
    inRender_.store(true);
    if (flushing_.load() || !playing_.load()) {
        juce::FloatVectorOperations::clear(left, frames);
        juce::FloatVectorOperations::clear(right, frames);
        inRender_.store(false);
        return false;
    }
    int start1, size1, start2, size2;
    fifo_.prepareToRead(frames, start1, size1, start2, size2);
    if (size1 > 0) {
        std::copy_n(ringL_.data() + start1, size1, left);
        std::copy_n(ringR_.data() + start1, size1, right);
    }
    if (size2 > 0) {
        std::copy_n(ringL_.data() + start2, size2, left + size1);
        std::copy_n(ringR_.data() + start2, size2, right + size1);
    }
    const int got = size1 + size2;
    fifo_.finishedRead(got);
    if (got < frames) {
        juce::FloatVectorOperations::clear(left + got, frames - got);
        juce::FloatVectorOperations::clear(right + got, frames - got);
    }
    framesPlayed_.fetch_add(got);
    if (got < frames && decoderDone_.load() && fifo_.getNumReady() == 0)
        playing_.store(false); // end of the file
    inRender_.store(false);
    return got > 0;
}

bool Player::push(const float* left, const float* right, int frames, int generation)
{
    int done = 0;
    while (done < frames) {
        if (threadShouldExit() || requestGeneration_.load() != generation)
            return false;
        int start1, size1, start2, size2;
        fifo_.prepareToWrite(frames - done, start1, size1, start2, size2);
        if (size1 + size2 == 0) {
            juce::Thread::sleep(5);
            continue;
        }
        std::copy_n(left + done, size1, ringL_.data() + start1);
        std::copy_n(right + done, size1, ringR_.data() + start1);
        if (size2 > 0) {
            std::copy_n(left + done + size1, size2, ringL_.data() + start2);
            std::copy_n(right + done + size1, size2, ringR_.data() + start2);
        }
        fifo_.finishedWrite(size1 + size2);
        done += size1 + size2;
    }
    return true;
}

bool Player::decodeWithFfmpeg(const juce::File& file, const ffmpeg::Tools& tools, int stream, double start,
                              double rate, int generation)
{
    std::vector<float> left(kBlock), right(kBlock);
    bool interrupted = false;
    std::int64_t delivered = 0;
    ffmpeg::DecodeOptions options;
    options.startSeconds = start;
    options.outputSampleRate = rate;
    options.outputChannels = 2;
    const auto error = ffmpeg::decodeAudio(
        tools, file, stream, 2,
        [&](const float* interleaved, int frames) {
            for (int offset = 0; offset < frames;) {
                const int n = juce::jmin(kBlock, frames - offset);
                for (int i = 0; i < n; ++i) {
                    left[static_cast<size_t>(i)] = interleaved[2 * (offset + i)];
                    right[static_cast<size_t>(i)] = interleaved[2 * (offset + i) + 1];
                }
                if (!push(left.data(), right.data(), n, generation)) {
                    interrupted = true;
                    return false;
                }
                offset += n;
                delivered += n;
            }
            return true;
        },
        options);
    if (interrupted)
        return false;
    if (error.isNotEmpty() && delivered == 0) {
        log::warning("playback: FFmpeg could not decode '" + file.getFileName() + "' (" + error +
                     "), trying the built-in decoders");
        return decodeBuiltIn(file, start, rate, generation);
    }
    return true;
}

bool Player::decodeBuiltIn(const juce::File& file, double start, double rate, int generation)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto* reader = formats.createReaderFor(file);
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->sampleRate > ffmpeg::kMaxSampleRate ||
        reader->numChannels < 1) {
        delete reader;
        log::warning("playback: no decoder for '" + file.getFileName() + "'");
        return true;
    }
    const int channels = juce::jmin(static_cast<int>(reader->numChannels), 32);
    const double inRate = reader->sampleRate;
    const auto length = reader->lengthInSamples;

    juce::AudioFormatReaderSource source(reader, true);
    source.setNextReadPosition(static_cast<juce::int64>(start * inRate));
    juce::ResamplingAudioSource resampler(&source, false, channels);
    resampler.setResamplingRatio(inRate / rate);
    resampler.prepareToPlay(kBlock, rate);

    juce::AudioBuffer<float> buffer(channels, kBlock);
    std::vector<float> left(kBlock), right(kBlock);
    while (source.getNextReadPosition() < length) {
        if (threadShouldExit() || requestGeneration_.load() != generation)
            return false;
        juce::AudioSourceChannelInfo info(&buffer, 0, kBlock);
        resampler.getNextAudioBlock(info);
        downmix(buffer, kBlock, left.data(), right.data());
        if (!push(left.data(), right.data(), kBlock, generation))
            return false;
    }
    return true;
}

void Player::run()
{
    int handled = -1;
    while (!threadShouldExit()) {
        const int generation = requestGeneration_.load();
        if (generation == handled) {
            wake_.wait(200);
            continue;
        }
        handled = generation;

        // Flush: keep the audio thread out of the ring while it is reset.
        flushing_.store(true);
        while (inRender_.load())
            std::this_thread::yield();
        fifo_.reset();
        framesPlayed_.store(0);
        basePosition_.store(requestPosition_.load());
        decoderDone_.store(false);
        appliedGeneration_.store(generation);
        flushing_.store(false);

        if (!loaded_.load())
            continue;
        juce::File file;
        ffmpeg::Tools tools;
        int stream = 0;
        {
            const std::scoped_lock lock(sourceMutex_);
            file = file_;
            tools = tools_;
            stream = stream_;
        }
        const double start = basePosition_.load();
        const double rate = outputRate_.load();
        const bool finished = tools.valid() ? decodeWithFfmpeg(file, tools, stream, start, rate, generation)
                                            : decodeBuiltIn(file, start, rate, generation);
        if (finished && requestGeneration_.load() == generation)
            decoderDone_.store(true);
    }
}

} // namespace lm::media
