// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "loudness/ChannelLayout.hpp"

#include <functional>
#include <optional>
#include <vector>

/// Access to the FFmpeg command-line tools shipped with the application
/// (LGPL build, in an "ffmpeg" folder next to the executable).
///
/// FFmpeg runs as a separate process: a malformed or hostile media file can
/// at worst crash that process, never the meter, and the LGPL components stay
/// cleanly separated from this program.
namespace lm::ffmpeg {

/// Sanity limits for values read from media files (headers or ffprobe output),
/// which a damaged or hostile file controls. They bound the buffers sized from
/// them. 512 channels is FFmpeg's own decoder limit (FF_SANE_NB_CHANNELS).
inline constexpr int kMaxDecodeChannels = 512;
inline constexpr double kMaxSampleRate = 1536000.0;

struct Tools {
    juce::File ffmpeg;
    juce::File ffprobe;
    [[nodiscard]] bool valid() const { return ffmpeg.existsAsFile() && ffprobe.existsAsFile(); }
};

/// Looks next to the executable / plug-in binary, then in the user-configured
/// folder, then on PATH.
Tools locate(const juce::File& configuredFolder = {});

struct AudioStream {
    int index = 0;          ///< index among the audio streams (for -map 0:a:N)
    juce::String codec;     ///< codec name
    juce::String codecLongName;
    juce::String profile;
    juce::String layoutName; ///< FFmpeg channel layout name, e.g. "5.1(side)"
    juce::String language;
    juce::String title;
    int channels = 0;
    double sampleRate = 0.0;
    int bitsPerSample = 0;
    /// Codec that can carry immersive object metadata which only a proprietary
    /// decoder can render: the channel bed / core is what FFmpeg decodes.
    bool objectBasedCodec = false;
};

struct MediaInfo {
    juce::String container;      ///< e.g. "QuickTime / MOV"
    juce::String containerShort; ///< e.g. "mov,mp4,m4a"
    double durationSeconds = 0.0;
    std::int64_t bitRate = 0;
    bool hasVideo = false;
    juce::String videoCodec;
    int width = 0;
    int height = 0;
    double frameRate = 0.0;
    std::vector<AudioStream> audio;
};

/// Runs ffprobe. Returns nullopt and sets `error` on failure.
std::optional<MediaInfo> probe(const Tools& tools, const juce::File& file, juce::String& error);

/// Measurement layout for an FFmpeg channel layout name (positions and
/// BS.1770 weights). Unknown names fall back to a generic layout.
loudness::ChannelLayout layoutFromName(const juce::String& layoutName, int channels);

/// Optional conversions done by FFmpeg while decoding (playback).
struct DecodeOptions {
    double startSeconds = 0.0;     ///< seek before decoding
    double outputSampleRate = 0.0; ///< 0 = native rate
    int outputChannels = 0;        ///< 0 = native channel count (downmix otherwise)
};

/// Decodes one audio stream to 32-bit float, native rate and channel count
/// unless `options` asks otherwise. `channels` is the channel count of the
/// delivered blocks. `onBlock(interleaved, frames)` is called for each decoded
/// block; return false from it to stop. Returns an empty string on success.
juce::String decodeAudio(const Tools& tools, const juce::File& file, int audioStreamIndex, int channels,
                         const std::function<bool(const float* interleaved, int frames)>& onBlock,
                         const DecodeOptions& options = {});

/// Extracts one video frame at `seconds` as PNG bytes, scaled to `width`.
juce::MemoryBlock extractFramePng(const Tools& tools, const juce::File& file, double seconds, int width);

} // namespace lm::ffmpeg
