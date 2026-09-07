#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class PointObstacleConstraint final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, revision};
    }
    bool contains(Vec3 point) const override {
        return point.finite() && distance(point, obstacle) > 0.01F;
    }
    bool permitsSegment(Vec3 start, Vec3 end, float radius) const override {
        ++sweeps;
        if (mutate)
            ++revision;
        const Vec3 edge = end - start;
        const float t =
            edge.lengthSquared() > 0
                ? std::clamp(dot(obstacle - start, edge) / edge.lengthSquared(), 0.0F, 1.0F)
                : 0;
        return start.finite() && end.finite() && (!forwardOnly || end.x >= start.x)
               && distance(start + edge * t, obstacle) > radius + 0.01F;
    }
    Vec3 obstacle{};
    bool mutate{};
    bool forwardOnly{};
    mutable std::size_t sweeps{};
    mutable std::uint64_t revision{1};
};
} // namespace

int main() {
    const auto first = Volume::empty({{0, 0, 0}, {4, 4, 4}}, {0.5F, 0, 32'768});
    const auto second = Volume::empty({{4.5F, 0, 0}, {8.5F, 4, 4}}, {0.5F, 0, 32'768});
    if (!first.volume || !second.volume)
        return EXIT_FAILURE;
    const auto world = Volume::empty({{-1, -1, -1}, {10, 5, 6}}, {0.5F, 0, 32'768});
    if (!world.volume)
        return EXIT_FAILURE;
    const VolumeTrajectoryConstraint collision(world.volume->immutableSnapshot());
    const std::array sources{NavigationKinematicLinkSource{1, first.volume->immutableSnapshot()},
                             NavigationKinematicLinkSource{2, second.volume->immutableSnapshot()},
                             NavigationKinematicLinkSource{3, nullptr}};
    NavigationKinematicLinkSettings settings;
    settings.maximumGap = 1;
    const auto batch =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, settings);
    bool ok = require(batch.links.size() == 1 && batch.diagnostics.consideredPairs == 3
                          && batch.diagnostics.rejectedGeometry == 2,
                      "builder must return candidate data and classify invalid volume pairs");
    if (batch.links.empty())
        return EXIT_FAILURE;
    const auto& link = batch.links.front();
    ok &= require(link.id == 0 && link.fromProvider == 1 && link.toProvider == 2 && link.valid()
                      && link.constraint.motion == NavigationTransitionMotion::ballistic
                      && link.constraint.duration > 0,
                  "candidate must retain physical data without assigning a graph identity");
    const auto repeated =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, settings);
    ok &= require(repeated.links.size() == 1 && repeated.links.front().entry == link.entry
                      && repeated.links.front().exit == link.exit
                      && repeated.links.front().constraint.duration == link.constraint.duration
                      && repeated.links.front().constraint.entryDirection
                             == link.constraint.entryDirection,
                  "candidate generation must be deterministic for the same snapshots");
    settings.maximumProviderPairs = 1;
    const auto capped =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, settings);
    ok &= require(capped.diagnostics.budgetExhausted && capped.diagnostics.consideredPairs == 1
                      && capped.links.size() == 1,
                  "pair budget must count exactly the work performed");
    settings.maximumProviderPairs = 10;
    settings.maximumLaunchSpeed = 0;
    const auto impossible =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, settings);
    ok &= require(impossible.links.empty() && impossible.diagnostics.rejectedKinematics == 1,
                  "impossible speed envelope must reject the ballistic candidate");
    const auto blockedTarget = Volume::empty({{4.5F, 0, 0}, {8.5F, 4, 4}}, {0.5F, 0, 32'768});
    if (!blockedTarget.volume)
        return EXIT_FAILURE;
    ok &= require(blockedTarget.volume->setOccupied(Int3{0, 4, 4}, true),
                  "landing obstruction must be installed");
    const std::array blockedSources{
        sources.front(),
        NavigationKinematicLinkSource{2, blockedTarget.volume->immutableSnapshot()}};
    NavigationKinematicLinkSettings blockedSettings;
    blockedSettings.maximumGap = 1;
    blockedSettings.arcSamples = 2;
    blockedSettings.minimumFlightTime = 0.1F;
    blockedSettings.maximumFlightTime = 0.1F;
    const auto blocked = NavigationKinematicLinkBuilder::generateBallistic(
        blockedSources, collision, blockedSettings);
    ok &= require(blocked.links.empty() && blocked.diagnostics.rejectedCollision == 1,
                  "a chord crossing the target boundary must not skip an occupied landing");
    const VolumeTrajectoryConstraint incomplete(first.volume->immutableSnapshot());
    const auto unknown =
        NavigationKinematicLinkBuilder::generateBallistic(sources, incomplete, blockedSettings);
    ok &= require(unknown.links.empty() && unknown.diagnostics.rejectedCollision == 1,
                  "an endpoint-only collision snapshot must not certify the uncovered gap");
    PointObstacleConstraint curved;
    curved.obstacle = {4.075F, 2, 2.75F};
    auto curvedSettings = blockedSettings;
    curvedSettings.minimumFlightTime = 1;
    curvedSettings.maximumFlightTime = 1;
    curvedSettings.gravity = {0, 0, -8};
    ok &= require(curved.permitsSegment({3.9F, 2, 2}, {4.25F, 2, 3}, 0),
                  "the uninflated chord deliberately misses the obstacle on the actual parabola");
    for (const std::size_t samples : {2U, 8U, 32U, 128U}) {
        curvedSettings.arcSamples = samples;
        const auto curvedBlocked =
            NavigationKinematicLinkBuilder::generateBallistic(sources, curved, curvedSettings);
        ok &=
            require(curvedBlocked.links.empty() && curvedBlocked.diagnostics.rejectedCollision == 1,
                    "curve-to-chord inflation must reject a collision between arc samples");
    }
    curved.obstacle = {100, 100, 100};
    curved.mutate = true;
    const auto stale =
        NavigationKinematicLinkBuilder::generateBallistic(sources, curved, blockedSettings);
    ok &= require(stale.links.empty() && stale.diagnostics.staleCollision,
                  "changing collision data must invalidate the entire candidate batch");
    auto overflowSettings = blockedSettings;
    overflowSettings.flightTimeSamples = std::numeric_limits<std::size_t>::max();
    ok &=
        require(!overflowSettings.valid(), "inclusive time sampling must reject a wrapping bound");
    auto directionalSettings = blockedSettings;
    directionalSettings.minimumFlightTime = 1;
    directionalSettings.maximumFlightTime = 1;
    directionalSettings.gravity = {1, 0, 0};
    directionalSettings.maximumLaunchSpeed = 1;
    const auto oneWay =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, directionalSettings);
    directionalSettings.bidirectional = true;
    const auto twoWay =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, directionalSettings);
    ok &= require(oneWay.links.size() == 1 && twoWay.links.empty()
                      && twoWay.diagnostics.rejectedKinematics == 1,
                  "bidirectional links must satisfy the launch-speed envelope in both directions");
    auto finiteSettings = blockedSettings;
    finiteSettings.minimumFlightTime = std::numeric_limits<float>::max();
    finiteSettings.maximumFlightTime = std::numeric_limits<float>::max();
    const auto nonFinite =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, finiteSettings);
    ok &= require(nonFinite.links.empty() && nonFinite.diagnostics.rejectedKinematics == 1,
                  "finite settings producing non-finite arithmetic must not emit a transition");
    directionalSettings.bidirectional = false;
    directionalSettings.gravity = {1.4F, 0, 0};
    const auto stationary =
        NavigationKinematicLinkBuilder::generateBallistic(sources, collision, directionalSettings);
    ok &= require(stationary.links.empty() && stationary.diagnostics.rejectedKinematics == 1,
                  "an unresolved launch direction must not emit an invalid action constraint");
    const auto guided = NavigationKinematicLinkBuilder::buildGuided(
        1, 2, collision, {{1, 2, 2}, {3, 2, 3}, {5, 2, 2}}, 5);
    ok &= require(guided && guided->id == 0 && guided->valid()
                      && guided->constraint.guidePoints.size() == 3,
                  "guided data must be independently constructible without a graph");
    PointObstacleConstraint railCollision;
    railCollision.obstacle = {2, 2, 2};
    const auto obstructedRail = NavigationKinematicLinkBuilder::buildGuided(
        1, 2, railCollision, {{1, 2, 2}, {3, 2, 2}, {5, 2, 2}}, 5);
    ok &= require(!railCollision.permitsSegment({1, 2, 2}, {3, 2, 2}, 0) && !obstructedRail,
                  "guided helper must not emit a rail crossing the supplied collision geometry");
    ok &= require(
        !NavigationKinematicLinkBuilder::buildGuided(0, 2, collision, {{0, 0, 0}, {1, 0, 0}}, 5)
            && !NavigationKinematicLinkBuilder::buildGuided(1, 2, collision, {{0, 0, 0}}, 5)
            && !NavigationKinematicLinkBuilder::buildGuided(
                1, 2, collision, {{0, 0, 0}, {1, 0, 0}}, std::numeric_limits<float>::quiet_NaN()),
        "invalid guided data must fail before graph publication");
    for (float x : {1.0F, 2.0F, 3.0F, 4.0F, 5.0F}) {
        railCollision.obstacle = {x, 2, 2};
        ok &= require(
            !NavigationKinematicLinkBuilder::buildGuided(
                1, 2, railCollision, {{1, 2, 2}, {3, 2, 2}, {5, 2, 2}}, 5),
            "both endpoints, intermediate vertices and segment interiors need collision checks");
    }
    ok &= require(!NavigationKinematicLinkBuilder::buildGuided(
                      1, 2, incomplete, {{1, 2, 2}, {3, 2, 2}, {5, 2, 2}}, 5),
                  "a guided rail must not cross unknown collision coverage");
    railCollision.obstacle = {2, 2.1F, 2};
    ok &= require(
        NavigationKinematicLinkBuilder::buildGuided(1, 2, railCollision, {{1, 2, 2}, {5, 2, 2}}, 5)
                .has_value()
            && !NavigationKinematicLinkBuilder::buildGuided(
                1, 2, railCollision, {{1, 2, 2}, {5, 2, 2}}, 5, 0.2F),
        "the swept body must reject an obstacle missed by the rail centerline");
    for (float radius :
         {-1.0F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
        ok &= require(!NavigationKinematicLinkBuilder::buildGuided(
                          1, 2, collision, {{1, 2, 2}, {5, 2, 2}}, 5, radius),
                      "invalid guided clearance must fail before querying collision");
    railCollision.obstacle = {100, 100, 100};
    railCollision.forwardOnly = true;
    ok &= require(
        NavigationKinematicLinkBuilder::buildGuided(1, 2, railCollision, {{1, 2, 2}, {5, 2, 2}}, 5)
                .has_value()
            && !NavigationKinematicLinkBuilder::buildGuided(1,
                                                            2,
                                                            railCollision,
                                                            {{1, 2, 2}, {5, 2, 2}},
                                                            5,
                                                            0,
                                                            NavAction::fromName("test.guided"),
                                                            true),
        "bidirectional certification must not assume an oracle is symmetric");
    railCollision.forwardOnly = false;
    railCollision.mutate = true;
    ok &= require(!NavigationKinematicLinkBuilder::buildGuided(
                      1, 2, railCollision, {{1, 2, 2}, {5, 2, 2}}, 5),
                  "changed collision revisions must discard the complete guided rail");
    railCollision.mutate = false;
    if (guided) {
        auto authored = *guided;
        authored.entry.x += 0.25F;
        railCollision.sweeps = 0;
        ok &= require(!NavigationKinematicLinkBuilder::validateGuided(authored, railCollision, 0)
                          && railCollision.sweeps == 0,
                      "entry/rail mismatch must fail before collision work");
        authored = *guided;
        authored.exit.x += 0.25F;
        ok &= require(!NavigationKinematicLinkBuilder::validateGuided(authored, railCollision, 0),
                      "exit/rail mismatch must fail instead of certifying a different trajectory");
    }
    for (std::size_t count : {2U, 3U, 64U, 1024U}) {
        std::vector<Vec3> rail;
        rail.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            rail.push_back(
                {1.0F + 4.0F * static_cast<float>(index) / static_cast<float>(count - 1), 2, 2});
        railCollision.sweeps = 0;
        const auto admitted = NavigationKinematicLinkBuilder::buildGuided(
            1, 2, railCollision, rail, 5, 0.2F, NavAction::fromName("test.guided"), true);
        ok &= require(admitted && admitted->constraint.guidePoints == rail
                          && railCollision.sweeps == 2 * (count - 1),
                      "certification must preserve exact rails with linear directed-sweep work");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
