#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>

#include <cstddef>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#endif

int main() {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    const auto agent = engine.createAgent();
    if (!engine.valid() || !agent || !engine.destroyAgent(*agent))
        return 1;
    const TriangleSoup soup;
    std::size_t visited = 0;
    soup.forEachTriangle([&visited](const Triangle&) { ++visited; });
    const Int3 position{17, 23, 41};
    const Int3 decoded = spatialDecode(spatialEncode(position));
    Path path;
    path.points = {{{0, 0, 0}}, {{4, 0, 0}}};
    const auto plan = MotionPlan::buildGround(path, 0, 1);
    MovementController controller;
    NavigationActionSystem actions;
    const bool motionValid =
        NavigationAgentProfile{}.valid() && NavigationMotionState{}.valid()
        && actions.activeCount() == 0 && plan.status() == MotionPlanStatus::missingCorridor
        && controller.setPath(path) && controller.update(MovementState{}, 0.05F).valid;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    LocalAvoidanceSystem avoidance;
    if (!avoidance.valid() || !avoidance.addAgent({0, 0, 0}) || !avoidance.step())
        return 1;
#endif
    return motionValid && visited == 0 && soup.contiguousTriangles().empty()
                   && decoded.x == position.x && decoded.y == position.y && decoded.z == position.z
               ? 0
               : 1;
}
