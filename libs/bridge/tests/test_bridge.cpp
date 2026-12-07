// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include "lmbridge/AudioBridge.hpp"

#include <array>
#include <memory>
#include <vector>

using namespace lmbridge;

namespace {

struct Planes {
    explicit Planes(std::uint32_t frames)
    {
        for (auto& b : buffers)
            b.assign(frames, 0.0f);
        for (int c = 0; c < kMaxChannels; ++c)
            pointers[static_cast<size_t>(c)] = buffers[static_cast<size_t>(c)].data();
    }
    std::array<std::vector<float>, kMaxChannels> buffers;
    std::array<float*, kMaxChannels> pointers{};
};

void writeRamp(Writer& w, std::uint32_t channels, std::uint32_t frames, float& next)
{
    std::array<std::vector<float>, kMaxChannels> data;
    std::array<const float*, kMaxChannels> ptrs{};
    for (std::uint32_t c = 0; c < channels; ++c) {
        data[c].resize(frames);
        for (std::uint32_t i = 0; i < frames; ++i)
            data[c][i] = next + static_cast<float>(i) + 1000.0f * static_cast<float>(c);
        ptrs[c] = data[c].data();
    }
    next += static_cast<float>(frames);
    w.write(ptrs.data(), channels, frames);
}

} // namespace

TEST_CASE("Bridge: writer appears in the source list and audio round-trips", "[bridge]")
{
    Writer writer;
    REQUIRE(writer.open());
    writer.setName("Mic/Aux \xc3\xa1udio");
    writer.setFormat(48000, 2, SpeakerLayout::Stereo);

    Reader reader;
    REQUIRE(reader.open());
    const auto sources = reader.sources();
    const SourceInfo* mine = nullptr;
    for (const auto& s : sources)
        if (s.name == "Mic/Aux \xc3\xa1udio")
            mine = &s;
    REQUIRE(mine != nullptr);
    CHECK(mine->sampleRate == 48000);
    CHECK(mine->channels == 2);
    CHECK(mine->layout == SpeakerLayout::Stereo);
    REQUIRE(reader.attach(mine->slot, mine->session));

    float next = 0.0f;
    writeRamp(writer, 2, 1024, next);
    writeRamp(writer, 2, 1024, next);

    Planes out(4096);
    auto block = reader.read(out.pointers.data(), 4096);
    CHECK(block.formatChanged);
    REQUIRE(block.frames == 2048);
    CHECK(block.channels == 2);
    CHECK(out.buffers[0][0] == 0.0f);
    CHECK(out.buffers[0][2047] == 2047.0f);
    CHECK(out.buffers[1][10] == 1010.0f);

    block = reader.read(out.pointers.data(), 4096);
    CHECK(block.frames == 0);
    CHECK_FALSE(block.formatChanged);
}

TEST_CASE("Bridge: ring wrap-around keeps the data contiguous", "[bridge]")
{
    Writer writer;
    REQUIRE(writer.open());
    writer.setName("wrap test");
    writer.setFormat(48000, 1, SpeakerLayout::Mono);
    Reader reader;
    REQUIRE(reader.open());
    SourceInfo info;
    int slot = -1;
    for (const auto& s : reader.sources())
        if (s.name == "wrap test")
            slot = s.slot, info = s;
    REQUIRE(slot >= 0);
    REQUIRE(reader.attach(slot, info.session));

    Planes out(8192);
    float next = 0.0f;
    float expected = 0.0f;
    for (int round = 0; round < 40; ++round) { // 40 x 4000 frames > 2 x capacity
        writeRamp(writer, 1, 4000, next);
        const auto block = reader.read(out.pointers.data(), 8192);
        REQUIRE(block.frames == 4000);
        for (std::uint32_t i = 0; i < block.frames; ++i)
            REQUIRE(out.buffers[0][i] == expected + static_cast<float>(i));
        expected += 4000.0f;
    }
    CHECK(reader.read(out.pointers.data(), 8192).overruns == 0);
}

TEST_CASE("Bridge: a slow reader skips ahead and reports an overrun", "[bridge]")
{
    Writer writer;
    REQUIRE(writer.open());
    writer.setName("overrun test");
    writer.setFormat(48000, 1, SpeakerLayout::Mono);
    Reader reader;
    REQUIRE(reader.open());
    int slot = -1;
    std::uint64_t session = 0;
    for (const auto& s : reader.sources())
        if (s.name == "overrun test")
            slot = s.slot, session = s.session;
    REQUIRE(reader.attach(slot, session));

    float next = 0.0f;
    for (int i = 0; i < 100; ++i)
        writeRamp(writer, 1, 1024, next); // 102400 frames > capacity
    Planes out(kCapacity);
    const auto block = reader.read(out.pointers.data(), kCapacity);
    CHECK(block.overruns == 1);
    CHECK(block.frames == kCapacity / 2);
    CHECK(out.buffers[0][block.frames - 1] == next - 1.0f); // newest sample is the last one
}

TEST_CASE("Bridge: format change and session end are reported", "[bridge]")
{
    auto writer = std::make_unique<Writer>();
    REQUIRE(writer->open());
    writer->setName("format test");
    writer->setFormat(44100, 2, SpeakerLayout::Stereo);
    Reader reader;
    REQUIRE(reader.open());
    int slot = -1;
    std::uint64_t session = 0;
    for (const auto& s : reader.sources())
        if (s.name == "format test")
            slot = s.slot, session = s.session;
    REQUIRE(reader.attach(slot, session));
    Planes out(2048);
    CHECK(reader.read(out.pointers.data(), 2048).formatChanged);

    writer->setFormat(48000, 6, SpeakerLayout::FivePointOne);
    float next = 0.0f;
    writeRamp(*writer, 6, 480, next);
    auto block = reader.read(out.pointers.data(), 2048);
    CHECK(block.formatChanged);
    CHECK(block.sampleRate == 48000);
    CHECK(block.channels == 6);
    CHECK(block.layout == SpeakerLayout::FivePointOne);
    CHECK(block.frames == 480);

    writer.reset(); // filter removed in OBS
    CHECK(reader.read(out.pointers.data(), 2048).sessionEnded);
}

TEST_CASE("Bridge: several writers get distinct slots", "[bridge]")
{
    Writer a, b;
    REQUIRE(a.open());
    REQUIRE(b.open());
    a.setName("source A");
    b.setName("source B");
    Reader reader;
    REQUIRE(reader.open());
    int foundA = -1, foundB = -1;
    for (const auto& s : reader.sources()) {
        if (s.name == "source A")
            foundA = s.slot;
        if (s.name == "source B")
            foundB = s.slot;
    }
    CHECK(foundA >= 0);
    CHECK(foundB >= 0);
    CHECK(foundA != foundB);
}

TEST_CASE("Bridge: an implausible sample rate is not read", "[bridge]")
{
    Writer writer;
    REQUIRE(writer.open());
    writer.setName("bad rate");
    writer.setFormat(4000000000u, 2, SpeakerLayout::Stereo);

    Reader reader;
    REQUIRE(reader.open());
    const SourceInfo* mine = nullptr;
    const auto sources = reader.sources();
    for (const auto& s : sources)
        if (s.name == "bad rate")
            mine = &s;
    REQUIRE(mine != nullptr);
    REQUIRE(reader.attach(mine->slot, mine->session));

    float next = 0.0f;
    writeRamp(writer, 2, 512, next);
    Planes out(1024);
    auto block = reader.read(out.pointers.data(), 1024);
    CHECK(block.frames == 0);

    writer.setFormat(48000, 2, SpeakerLayout::Stereo);
    writeRamp(writer, 2, 512, next);
    block = reader.read(out.pointers.data(), 1024);
    CHECK(block.formatChanged);
    CHECK(block.frames > 0);
}
