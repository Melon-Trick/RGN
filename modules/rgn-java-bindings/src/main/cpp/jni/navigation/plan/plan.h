// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context/context.h"
#include <rgn/support/quota_resource.h>
#include <array>

namespace rgn_java::jni::navigation {
namespace regional {
struct RepairAttempt;
}
struct RegionalDestination {
    std::uint64_t topologyIdentity;
    rgn::SearchState state;
};
struct PlanPeer {
    PlanPeer(std::shared_ptr<movement::World> current,
             std::uint64_t maximumWork,
             std::size_t maximumBytes,
             std::pmr::memory_resource& upstream = *std::pmr::new_delete_resource(),
             std::shared_ptr<rgn::WorkBudget> sharedWork = {});
    ~PlanPeer();
    // O(1) control setup, independent of graph/geometry size: open borrows its
    // request only during creation. NavigationPlan owns its resolved config,
    // source/models/geometry and query; keeping AgentPlanRequest here would also
    // retain its unused context/registry roots. No graph traversal or copy.
    // controlBytes() excludes shared_ptr blocks, shared captures, allocator metadata and JVM.
    // Destruction: execution slot, plan, transferred allocator pins, local allocator/grant/world. A
    // transferred MovementExecution still borrows these three actual roots.
    std::shared_ptr<movement::World> world;
    rgn::WorkBudget localWork;
    const std::shared_ptr<rgn::WorkBudget> sharedWork;
    rgn::WorkBudget& work;
    std::shared_ptr<rgn::QuotaResource> memoryOwner;
    rgn::QuotaResource& memory;
    // At most current + staged sequence allocator pins. No graph/plan chain.
    // Retired consumed handles must close before their remaining query/path
    // allocations disappear; zero-resident roots retire before the next stage.
    std::array<std::shared_ptr<rgn::QuotaResource>, 2> regionalMemory;
    static constexpr std::size_t controlBytes() noexcept {
        return sizeof(PlanPeer) + sizeof(rgn::QuotaResource);
    }
    std::unique_ptr<rgn::NavigationPlan> value;
    std::unique_ptr<regional::RepairAttempt> regionalAttempt;
    void settleRegionalAttempt() noexcept;
    // A prepared sequence has no search configuration. Keep its actual inputs
    // on this same plan owner, before the execution slot in destruction order.
    struct DirectPreparation {
        std::unique_ptr<rgn::MovementEndpointQueries> queries;
        std::unique_ptr<rgn::MovementSequence> sequence;
        rgn::MovementChecks checks;
        rgn::MovementExecutionSettings settings;
    };
    std::optional<DirectPreparation> direct;
    const rgn::MovementSequence* prepared() const noexcept {
        return value ? value->prepared() : direct ? direct->sequence.get() : nullptr;
    }
    std::optional<rgn::MovementExecution> execution;
    // Original abstract goal, copied only from a resolved guide. It is neither
    // a local anchor nor replaced by a staged window; no guide/route is retained.
    std::optional<RegionalDestination> regionalDestination;
    void begin() {
        if (world)
            world->reset();
    }
};
PlanPeer& planPeer(jlong);
jobject publishPlan(JNIEnv&, rgn::NavigationProblem, std::unique_ptr<PlanPeer> = {});
}
