// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Test tool: plays the role of the OBS filter. Sends a 997 Hz sine to the
// local audio bridge in real time so the application can be tested without
// OBS Studio.
//
//   bridge_sender [name] [seconds] [dBFS] [channels]
//   defaults:      "Test source" 20 -18 2
//
// A stereo sine at -18 dBFS measures -18.0 LUFS (ITU-R BS.1770).

#include "lmbridge/AudioBridge.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char* argv[])
{
    const std::string name = argc > 1 ? argv[1] : "Test source";
    const double seconds = argc > 2 ? std::atof(argv[2]) : 20.0;
    const double dbfs = argc > 3 ? std::atof(argv[3]) : -18.0;
    const int channels = argc > 4 ? std::atoi(argv[4]) : 2;
    if (channels < 1 || channels > lmbridge::kMaxChannels) {
        std::fprintf(stderr, "channels must be 1..%d\n", lmbridge::kMaxChannels);
        return 2;
    }

    lmbridge::Writer writer;
    if (!writer.open()) {
        std::fprintf(stderr, "could not open the bridge\n");
        return 1;
    }
    constexpr std::uint32_t rate = 48000, block = 480; // 10 ms
    writer.setName(name.c_str());
    writer.setFormat(rate, static_cast<std::uint32_t>(channels),
                     channels == 2 ? lmbridge::SpeakerLayout::Stereo
                                   : (channels == 1 ? lmbridge::SpeakerLayout::Mono : lmbridge::SpeakerLayout::Unknown));

    const double amp = std::pow(10.0, dbfs / 20.0);
    std::vector<std::vector<float>> data(static_cast<size_t>(channels), std::vector<float>(block));
    std::vector<const float*> planes(static_cast<size_t>(channels));
    const auto blocks = static_cast<long long>(seconds * rate / block);
    auto next = std::chrono::steady_clock::now();
    long long n = 0;
    for (long long b = 0; b < blocks; ++b) {
        for (std::uint32_t i = 0; i < block; ++i, ++n) {
            const auto v = static_cast<float>(amp * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / rate));
            for (auto& ch : data)
                ch[i] = v;
        }
        for (size_t c = 0; c < data.size(); ++c)
            planes[c] = data[c].data();
        writer.write(planes.data(), static_cast<std::uint32_t>(channels), block);
        next += std::chrono::milliseconds(10);
        std::this_thread::sleep_until(next);
    }
    std::printf("sent %.1f s of audio as '%s'\n", seconds, name.c_str());
    return 0;
}
