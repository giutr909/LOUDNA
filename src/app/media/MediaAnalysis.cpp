// SPDX-License-Identifier: AGPL-3.0-or-later
#include "MediaAnalysis.h"

#include "../ChannelMapping.h"
#include "AdmRenderer.h"
#include "../Log.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <mutex>
#include <new>

namespace lm::media {

namespace {
std::mutex downmixMutex;
loudness::DownmixSettings downmixSettings;

/// Memory reserved up front for the per-step results. The duration comes from
/// the file header, which a damaged or hostile file controls: the reservation
/// is capped (longer files still work, the vectors simply grow).
constexpr double kMaxReservedSeconds = 24.0 * 3600.0;

size_t reserveCount(double durationSeconds, double perSecond)
{
    if (!std::isfinite(durationSeconds) || durationSeconds <= 0.0)
        return 16;
    return static_cast<size_t>(std::min(durationSeconds, kMaxReservedSeconds) * perSecond) + 16;
}

loudness::DownmixSettings analysisDownmix()
{
    const std::scoped_lock lock(downmixMutex);
    return downmixSettings;
}

/// Collects one Step per 100 ms of measured audio.
class StepCollector final : public loudness::StepListener {
public:
    explicit StepCollector(AnalysisResult& result) : result_(result) {}
    void onMeterStep(const loudness::Readings& r) noexcept override
    {
        const auto n = static_cast<int>(juce::jmin<std::uint32_t>(r.numChannels, loudness::kMaxChannels));
        if (result_.stepPeakChannels != n) { // first step (the layout is fixed for a file)
            result_.stepPeakChannels = n;
            result_.stepChannelPeaks.clear();
            result_.stepChannelPeaks.reserve(result_.steps.capacity() * static_cast<size_t>(n));
        }
        float peak = 0.0f;
        for (int c = 0; c < n; ++c) {
            peak = std::max(peak, r.channelTruePeak[static_cast<size_t>(c)]);
            result_.stepChannelPeaks.push_back(r.channelTruePeak[static_cast<size_t>(c)]);
        }
        result_.steps.push_back({static_cast<float>(r.momentaryLufs), static_cast<float>(r.shortTermLufs), peak,
                                 static_cast<float>(r.slidingLufs), static_cast<float>(r.downmixShortTermLu)});
    }

private:
    AnalysisResult& result_;
};

/// Builds the waveform overview (min / max of all channels per point).
class WaveCollector {
public:
    explicit WaveCollector(std::vector<WavePoint>& points) : points_(points) {}

    void prepare(double sampleRate, double durationSeconds)
    {
        block_ = juce::jmax(1, juce::roundToInt(sampleRate / kWavePointsPerSecond));
        count_ = 0;
        lo_ = hi_ = 0.0f;
        points_.reserve(reserveCount(durationSeconds, kWavePointsPerSecond));
    }

    void add(const float* const* channels, int numChannels, int frames)
    {
        for (int i = 0; i < frames; ++i) {
            for (int c = 0; c < numChannels; ++c) {
                const float v = channels[c][i];
                lo_ = std::min(lo_, v);
                hi_ = std::max(hi_, v);
            }
            if (++count_ >= block_) {
                points_.push_back({lo_, hi_});
                count_ = 0;
                lo_ = hi_ = 0.0f;
            }
        }
    }

private:
    std::vector<WavePoint>& points_;
    int block_ = 960;
    int count_ = 0;
    float lo_ = 0.0f, hi_ = 0.0f;
};

void logResult(const AnalysisResult& r)
{
    log::info("analysis: '" + r.fileName + "' via " + r.decoder + ", " + r.codec + ", " +
              juce::String(r.sampleRate, 0) + " Hz, " + juce::String(r.numChannels) + " ch, " +
              juce::String(r.durationSeconds, 1) + " s, I=" + juce::String(r.readings.integratedLufs, 1) +
              " LUFS, " + juce::String(r.analysisSeconds, 1) + " s");
}

AnalysisResult analyseWithFfmpeg(const juce::File& file, const ffmpeg::Tools& tools, int streamIndex,
                                 const ProgressCallback& shouldContinue)
{
    AnalysisResult result;
    result.fileName = file.getFileName();
    result.decoder = "FFmpeg";

    juce::String error;
    const auto info = ffmpeg::probe(tools, file, error);
    if (!info) {
        result.error = error == "The file contains no audio." ? TRANS("The file contains no audio.")
                                                              : TRANS("This file format or codec is not supported.");
        log::warning("analysis: probe failed for '" + result.fileName + "': " + error);
        return result;
    }

    streamIndex = juce::jlimit(0, static_cast<int>(info->audio.size()) - 1, streamIndex);
    const auto& stream = info->audio[static_cast<size_t>(streamIndex)];
    const int channels = juce::jmin(stream.channels, static_cast<int>(loudness::kMaxChannels));

    result.container = info->container;
    result.codec = stream.codecLongName.isNotEmpty() ? stream.codecLongName : stream.codec;
    if (stream.profile.isNotEmpty())
        result.codec << " (" << stream.profile << ")";
    result.hasVideo = info->hasVideo;
    if (info->hasVideo)
        result.videoDescription = info->videoCodec + ", " + juce::String(info->width) + "x" +
                                  juce::String(info->height) +
                                  (info->frameRate > 0.0 ? ", " + juce::String(info->frameRate, 3) + " fps" : "");
    result.audioStreamCount = static_cast<int>(info->audio.size());
    for (const auto& s : info->audio) {
        juce::String d;
        d << (s.index + 1) << ": " << s.codec;
        if (s.layoutName.isNotEmpty())
            d << ", " << s.layoutName;
        else
            d << ", " << s.channels << " ch";
        if (s.language.isNotEmpty() && s.language != "und")
            d << ", " << s.language;
        if (s.title.isNotEmpty())
            d << " - " << s.title;
        result.audioStreams.add(d);
    }
    result.audioStream = streamIndex;
    result.sampleRate = stream.sampleRate;
    result.numChannels = channels;
    result.durationSeconds = info->durationSeconds;

    if (stream.channels > channels)
        result.warnings.add(TRANS("Only the first 32 channels are measured."));
    if (stream.objectBasedCodec)
        result.warnings.add(TRANS("This codec can carry immersive object metadata that only a proprietary "
                                  "decoder renders. The decoded channel bed is measured."));

    auto layout = ffmpeg::layoutFromName(stream.layoutName, channels);
    result.layoutName = stream.layoutName.isNotEmpty() ? stream.layoutName : juce::String(layout.name());

    loudness::LoudnessMeter meter;
    meter.prepare(stream.sampleRate, layout);
    meter.setDownmix(analysisDownmix());
    StepCollector collector(result);
    meter.setStepListener(&collector);
    result.steps.reserve(reserveCount(info->durationSeconds, 10.0));
    WaveCollector wave(result.waveform);
    wave.prepare(stream.sampleRate, info->durationSeconds);

    // De-interleave into planar buffers for the meter.
    juce::AudioBuffer<float> planar(stream.channels, 16384);
    std::int64_t framesDone = 0;
    const double totalFrames = info->durationSeconds * stream.sampleRate;
    bool cancelled = false;

    const auto decodeError = ffmpeg::decodeAudio(
        tools, file, streamIndex, stream.channels, [&](const float* interleaved, int frames) {
            if (planar.getNumSamples() < frames)
                planar.setSize(stream.channels, frames, false, false, true);
            for (int c = 0; c < stream.channels; ++c) {
                float* dst = planar.getWritePointer(c);
                for (int i = 0; i < frames; ++i)
                    dst[i] = interleaved[static_cast<size_t>(i) * static_cast<size_t>(stream.channels) +
                                         static_cast<size_t>(c)];
            }
            meter.process(planar.getArrayOfReadPointers(), channels, frames);
            wave.add(planar.getArrayOfReadPointers(), channels, frames);
            framesDone += frames;
            if (shouldContinue) {
                const double progress = totalFrames > 0.0 ? juce::jlimit(0.0, 1.0, framesDone / totalFrames) : 0.0;
                if (!shouldContinue(progress, result)) {
                    cancelled = true;
                    return false;
                }
            }
            return true;
        });

    result.readings = meter.readings();
    if (stream.sampleRate > 0.0)
        result.durationSeconds = static_cast<double>(framesDone) / stream.sampleRate;

    if (cancelled) {
        result.cancelled = true;
    } else if (decodeError.isNotEmpty()) {
        result.error = TRANS("The file could not be decoded completely (damaged or unsupported).");
        log::error("analysis: '" + result.fileName + "': " + decodeError);
    } else if (framesDone == 0) {
        result.error = TRANS("The file contains no audio.");
    } else {
        result.ok = true;
    }
    return result;
}

AnalysisResult analyseBuiltIn(const juce::File& file, const ProgressCallback& shouldContinue)
{
    AnalysisResult result;
    result.fileName = file.getFileName();
    result.decoder = "Built-in";

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr) {
        result.error = TRANS("This file format or codec is not supported.");
        return result;
    }
    if (reader->numChannels < 1 || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0) {
        result.error = TRANS("The file contains no audio.");
        return result;
    }
    // Header values a damaged or hostile file controls; they size the buffers below.
    if (reader->numChannels > static_cast<unsigned int>(ffmpeg::kMaxDecodeChannels) ||
        reader->sampleRate > ffmpeg::kMaxSampleRate) {
        result.error = TRANS("The file could not be decoded completely (damaged or unsupported).");
        log::warning("analysis: '" + result.fileName + "': implausible header (" + juce::String(reader->numChannels) +
                     " channels, " + juce::String(reader->sampleRate) + " Hz)");
        return result;
    }

    const int numChannels = juce::jmin(static_cast<int>(reader->numChannels), static_cast<int>(loudness::kMaxChannels));
    const auto set = reader->getChannelLayout();
    auto layout = set.size() == numChannels
                      ? toMeasurementLayout(set)
                      : loudness::ChannelLayout::forChannelCount(static_cast<std::size_t>(numChannels));

    result.container = reader->getFormatName();
    const bool uncompressed = reader->getFormatName().containsIgnoreCase("WAV") || reader->getFormatName().containsIgnoreCase("AIFF");
    result.codec = uncompressed ? "PCM " + juce::String(reader->bitsPerSample) + "-bit" +
                                      (reader->usesFloatingPointData ? " float" : "")
                                : reader->getFormatName();
    result.audioStreamCount = 1;
    result.layoutName = layout.name();
    result.numChannels = numChannels;
    result.sampleRate = reader->sampleRate;
    result.durationSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;

    loudness::LoudnessMeter meter;
    meter.prepare(reader->sampleRate, layout);
    meter.setDownmix(analysisDownmix());
    StepCollector collector(result);
    meter.setStepListener(&collector);
    result.steps.reserve(reserveCount(result.durationSeconds, 10.0));
    WaveCollector wave(result.waveform);
    wave.prepare(reader->sampleRate, result.durationSeconds);

    constexpr int kBlock = 16384;
    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), kBlock);
    const auto total = reader->lengthInSamples;
    juce::int64 position = 0;
    while (position < total) {
        if (shouldContinue && !shouldContinue(static_cast<double>(position) / static_cast<double>(total), result)) {
            result.cancelled = true;
            break;
        }
        const auto todo = static_cast<int>(juce::jmin<juce::int64>(kBlock, total - position));
        if (!reader->read(&buffer, 0, todo, position, true, true)) {
            result.error = TRANS("The file could not be decoded completely (damaged or unsupported).");
            break;
        }
        meter.process(buffer.getArrayOfReadPointers(), numChannels, todo);
        wave.add(buffer.getArrayOfReadPointers(), numChannels, todo);
        position += todo;
    }

    result.readings = meter.readings();
    result.ok = !result.cancelled && result.error.isEmpty();
    return result;
}

AnalysisResult analyseAdm(const juce::File& file, const ProgressCallback& shouldContinue)
{
    AnalysisResult result;
    result.fileName = file.getFileName();
    result.decoder = "ADM renderer (ITU-R BS.2127)";
    result.renderedFromAdm = true;
    result.container = "BW64 / ADM";
    result.codec = "PCM";
    result.audioStreamCount = 1;
    result.admMetadata = true;

    loudness::LoudnessMeter meter;
    StepCollector collector(result);
    WaveCollector wave(result.waveform);
    AdmRenderInfo info;
    bool cancelled = false;
    std::int64_t framesDone = 0;

    const bool ok = renderAdm(
        file, admRenderLayout(), info,
        [&](const AdmRenderInfo& prepared) {
            meter.prepare(prepared.sampleRate, prepared.layout);
            meter.setDownmix(analysisDownmix());
            meter.setStepListener(&collector);
            result.sampleRate = prepared.sampleRate;
            result.numChannels = static_cast<int>(prepared.layout.size());
            result.layoutName = prepared.layout.name();
            if (prepared.sampleRate > 0.0) {
                result.durationSeconds = static_cast<double>(prepared.frames) / prepared.sampleRate;
                result.steps.reserve(reserveCount(result.durationSeconds, 10.0));
            }
            wave.prepare(prepared.sampleRate, result.durationSeconds);
        },
        [&](const float* const* channels, int numChannels, int frames, double progress) {
            meter.process(channels, numChannels, frames);
            wave.add(channels, numChannels, frames);
            framesDone += frames;
            if (shouldContinue && !shouldContinue(progress, result)) {
                cancelled = true;
                return false;
            }
            return true;
        });

    result.warnings = info.warnings;
    if (!ok) {
        result.error = info.error;
        return result;
    }
    result.readings = meter.readings();
    result.sampleRate = info.sampleRate;
    result.numChannels = static_cast<int>(info.layout.size());
    result.layoutName = info.layout.name();
    result.durationSeconds = info.sampleRate > 0.0 ? static_cast<double>(framesDone) / info.sampleRate : 0.0;
    result.warnings.insert(0, TRANS("ADM rendered to %layout% (ITU-R BS.2127): %objects% object and %speakers% "
                                    "direct-speaker track(s).")
                                  .replace("%layout%", info.layoutLabel)
                                  .replace("%objects%", juce::String(info.objectTracks))
                                  .replace("%speakers%", juce::String(info.speakerTracks)));
    result.cancelled = cancelled;
    result.ok = !cancelled && framesDone > 0;
    if (!cancelled && framesDone == 0)
        result.error = TRANS("The file contains no audio.");
    return result;
}

} // namespace

StepStats statsUpTo(const std::vector<Step>& steps, int lastStep)
{
    StepStats st;
    if (steps.empty() || lastStep < 0)
        return st;
    const auto n = static_cast<size_t>(juce::jmin(lastStep, static_cast<int>(steps.size()) - 1)) + 1;
    st.seconds = static_cast<double>(n) / 10.0;
    st.momentary = steps[n - 1].momentaryLufs;
    st.shortTerm = steps[n - 1].shortTermLufs;
    st.sliding = steps[n - 1].slidingLufs;
    st.downmix = steps[n - 1].downmixLu;

    auto energy = [](double lufs) { return std::pow(10.0, (lufs + 0.691) / 10.0); };
    auto loudness = [](double e) { return -0.691 + 10.0 * std::log10(e); };

    double sumAbs = 0.0;
    int countAbs = 0;
    std::vector<double> shortTerms;
    shortTerms.reserve(n);
    double sumShort = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const auto& s = steps[i];
        st.truePeakMax = std::max(st.truePeakMax, s.peak);
        if (std::isfinite(s.momentaryLufs)) {
            st.maxMomentary = std::max(st.maxMomentary, static_cast<double>(s.momentaryLufs)); // as the meter
            if (s.momentaryLufs > -70.0f && i >= kFirstFullMomentaryStep) {
                sumAbs += energy(s.momentaryLufs);
                ++countAbs;
            }
        }
        if (std::isfinite(s.shortTermLufs) && i >= kFirstFullShortTermStep) {
            st.maxShortTerm = std::max(st.maxShortTerm, static_cast<double>(s.shortTermLufs));
            if (s.shortTermLufs > -70.0f) {
                shortTerms.push_back(s.shortTermLufs);
                sumShort += energy(s.shortTermLufs);
            }
        }
    }
    if (countAbs > 0) {
        const double gate = loudness(sumAbs / countAbs) - 10.0;
        double sum = 0.0;
        int count = 0;
        for (size_t i = 0; i < n; ++i) {
            const double m = steps[i].momentaryLufs;
            if (i >= kFirstFullMomentaryStep && std::isfinite(m) && m > -70.0 && m > gate) {
                sum += energy(m);
                ++count;
            }
        }
        if (count > 0)
            st.integrated = loudness(sum / count);
    }
    if (!shortTerms.empty()) {
        const double gate = loudness(sumShort / static_cast<double>(shortTerms.size())) - 20.0;
        std::erase_if(shortTerms, [gate](double v) { return v < gate; });
        if (shortTerms.size() >= 2) {
            std::sort(shortTerms.begin(), shortTerms.end());
            auto percentile = [&](double p) {
                const auto idx = static_cast<size_t>(std::round(p * static_cast<double>(shortTerms.size() - 1)));
                return shortTerms[std::min(idx, shortTerms.size() - 1)];
            };
            st.loudnessRange = percentile(0.95) - percentile(0.10);
        }
    }
    return st;
}

void setAnalysisDownmix(const loudness::DownmixSettings& settings)
{
    const std::scoped_lock lock(downmixMutex);
    downmixSettings = settings;
}

bool hasAdmMetadata(const juce::File& file)
{
    juce::FileInputStream in(file);
    if (!in.openedOk())
        return false;
    char id[4];
    if (in.read(id, 4) != 4)
        return false;
    const juce::String riff(id, 4);
    if (riff != "RIFF" && riff != "RF64" && riff != "BW64")
        return false;
    in.skipNextBytes(4);
    if (in.read(id, 4) != 4 || juce::String(id, 4) != "WAVE")
        return false;

    bool axml = false;
    bool chna = false;
    // Walk the chunk list (RF64/BW64 data sizes may be 0xFFFFFFFF: stop at 'data'
    // only if its size is unknown; ADM chunks usually precede or follow it).
    for (int guard = 0; guard < 64 && !in.isExhausted(); ++guard) {
        if (in.read(id, 4) != 4)
            break;
        const juce::String chunk(id, 4);
        const auto size = static_cast<juce::uint32>(in.readInt());
        if (chunk == "axml")
            axml = true;
        else if (chunk == "chna")
            chna = true;
        if (axml && chna)
            return true;
        if (size == 0xffffffffu)
            break;
        in.skipNextBytes(static_cast<juce::int64>(size) + (size & 1u));
    }
    return axml && chna;
}

namespace {

AnalysisResult analyseUnchecked(const juce::File& file, const ffmpeg::Tools& tools, int audioStream,
                                const ProgressCallback& shouldContinue)
{
    const bool adm = hasAdmMetadata(file);
    juce::String admError;
    if (adm && admRenderingAvailable()) {
        auto rendered = analyseAdm(file, shouldContinue);
        if (rendered.ok || rendered.cancelled) {
            if (rendered.ok)
                logResult(rendered);
            return rendered;
        }
        admError = rendered.error;
        log::warning("analysis: ADM rendering failed for '" + file.getFileName() + "', measuring the tracks: " +
                     rendered.error);
    }

    AnalysisResult result = tools.valid() ? analyseWithFfmpeg(file, tools, audioStream, shouldContinue)
                                          : analyseBuiltIn(file, shouldContinue);
    result.fileName = file.getFileName();
    result.admMetadata = adm;
    if (adm)
        result.warnings.add(TRANS("ADM metadata found but it could not be rendered: the tracks are measured as "
                                  "channels.") +
                            (admError.isNotEmpty() ? " (" + admError + ")" : juce::String()));
    if (!tools.valid())
        result.warnings.add(TRANS("Video and codec support is missing (reinstall the application): only WAV, AIFF, FLAC, Ogg and MP3 can be read."));
    if (result.ok)
        logResult(result);
    return result;
}

} // namespace

AnalysisResult analyse(const juce::File& file, const ffmpeg::Tools& tools, int audioStream,
                       const ProgressCallback& shouldContinue)
{
    // A malformed file must never take the application (or, for the plug-in,
    // the host) down: an exception here becomes an analysis error.
    try {
        return analyseUnchecked(file, tools, audioStream, shouldContinue);
    } catch (const std::bad_alloc&) {
        log::error("analysis: '" + file.getFileName() + "': out of memory");
    } catch (const std::exception& e) {
        log::error("analysis: '" + file.getFileName() + "': " + juce::String(e.what()));
    } catch (...) {
        log::error("analysis: '" + file.getFileName() + "': unknown error");
    }
    AnalysisResult result;
    result.fileName = file.getFileName();
    result.error = TRANS("The file could not be decoded completely (damaged or unsupported).");
    return result;
}

} // namespace lm::media
