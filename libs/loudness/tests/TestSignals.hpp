// SPDX-License-Identifier: AGPL-3.0-or-later
// Synthetic signals reproducing the EBU Tech 3341 / 3342 minimum test cases.
#pragma once

#include "loudness/LoudnessMeter.hpp"

#include <cmath>
#include <numbers>
#include <vector>

namespace testsignals {

struct Segment {
    double levelDbfs; // sine peak level; <= -200 means digital silence
    double seconds;
};

/// Feeds a 1 kHz sine with the given per-segment levels to every active
/// channel (phase-continuous), in blocks of `blockSize` samples.
inline void feedSine(loudness::LoudnessMeter& meter, const std::vector<Segment>& segments,
                     const std::vector<bool>& activeChannels, double frequency = 1000.0, int blockSize = 512)
{
    const double fs = meter.sampleRate();
    const auto numChannels = activeChannels.size();
    std::vector<std::vector<float>> buffers(numChannels, std::vector<float>(static_cast<std::size_t>(blockSize)));
    std::vector<const float*> pointers(numChannels);
    for (std::size_t c = 0; c < numChannels; ++c)
        pointers[c] = buffers[c].data();

    long long n = 0;
    for (const auto& seg : segments) {
        const double amplitude = seg.levelDbfs <= -200.0 ? 0.0 : std::pow(10.0, seg.levelDbfs / 20.0);
        auto remaining = static_cast<long long>(std::llround(seg.seconds * fs));
        while (remaining > 0) {
            const int todo = static_cast<int>(std::min<long long>(remaining, blockSize));
            for (int i = 0; i < todo; ++i) {
                const auto v = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * frequency *
                                                                       static_cast<double>(n + i) / fs));
                for (std::size_t c = 0; c < numChannels; ++c)
                    buffers[c][static_cast<std::size_t>(i)] = activeChannels[c] ? v : 0.0f;
            }
            meter.process(pointers.data(), static_cast<int>(numChannels), todo);
            n += todo;
            remaining -= todo;
        }
    }
}

inline void feedStereoSine(loudness::LoudnessMeter& meter, const std::vector<Segment>& segments)
{
    feedSine(meter, segments, {true, true});
}

} // namespace testsignals
