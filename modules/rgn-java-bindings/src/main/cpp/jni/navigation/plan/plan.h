// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../context/context.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation {
struct PlanPeer {
    PlanPeer(const RequestPeer& request, std::uint64_t maximumWork, std::size_t maximumBytes)
        : input(request.value), world(request.current), work(maximumWork),
          memory(maximumBytes, *std::pmr::new_delete_resource()) {}
    // Destruction: execution slot, then plan, then allocator/grant/inputs.
    // The request pins the exact context/configuration and World snapshots.
    rgn::AgentPlanRequest input;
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
