#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <memory>
#include <cstddef>
#include "physical_detour_tests.h"
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>

#include <algorithm>
#include <array>
#include <cmath>

#include "physical_intent_fixture.h"
using namespace physical_intent_test;
namespace {
// A conservative tube oracle for the union of two eroded half-planes. The
// finite cross-section at the common boundary proves the entire straight chord;
// it is independent of the stopping strategy and has O(1) time/storage per call.
class CornerSupport final : public TrajectoryConstraint {
public:
    Vec3 origin, forward, side;
    float wall{}, bend{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 68, 0};
    }
    double project(Vec3 p, Vec3 axis) const {
        return (double(p.x) - double(origin.x)) * double(axis.x)
               + (double(p.y) - double(origin.y)) * double(axis.y)
               + (double(p.z) - double(origin.z)) * double(axis.z);
    }
    bool contains(Vec3 p) const override {
        return p.finite()
               && (project(p, forward) <= double(wall) || project(p, side) >= double(bend));
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (!a.finite() || !b.finite() || !std::isfinite(radius) || radius < 0)
            return false;
        const double x = double(wall) - double(radius), y = double(bend) + double(radius);
        const double ax = project(a, forward), bx = project(b, forward);
        const double ay = project(a, side), by = project(b, side);
        if ((ax > x && ay < y) || (bx > x && by < y))
            return false;
        if ((ax <= x && bx <= x) || (ay >= y && by >= y))
            return true;
        if (ax == bx)
            return false;
        const double phase = std::clamp((x - ax) / (bx - ax), 0., 1.);
        return ay + (by - ay) * phase >= y;
    }
};
void terrainDetour(Vec3 forward, Vec3 up, float scale, float wall) {
    Fixture f;
    f.profile.radius *= scale;
    f.profile.height *= scale;
    f.profile.maximumSpeed *= scale;
    f.profile.maximumAcceleration *= scale;
    f.profile.maximumDeceleration *= scale;
    f.profile.maximumJerk *= scale;
    MovementControllerSettings owner;
    owner.predictionSteps(0);
    owner.lookAheadDistance *= scale;
    owner.slowdownDistance *= scale;
    owner.waypointTolerance *= scale;
    f.controller = MovementController(f.profile, owner);
    const auto side = cross(up, forward);
    auto support = std::make_shared<CornerSupport>();
    support->origin = {7 * scale, -11 * scale, 5 * scale};
    support->forward = forward;
    support->side = side;
    support->wall = wall * scale;
    support->bend = scale;
    Path path;
    path.points = {{support->origin},
                   {support->origin + side * (2 * scale)},
                   {support->origin + side * (2 * scale) + forward * (3 * scale)}};
    require(
        f.controller.setMotionPlan(MotionPlan::buildConstrained(path, support, f.profile.radius)),
        "corner plan installation");
    auto& observation = f.runtime.agents[0];
    observation.state.position = support->origin;
    observation.state.velocity = forward * scale;
    observation.state.forward = forward;
    observation.state.up = up;
    observation.profile = intentKinematicProfile(f.profile);
    observation.radius = f.profile.radius;
    observation.clearanceRadius = f.profile.radius;
    observation.effectiveMaximumSpeed = f.profile.maximumSpeed;
    observation.support = support;
    observation.stamp = support->stamp();
    f.prefer();
    AvoidanceIntentSettings settings;
    settings.forecastAlgorithm = AvoidanceForecastAlgorithm::stopping;
    MotionIntentCache cache(settings, f.runtime.timeStep());
    cache.actors.reserve(1);
    cache.commands.resize(1);
    auto& actor = cache.actors.emplace_back(&cache.resource);
    actor.id = 1;
    actor.revision = 1;
    actor.observation = observation;
    actor.plan = requiredMotionPlan(f.controller).sharedPath();
    IntentForecast ordinary(&cache.resource);
    ordinary.id = actor.id;
    ordinary.observation = observation;
    ordinary.plan = actor.plan;
    AvoidanceIntentResult refused;
    require(!forecastIntentActor(ordinary, &f.controller, cache, settings, refused, true)
                && refused.forecastStatus == PathStatus::noPath,
            "ordinary braking continuation hits the corner before any pair check");
    const auto result = forecastStoppingIntents(cache, f.sources, settings);
    require(result.status == AvoidanceIntentStatus::success,
            "terrain refusal preserves complete safe baseline");
    require(dot(cache.commands[0], side) > 0,
            "a terrain-refused ordinary command can admit a certified lateral detour");
    require(result.forecastSteps <= settings.maximumForecastSteps
                && result.pairChecks <= settings.maximumPairChecks,
            "unchanged work limits");
    require(actor.states.back().velocity == Vec3{} && actor.states.back().acceleration == Vec3{},
            "complete stopping tail");
    for (std::size_t i = 1; i < actor.states.size(); ++i) {
        const auto& before = actor.states[i - 1];
        const auto& after = actor.states[i];
        require(support->permitsSegment(before.position, after.position, f.profile.radius),
                "entire swept detour remains in conservative corner support");
        require(motion_detail::permitsKinematicVelocity(after.velocity,
                                                        before.velocity,
                                                        before.acceleration,
                                                        f.profile.maximumSpeed,
                                                        f.profile.maximumAcceleration,
                                                        f.profile.maximumDeceleration,
                                                        f.profile.maximumJerk,
                                                        f.runtime.timeStep()),
                "every tail command respects unchanged dynamics");
        require(permitsKinematicPosition(
                    before.position, after.velocity, f.runtime.timeStep(), after.position),
                "common integration per chord");
    }
}
} // namespace
void physicalTerrainDetourContracts() {
    constexpr std::array forwards{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    constexpr std::array ups{Vec3{0, 0, 1}, Vec3{0, 0, 1}, Vec3{0, 1, 0}};
    for (std::size_t axis = 0; axis < forwards.size(); ++axis)
        for (float sign : {-1.F, 1.F})
            for (float scale : {.25F, 1.F, 4.F})
                for (float wall : {.32F, .322F, .324F})
                    terrainDetour(forwards[axis] * sign, ups[axis], scale, wall);
}
