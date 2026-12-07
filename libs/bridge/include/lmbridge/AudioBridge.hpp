// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Local audio bridge: lets a host integration (the OBS Studio filter) send
// audio to the LOUDNA application on the same computer through a
// block of shared memory. Nothing leaves the computer: no network, no files.
//
// Layout: a fixed number of slots; each slot is owned by one writer (one OBS
// filter instance) and holds a lock-free, single-writer ring buffer of planar
// 32-bit float audio. Readers never block the writer: if a reader falls behind
// by more than the ring capacity it skips ahead and reports an overrun.

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace lmbridge {

inline constexpr std::uint32_t kMagic = 0x314D424Cu; // "LBM1"
inline constexpr std::uint32_t kVersion = 1;
inline constexpr int kSlotCount = 8;
inline constexpr int kMaxChannels = 8;            // OBS supports up to 7.1
inline constexpr std::uint32_t kCapacity = 1u << 16; // frames per channel (~1.3 s at 48 kHz)
inline constexpr std::uint64_t kStaleAfterMs = 3000; // writer considered idle after this
// Any process of the same user can write to the shared block: the reader only
// accepts sample rates in this range (outside it the stream is not read).
inline constexpr std::uint32_t kMinSampleRate = 8000;
inline constexpr std::uint32_t kMaxSampleRate = 768000;

/// Channel order of the stream (matches the OBS speaker layouts).
enum class SpeakerLayout : std::uint32_t {
    Unknown = 0,
    Mono = 1,
    Stereo = 2,
    TwoPointOne = 3,  // FL FR LFE
    FourPointZero = 4, // FL FR FC RC
    FourPointOne = 5, // FL FR FC LFE RC
    FivePointOne = 6, // FL FR FC LFE RL RR
    SevenPointOne = 8, // FL FR FC LFE RL RR SL SR
};

/// Monotonic milliseconds shared by all processes of the machine.
std::uint64_t nowMs() noexcept;

struct SourceInfo {
    int slot = -1;
    std::uint64_t session = 0; ///< changes whenever the slot gets a new owner
    std::string name;          ///< UTF-8 display name (e.g. the OBS source name)
    std::uint32_t sampleRate = 0;
    std::uint32_t channels = 0;
    SpeakerLayout layout = SpeakerLayout::Unknown;
    bool active = false;       ///< audio received recently
};

class SharedRegion;

/// Writer side (one per OBS filter instance). Real-time safe after open():
/// write() never allocates, locks or makes system calls.
class Writer {
public:
    Writer();
    ~Writer();
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;

    /// Opens (or creates) the shared region and claims a free slot.
    bool open();
    void close();
    [[nodiscard]] bool isOpen() const noexcept { return slot_ >= 0; }

    /// Copies a NUL-terminated UTF-8 name (truncated to 255 bytes). No allocation.
    void setName(const char* utf8Name) noexcept;
    void setFormat(std::uint32_t sampleRate, std::uint32_t channels, SpeakerLayout layout) noexcept;
    /// Appends `frames` frames of planar audio (`channels` pointers).
    void write(const float* const* planes, std::uint32_t channels, std::uint32_t frames) noexcept;

private:
    SharedRegion* region_ = nullptr;
    int slot_ = -1;
};

/// Reader side (the application).
class Reader {
public:
    Reader();
    ~Reader();
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;

    /// Opens the shared region if a writer created it. Cheap to call again.
    bool open();
    [[nodiscard]] bool isOpen() const noexcept { return region_ != nullptr; }

    /// Slots that currently have an owner.
    [[nodiscard]] std::vector<SourceInfo> sources();
    [[nodiscard]] bool info(int slot, SourceInfo& out);

    /// Starts reading a slot from its current position.
    bool attach(int slot, std::uint64_t session);
    void detach() noexcept { slot_ = -1; }

    struct Block {
        std::uint32_t frames = 0;
        std::uint32_t channels = 0;
        std::uint32_t sampleRate = 0;
        SpeakerLayout layout = SpeakerLayout::Unknown;
        bool formatChanged = false;
        bool sessionEnded = false;  ///< the writer went away or the slot was reused
        std::uint64_t overruns = 0; ///< total number of times data was skipped
    };

    /// Copies up to `maxFrames` new frames into `planes` (kMaxChannels
    /// buffers of at least maxFrames floats). Returns what was read.
    Block read(float* const* planes, std::uint32_t maxFrames);

private:
    SharedRegion* region_ = nullptr;
    int slot_ = -1;
    std::uint64_t session_ = 0;
    std::uint64_t position_ = 0;
    std::uint32_t formatGeneration_ = 0;
    std::uint64_t overruns_ = 0;
};

} // namespace lmbridge
