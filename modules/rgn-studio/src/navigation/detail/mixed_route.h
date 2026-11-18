// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"

namespace rgn::studio::navigation_detail {
struct MixedRouteRequest {
    MovementBody body;
    MovementState initial, terminal;
    bool reverse;
    SourceRevision revision;
    std::span<const MixedPort, 2> ports;
};
MovementState mixedGroundPort(const simulation::SceneWorld&, Vec3 origin, const MixedPort&);

// The returned plan owns its joined source and children. The scene, world,
// planning grant and resource still outlive the plan as for any native route.
NavigationBuild planMixedRoute(NavigationBuilder&,
                               const PreviewScene&,
                               const JourneySettings&,
                               simulation::SceneWorld&,
                               const NavigationConfiguration&,
                               const MixedRouteRequest&,
                               WorkContext&,
                               const AgentPlanRequest* continuation = nullptr);
}
