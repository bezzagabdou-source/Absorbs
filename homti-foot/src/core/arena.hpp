// Homti Engine — memory.
// Linear (bump) arena for per-frame scratch and pooled fixed-size blocks for
// simulation objects. The hot path never calls new/delete (brief §A rules).
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>

namespace homti::memory {

/// Bump allocator over a caller-owned buffer. Not thread-safe (frame-local).
class Arena {
public:
    Arena() = default;
    Arena(void* buffer, std::size_t bytes) { reset(buffer, bytes); }

    void reset(void* buffer, std::size_t bytes) {
        base_ = static_cast<std::byte*>(buffer);
        capacity_ = bytes;
        offset_ = 0;
        peak_ = 0;
    }

    void* allocate(std::size_t bytes, std::size_t align = alignof(std::max_align_t)) {
        if (base_ == nullptr || bytes == 0)
            return nullptr;
        const std::size_t aligned = (offset_ + (align - 1)) & ~(align - 1);
        if (aligned + bytes > capacity_)
            return nullptr; // caller handles OOM
        offset_ = aligned + bytes;
        if (offset_ > peak_)
            peak_ = offset_;
        return base_ + aligned;
    }

    template <typename T, typename... Args>
    T* make(Args&&... args) {
        static_assert(std::is_trivially_destructible_v<T>,
                      "Arena does not run destructors; use only POD-like types");
        void* p = allocate(sizeof(T), alignof(T));
        if (p == nullptr)
            return nullptr;
        return new (p) T(static_cast<Args&&>(args)...);
    }

    void rewind() { offset_ = 0; }

    std::size_t used() const { return offset_; }
    std::size_t capacity() const { return capacity_; }
    std::size_t peak() const { return peak_; }

private:
    std::byte* base_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t offset_ = 0;
    std::size_t peak_ = 0;
};

/// Free-list pool of fixed-size blocks. O(1) acquire/release, no fragmentation.
template <typename T, std::size_t N>
class Pool {
public:
    static_assert(N > 0);

    Pool() {
        for (std::size_t i = 0; i + 1 < N; ++i) {
            freeList_[i] = static_cast<std::int32_t>(i + 1);
        }
        freeList_[N - 1] = -1;
        head_ = 0;
        live_ = 0;
    }

    T* acquire() {
        if (head_ < 0)
            return nullptr;
        const std::int32_t idx = head_;
        head_ = freeList_[idx];
        ++live_;
        return reinterpret_cast<T*>(slots_ + idx * sizeof(T));
    }

    void release(T* p) {
        if (p == nullptr)
            return;
        const auto off = reinterpret_cast<std::byte*>(p) - slots_;
        if (off < 0 || static_cast<std::size_t>(off) % sizeof(T) != 0)
            return;
        const std::int32_t idx =
            static_cast<std::int32_t>(off / static_cast<std::ptrdiff_t>(sizeof(T)));
        if (idx < 0 || idx >= static_cast<std::int32_t>(N))
            return;
        freeList_[idx] = head_;
        head_ = idx;
        if (live_ > 0)
            --live_;
    }

    std::size_t live() const { return live_; }
    std::size_t capacity() const { return N; }
    bool empty() const { return live_ == 0; }
    bool full() const { return head_ < 0; }

private:
    alignas(T) std::byte slots_[N * sizeof(T)];
    std::int32_t freeList_[N];
    std::int32_t head_ = -1;
    std::size_t live_ = 0;
};

} // namespace homti::memory
