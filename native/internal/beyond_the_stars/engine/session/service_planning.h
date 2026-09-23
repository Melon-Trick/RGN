#pragma once

#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <atomic>
#include <memory>
#include <optional>

namespace beyond_the_stars::engine_detail {

/// Private three-phase request contract. begin/publish require the session owner's lock;
/// prepare touches only owned query data and the query-safe planner, never live agent state.
/// The owner keeps the service alive until preparation returns. Publication checks both the
/// generational agent handle and request identity, so cancellation/replacement cannot resurrect it.
/// begin stages all allocating input copies before acceptance; a preparation refusal leaves the
/// previous request intact. Errors during prepare/publish occur after acceptance, not before it.
/// prepare captures computation failures into Work without touching live state. publish commits
/// a terminal failure only if its identity is still current; cancelled/superseded work cannot
/// overwrite another request. Error-message allocation is best effort, never required to stop.
struct ServicePlanning {
    struct Work {
        NavigationAgentHandle agent;
        NavigationMoveRequestId request{};
        AgentRouteQuery query;
        MotionPlanSettings motionSettings;
        bool noLocomotion{};
        std::shared_ptr<std::atomic_bool> cancellation;
        MultiDomainPathResult route;
        std::optional<MotionPlan> plan;
    };

    static std::optional<Work> begin(NavigationService& service,
                                     NavigationAgentHandle agent,
                                     Vec3 start,
                                     Vec3 destination,
                                     NavigationServiceRequestSettings settings);
    static void prepare(NavigationService& service, Work& work);
    static bool publish(NavigationService& service, Work work);
    /// Examines the published source path under the request lock, without copying its storage.
    /// Caller holds the session owner lock. Conservative segment AABBs preserve invalidation
    /// semantics; no borrowed route pointer escapes this call.
    static bool routeIntersects(const NavigationService& service,
                                NavigationAgentHandle agent,
                                const Aabb& bounds);
};

} // namespace beyond_the_stars::engine_detail
