// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/ChannelLayout.hpp"

#include <cmath>
#include <utility>

namespace loudness {

double bs1770Weight(const ChannelInfo& channel) noexcept
{
    if (channel.weightOverride)
        return *channel.weightOverride;
    if (channel.isLfe)
        return 0.0;

    const double az = std::fabs(channel.azimuthDeg);
    const double el = std::fabs(channel.elevationDeg);
    if (el < 30.0 && az >= 60.0 && az <= 120.0)
        return 1.41;
    return 1.0;
}

ChannelLayout::ChannelLayout(std::string name, std::vector<ChannelInfo> channels)
    : name_(std::move(name)), channels_(std::move(channels))
{
}

namespace {
ChannelInfo ch(const char* label, double az, double el = 0.0) { return {label, az, el, false, std::nullopt}; }
ChannelInfo lfe(const char* label = "LFE") { return {label, 0.0, -30.0, true, std::nullopt}; }
} // namespace

ChannelLayout ChannelLayout::mono() { return {"Mono", {ch("M", 0.0)}}; }

ChannelLayout ChannelLayout::stereo() { return {"Stereo", {ch("L", 30.0), ch("R", -30.0)}}; }

ChannelLayout ChannelLayout::surround51()
{
    return {"5.1", {ch("L", 30.0), ch("R", -30.0), ch("C", 0.0), lfe(), ch("Ls", 110.0), ch("Rs", -110.0)}};
}

ChannelLayout ChannelLayout::surround71()
{
    return {"7.1",
            {ch("L", 30.0), ch("R", -30.0), ch("C", 0.0), lfe(), ch("Lss", 90.0), ch("Rss", -90.0),
             ch("Lrs", 135.0), ch("Rrs", -135.0)}};
}

ChannelLayout ChannelLayout::immersive714()
{
    auto layout = surround71();
    layout.name_ = "7.1.4";
    layout.channels_.push_back(ch("Ltf", 45.0, 45.0));
    layout.channels_.push_back(ch("Rtf", -45.0, 45.0));
    layout.channels_.push_back(ch("Ltr", 135.0, 45.0));
    layout.channels_.push_back(ch("Rtr", -135.0, 45.0));
    return layout;
}

ChannelLayout ChannelLayout::immersive916()
{
    auto layout = immersive714();
    layout.name_ = "9.1.6";
    layout.channels_.push_back(ch("Lw", 60.0));
    layout.channels_.push_back(ch("Rw", -60.0));
    layout.channels_.push_back(ch("Ltm", 90.0, 45.0));
    layout.channels_.push_back(ch("Rtm", -90.0, 45.0));
    return layout;
}

ChannelLayout ChannelLayout::forChannelCount(std::size_t count)
{
    switch (count) {
    case 1: return mono();
    case 2: return stereo();
    case 6: return surround51();
    case 8: return surround71();
    case 12: return immersive714();
    case 16: return immersive916();
    default: break;
    }
    std::vector<ChannelInfo> channels;
    channels.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        ChannelInfo info;
        info.label = "Ch " + std::to_string(i + 1);
        channels.push_back(std::move(info));
    }
    return {"Discrete " + std::to_string(count), std::move(channels)};
}

std::vector<double> ChannelLayout::weights() const
{
    std::vector<double> result;
    result.reserve(channels_.size());
    for (const auto& c : channels_)
        result.push_back(bs1770Weight(c));
    return result;
}

} // namespace loudness
