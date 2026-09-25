#include <beyond_the_stars/engine/configuration/navigation_agent_setup.h>
#include <beyond_the_stars/engine/configuration/navigation_link_setup.h>
#include <beyond_the_stars/engine/configuration/navigation_surface_setup.h>
#include <beyond_the_stars/engine/configuration/navigation_volume_setup.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <utility>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/configuration/navigation_ground_setup.h>
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#endif

#include <functional>
#include <optional>

namespace beyond_the_stars {
namespace {
template <typename Setup>
Setup configured(const std::function<void(Setup&)>& configure) {
    Setup setup;
    if (configure)
        configure(setup);
    return setup;
}
} // namespace

std::optional<NavigationEngineAgentHandle>
NavigationEngine::agent(const std::function<void(NavigationAgentSetup&)>& configure) {
    auto setup = configured(configure);
    const auto agent = createAgent(setup.value_);
    if (agent && !setTrafficSettings(*agent, setup.traffic_)) {
        static_cast<void>(destroyAgent(*agent));
        return std::nullopt;
    }
    if (agent && setup.reservationExecution_
        && !setReservationExecution(*agent, std::move(setup.reservationExecution_))) {
        static_cast<void>(destroyAgent(*agent));
        return std::nullopt;
    }
    if (agent && setup.retainedRouting_
        && !setRetainedRouting(*agent, std::move(setup.retainedRouting_))) {
        static_cast<void>(destroyAgent(*agent));
        return std::nullopt;
    }
    return agent;
}
NavigationRegionResult
NavigationEngine::volume(const GeometryProvider& geometry,
                         Aabb bounds,
                         const std::function<void(NavigationVolumeSetup&)>& configure) {
    return buildVolume(geometry, bounds, configured(configure).value_);
}
NavigationRegionResult
NavigationEngine::surface(const GeometryProvider& geometry,
                          const std::function<void(NavigationSurfaceSetup&)>& configure) {
    return buildSurface(geometry, configured(configure).value_);
}
#if defined(BEYONDTHESTARS_HAS_GROUND)
NavigationRegionResult
NavigationEngine::ground(const GeometryProvider& geometry,
                         Aabb bounds,
                         const std::function<void(NavigationGroundSetup&)>& configure) {
    return buildGround(geometry, bounds, configured(configure).value_);
}
NavigationRegionResult
NavigationEngine::groundStream(const GeometryProvider& geometry,
                               Aabb bounds,
                               const std::function<void(NavigationGroundSetup&)>& configure,
                               const GroundStreamingSettings& streaming) {
    return buildGroundStream(geometry, bounds, configured(configure).value_, streaming);
}
#endif
std::optional<NavTransitionId>
NavigationEngine::connect(NavigationRegionHandle from,
                          NavigationRegionHandle to,
                          const std::function<void(NavigationLinkSetup&)>& configure) {
    auto setup = configured(configure);
    if (!setup.endpoints_)
        return std::nullopt;
    setup.value_.from = from;
    setup.value_.to = to;
    if (setup.collision_)
        return connectGuidedRegions(setup.value_, *setup.collision_, setup.radius_);
    return connectRegions(setup.value_);
}
} // namespace beyond_the_stars
