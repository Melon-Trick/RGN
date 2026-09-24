#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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
bool flightComfortRoom() {
    using namespace beyond_the_stars;
    bool ok = true;
    for (const float scale : {.125F, 1.F, 8.F}) {
        auto world = Volume::empty({{0, 0, 0}, Vec3{8, 8, 8} * scale}, {scale, 0, 512});
        if (!require(static_cast<bool>(world), "flight comfort world must build"))
            return false;
        const VolumeTrajectoryConstraint constraint(*world.volume);
        ok &=
            require(std::abs(constraint.preferredRoom(Vec3{4, .2F, 4} * scale, .05F * scale, scale)
                             - .15F * scale)
                        < 1.e-5F * scale,
                    "flight room must measure voxel-world boundaries after body clearance");
        for (const bool reverse : {false, true}) {
            Path path;
            path.points = {{Vec3{1, .2F, 4} * scale}, {Vec3{7, .2F, 4} * scale}};
            if (reverse)
                std::reverse(path.points.begin(), path.points.end());
            NavigationTrajectorySettings fitting;
            fitting.agentRadius = .05F * scale;
            fitting.maximumCurveDeviation = .01F * scale;
            fitting.maximumChordLength = .1F * scale;
            SmoothingSettings smoothing;
            smoothing.mode = SmoothingMode::comfort;
            smoothing.maximumKnotOffset = 1.5F * scale;
            smoothing.preferredClearance = scale;
            smoothing.clearanceWeight = 20;
            const auto curve = NavigationTrajectory::build(path, constraint, fitting, smoothing);
            if (!require(static_cast<bool>(curve), "flight comfort curve must fit"))
                return false;
            ok &= require(curve.trajectory->sampleNormalized(.5F)->position.y > .5F * scale,
                          "flight comfort must leave a wall when room is available");
            for (int sample = 0; sample <= 256; ++sample) {
                const auto point =
                    curve.trajectory->sampleNormalized(static_cast<float>(sample) / 256)->position;
                ok &= require(constraint.permitsSegment(point, point, fitting.agentRadius),
                              "flight comfort samples must retain body clearance");
            }
        }
        ok &= require(world.volume->setOccupied(Int3{4, 0, 4}, true), "flight obstacle edit");
        ok &= require(constraint.preferredRoom(Vec3{4.5F, .5F, 4.5F} * scale, 0, scale) == 0,
                      "flight preference must reject newly occupied space");
    }
    return ok;
}

bool emptyClearanceTransitions() {
    using namespace beyond_the_stars;
    bool ok = true;
    for (const float scale : {.125F, 1.F, 8.F}) {
        auto built = Volume::empty({{0, 0, 0}, Vec3{8, 8, 8} * scale}, {scale, 0, 512});
        if (!require(static_cast<bool>(built), "empty clearance fixture must build"))
            return false;
        auto& volume = *built.volume;
        const auto emptySnapshot = volume.immutableSnapshot();
        const Vec3 point = Vec3{3.5F, 3.5F, 3.5F} * scale;
        const auto checkDistance = [&](float expected) {
            return require(std::abs(volume.clearanceAt(point, 8 * scale) - expected * scale)
                               < 1.e-5F * scale,
                           "clearance must follow static and dynamic occupancy transitions");
        };
        ok &= checkDistance(3.5F);
        const VolumeTrajectoryConstraint constraint(volume);
        const Vec3 boundary = Vec3{.25F, 3.5F, 3.5F} * scale;
        ok &= require(!constraint.permitsSegment(boundary, boundary, .25F * scale)
                          && constraint.permitsSegment(boundary, boundary, .2F * scale),
                      "empty volume shortcut must retain strict world boundary clearance");
        const Int3 obstacle{4, 3, 3};
        ok &= require(volume.setOccupied(obstacle, true), "static insertion must succeed");
        ok &= checkDistance(.5F);
        const auto occupiedSnapshot = volume.immutableSnapshot();
        NavigationDynamicOcclusion first(built.volume), second(built.volume);
        ok &= require(first.update({obstacle}) && second.update({obstacle}),
                      "overlapping dynamic owners must publish");
        ok &= require(volume.setOccupied(obstacle, false), "static removal must succeed");
        ok &= checkDistance(.5F);
        ok &= require(first.clear(), "first dynamic owner must release");
        ok &= checkDistance(.5F);
        ok &= require(second.clear(), "last dynamic owner must release");
        ok &= checkDistance(3.5F);
        ok &= require(first.update({obstacle}), "dynamic-only insertion must invalidate emptiness");
        ok &= checkDistance(.5F);
        ok &= require(first.clear(), "dynamic-only removal must restore emptiness");
        ok &= checkDistance(3.5F);
        ok &= require(std::abs(emptySnapshot->clearanceAt(point, 8 * scale) - 3.5F * scale)
                              < 1.e-5F * scale
                          && std::abs(occupiedSnapshot->clearanceAt(point, 8 * scale) - .5F * scale)
                                 < 1.e-5F * scale,
                      "retained snapshots must keep their own occupancy verdict");
    }
    return ok;
}

bool sweptCorpus() {
    using namespace beyond_the_stars;
    bool ok = true;
    // Independent dense samples against known voxel boxes. Axis permutations,
    // translations, scales and both directions exercise the swept-box certificate.
    for (float scale : {.015625F, 1.F, 128.F}) {
        const Vec3 offset{13 * scale, -7 * scale, 29 * scale};
        auto built = Volume::empty({offset, offset + Vec3{8, 8, 8} * scale}, {scale, 0, 512});
        if (!require(static_cast<bool>(built), "scaled swept corpus must build"))
            return false;
        constexpr std::array obstacles{Int3{3, 2, 2}, Int3{5, 5, 4}, Int3{2, 5, 6}};
        for (const auto cell : obstacles)
            ok &= require(built.volume->setOccupied(cell, true), "corpus obstacle must apply");
        const VolumeTrajectoryConstraint constraint(*built.volume);
        std::uint32_t random = 17;
        const auto coordinate = [&] {
            random = random * 1664525U + 1013904223U;
            return .5F + 7.F * static_cast<float>(random >> 8U) / 16777216.F;
        };
        for (int trial = 0; trial < 160; ++trial) {
            const Vec3 start = offset + Vec3{coordinate(), coordinate(), coordinate()} * scale;
            const Vec3 end = offset + Vec3{coordinate(), coordinate(), coordinate()} * scale;
            const float radius = (.05F + .35F * static_cast<float>(trial % 7) / 6.F) * scale;
            const bool forward = constraint.permitsSegment(start, end, radius);
            const bool reverse = constraint.permitsSegment(end, start, radius);
            if (!forward && !reverse)
                continue;
            for (int sample = 0; sample <= 256; ++sample) {
                const auto point = lerp(start, end, static_cast<float>(sample) / 256.F);
                for (const auto cell : obstacles) {
                    const Vec3 minimum = offset
                                         + Vec3{static_cast<float>(cell.x),
                                                static_cast<float>(cell.y),
                                                static_cast<float>(cell.z)}
                                               * scale;
                    const Aabb box{minimum, minimum + Vec3{scale, scale, scale}};
                    ok &= require(
                        distance(point, box.closestPoint(point)) > radius,
                        "certified swept bodies must clear independently sampled obstacles");
                }
            }
        }
        // Known parallel clear/colliding paths, permuted through all three axes.
        for (int axis = 0; axis < 3; ++axis) {
            const auto permute = [axis](Vec3 value) {
                return axis == 0   ? value
                       : axis == 1 ? Vec3{value.y, value.z, value.x}
                                   : Vec3{value.z, value.x, value.y};
            };
            auto single = Volume::empty({offset, offset + Vec3{8, 8, 8} * scale}, {scale, 0, 512});
            if (!single)
                return false;
            const auto voxel = permute({3, 2, 2});
            ok &= single.volume->setOccupied(Int3{static_cast<int>(voxel.x),
                                                  static_cast<int>(voxel.y),
                                                  static_cast<int>(voxel.z)},
                                             true);
            const VolumeTrajectoryConstraint check(*single.volume);
            for (const float y : {1.5F, 1.9F}) {
                const auto a = offset + permute({1.5F, y, 2.5F}) * scale;
                const auto b = offset + permute({6.5F, y, 2.5F}) * scale;
                const bool expected = y < 1.75F;
                ok &= require(check.permitsSegment(a, b, .25F * scale) == expected
                                  && check.permitsSegment(b, a, .25F * scale) == expected,
                              "axis-permuted swept spheres must preserve strict wall clearance");
            }
        }
    }
    return ok;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = sweptCorpus();
    ok &= flightComfortRoom();
    ok &= emptyClearanceTransitions();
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
    const float grazingY = std::nextafter(1.75F, 0.F);
    ok &= require(
        2.F - grazingY > .25F
            && constraint->permitsSegment({1.5F, grazingY, 2.5F}, {6.5F, grazingY, 2.5F}, .25F)
            && constraint->permitsSegment({6.5F, grazingY, 2.5F}, {1.5F, grazingY, 2.5F}, .25F),
        "a strictly separated grazing sphere must not exhaust point advancement");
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
