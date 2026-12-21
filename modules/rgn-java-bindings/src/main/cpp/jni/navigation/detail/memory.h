// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
namespace rgn_java::jni::navigation {
// Per-operation observation, never a quota/grant reset. O(1) delegation and state
// per allocate/free, no allocation directory; upstream/allocator costs excluded.
class OwnerMemory final : public std::pmr::memory_resource {
public:
    explicit OwnerMemory(std::size_t cap) : quota_(cap, *std::pmr::new_delete_resource()) {}
    void begin() noexcept {
        failure_ = rgn::NavigationIssue::none;
    }
    rgn::NavigationIssue failure() const noexcept {
        return failure_;
    }
    rgn::NavigationFrameMemory frameMemory() const noexcept {
        return {quota_.limit(), quota_.resident(), quota_.peak()};
    }
    std::size_t resident() const noexcept {
        return quota_.resident();
    }
    std::size_t peak() const noexcept {
        return quota_.peak();
    }

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        try {
            return quota_.allocate(bytes, alignment);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure_ = rgn::NavigationIssue::memoryLimit;
            throw;
        } catch (const std::bad_alloc&) {
            failure_ = rgn::NavigationIssue::allocationFailure;
            throw;
        }
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        quota_.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    rgn::QuotaResource quota_;
    rgn::NavigationIssue failure_{rgn::NavigationIssue::none};
};
}
