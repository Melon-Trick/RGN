// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "topology.h"
#include <rgn/planning/regional_route_search.h>

namespace rgn_java::jni::navigation::regional {
struct RouteQuery {
    RouteQuery(JNIEnv& env,
               jobject source,
               std::size_t callbackBytes,
               std::size_t pathBytes,
               std::uint64_t credits,
               rgn::MovementBody body)
        : topology(env, source, callbackBytes, Topology::Input::declared), work(credits),
          search(topology, pathBytes, *std::pmr::new_delete_resource()), body(body) {}
    Topology topology;
    rgn::WorkBudget work;
    rgn::RegionalRouteSearch search;
    const rgn::MovementBody body;
};
struct RouteLookup {
    rgn::RegionalRouteStep step;
    std::optional<rgn::SearchStatus> blocked;
};
[[nodiscard]] RouteLookup resolveStep(RouteQuery&,
                                      std::size_t index,
                                      rgn::SourceRevision window,
                                      std::size_t maximumLookupBytes);
jobject lookupStatus(JNIEnv&, const RouteLookup&);
}
