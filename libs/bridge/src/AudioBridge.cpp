// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lmbridge/AudioBridge.hpp"

#include <algorithm>
#include <cstring>
#include <new>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#endif

namespace lmbridge {

namespace {

static_assert(std::atomic<std::uint64_t>::is_always_lock_free, "64-bit atomics must be lock-free");
static_assert(std::atomic<std::uint32_t>::is_always_lock_free, "32-bit atomics must be lock-free");

constexpr std::uint32_t kMask = kCapacity - 1;
static_assert((kCapacity & kMask) == 0, "capacity must be a power of two");

struct alignas(64) SlotHeader {
    std::atomic<std::uint32_t> state;            // 0 = free, 1 = owned
    std::atomic<std::uint32_t> ownerPid;
    std::atomic<std::uint64_t> session;
    std::atomic<std::uint64_t> heartbeatMs;      // last write() or claim
    std::atomic<std::uint32_t> formatGeneration; // odd while the format is being changed
    std::atomic<std::uint32_t> sampleRate;
    std::atomic<std::uint32_t> channels;
    std::atomic<std::uint32_t> layout;
    std::atomic<std::uint32_t> nameSequence;     // odd while the name is being written
    char name[256];
    alignas(64) std::atomic<std::uint64_t> writeFrames; // total frames written
};

struct Slot {
    SlotHeader header;
    float samples[kMaxChannels][kCapacity];
};

struct Block {
    std::atomic<std::uint32_t> magic;
    std::uint32_t version;
    std::uint32_t slotCount;
    std::uint32_t capacity;
    Slot slots[kSlotCount];
};

constexpr std::size_t kRegionSize = sizeof(Block);

#if defined(_WIN32)
constexpr const wchar_t* kRegionName = L"Local\\LoudnaAudioBridge1";
#else
constexpr const char* kRegionName = "/loudna-audio-bridge-1";
#endif

std::uint32_t currentPid() noexcept
{
#if defined(_WIN32)
    return static_cast<std::uint32_t>(GetCurrentProcessId());
#else
    return static_cast<std::uint32_t>(getpid());
#endif
}

bool processAlive(std::uint32_t pid) noexcept
{
    if (pid == 0)
        return false;
#if defined(_WIN32)
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (h == nullptr)
        return GetLastError() == ERROR_ACCESS_DENIED; // exists but not ours to open
    DWORD code = 0;
    const bool alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return alive;
#else
    return kill(static_cast<pid_t>(pid), 0) == 0;
#endif
}

} // namespace

std::uint64_t nowMs() noexcept
{
#if defined(_WIN32)
    return GetTickCount64();
#else
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000u + static_cast<std::uint64_t>(ts.tv_nsec) / 1000000u;
#endif
}

/// Maps the shared block (created by writers, opened read-only by readers).
class SharedRegion {
public:
    static SharedRegion* open(bool create)
    {
        auto* region = new (std::nothrow) SharedRegion();
        if (region == nullptr)
            return nullptr;
        if (!region->map(create)) {
            delete region;
            return nullptr;
        }
        return region;
    }

    ~SharedRegion()
    {
#if defined(_WIN32)
        if (view_ != nullptr)
            UnmapViewOfFile(view_);
        if (mapping_ != nullptr)
            CloseHandle(mapping_);
#else
        if (view_ != nullptr)
            munmap(view_, kRegionSize);
#endif
    }

    Block& block() noexcept { return *static_cast<Block*>(view_); }

private:
    bool map(bool create)
    {
#if defined(_WIN32)
        if (create) {
            const auto size = static_cast<unsigned long long>(kRegionSize);
            mapping_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                          static_cast<DWORD>(size >> 32), static_cast<DWORD>(size & 0xffffffffu),
                                          kRegionName);
        } else {
            mapping_ = OpenFileMappingW(FILE_MAP_READ, FALSE, kRegionName);
        }
        if (mapping_ == nullptr)
            return false;
        view_ = MapViewOfFile(mapping_, create ? FILE_MAP_ALL_ACCESS : FILE_MAP_READ, 0, 0, kRegionSize);
        if (view_ == nullptr)
            return false;
#else
        const int fd = create ? shm_open(kRegionName, O_RDWR | O_CREAT, 0600) : shm_open(kRegionName, O_RDONLY, 0);
        if (fd < 0)
            return false;
        if (create) {
            struct stat st {};
            if (fstat(fd, &st) != 0 || (static_cast<std::size_t>(st.st_size) < kRegionSize &&
                                        ftruncate(fd, static_cast<off_t>(kRegionSize)) != 0)) {
                ::close(fd);
                return false;
            }
        }
        void* p = mmap(nullptr, kRegionSize, create ? (PROT_READ | PROT_WRITE) : PROT_READ, MAP_SHARED, fd, 0);
        ::close(fd);
        if (p == MAP_FAILED)
            return false;
        view_ = p;
#endif
        auto& b = block();
        if (create) {
            // New mappings are zero-filled; the first writer stamps the header.
            std::uint32_t expected = 0;
            if (b.magic.load(std::memory_order_acquire) == 0) {
                b.version = kVersion;
                b.slotCount = kSlotCount;
                b.capacity = kCapacity;
                b.magic.compare_exchange_strong(expected, kMagic, std::memory_order_acq_rel);
            }
        }
        return b.magic.load(std::memory_order_acquire) == kMagic && b.version == kVersion &&
               b.slotCount == static_cast<std::uint32_t>(kSlotCount) && b.capacity == kCapacity;
    }

#if defined(_WIN32)
    HANDLE mapping_ = nullptr;
#endif
    void* view_ = nullptr;
};

//==============================================================================
Writer::Writer() = default;
Writer::~Writer() { close(); }

bool Writer::open()
{
    if (slot_ >= 0)
        return true;
    if (region_ == nullptr)
        region_ = SharedRegion::open(true);
    if (region_ == nullptr)
        return false;

    auto& b = region_->block();
    const auto now = nowMs();
    static std::atomic<std::uint32_t> counter{0};
    for (int i = 0; i < kSlotCount; ++i) {
        auto& h = b.slots[i].header;
        std::uint32_t expected = 0;
        bool claimed = h.state.compare_exchange_strong(expected, 1u, std::memory_order_acq_rel);
        if (!claimed) {
            // Reclaim slots left behind by a writer that crashed.
            const auto age = now - h.heartbeatMs.load(std::memory_order_acquire);
            if (age > 10 * kStaleAfterMs && !processAlive(h.ownerPid.load()))
                claimed = true;
        }
        if (!claimed)
            continue;

        h.ownerPid.store(currentPid());
        h.writeFrames.store(0, std::memory_order_relaxed);
        h.sampleRate.store(0);
        h.channels.store(0);
        h.layout.store(0);
        h.formatGeneration.fetch_add(2, std::memory_order_relaxed);
        h.nameSequence.store(0);
        h.name[0] = '\0';
        h.heartbeatMs.store(now, std::memory_order_relaxed);
        const std::uint64_t session = (now << 20) ^ (static_cast<std::uint64_t>(currentPid()) << 8) ^
                                      counter.fetch_add(1) ^ static_cast<std::uint64_t>(i);
        h.session.store(session == 0 ? 1 : session, std::memory_order_release);
        slot_ = i;
        return true;
    }
    return false;
}

void Writer::close()
{
    if (region_ != nullptr && slot_ >= 0) {
        auto& h = region_->block().slots[slot_].header;
        h.session.store(0, std::memory_order_release);
        h.ownerPid.store(0);
        h.state.store(0, std::memory_order_release);
    }
    slot_ = -1;
    delete region_;
    region_ = nullptr;
}

void Writer::setName(const char* utf8Name) noexcept
{
    if (slot_ < 0 || utf8Name == nullptr)
        return;
    auto& h = region_->block().slots[slot_].header;
    if (std::strncmp(h.name, utf8Name, sizeof(h.name) - 1) == 0)
        return;
    h.nameSequence.fetch_add(1, std::memory_order_acq_rel); // odd: writing
    std::size_t n = std::min(std::strlen(utf8Name), sizeof(h.name) - 1);
    // Do not cut a UTF-8 sequence in the middle.
    while (n > 0 && n < std::strlen(utf8Name) && (static_cast<unsigned char>(utf8Name[n]) & 0xC0u) == 0x80u)
        --n;
    std::memcpy(h.name, utf8Name, n);
    h.name[n] = '\0';
    h.nameSequence.fetch_add(1, std::memory_order_release); // even: done
}

void Writer::setFormat(std::uint32_t sampleRate, std::uint32_t channels, SpeakerLayout layout) noexcept
{
    if (slot_ < 0)
        return;
    auto& h = region_->block().slots[slot_].header;
    channels = std::min<std::uint32_t>(channels, kMaxChannels);
    if (h.sampleRate.load(std::memory_order_relaxed) == sampleRate && h.channels.load(std::memory_order_relaxed) == channels &&
        h.layout.load(std::memory_order_relaxed) == static_cast<std::uint32_t>(layout))
        return;
    h.formatGeneration.fetch_add(1, std::memory_order_acq_rel);
    h.sampleRate.store(sampleRate, std::memory_order_relaxed);
    h.channels.store(channels, std::memory_order_relaxed);
    h.layout.store(static_cast<std::uint32_t>(layout), std::memory_order_relaxed);
    h.formatGeneration.fetch_add(1, std::memory_order_release);
}

void Writer::write(const float* const* planes, std::uint32_t channels, std::uint32_t frames) noexcept
{
    if (slot_ < 0 || planes == nullptr)
        return;
    auto& slot = region_->block().slots[slot_];
    auto& h = slot.header;
    channels = std::min<std::uint32_t>(channels, kMaxChannels);
    std::uint64_t pos = h.writeFrames.load(std::memory_order_relaxed);
    std::uint32_t offset = 0; // frames of the input already copied
    while (offset < frames) {
        // At most half the ring per step, so a reader always sees whole steps.
        const std::uint32_t chunk = std::min(frames - offset, kCapacity / 2);
        const auto start = static_cast<std::uint32_t>(pos & kMask);
        const std::uint32_t first = std::min(chunk, kCapacity - start);
        for (std::uint32_t c = 0; c < channels; ++c) {
            if (planes[c] == nullptr)
                continue;
            std::memcpy(&slot.samples[c][start], planes[c] + offset, first * sizeof(float));
            if (chunk > first)
                std::memcpy(&slot.samples[c][0], planes[c] + offset + first, (chunk - first) * sizeof(float));
        }
        pos += chunk;
        offset += chunk;
        h.writeFrames.store(pos, std::memory_order_release);
    }
    h.heartbeatMs.store(nowMs(), std::memory_order_release);
}

//==============================================================================
Reader::Reader() = default;
Reader::~Reader() { delete region_; }

bool Reader::open()
{
    if (region_ == nullptr)
        region_ = SharedRegion::open(false);
    return region_ != nullptr;
}

bool Reader::info(int slot, SourceInfo& out)
{
    if (region_ == nullptr || slot < 0 || slot >= kSlotCount)
        return false;
    const auto& h = region_->block().slots[slot].header;
    if (h.state.load(std::memory_order_acquire) != 1u)
        return false;
    out.slot = slot;
    out.session = h.session.load(std::memory_order_acquire);
    if (out.session == 0)
        return false;

    for (int attempt = 0; attempt < 4; ++attempt) {
        const auto g0 = h.formatGeneration.load(std::memory_order_acquire);
        out.sampleRate = h.sampleRate.load(std::memory_order_relaxed);
        out.channels = std::min<std::uint32_t>(h.channels.load(std::memory_order_relaxed), kMaxChannels);
        out.layout = static_cast<SpeakerLayout>(h.layout.load(std::memory_order_relaxed));
        if ((g0 & 1u) == 0 && h.formatGeneration.load(std::memory_order_acquire) == g0)
            break;
    }
    char name[sizeof(h.name)] = {};
    for (int attempt = 0; attempt < 4; ++attempt) {
        const auto s0 = h.nameSequence.load(std::memory_order_acquire);
        std::memcpy(name, h.name, sizeof(name));
        name[sizeof(name) - 1] = '\0';
        if ((s0 & 1u) == 0 && h.nameSequence.load(std::memory_order_acquire) == s0)
            break;
    }
    out.name = name;
    out.active = nowMs() - h.heartbeatMs.load(std::memory_order_acquire) < kStaleAfterMs;
    return true;
}

std::vector<SourceInfo> Reader::sources()
{
    std::vector<SourceInfo> list;
    if (!open())
        return list;
    for (int i = 0; i < kSlotCount; ++i) {
        SourceInfo s;
        if (info(i, s))
            list.push_back(std::move(s));
    }
    return list;
}

bool Reader::attach(int slot, std::uint64_t session)
{
    SourceInfo s;
    if (!open() || !info(slot, s) || s.session != session)
        return false;
    const auto& h = region_->block().slots[slot].header;
    slot_ = slot;
    session_ = session;
    position_ = h.writeFrames.load(std::memory_order_acquire);
    formatGeneration_ = h.formatGeneration.load(std::memory_order_acquire) - 2; // report the format once
    return true;
}

Reader::Block Reader::read(float* const* planes, std::uint32_t maxFrames)
{
    Block result;
    result.overruns = overruns_;
    if (region_ == nullptr || slot_ < 0) {
        result.sessionEnded = true;
        return result;
    }
    const auto& slot = region_->block().slots[slot_];
    const auto& h = slot.header;
    if (h.state.load(std::memory_order_acquire) != 1u || h.session.load(std::memory_order_acquire) != session_) {
        result.sessionEnded = true;
        return result;
    }

    const auto generation = h.formatGeneration.load(std::memory_order_acquire);
    result.sampleRate = h.sampleRate.load(std::memory_order_relaxed);
    result.channels = std::min<std::uint32_t>(h.channels.load(std::memory_order_relaxed), kMaxChannels);
    result.layout = static_cast<SpeakerLayout>(h.layout.load(std::memory_order_relaxed));
    if ((generation & 1u) != 0 || result.channels == 0 || result.sampleRate < kMinSampleRate ||
        result.sampleRate > kMaxSampleRate)
        return result; // format being changed, not set yet or implausible
    if (generation != formatGeneration_) {
        formatGeneration_ = generation;
        result.formatChanged = true;
    }

    const auto written = h.writeFrames.load(std::memory_order_acquire);
    if (written < position_) { // writer restarted its counter
        position_ = written;
        return result;
    }
    if (written - position_ > kCapacity - kCapacity / 8) {
        position_ = written - kCapacity / 2;
        result.overruns = ++overruns_;
    }
    const auto available = static_cast<std::uint32_t>(std::min<std::uint64_t>(written - position_, maxFrames));
    if (available == 0)
        return result;

    const auto start = static_cast<std::uint32_t>(position_ & kMask);
    const std::uint32_t first = std::min(available, kCapacity - start);
    for (std::uint32_t c = 0; c < result.channels; ++c) {
        std::memcpy(planes[c], &slot.samples[c][start], first * sizeof(float));
        if (available > first)
            std::memcpy(planes[c] + first, &slot.samples[c][0], (available - first) * sizeof(float));
    }
    // If the writer lapped us while copying, the copy may be torn: drop it.
    const auto after = h.writeFrames.load(std::memory_order_acquire);
    if (after - position_ > kCapacity) {
        position_ = after - kCapacity / 2;
        result.overruns = ++overruns_;
        return result;
    }
    position_ += available;
    result.frames = available;
    return result;
}

} // namespace lmbridge
