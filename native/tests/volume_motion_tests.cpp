#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1.0F, 0.0F, 512});
    if (!require(static_cast<bool>(built), "Volume fixture must build"))
        return EXIT_FAILURE;
    ok &= require(built.volume->setOccupied(Int3{3, 2, 2}, true), "obstacle must be installed");
    auto provider = std::make_shared<VolumeNavigationProvider>(built.volume);
    auto queried = provider->findPath({1.5F, 1.5F, 2.5F}, {6.5F, 1.5F, 2.5F});
    if (!require(static_cast<bool>(queried), "provider route must exist"))
        return EXIT_FAILURE;
    auto constraint = provider->captureMotionConstraint(queried.path);
    if (!require(static_cast<bool>(constraint), "provider must retain a matching snapshot"))
        return EXIT_FAILURE;
    ok &= require(constraint->stamp().source == built.volume->id()
                      && constraint->stamp().revision == built.volume->revision(),
                  "certificate must name exactly the path's volume and revision");
    ok &= require(!constraint->contains({-1, -1, -1}) && !constraint->contains({3.5F, 2.5F, 2.5F})
                      && constraint->contains({2.5F, 1.5F, 2.5F}),
                  "support must exclude exterior and occupied positions, not just use bounds");
    ok &= require(!constraint->permitsSegment({1.5F, 1.5F, 2.5F}, {9, 1.5F, 2.5F}, 0)
                      && !constraint->permitsSegment({-2, -2, -2}, {-1, -1, -1}, 0),
                  "segments clipped partly or wholly outside the volume must not be certified");
    ok &= require(!constraint->permitsSegment({1.5F, 1.9F, 2.5F}, {6.5F, 1.9F, 2.5F}, 0.25F)
                      && !constraint->permitsSegment({6.5F, 1.9F, 2.5F}, {1.5F, 1.9F, 2.5F}, 0.25F),
                  "off-center swept bodies must not clip a wall even when center voxels are clear");
    ok &= require(!constraint->permitsSegment({2.9F, 1.9F, 2.5F}, {2.9F, 1.9F, 2.5F}, 0.15F),
                  "zero-length landing checks must reject a sphere overlapping a voxel corner");
    ok &= require(!constraint->permitsSegment({1, 1, 1}, {2, 1, 1}, -1)
                      && !constraint->permitsSegment(
                          {1, 1, 1}, {2, 1, 1}, std::numeric_limits<float>::infinity()),
                  "invalid physical radii must be rejected");
    for (const float radius : {0.0F, 0.1F, 0.3F, 0.49F}) {
        ok &= require(
            constraint->permitsSegment({1.5F, 1.5F, 2.5F}, {6.5F, 1.5F, 2.5F}, radius),
            "a genuinely clear straight corridor must remain traversable for every fitting radius");
    }
    MotionPlanSettings settings;
    settings.fitting.agentRadius = 0.02F;
    auto plan = MotionPlan::buildConstrained(queried.path, constraint, 0.3F, settings);
    ok &= require(plan.status() == MotionPlanStatus::certifiedProvider && plan.trajectory()
                      && std::abs(plan.clearanceRadius() - 0.32F) < 1.0e-6F,
                  "Volume fitting must include the body radius plus the configured extra margin");
    if (plan.trajectory()) {
        ok &= require(plan.trajectory()->clearanceRadius() == plan.clearanceRadius(),
                      "fitting and following must share the same clearance contract");
        // Independent fine samples check distance to the known obstacle box, not the oracle itself.
        const Aabb obstacle{{3, 2, 2}, {4, 3, 3}};
        for (int index = 0; index <= 200; ++index) {
            const auto sample =
                plan.trajectory()->sampleNormalized(static_cast<float>(index) / 200);
            ok &= require(
                sample
                    && distance(sample->position, obstacle.closestPoint(sample->position)) > 0.32F,
                "published curve must keep the entire sphere clear of the known voxel box");
        }
        MovementController controller;
        ok &= require(controller.setMotionPlan(plan),
                      "controller must consume the retained provider plan");
        MovementState observed;
        observed.position = {1.5F, 1.5F, 2.5F};
        ok &= require(controller.update(observed, 0.05F).valid,
                      "clear Volume following must remain executable");
        observed.position = {3.5F, 1.9F, 2.5F};
        ok &= require(
            !controller.update(observed, 0.05F).valid,
            "look-ahead must reject a body already clipping the wall, even if its center is clear");
    }
    MultiDomainPathResult route;
    route.query = queried;
    route.segments = {{7, navigation_domains::volume, 0, queried.path.points.size() - 1}};
    const auto resolved = MotionPlan::buildRoute(
        route, 0.3F, 1.8F, settings, {}, [&](NavProviderId id, const Path& path) {
            return id == 7 ? provider->captureMotionConstraint(path) : nullptr;
        });
    ok &= require(resolved.status() == MotionPlanStatus::certifiedProvider,
                  "route preparation must invoke the provider's retained oracle");
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).status()
                      == MotionPlanStatus::missingCorridor,
                  "providers without a certificate must retain explicit discrete fallback");
    route.segments.front().domain = navigation_domains::surface;
    ok &= require(
        MotionPlan::buildRoute(
            route, 0.3F, 1.8F, {}, {}, [&](NavProviderId, const Path&) { return constraint; })
                .status()
            == MotionPlanStatus::missingCorridor,
        "a Volume oracle must never certify a Surface route");
    auto unrelated = queried.path;
    unrelated.volumeRevisions.front().volume += 1;
    ok &= require(!provider->captureMotionConstraint(unrelated),
                  "wrong volume identity must be rejected");
    unrelated = queried.path;
    unrelated.points.front().volume += 1;
    ok &= require(!provider->captureMotionConstraint(unrelated),
                  "foreign point metadata must be rejected");
    unrelated = queried.path;
    unrelated.volumeRevisions.push_back({built.volume->id(), built.volume->revision() + 1});
    ok &= require(!provider->captureMotionConstraint(unrelated),
                  "conflicting revisions must be rejected");
    const auto capturedStamp = constraint->stamp();
    ok &= require(built.volume->setOccupied(Int3{5, 1, 2}, true),
                  "post-capture world edit must apply");
    ok &= require(!provider->captureMotionConstraint(queried.path),
                  "stale routes must not get a new certificate");
    const VolumeTrajectoryConstraint live(*built.volume);
    ok &= require(!live.permitsSegment({1.5F, 1.5F, 2.5F}, {6.5F, 1.5F, 2.5F}, 0.3F)
                      && constraint->stamp() == capturedStamp
                      && constraint->permitsSegment({1.5F, 1.5F, 2.5F}, {6.5F, 1.5F, 2.5F}, 0.3F),
                  "COW edits must change live collision without mutating a retained plan snapshot");
    provider.reset();
    built.volume.reset();
    constraint.reset();
    ok &= require(plan.constraint() && plan.trajectory() && plan.trajectory()->sample(0)
                      && plan.constraint()->contains({5.5F, 1.5F, 2.5F}),
                  "plan support and curve must outlive their source provider and mutable volume");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
