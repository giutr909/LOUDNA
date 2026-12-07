// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace loudness {

/// Maximum number of channels the meter processes (enough for 22.2 and custom layouts).
inline constexpr std::size_t kMaxChannels = 32;

/// One loudspeaker feed. Angles follow ITU-R BS.2051 conventions
/// (azimuth: 0 = front centre, positive = left; elevation: 0 = ear height).
struct ChannelInfo {
    std::string label;
    double azimuthDeg = 0.0;
    double elevationDeg = 0.0;
    bool isLfe = false;
    /// When set, replaces the weighting derived from the position.
    std::optional<double> weightOverride;
};

/// Channel weighting G_i as defined by ITU-R BS.1770-5:
///  - LFE channels are excluded (weight 0);
///  - 1.41 (~ +1.5 dB) for |elevation| < 30 deg and 60 deg <= |azimuth| <= 120 deg;
///  - 1.0 otherwise.
[[nodiscard]] double bs1770Weight(const ChannelInfo& channel) noexcept;

class ChannelLayout {
public:
    ChannelLayout() = default;
    ChannelLayout(std::string name, std::vector<ChannelInfo> channels);

    [[nodiscard]] static ChannelLayout mono();
    [[nodiscard]] static ChannelLayout stereo();
    [[nodiscard]] static ChannelLayout surround51();   // L R C LFE Ls Rs
    [[nodiscard]] static ChannelLayout surround71();   // L R C LFE Lss Rss Lrs Rrs
    [[nodiscard]] static ChannelLayout immersive714(); // 7.1 + Ltf Rtf Ltr Rtr
    [[nodiscard]] static ChannelLayout immersive916(); // 7.1.4 + Lw Rw + Ltm Rtm
    /// Generic layout for an arbitrary channel count: known layouts for
    /// 1, 2, 6, 8, 12, 16 channels, otherwise discrete channels with weight 1.0.
    [[nodiscard]] static ChannelLayout forChannelCount(std::size_t count);

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] std::size_t size() const noexcept { return channels_.size(); }
    [[nodiscard]] const std::vector<ChannelInfo>& channels() const noexcept { return channels_; }
    [[nodiscard]] std::vector<ChannelInfo>& channels() noexcept { return channels_; }

    /// Effective weight of each channel (position rule or override).
    [[nodiscard]] std::vector<double> weights() const;

private:
    std::string name_;
    std::vector<ChannelInfo> channels_;
};

} // namespace loudness
