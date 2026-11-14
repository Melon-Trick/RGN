// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context/context.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation {
struct PlanPeer {
    PlanPeer(std::shared_ptr<movement::World> current,
             std::uint64_t maximumWork,
             std::size_t maximumBytes)
        : world(std::move(current)), work(maximumWork),
          memory(maximumBytes, *std::pmr::new_delete_resource()) {}
    // O(1) control setup, independent of graph/geometry size: open borrows its
    // request only during creation. NavigationPlan owns its resolved config,
    // source/models/geometry and query; keeping AgentPlanRequest here would also
    // retain its unused context/registry roots. No graph traversal or copy.
    // sizeof(PlanPeer) excludes the shared captures, allocator metadata and JVM.
    // Destruction: execution slot, then plan, then allocator/grant/world. A
    // transferred MovementExecution still borrows these three actual roots.
    std::shared_ptr<movement::World> world;
    rgn::WorkBudget work;
    rgn::QuotaResource memory;
    std::unique_ptr<rgn::NavigationPlan> value;
    std::optional<rgn::MovementExecution> execution;
    void begin() {
        if (world)
            world->reset();
    }
};
PlanPeer& planPeer(jlong);
}
