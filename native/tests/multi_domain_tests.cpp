#include <BeyondTheStars/Navigation/Navigation.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(beyond_the_stars::NavDomain domain,
                beyond_the_stars::Aabb bounds,
                beyond_the_stars::VolumeId volume,
                std::uint64_t revision,
                float minimumClearance)
        : domain_(domain), bounds_(bounds), volume_(volume),
          revision_(revision), minimumClearance_(minimumClearance) {}

    beyond_the_stars::NavDomain domain() const noexcept override { return domain_; }
    bool valid() const noexcept override { return bounds_.valid(); }
    beyond_the_stars::Aabb bounds() const noexcept override { return bounds_; }
    beyond_the_stars::PathResult findPath(
        beyond_the_stars::Vec3 start, beyond_the_stars::Vec3 goal,
        const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 0.001F) || !bounds_.contains(goal, 0.001F))
            return {PathStatus::noPath, {}, "point outside mock provider"};
        Path path;
        path.points = {{start, volume_, {}}, {goal, volume_, {}}};
        path.corridor = {{start, {}, minimumClearance_, volume_}};
        path.length = distance(start, goal);
        path.cost = path.length;
        path.minimumClearance = minimumClearance_;
        path.volumeRevision = revision_;
        path.volumeRevisions = {{volume_, revision_}};
        path.expandedNodes = 4;
        path.lineOfSightChecks = 1;
        path.postProcess.rawPointCount = 2;
        path.postProcess.finalPointCount = 2;
        path.postProcess.validationSamples = 2;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::NavDomain domain_;
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::VolumeId volume_{};
    std::uint64_t revision_{};
    float minimumClearance_{};
};
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    MultiDomainPlanner planner;
    const auto ground = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground,
        Aabb{{-4.0F,-2.0F,-2.0F},{0.0F,2.0F,2.0F}}, 101, 11, 2.0F));
    const auto volume = planner.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::volume,
        Aabb{{0.0F,-2.0F,-2.0F},{4.0F,2.0F,2.0F}}, 202, 22, 1.5F));
    ok &= require(ground && volume && planner.providerIds().size() == 2,
                  "multi-domain providers must receive stable registry IDs");
    if (!ground || !volume) return EXIT_FAILURE;

    NavDomainTransition ladder;
    ladder.fromProvider = *ground;
    ladder.toProvider = *volume;
    ladder.entry = {-0.25F,0.0F,0.0F};
    ladder.exit = {0.25F,0.0F,0.0F};
    ladder.action = NavAction::fromName("test.climb");
    ladder.traversalCost = 3.0F;
    ladder.bidirectional = true;
    ladder.userData = 9001;
    const auto transition = planner.addTransition(ladder);
    ok &= require(transition.has_value(),
                  "typed domain transitions must be accepted between registered providers");

    const auto forward = planner.findPath({-3.0F,0.0F,0.0F}, {3.0F,0.0F,0.0F});
    ok &= require(forward && forward.segments.size() == 2 &&
                      forward.transitions.size() == 1 &&
                      forward.transitions.front().transition == *transition &&
                      forward.transitions.front().action ==
                          NavAction::fromName("test.climb") &&
                      forward.transitions.front().userData == 9001 &&
                      forward.segments.front().domain ==
                          navigation_domains::ground &&
                      forward.segments.back().domain ==
                          navigation_domains::volume,
                  "the planner must reconstruct one annotated cross-domain path");
    ok &= require(std::abs(forward.query.path.cost - 9.0F) < 1.0e-5F &&
                      std::abs(forward.query.path.length - 6.0F) < 1.0e-5F &&
                      forward.query.path.points.front().position == Vec3{-3.0F,0.0F,0.0F} &&
                      forward.query.path.points.back().position == Vec3{3.0F,0.0F,0.0F},
                  "transition distance and action cost must contribute to the route cost");
    ok &= require(forward.query.path.volumeRevision == 0 &&
                      forward.query.path.volumeRevisions.size() == 2 &&
                      forward.query.path.corridor.size() == 2 &&
                      forward.query.path.minimumClearance == 1.5F &&
                      forward.query.path.points.size() == 6 &&
                      forward.query.path.expandedNodes == 8 &&
                      forward.query.path.lineOfSightChecks == 2 &&
                      forward.query.path.postProcess.rawPointCount == 4 &&
                      forward.query.path.postProcess.finalPointCount ==
                          forward.query.path.points.size() &&
                      forward.query.path.postProcess.validationSamples == 4,
                  "cross-domain composition must preserve segment diagnostics");

    const auto reverse = planner.findPath({3.0F,0.0F,0.0F}, {-3.0F,0.0F,0.0F});
    ok &= require(reverse && reverse.transitions.size() == 1 &&
                      reverse.transitions.front().fromProvider == *volume &&
                      reverse.transitions.front().toProvider == *ground,
                  "bidirectional transitions must reverse their provider endpoints");

    NavDomainTransition disabled = planner.transitions().front();
    disabled.enabled = false;
    ok &= require(planner.updateTransition(disabled) &&
                      planner.findPath({-3.0F,0.0F,0.0F}, {3.0F,0.0F,0.0F})
                              .query.status == PathStatus::noPath,
                  "disabled transitions must be excluded from high-level routing");
    disabled.enabled = true;
    ok &= require(planner.updateTransition(disabled),
                  "domain transitions must be mutable by stable ID");

    NavDomainTransition localTeleport;
    localTeleport.fromProvider = *ground;
    localTeleport.toProvider = *ground;
    localTeleport.entry = {-3.0F, 0.0F, 0.0F};
    localTeleport.exit = {-1.0F, 0.0F, 0.0F};
    localTeleport.action = NavAction::fromName("test.teleport");
    const auto localTeleportId = planner.addTransition(localTeleport);
    ok &= require(localTeleportId && planner.removeTransition(*localTeleportId),
                  "custom links must connect locations in the same provider");

    MultiDomainSettings invalid;
    invalid.maximumHighLevelExpansions = 0;
    ok &= require(planner.findPath({}, {}, {}, invalid).query.status ==
                      PathStatus::invalidRequest,
                  "high-level search budgets must be explicit and non-zero");
    ok &= require(planner.unregisterProvider(*volume) && planner.transitions().empty() &&
                      !planner.provider(*volume),
                  "unregistering a provider must remove its dangling transitions");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
