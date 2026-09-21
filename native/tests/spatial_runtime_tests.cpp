#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(beyond_the_stars::Aabb bounds, beyond_the_stars::NavDomain domain)
        : bounds_(bounds), domain_(domain) {}

    beyond_the_stars::NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return bounds_.valid();
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    std::uint64_t revision() const noexcept override {
        return revision_;
    }
    void revise() noexcept {
        ++revision_;
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3 start,
                                          beyond_the_stars::Vec3 goal,
                                          const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 1.0e-4F) || !bounds_.contains(goal, 1.0e-4F))
            return {PathStatus::noPath, {}, "outside provider"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::NavDomain domain_;
    std::uint64_t revision_{};
};

class GuidedPublicationConstraint final : public beyond_the_stars::TrajectoryConstraint {
public:
    explicit GuidedPublicationConstraint(const TrajectoryConstraint& collision,
                                         std::function<void()> mutation = {})
        : collision_(collision), mutation_(std::move(mutation)) {}
    beyond_the_stars::TrajectoryConstraintStamp stamp() const override {
        auto result = collision_.stamp();
        ++stampCalls;
        if (changeAfterValidation && stampCalls >= 4)
            ++result.revision;
        return result;
    }
    bool contains(beyond_the_stars::Vec3 point) const override {
        return collision_.contains(point);
    }
    bool permitsSegment(beyond_the_stars::Vec3 start,
                        beyond_the_stars::Vec3 end,
                        float radius) const override {
        if (mutation_) {
            auto mutate = std::move(mutation_);
            mutation_ = {};
            mutate();
        }
        return collision_.permitsSegment(start, end, radius);
    }
    bool changeAfterValidation{};
    mutable std::size_t stampCalls{};

private:
    const TrajectoryConstraint& collision_;
    mutable std::function<void()> mutation_;
};

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    NavigationMotionModelRegistry motionModels;
    const auto vehicleId = NavigationMotionModelId::fromName("test.vehicle");
    const auto flightId = NavigationMotionModelId::fromName("test.flight");
    ok &=
        require(motionModels.registerModel(vehicleId, std::make_shared<GroundVehicleMotionModel>())
                    && motionModels.registerModel(flightId, std::make_shared<SixDofMotionModel>())
                    && motionModels.ids().size() == 2,
                "motion models must be replaceable through a typed registry");
    NavigationMotionState physicalState;
    NavigationMotionControl throttle;
    throttle.throttle = 1.0F;
    const auto vehicleStep =
        motionModels.resolve(vehicleId)->step(physicalState, throttle, {}, 0.02F);
    const auto flightStep =
        motionModels.resolve(flightId)->step(physicalState, throttle, {}, 0.02F);
    ok &= require(vehicleStep.valid() && vehicleStep.state.linearVelocity.x > 0.0F
                      && vehicleStep.state.gear == 1 && vehicleStep.rolloverRisk >= 0.0F
                      && flightStep.valid() && flightStep.stalled,
                  "built-in vehicle and 6-DoF models must expose physical state and risk");

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 32'768});
    ok &= require(static_cast<bool>(built), "spatial fixture must build");
    if (!built)
        return EXIT_FAILURE;

    ok &= require(built.volume->setOccupied(Int3{2, 2, 2}, true),
                  "projection fixture must contain an obstacle");
    const auto dynamicVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 2.0F}}, {0.5F, 0.0F, 32'768});
    NavigationDynamicOcclusion shapedObstacle(dynamicVolume.volume);
    NavigationTransform obstacleTransform;
    obstacleTransform.translation = {2.0F, 2.0F, 1.0F};
    const auto obstacleCenter = dynamicVolume.volume->worldToVoxel(obstacleTransform.translation);
    ok &= require(shapedObstacle.updateShape(NavigationShape::orientedBox({0.75F, 0.25F, 0.5F}),
                                             obstacleTransform)
                      && !shapedObstacle.voxels().empty() && obstacleCenter
                      && dynamicVolume.volume->occupied(*obstacleCenter),
                  "dynamic navigation must rasterize shapes in anisotropic volume grids");
    NavigationSpatialQuerySettings spatial;
    spatial.maximumProjectionDistance = 2.0F;
    spatial.randomSeed = 42;
    const Vec3 blocked = built.volume->voxelCenter({2, 2, 2});
    const auto projection = NavigationSpatialQuery::project(*built.volume, blocked, spatial);
    ok &= require(projection && projection->distance > 0.0F
                      && NavigationSpatialQuery::navigable(*built.volume, projection->position),
                  "projection must return the closest navigable voxel");
    const auto randomFirst = NavigationSpatialQuery::randomNavigable(
        *built.volume, built.volume->volumeBounds(), 8, spatial);
    const auto randomSecond = NavigationSpatialQuery::randomNavigable(
        *built.volume, built.volume->volumeBounds(), 8, spatial);
    ok &= require(randomFirst.size() == 8 && randomFirst == randomSecond,
                  "random spatial queries must be deterministic and budgeted");
    const std::array<Vec3, 2> batchPoints{projection->position, blocked};
    const auto navigableBatch = NavigationSpatialQuery::navigableBatch(*built.volume, batchPoints);
    ok &= require(navigableBatch.size() == 2 && navigableBatch[0] && !navigableBatch[1],
                  "batch spatial queries must preserve input order");
    const auto reachable = NavigationReachabilityQuery::randomPoints(
        *built.volume, {0.75F, 0.75F, 0.75F}, built.volume->volumeBounds(), 3, {}, spatial);
    ok &= require(reachable.size() == 3 && reachable.front().pathLength >= 0.0F,
                  "reachable sampling must compose spatial and planning modules");
    const std::array<Vec3, 2> lengthGoals{Vec3{2.25F, 0.75F, 0.75F}, Vec3{3.25F, 0.75F, 0.75F}};
    const auto pathLengths =
        NavigationReachabilityQuery::pathLengths(*built.volume, {0.75F, 0.75F, 0.75F}, lengthGoals);
    ok &= require(pathLengths.size() == 2 && pathLengths[0] && pathLengths[1]
                      && *pathLengths[1] >= *pathLengths[0],
                  "batch path-distance queries must preserve ordered reachable results");

    TriangleSoup emptyGeometry;
    std::array<NavigationResolutionRegion, 2> resolutionRegions;
    resolutionRegions[0].bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    resolutionRegions[0].settings.voxelSize = 0.5F;
    resolutionRegions[0].name = "detail";
    resolutionRegions[1].bounds = {{4.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 4.0F}};
    resolutionRegions[1].settings.voxelSize = 1.0F;
    resolutionRegions[1].name = "coarse";
    NavigationResolutionSystem resolutionWorld;
    const auto resolutionBuild = resolutionWorld.build(emptyGeometry, resolutionRegions);
    ok &= require(resolutionBuild && resolutionWorld.volumes().size() == 2
                      && resolutionWorld.volumes()[0]->voxelSize() == 0.5F
                      && resolutionWorld.volumes()[1]->voxelSize() == 1.0F
                      && resolutionWorld.findPath({0.75F, 0.75F, 0.75F}, {7.5F, 0.75F, 0.75F}),
                  "regional resolution must route across non-overlapping voxel scales");
    Path sampledPath;
    sampledPath.points = {{{0.0F, 0.0F, 0.0F}}, {{2.0F, 0.0F, 0.0F}}};
    ok &= require(NavigationReachabilityQuery::samplePath(sampledPath, 0.5F).size() == 5,
                  "path-distance sampling must include stable endpoints");

    NavigationReferenceFrameSystem frames;
    NavigationTransform platformTransform;
    platformTransform.translation = {10.0F, 0.0F, 0.0F};
    const auto frameId =
        frames.registerFrame(std::make_shared<VolumeNavigationProvider>(built.volume),
                             platformTransform,
                             {2.0F, 0.0F, 0.0F});
    ok &= require(frameId.has_value(), "moving reference frame must register");
    const auto frameProvider = frameId ? frames.provider(*frameId) : nullptr;
    const auto framePath =
        frameProvider ? frameProvider->findPath({10.75F, 0.75F, 0.75F}, {13.25F, 0.75F, 0.75F})
                      : PathResult{};
    ok &= require(
        framePath && framePath.path.referenceFrameRevisions.size() == 1
            && frameProvider->pathCurrent(framePath.path)
            && distance(framePath.path.points.front().position, Vec3{10.75F, 0.75F, 0.75F}) < 0.51F,
        "frame providers must transform queries and stamp path revisions");
    const auto predicted = frameProvider ? frameProvider->predict(0.5F) : NavigationTransform{};
    ok &= require(std::abs(predicted.translation.x - 11.0F) < 1.0e-5F,
                  "reference frame motion must be predictable");
    platformTransform.translation = {12.0F, 0.0F, 0.0F};
    ok &= require(frameId && frames.updateFrame(*frameId, platformTransform)
                      && !frames.pathCurrent(framePath.path),
                  "moving a platform must invalidate paths stamped with its old revision");
    Path rebased = framePath.path;
    ok &=
        require(frames.rebase(rebased) && frames.pathCurrent(rebased)
                    && rebased.points.front().position.x > framePath.path.points.front().position.x,
                "frame-relative paths must rebase onto a moving platform without graph search");

    Path trackingPath;
    trackingPath.points = {{{0.75F, 0.75F, 0.75F}}, {{3.25F, 0.75F, 0.75F}}};
    auto trackedTrajectory = NavigationTrajectory::build(trackingPath, *built.volume);
    NavigationTrajectoryTracker tracker;
    const auto trackingStatus = trackedTrajectory ? tracker.update(*trackedTrajectory.trajectory,
                                                                   *built.volume,
                                                                   {0.75F, 0.75F, 0.75F},
                                                                   {3.25F, 1.25F, 0.75F})
                                                  : NavigationTrajectoryTrackingStatus::invalid;
    ok &= require(trackingStatus == NavigationTrajectoryTrackingStatus::retargeted,
                  "trajectory tracking must automatically retarget a moving destination");

    // A valid tiny spacing must be capped before float-to-integer conversion.
    auto denseTrajectory = NavigationTrajectory::build(trackingPath, *built.volume);
    NavigationTrajectoryTrackingSettings denseSettings;
    denseSettings.maximumDeviation = 0.01F;
    denseSettings.projectionSpacing = std::numeric_limits<float>::min();
    denseSettings.maximumProjectionSamples = 5;
    NavigationTrajectoryTracker denseTracker(denseSettings);
    ok &= require(denseTrajectory
                      && denseTracker.update(*denseTrajectory.trajectory,
                                             *built.volume,
                                             {2.0F, 0.75F, 0.75F},
                                             {3.25F, 0.75F, 0.75F})
                             == NavigationTrajectoryTrackingStatus::retargeted
                      && denseTracker.deviation() < 0.01F,
                  "tiny projection spacing must sample the interior within its quota");

    denseSettings.maximumProjectionSamples = 1;
    NavigationTrajectoryTracker singleTracker(denseSettings);
    ok &= require(denseTrajectory
                      && singleTracker.update(*denseTrajectory.trajectory,
                                              *built.volume,
                                              {0.75F, 0.75F, 0.75F},
                                              {3.25F, 0.75F, 0.75F})
                             == NavigationTrajectoryTrackingStatus::retargeted
                      && singleTracker.projectedDistance() == 0.0F
                      && singleTracker.deviation() == 0.0F,
                  "one projection sample must evaluate the start without division by zero");

    MultiDomainPlanner planner;
    const auto ground = planner.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}, navigation_domains::ground));
    const auto volume = planner.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{0.4F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}, navigation_domains::volume));
    NavigationTransitionGenerationSettings transitionSettings;
    transitionSettings.maximumGap = 0.5F;
    transitionSettings.endpointInset = 0.05F;
    transitionSettings.requireMatchingDomains = false;
    transitionSettings.action = NavAction::fromName("test.change-domain");
    const auto generated = NavigationTransitionGenerator::generate(planner, transitionSettings);
    const auto repeated = NavigationTransitionGenerator::generate(planner, transitionSettings);
    ok &= require(ground && volume && generated.generatedTransitions.size() == 1
                      && repeated.generatedTransitions.empty() && repeated.duplicateTransitions == 1
                      && planner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}),
                  "automatic transitions must connect nearby providers without duplicates");

    MultiDomainPlanner managedPlanner;
    const auto firstTile = managedPlanner.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}, navigation_domains::ground));
    const auto secondTile = managedPlanner.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}, navigation_domains::ground));
    const auto flightTile = managedPlanner.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{4.0F, -2.0F, -2.0F}, {8.0F, 2.0F, 2.0F}}, navigation_domains::volume));
    const auto managedReport = managedPlanner.lastAutomaticTransitionReport();
    ok &= require(
        firstTile && secondTile && flightTile && managedPlanner.automaticTransitionsEnabled()
            && managedPlanner.transitions().size() == 1
            && !managedPlanner.transitions().front().action.valid()
            && managedReport.rejectedByDomain == 2
            && managedPlanner.findPath({-3.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F})
            && managedPlanner.findPath({-3.0F, 0.0F, 0.0F}, {7.0F, 0.0F, 0.0F}).query.status
                   == PathStatus::noPath,
        "managed topology must join seamless same-domain providers without inventing "
        "cross-domain gameplay");
    NavDomainTransition authoredTransition;
    if (secondTile && flightTile) {
        authoredTransition.fromProvider = *secondTile;
        authoredTransition.toProvider = *flightTile;
    }
    authoredTransition.entry = {3.5F, 0.0F, 0.0F};
    authoredTransition.exit = {4.5F, 0.0F, 0.0F};
    authoredTransition.action = NavAction::fromName("test.take-off");
    const auto authoredId = managedPlanner.addTransition(authoredTransition);
    managedPlanner.disableAutomaticTransitions();
    ok &= require(authoredId && !managedPlanner.automaticTransitionsEnabled()
                      && managedPlanner.transitions().size() == 1
                      && managedPlanner.transitions().front().id == *authoredId,
                  "disabling auto-connections must preserve application-authored transitions");
    NavigationTransitionGenerationSettings managedSettings;
    managedSettings.maximumGap = 0.0F;
    ok &= require(managedPlanner.enableAutomaticTransitions(managedSettings)
                      && managedPlanner.transitions().size() == 2
                      && managedPlanner.findPath({-3.0F, 0.0F, 0.0F}, {7.0F, 0.0F, 0.0F}),
                  "re-enabling managed topology must reconcile framework links around semantic "
                  "application links");

    const auto jumpSource =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 32'768});
    const auto jumpTarget =
        Volume::empty({{4.5F, 0.0F, 0.0F}, {8.5F, 4.0F, 4.0F}}, {0.5F, 0.0F, 32'768});
    MultiDomainPlanner jumpPlanner;
    const auto jumpFrom =
        jumpPlanner.registerProvider(std::make_shared<VolumeNavigationProvider>(jumpSource.volume));
    const auto jumpTo =
        jumpPlanner.registerProvider(std::make_shared<VolumeNavigationProvider>(jumpTarget.volume));
    NavigationKinematicLinkSettings jumpSettings;
    jumpSettings.maximumGap = 1.0F;
    const auto jumpWorld = Volume::empty({{-1, -1, -1}, {10, 5, 6}}, {0.5F, 0, 32'768});
    if (!jumpWorld.volume)
        return EXIT_FAILURE;
    const VolumeTrajectoryConstraint jumpCollision(jumpWorld.volume->immutableSnapshot());
    const auto jumpReport = NavigationKinematicLinkGenerator::generateBallistic(
        jumpPlanner, jumpCollision, jumpSettings);
    ok &= require(jumpFrom && jumpTo && jumpReport.status == PathStatus::success
                      && jumpReport.links.size() == 1 && jumpReport.diagnostics.consideredPairs == 1
                      && jumpPlanner.transitions().front().constraint.motion
                             == NavigationTransitionMotion::ballistic
                      && jumpPlanner.transitions().front().constraint.duration > 0.0F,
                  "ballistic links must solve and retain executable kinematic constraints");
    const auto guided = jumpFrom && jumpTo
                            ? NavigationKinematicLinkGenerator::addGuided(
                                  jumpPlanner,
                                  *jumpFrom,
                                  *jumpTo,
                                  jumpCollision,
                                  {{3.9F, 2.0F, 2.0F}, {4.25F, 2.5F, 2.5F}, {4.6F, 2.0F, 2.0F}},
                                  5.0F)
                            : std::nullopt;
    ok &= require(guided
                      && jumpPlanner.transitions().back().constraint.motion
                             == NavigationTransitionMotion::guided
                      && jumpPlanner.transitions().back().constraint.guidePoints.size() == 3,
                  "guided links must retain their rail geometry and speed constraint");
    if (jumpFrom && jumpTo) {
        if (guided) {
            auto authored = jumpPlanner.transitions().back();
            authored.id = 0;
            authored.enabled = false;
            authored.userData = 987654;
            authored.traversalCost = 12.0F;
            authored.constraint.minimumSpeed = 1.0F;
            const auto published = NavigationKinematicLinkGenerator::addGuided(
                jumpPlanner, authored, jumpCollision, 0);
            const auto stored = jumpPlanner.transitions().back();
            ok &= require(
                published && !stored.enabled && stored.userData == authored.userData
                    && stored.traversalCost == authored.traversalCost
                    && stored.constraint.minimumSpeed == 1.0F
                    && stored.constraint.guidePoints == authored.constraint.guidePoints
                    && stored.constraint.entryDirection == authored.constraint.entryDirection
                    && stored.constraint.exitDirection == authored.constraint.exitDirection,
                "validated descriptor publication must preserve all authored metadata");
        }
        const std::vector<Vec3> rail{{3.9F, 2, 2}, {4.25F, 2.5F, 2.5F}, {4.6F, 2, 2}};
        const auto before = jumpPlanner.transitions().size();
        GuidedPublicationConstraint changedCollision(jumpCollision);
        changedCollision.changeAfterValidation = true;
        ok &= require(!NavigationKinematicLinkGenerator::addGuided(
                          jumpPlanner, *jumpFrom, *jumpTo, changedCollision, rail, 5)
                          && changedCollision.stampCalls >= 4
                          && jumpPlanner.transitions().size() == before,
                      "collision changes after rail validation must prevent graph publication");
        GuidedPublicationConstraint replacement(jumpCollision, [&] {
            static_cast<void>(
                jumpPlanner.replaceProvider(*jumpTo,
                                            std::make_shared<VolumeNavigationProvider>(
                                                jumpTarget.volume->immutableSnapshot())));
        });
        ok &= require(
            !NavigationKinematicLinkGenerator::addGuided(
                jumpPlanner, *jumpFrom, *jumpTo, replacement, rail, 5)
                && jumpPlanner.transitions().size() == before,
            "replaced providers must not receive a rail validated against their predecessors");
        const auto target = std::make_shared<BoxProvider>(jumpTarget.volume->volumeBounds(),
                                                          navigation_domains::volume);
        ok &= require(jumpPlanner.replaceProvider(*jumpTo, target),
                      "revised provider fixture must install");
        GuidedPublicationConstraint revision(jumpCollision, [&] { target->revise(); });
        ok &=
            require(!NavigationKinematicLinkGenerator::addGuided(
                        jumpPlanner, *jumpFrom, *jumpTo, revision, rail, 5)
                        && jumpPlanner.transitions().size() == before,
                    "in-place provider publications during certification must reject guided links");
        ok &=
            require(NavigationKinematicLinkGenerator::addGuided(
                        jumpPlanner, *jumpFrom, *jumpTo, jumpCollision, rail, 5)
                            .has_value()
                        && jumpPlanner.transitions().size() == before + 1,
                    "a rejected guided publication must allow retry without losing existing links");
        ok &= require(jumpPlanner.replaceProvider(
                          *jumpTo, std::make_shared<VolumeNavigationProvider>(jumpTarget.volume)),
                      "the shared ballistic fixture must recover its Volume provider");
    }
    const auto beforeInvalid = jumpPlanner.transitions().size();
    auto invalidJumpSettings = jumpSettings;
    invalidJumpSettings.maximumGap = -1;
    const auto invalidJumpReport = NavigationKinematicLinkGenerator::generateBallistic(
        jumpPlanner, jumpCollision, invalidJumpSettings);
    ok &= require(invalidJumpReport.status == PathStatus::invalidRequest
                      && invalidJumpReport.links.empty()
                      && jumpPlanner.transitions().size() == beforeInvalid,
                  "invalid generation must not mutate the graph");
    {
        auto outer = jumpPlanner.beginGraphTransaction();
        const auto nested = NavigationKinematicLinkGenerator::generateBallistic(
            jumpPlanner, jumpCollision, jumpSettings);
        ok &= require(nested.status == PathStatus::success && nested.links.size() == 1,
                      "Engine publication must join the caller's graph transaction");
    }
    ok &= require(jumpPlanner.transitions().size() == beforeInvalid,
                  "abandoned outer publication must roll back generated links");

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    ContextSteeringSystem steering;
    const auto obstacle = steering.addObstacle(
        {2.0F, 2.0F, 2.0F}, NavigationShape::orientedBox({1.0F, 0.5F, 0.5F}), {0.25F, 0.0F, 0.0F});
    const auto before =
        obstacle ? steering.state(*obstacle) : std::optional<ContextSteeringAgentState>{};
    ok &= require(obstacle && steering.step(*built.volume)
                      && steering.state(*obstacle)->position == before->position
                      && steering.state(*obstacle)->velocity == before->velocity,
                  "externally controlled shaped obstacles must not be integrated by avoidance");
#endif

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
