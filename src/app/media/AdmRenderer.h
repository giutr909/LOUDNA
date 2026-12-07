// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "loudness/ChannelLayout.hpp"

#include <functional>
#include <vector>

namespace lm::media {

/// Loudspeaker layout of ITU-R BS.2051 offered for ADM rendering.
struct AdmLayoutChoice {
    const char* id;    ///< BS.2051 name, e.g. "4+7+0"
    const char* label; ///< common name, e.g. "7.1.4"
};

/// Layouts the renderer supports (BS.2127 renders to BS.2051 layouts).
const std::vector<AdmLayoutChoice>& admLayouts();
/// True when the application was built with the ADM renderer.
bool admRenderingAvailable();

/// Layout used for ADM files (thread-safe; default "4+7+0", i.e. 7.1.4).
void setAdmRenderLayout(const juce::String& id);
juce::String admRenderLayout();

struct AdmRenderInfo {
    juce::String layoutId;
    juce::String layoutLabel;
    loudness::ChannelLayout layout; ///< rendered loudspeaker layout
    double sampleRate = 0.0;
    std::int64_t frames = 0;
    int inputTracks = 0;
    int objectTracks = 0;
    int speakerTracks = 0;
    int skippedTracks = 0; ///< HOA / Matrix / Binaural, or tracks without metadata
    juce::StringArray warnings;
    juce::String error;
};

/// Renders an ADM BWF file (BW64 / RF64 / WAV with axml + chna) to a
/// BS.2051 layout with the EBU ITU-R BS.2127 gain calculators, block by
/// block. `onPrepared` is called once the layout is known; `onBlock` receives
/// planar output and returns false to cancel. Returns false on failure
/// (info.error is set). Not real-time; call from a worker thread.
bool renderAdm(const juce::File& file, const juce::String& layoutId, AdmRenderInfo& info,
               const std::function<void(const AdmRenderInfo&)>& onPrepared,
               const std::function<bool(const float* const* channels, int numChannels, int frames, double progress)>& onBlock);

} // namespace lm::media
