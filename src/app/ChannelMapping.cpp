// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ChannelMapping.h"

namespace lm {

namespace {

struct Position {
    double azimuth;
    double elevation;
    bool lfe;
};

// Azimuth: positive = left (ITU-R BS.2051). Elevation in degrees.
Position positionOf(juce::AudioChannelSet::ChannelType type)
{
    using T = juce::AudioChannelSet;
    switch (type) {
    case T::left: return {30.0, 0.0, false};
    case T::right: return {-30.0, 0.0, false};
    case T::centre: return {0.0, 0.0, false};
    case T::LFE:
    case T::LFE2: return {0.0, -30.0, true};
    case T::leftSurround: return {110.0, 0.0, false};
    case T::rightSurround: return {-110.0, 0.0, false};
    case T::leftCentre: return {15.0, 0.0, false};
    case T::rightCentre: return {-15.0, 0.0, false};
    case T::centreSurround: return {180.0, 0.0, false};
    case T::leftSurroundSide: return {90.0, 0.0, false};
    case T::rightSurroundSide: return {-90.0, 0.0, false};
    case T::leftSurroundRear: return {135.0, 0.0, false};
    case T::rightSurroundRear: return {-135.0, 0.0, false};
    case T::wideLeft: return {60.0, 0.0, false};
    case T::wideRight: return {-60.0, 0.0, false};
    case T::topMiddle: return {0.0, 90.0, false};
    case T::topFrontLeft: return {45.0, 45.0, false};
    case T::topFrontCentre: return {0.0, 45.0, false};
    case T::topFrontRight: return {-45.0, 45.0, false};
    case T::topRearLeft: return {135.0, 45.0, false};
    case T::topRearCentre: return {180.0, 45.0, false};
    case T::topRearRight: return {-135.0, 45.0, false};
    case T::topSideLeft: return {90.0, 45.0, false};
    case T::topSideRight: return {-90.0, 45.0, false};
    case T::bottomFrontLeft: return {45.0, -30.0, false};
    case T::bottomFrontCentre: return {0.0, -30.0, false};
    case T::bottomFrontRight: return {-45.0, -30.0, false};
    case T::bottomSideLeft: return {90.0, -30.0, false};
    case T::bottomSideRight: return {-90.0, -30.0, false};
    case T::bottomRearLeft: return {135.0, -30.0, false};
    case T::bottomRearCentre: return {180.0, -30.0, false};
    case T::bottomRearRight: return {-135.0, -30.0, false};
    default: return {0.0, 0.0, false}; // discrete / ambisonic / unknown: weight 1.0
    }
}

} // namespace

loudness::ChannelLayout toMeasurementLayout(const juce::AudioChannelSet& set)
{
    std::vector<loudness::ChannelInfo> channels;
    const auto types = set.getChannelTypes();
    channels.reserve(static_cast<size_t>(types.size()));

    int index = 0;
    for (auto type : types) {
        ++index;
        const auto pos = positionOf(type);
        loudness::ChannelInfo info;
        auto label = juce::AudioChannelSet::getAbbreviatedChannelTypeName(type);
        if (label.isEmpty() || type == juce::AudioChannelSet::discreteChannel0 || set.isDiscreteLayout())
            label = juce::String(index);
        info.label = label.toStdString();
        info.azimuthDeg = pos.azimuth;
        info.elevationDeg = pos.elevation;
        info.isLfe = pos.lfe;
        channels.push_back(std::move(info));
    }

    auto name = set.getDescription();
    if (set == juce::AudioChannelSet::mono())
        name = "Mono";
    else if (set == juce::AudioChannelSet::stereo())
        name = "Stereo";
    return {name.toStdString(), std::move(channels)};
}

} // namespace lm
