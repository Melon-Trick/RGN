// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <algorithm>
#include <cstddef>
#include <memory_resource>
#include <new>

namespace rgn {
// Standard resource adapter, not a general allocator. O(1) accounting and O(1)
// retained counters per allocation; upstream allocation/deallocation costs and
// metadata are excluded. Counts requested live bytes, including transient vector
// growth, not just logical elements. Identity equality prevents cross-quota frees.
// The upstream outlives this resource, which outlives all its allocations.
// Counters and flags require external synchronization if shared across threads.
// Both failure flags latch; allocationFailed() means the upstream threw.
class QuotaResource final : public std::pmr::memory_resource {
public:
    // Preserve the cause through standard PMR arenas; existing bad_alloc
    // handlers still catch this. Upstream failures retain their original type.
    class LimitExceeded final : public std::bad_alloc {};
    QuotaResource(std::size_t limit, std::pmr::memory_resource& upstream)
        : limit_(limit), upstream_(upstream) {}
    QuotaResource(const QuotaResource&) = delete;
    QuotaResource& operator=(const QuotaResource&) = delete;
    std::size_t limit() const noexcept {
        return limit_;
    }
    std::size_t resident() const noexcept {
        return resident_;
    }
    std::size_t peak() const noexcept {
        return peak_;
    }
    bool exhausted() const noexcept {
        return exhausted_;
    }
    bool allocationFailed() const noexcept {
        return allocationFailed_;
    }

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (bytes > limit_ - resident_) {
            exhausted_ = true;
            throw LimitExceeded();
        }
        void* pointer{};
        try {
            pointer = upstream_.allocate(bytes, alignment);
        } catch (const std::bad_alloc&) {
            allocationFailed_ = true;
            throw;
        }
        resident_ += bytes;
        peak_ = std::max(peak_, resident_);
        return pointer;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        upstream_.deallocate(pointer, bytes, alignment);
        resident_ -= bytes;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    std::size_t limit_, resident_{}, peak_{};
    std::pmr::memory_resource& upstream_;
    bool exhausted_{}, allocationFailed_{};
};
} // namespace rgn
