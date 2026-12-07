// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "loudness/ChannelLayout.hpp"

namespace lm {

/// Converts a host / device channel set into a measurement layout with
/// loudspeaker positions, so BS.1770 channel weights are applied correctly
/// (LFE excluded, side surrounds +1.5 dB, heights 0 dB).
/// Discrete or unknown channel sets fall back to weight 1.0 per channel.
loudness::ChannelLayout toMeasurementLayout(const juce::AudioChannelSet& set);

} // namespace lm
