// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context/context.h"
#include "../execution/values.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation {
// Per-operation observation, never a quota/grant reset. O(1) delegation and state
// per allocate/free, no allocation directory; upstream/allocator costs excluded.
class SessionMemory final : public std::pmr::memory_resource {
public:
    explicit SessionMemory(std::size_t cap) : quota_(cap, *std::pmr::new_delete_resource()) {}
    void begin() noexcept {
        failure_ = rgn::NavigationIssue::none;
    }
    rgn::NavigationIssue failure() const noexcept {
        return failure_;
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
struct SessionPeer {
    SessionPeer(const RequestPeer& source, std::uint64_t workLimit, std::size_t bytes)
        : input(source.value), live(source.current), snapshot(source.snapshot),
          work(std::make_unique<rgn::WorkBudget>(workLimit)), memory(bytes) {}
    // Destruction: session, then its PMR/grant and captured inputs. Replacement
    // grant pointers move only after committed; no referenced grant lives on stack.
    rgn::AgentPlanRequest input;
    std::shared_ptr<movement::World> live, snapshot;
    rgn::SourceRevision snapshotRevision;
    std::unique_ptr<rgn::WorkBudget> work;
    std::unique_ptr<rgn::WorkBudget> executionWork;
    SessionMemory memory;
    rgn::NavigationIssue terminalResource{rgn::NavigationIssue::none};
    std::unique_ptr<rgn::NavigationSession> value;
    execution::View executionView() const {
        return {value->execution(), value->arrival(), value->pending()};
    }
    void begin() {
        memory.begin();
        if (live)
            live->reset();
        if (snapshot)
            snapshot->reset();
    }
    void settled() {
        if (value && value->report().phase == rgn::NavigationSessionPhase::failed
            && memory.failure() != rgn::NavigationIssue::none)
            terminalResource = memory.failure();
    }
};
SessionPeer& sessionPeer(jlong);
}
