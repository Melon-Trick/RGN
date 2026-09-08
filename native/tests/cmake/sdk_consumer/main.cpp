#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/occupancy/occlusion_voxel_set.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <memory>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#endif

namespace {
class ActionProbe final : public beyond_the_stars::INavigationActionHandler {
public:
    bool begin(const beyond_the_stars::NavigationActionContext& context) noexcept override {
        return context.request == 1 && context.traversal.constraint.guidePoints.size() == 2;
    }
    beyond_the_stars::NavigationActionStatus
    update(const beyond_the_stars::NavigationActionContext& context, float) noexcept override {
        return context.traversal.constraint.guidePoints.size() == 2
                   ? beyond_the_stars::NavigationActionStatus::succeeded
                   : beyond_the_stars::NavigationActionStatus::failed;
    }
    void cancel(const beyond_the_stars::NavigationActionContext&) noexcept override {}
};
} // namespace

int main() {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    const auto agent = engine.createAgent();
    if (!engine.valid() || !agent || !engine.destroyAgent(*agent))
        return 1;
    const auto world = Volume::empty({{-1, -1, -1}, {6, 2, 2}});
    if (!world)
        return 1;
    {
        RetainedMemoryBudget budget(65'536);
        {
            NavigationDynamicOcclusion obstacle(world.volume, &budget);
            if (!obstacle.update({{0, 0, 0}}))
                return 1;
            const OcclusionVoxelSet& occupied = obstacle.voxels();
            if (!occupied.contains({0, 0, 0}) || budget.used() == 0 || !obstacle.clear())
                return 1;
        }
        if (budget.used() != 0)
            return 1;
    }
    const VolumeTrajectoryConstraint collision(world.volume->immutableSnapshot());
    const auto guided = NavigationKinematicLinkBuilder::buildGuided(
        1, 2, collision, {{0, 0, 0}, {4, 0, 0}}, 4, 0.1F);
    if (!guided || guided->constraint.guidePoints.size() != 2)
        return 1;
    const auto left = Volume::empty({{-1, -1, -1}, {1, 2, 2}});
    const auto right = Volume::empty({{3, -1, -1}, {5, 2, 2}});
    if (!left || !right)
        return 1;
    const auto from = engine.addVolume(left.volume);
    const auto to = engine.addVolume(right.volume);
    if (!from || !to)
        return 1;
    NavigationConnection connection;
    connection.from = from.region;
    connection.to = to.region;
    connection.entry = guided->entry;
    connection.exit = guided->exit;
    connection.action = guided->action;
    connection.constraint = guided->constraint;
    if (!engine.connectGuidedRegions(connection, collision, 0.1F))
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
    TransitionTraversal crossing;
    crossing.transition = 1;
    crossing.action = NavAction::fromName("sdk.action-view");
    crossing.constraint.guidePoints = {{0, 0, 0}, {1, 0, 0}};
    if (!actions.registerHandler(crossing.action,
                                 {[] { return std::make_unique<ActionProbe>(); }, 1}))
        return 1;
    const auto action = actions.begin(1, crossing, {});
    if (!action || actions.update(*action, {}, 0.05F) != NavigationActionStatus::succeeded
        || !actions.release(*action))
        return 1;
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
