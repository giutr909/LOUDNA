// SPDX-License-Identifier: AGPL-3.0-or-later
#include "BridgeInput.h"

#include "Log.h"

#include <array>

namespace lm {

namespace {
constexpr std::uint32_t kReadFrames = 4800;

loudness::ChannelInfo speaker(const char* label, double azimuth, bool lfe = false)
{
    loudness::ChannelInfo c;
    c.label = label;
    c.azimuthDeg = azimuth;
    c.isLfe = lfe;
    return c;
}
} // namespace

loudness::ChannelLayout bridgeLayout(lmbridge::SpeakerLayout layout, std::uint32_t channels)
{
    using L = lmbridge::SpeakerLayout;
    const auto l = speaker("L", 30.0), r = speaker("R", -30.0), c = speaker("C", 0.0), lfe = speaker("LFE", 0.0, true);
    switch (layout) {
    case L::Mono:
        if (channels == 1)
            return loudness::ChannelLayout::mono();
        break;
    case L::Stereo:
        if (channels == 2)
            return loudness::ChannelLayout::stereo();
        break;
    case L::TwoPointOne:
        if (channels == 3)
            return {"2.1", {l, r, lfe}};
        break;
    case L::FourPointZero:
        if (channels == 4)
            return {"4.0", {l, r, c, speaker("Cs", 180.0)}};
        break;
    case L::FourPointOne:
        if (channels == 5)
            return {"4.1", {l, r, c, lfe, speaker("Cs", 180.0)}};
        break;
    case L::FivePointOne:
        if (channels == 6)
            return {"5.1", {l, r, c, lfe, speaker("Ls", 110.0), speaker("Rs", -110.0)}};
        break;
    case L::SevenPointOne:
        // OBS order: FL FR FC LFE RL RR SL SR (rear at 150 deg, sides at 90 deg).
        if (channels == 8)
            return {"7.1", {l, r, c, lfe, speaker("Lrs", 150.0), speaker("Rrs", -150.0), speaker("Lss", 90.0),
                            speaker("Rss", -90.0)}};
        break;
    case L::Unknown:
        break;
    }
    return loudness::ChannelLayout::forChannelCount(channels);
}

BridgeInput::BridgeInput(MeterProcessor& processor) : juce::Thread("OBS audio bridge"), processor_(processor) {}

BridgeInput::~BridgeInput() { stop(); }

std::vector<lmbridge::SourceInfo> BridgeInput::sources() { return listing_.sources(); }

juce::String BridgeInput::sourceName() const
{
    const juce::ScopedLock sl(nameLock_);
    return sourceName_;
}

void BridgeInput::start(const juce::String& name)
{
    stop();
    {
        const juce::ScopedLock sl(nameLock_);
        sourceName_ = name;
    }
    overruns_.store(0);
    state_.store(State::Waiting);
    processor_.beginExternalInput();
    startThread(juce::Thread::Priority::high);
    log::info("OBS input selected: '" + name + "'");
}

void BridgeInput::stop()
{
    if (isThreadRunning())
        stopThread(2000);
    if (state_.exchange(State::Off) != State::Off)
        processor_.endExternalInput();
}

bool BridgeInput::connect(lmbridge::Reader& reader)
{
    const auto wanted = sourceName().toStdString();
    for (const auto& s : reader.sources())
        if (s.name == wanted && reader.attach(s.slot, s.session))
            return true;
    return false;
}

void BridgeInput::run()
{
    lmbridge::Reader reader;
    std::array<std::vector<float>, lmbridge::kMaxChannels> buffers;
    std::array<float*, lmbridge::kMaxChannels> planes{};
    for (size_t c = 0; c < buffers.size(); ++c) {
        buffers[c].assign(kReadFrames, 0.0f);
        planes[c] = buffers[c].data();
    }

    bool attached = false;
    std::uint32_t idleMs = 0;
    while (!threadShouldExit()) {
        if (!attached) {
            attached = connect(reader);
            if (!attached) {
                state_.store(State::Waiting);
                wait(250);
                continue;
            }
            log::info("OBS input connected: '" + sourceName() + "'");
        }

        const auto block = reader.read(planes.data(), kReadFrames);
        overruns_.store(block.overruns);
        if (block.sessionEnded) {
            attached = false;
            reader.detach();
            log::warning("OBS input '" + sourceName() + "' went away; waiting for it");
            continue;
        }
        if (block.formatChanged) {
            const auto layout = bridgeLayout(block.layout, block.channels);
            processor_.processExternal(planes.data(), 0, 0, block.sampleRate, &layout);
        }
        if (block.frames == 0) {
            idleMs += 5;
            if (idleMs > lmbridge::kStaleAfterMs)
                state_.store(State::Waiting); // source silent / stopped in OBS
            wait(5);
            continue;
        }
        idleMs = 0;
        state_.store(State::Connected);
        processor_.processExternal(planes.data(), static_cast<int>(block.channels), static_cast<int>(block.frames),
                                   block.sampleRate, nullptr);
    }
}

} // namespace lm
