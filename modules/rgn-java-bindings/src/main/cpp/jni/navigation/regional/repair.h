// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "configuration.h"
#include "../../movement/world.h"
#include <rgn/navigation/regional_route.h>
#include <vector>

namespace rgn_java::jni::navigation::regional {
std::shared_ptr<movement::World> readWorld(JNIEnv&, jobject);

struct RepairState {
    RepairState(std::shared_ptr<rgn::RegionalRouteTopology> topology,
                std::shared_ptr<movement::World> world,
                std::shared_ptr<rgn::WorkBudget> grant,
                rgn::NavigationConfiguration configuration,
                std::shared_ptr<const rgn::SearchRegistry> search,
                rgn::MovementBody body,
                rgn::SourceRevision revision,
                std::size_t maximumExclusions,
                RegionalCaps limits,
                std::size_t maximumLookupBytes,
                std::size_t maximumTransferBytes)
        : topology(std::move(topology)), world(std::move(world)), grant(std::move(grant)),
          configuration(std::move(configuration)), search(std::move(search)),
          exclusions(maximumExclusions), view(*this->topology,
                                              this->world->value(),
                                              body,
                                              this->configuration,
                                              revision,
                                              exclusions,
                                              *this->grant),
          limits(limits), maximumLookupBytes(maximumLookupBytes),
          maximumTransferBytes(maximumTransferBytes) {}

    // Dependencies precede the borrowing kernel view in destruction order.
    const std::shared_ptr<rgn::RegionalRouteTopology> topology;
    const std::shared_ptr<movement::World> world;
    const std::shared_ptr<rgn::WorkBudget> grant;
    const rgn::NavigationConfiguration configuration;
    const std::shared_ptr<const rgn::SearchRegistry> search;
    std::vector<rgn::RegionalRouteEdge> exclusions;
    rgn::RegionalRouteRepair view;
    const RegionalCaps limits;
    const std::size_t maximumLookupBytes, maximumTransferBytes;
};

struct RepairAttempt {
    std::shared_ptr<RepairState> owner;
    rgn::RegionalRouteRefinement value;
};
}
