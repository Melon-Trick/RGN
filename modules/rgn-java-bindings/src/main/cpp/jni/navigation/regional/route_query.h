// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "topology.h"
#include "repair.h"
#include <rgn/planning/regional_route_search.h>

namespace rgn_java::jni::navigation::regional {
struct RouteQuery {
    RouteQuery(JNIEnv& env,
               jobject source,
               std::size_t callbackBytes,
               std::size_t pathBytes,
               std::uint64_t credits,
               rgn::MovementBody body,
               rgn::SearchLimits limits,
               std::shared_ptr<const rgn::SearchRegistry> registry,
               bool repairable)
        : topology(std::make_shared<Topology>(env, source, callbackBytes)), localWork(credits),
          grant(repairable ? std::make_shared<rgn::WorkBudget>(credits) : nullptr),
          work(grant ? *grant : localWork), body(body), limits(limits),
          registry(std::move(registry)),
          search(*topology, pathBytes, *std::pmr::new_delete_resource()) {}
    const std::shared_ptr<Topology> topology;
    rgn::WorkBudget localWork;
    const std::shared_ptr<rgn::WorkBudget> grant;
    rgn::WorkBudget& work;
    const rgn::MovementBody body;
    const rgn::SearchLimits limits;
    const std::shared_ptr<const rgn::SearchRegistry> registry;
    std::pmr::vector<char> registeredKey{std::pmr::new_delete_resource()};
    std::string_view strategy;
    std::shared_ptr<RepairState> repair;
    rgn::RegionalRouteSearch search;

    rgn::RegionalRouteTopology& source() const noexcept {
        return repair ? static_cast<rgn::RegionalRouteTopology&>(repair->view) : *topology;
    }
};
rgn::SearchSourceStatus preparePath(RouteQuery&);
struct RouteLookup {
    rgn::RegionalRouteStep step;
    std::optional<rgn::SearchStatus> blocked;
};
[[nodiscard]] RouteLookup resolveStep(RouteQuery&,
                                      std::size_t index,
                                      rgn::SourceRevision window,
                                      std::size_t maximumLookupBytes,
                                      const rgn::NavigationConfiguration* = nullptr);
jobject lookupStatus(JNIEnv&, const RouteLookup&);
}
