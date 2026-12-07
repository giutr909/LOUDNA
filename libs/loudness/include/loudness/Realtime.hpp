// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <type_traits>

namespace loudness {

/// Lock-free triple buffer: one producer (audio thread) publishes the latest
/// value, one consumer (UI thread) reads the most recent one. Neither side
/// ever blocks or allocates.
template <typename T>
class TripleBuffer {
    static_assert(std::is_trivially_copyable_v<T>, "TripleBuffer requires a trivially copyable type");

public:
    /// Producer side.
    void publish(const T& value) noexcept
    {
        buffers_[backIndex_] = value;
        const auto prev = middle_.exchange(static_cast<unsigned>(backIndex_) | kDirty, std::memory_order_acq_rel);
        backIndex_ = prev & kIndexMask;
    }

    /// Consumer side: returns true and updates `out` when a new value exists.
    bool read(T& out) noexcept
    {
        if ((middle_.load(std::memory_order_acquire) & kDirty) == 0)
            return false;
        const auto prev = middle_.exchange(static_cast<unsigned>(frontIndex_), std::memory_order_acq_rel);
        frontIndex_ = prev & kIndexMask;
        out = buffers_[frontIndex_];
        return true;
    }

private:
    static constexpr unsigned kDirty = 4u;
    static constexpr unsigned kIndexMask = 3u;

    std::array<T, 3> buffers_{};
    std::atomic<unsigned> middle_{1u};
    unsigned backIndex_ = 0u;  // owned by producer
    unsigned frontIndex_ = 2u; // owned by consumer
};

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4324) // padding from alignas is intentional (avoids false sharing)
#endif

/// Bounded single-producer / single-consumer FIFO. Push fails (drops the
/// value) when full instead of blocking the audio thread.
template <typename T, std::size_t Capacity>
class SpscQueue {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    bool push(const T& value) noexcept
    {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto tail = tail_.load(std::memory_order_acquire);
        if (head - tail >= Capacity)
            return false;
        items_[head & (Capacity - 1)] = value;
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    std::optional<T> pop() noexcept
    {
        const auto tail = tail_.load(std::memory_order_relaxed);
        const auto head = head_.load(std::memory_order_acquire);
        if (tail == head)
            return std::nullopt;
        T value = items_[tail & (Capacity - 1)];
        tail_.store(tail + 1, std::memory_order_release);
        return value;
    }

private:
    std::array<T, Capacity> items_{};
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

} // namespace loudness
