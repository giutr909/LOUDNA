// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "Ffmpeg.h"
#include "loudness/LoudnessMeter.hpp"

#include <functional>
#include <limits>
#include <vector>

namespace lm::media {

/// One 100 ms measurement step of a file (drives the radar and the timeline).
struct Step {
    float momentaryLufs;
    float shortTermLufs;
    float peak; ///< highest true peak of any channel in the step (linear)
    float slidingLufs = -std::numeric_limits<float>::infinity(); ///< 10 s sliding loudness
    float downmixLu = std::numeric_limits<float>::quiet_NaN();   ///< downmix minus source (short-term)
};

/// Waveform overview: lowest and highest sample of all channels per point.
struct WavePoint {
    float min;
    float max;
};
inline constexpr double kWavePointsPerSecond = 50.0;

struct AnalysisResult {
    bool ok = false;
    bool cancelled = false;
    juce::String error;
    juce::StringArray warnings;

    juce::String fileName;
    juce::String decoder;   ///< for the diagnostic log only (not shown to users)
    bool renderedFromAdm = false; ///< ADM file rendered to a channel layout
    juce::String container;
    juce::String codec;
    bool hasVideo = false;
    juce::String videoDescription;
    int audioStreamCount = 0;
    juce::StringArray audioStreams; ///< one description per audio stream (FFmpeg only)
    int audioStream = 0;
    juce::String layoutName;
    int numChannels = 0;
    double sampleRate = 0.0;
    double durationSeconds = 0.0;
    double analysisSeconds = 0.0;
    bool admMetadata = false; ///< BW64/WAV with an ADM (axml/chna) description

    loudness::Readings readings;
    std::vector<Step> steps;
    /// True peak of every channel in every step (linear): stepPeakChannels values
    /// per step, so the peak meters can show each channel up to a cursor position.
    std::vector<float> stepChannelPeaks;
    int stepPeakChannels = 0;
    std::vector<WavePoint> waveform; ///< kWavePointsPerSecond points per second
};

/// Progress callback: fraction done (0..1) and the result measured so far
/// (steps, waveform, format). Return false to cancel.
using ProgressCallback = std::function<bool(double progress, const AnalysisResult& partial)>;

/// Readings of a file from its start up to one 100 ms step (playback
/// cursor): integrated loudness (BS.1770 gating over the 400 ms momentary
/// blocks), loudness range (EBU Tech 3342 over the short-term values), maxima.
struct StepStats {
    double momentary = -std::numeric_limits<double>::infinity();
    double shortTerm = -std::numeric_limits<double>::infinity();
    double integrated = std::numeric_limits<double>::quiet_NaN();
    double loudnessRange = std::numeric_limits<double>::quiet_NaN();
    double maxMomentary = -std::numeric_limits<double>::infinity();
    double maxShortTerm = -std::numeric_limits<double>::infinity();
    float truePeakMax = 0.0f;
    double sliding = -std::numeric_limits<double>::infinity();
    double downmix = std::numeric_limits<double>::quiet_NaN();
    double seconds = 0.0;
};
StepStats statsUpTo(const std::vector<Step>& steps, int lastStep);

/// Index of the first step whose short-term (3 s) / momentary (400 ms) window is
/// complete. Earlier values are partial windows; the meter leaves them out of the
/// loudness range, the maximum short-term and the gating blocks.
inline constexpr size_t kFirstFullShortTermStep = 29;
inline constexpr size_t kFirstFullMomentaryStep = 3;

/// True when the file is a RIFF/RF64/BW64 wave file carrying ADM metadata
/// (ITU-R BS.2076 'axml' + BS.2088 'chna' chunks).
bool hasAdmMetadata(const juce::File& file);

/// Downmix coefficients used by the next analyses (stereo / mono downmix
/// deviation). Thread-safe.
void setAnalysisDownmix(const loudness::DownmixSettings& settings);

/// Measures a complete file. Uses FFmpeg when available (any container and
/// codec it supports, including video files) and the built-in decoders
/// otherwise. `onProgress` returns false to cancel.
/// Thread-safe: call from any non-real-time thread.
AnalysisResult analyse(const juce::File& file, const ffmpeg::Tools& tools, int audioStream = 0,
                       const ProgressCallback& onProgress = {});

} // namespace lm::media
