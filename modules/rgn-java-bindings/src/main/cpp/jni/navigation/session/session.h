// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context/context.h"
#include "../execution/values.h"
#include "../detail/memory.h"

namespace rgn_java::jni::navigation {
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
    OwnerMemory memory;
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
