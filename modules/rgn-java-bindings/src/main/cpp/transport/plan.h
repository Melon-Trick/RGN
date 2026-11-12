// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/regional_route.h>
#include <array>
#include <thread>
#include <variant>
#include <vector>

namespace rgn_java {
struct RegionalDestination {
    uint64_t topologyIdentity, state;
    bool operator==(const RegionalDestination&) const noexcept = default;
};
class HostWorld final : public rgn::GroundStateSampler, public rgn::SteeringFollowingWorld {
public:
    HostWorld(RgnGroundHost host, RgnRevision revision, RgnVec3 gravity) noexcept;
    bool publish(rgn::SourceRevision) noexcept;
    rgn::SourceRevision revision() const noexcept override;
    rgn::Vec3 gravity() const noexcept override;
    rgn::MovementPoseSample samplePose(rgn::SourceRevision,
                                       const rgn::MovementRequest&,
                                       double,
                                       rgn::WorkContext&) override;
    rgn::SearchSourceStatus sample(const rgn::GroundMesh&,
                                   uint32_t,
                                   rgn::Vec3,
                                   rgn::GroundStateSink&,
                                   rgn::WorkContext&) override;
    rgn::MovementBodyCheck
    validate(const rgn::MovementCandidate&, rgn::MovementTrajectory&, rgn::WorkContext&) override;
    void configureFollowing(const RgnOrientedFollowingHost&);
    void configureSnapshotPose(const RgnSnapshotPoseHost&);
    bool samplesPose() const noexcept {
        return (snapshotPose_ && snapshotPose_->sample) || (following_ && following_->samplePose);
    }
    rgn::SourceRevision steeringFrame() const noexcept override;
    rgn::PathSteeringObservationResult observeSteering(const rgn::MovementObservation&,
                                                       rgn::WorkContext&) override;
    rgn::MovementEndpointResult resolveSteering(const rgn::SteeringLocomotionInput&,
                                                rgn::WorkContext&) override;
    rgn::MovementBodyCheck validateSteering(const rgn::SteeringLocomotionInput&,
                                            const rgn::MovementCandidate&,
                                            rgn::MovementTrajectory&,
                                            rgn::WorkContext&) override;

private:
    RgnGroundHost host_;
    rgn::SourceRevision revision_;
    rgn::Vec3 gravity_;
    std::unique_ptr<const RgnOrientedFollowingHost> following_;
    std::unique_ptr<const RgnSnapshotPoseHost> snapshotPose_;
};

struct NavigationOpenOptions {
    NavigationOpenOptions(std::nullptr_t = nullptr) noexcept {}
    NavigationOpenOptions(const RgnNavigationOptions* value) noexcept : common(value) {}
    NavigationOpenOptions(const RgnOrientedFollowingOptions* value) noexcept
        : common(value ? &value->common : nullptr), oriented(value), requiresOrientation(true) {}
    NavigationOpenOptions(const RgnAvoidingFollowingOptions* value) noexcept
        : NavigationOpenOptions(value ? &value->oriented : nullptr) {
        avoidance = value ? &value->avoidance : nullptr;
    }

    const RgnNavigationOptions* common{};
    const RgnOrientedFollowingOptions* oriented{};
    const RgnFollowingAvoidanceSettings* avoidance{};
    bool requiresOrientation{};
};

std::shared_ptr<const rgn::MovementPoseSampler> followingPoseSampler(NavigationOpenOptions);

class CallGuard {
public:
    CallGuard() noexcept;
    ~CallGuard();
    CallGuard(const CallGuard&) = delete;
    CallGuard& operator=(const CallGuard&) = delete;
    static bool busy() noexcept;

private:
    bool previous_;
};

RgnStatus access(const RgnPlan* plan) noexcept;
rgn::SourceRevision revision(RgnRevision value) noexcept;
bool valid(RgnState value) noexcept;
bool valid(const RgnObservation&) noexcept;
std::optional<rgn::NavigationStop> executionStop(const RgnPlan&) noexcept;
rgn::MovementState state(RgnState value) noexcept;
rgn::MovementObservation observation(const RgnObservation&) noexcept;
RgnObservation wireObservation(const rgn::MovementObservation&) noexcept;
void executionReport(RgnExecutionReport&, const RgnPlan&, rgn::ExecutionUpdate) noexcept;
rgn::Vec3 vector(RgnVec3 value) noexcept;
RgnVec3 wire(rgn::Vec3 value) noexcept;
RgnState wire(const rgn::MovementState& value) noexcept;
RgnPhase wire(const rgn::MovementCandidate& value) noexcept;
RgnStatus wire(rgn::MovementStatus value) noexcept;
rgn::MovementStatus movementCallbackStatus(RgnStatus value) noexcept;
RgnStatus wire(rgn::SearchStatus value) noexcept;
RgnStatus wire(rgn::SearchSourceStatus value) noexcept;
RgnStatus wire(const rgn::NavigationProblem& value) noexcept;
RgnStatus wire(const rgn::NavigationReport& value) noexcept;
RgnStatus wire(const rgn::NavigationSessionReport& value) noexcept;
RgnStatus wire(const rgn::NavigationSessionBuild&) noexcept;
rgn::MovementCreation
makeModel(const RgnMove&,
          std::optional<double> controlAcceleration = std::nullopt,
          const std::shared_ptr<const rgn::MovementPoseSampler>& = {}) noexcept;
rgn::MovementBuilder movementBuilder(const RgnMove&, std::optional<double>) noexcept;
std::optional<rgn::MovementContact> movementContact(uint32_t) noexcept;
std::string_view strategyKey(uint32_t) noexcept;
rgn::NavigationConfigurationResult configuration(const rgn::NavigationSettings&, RgnRevision);
rgn::NavigationConfigurationResult configuration(const rgn::NavigationSettings&,
                                                 RgnRevision,
                                                 rgn::WorkBudget&,
                                                 const RgnNavigationOptions*);
RgnStatus configurationStatus(rgn::ConfigurationStatus) noexcept;
RgnStatus configureOptions(rgn::NavigationSettings&, NavigationOpenOptions, rgn::WorkBudget&);
bool validFollowingHost(const RgnOrientedFollowingHost&) noexcept;
RgnStatus configureProfileOptions(rgn::NavigationSettings&,
                                  const RgnNavigationOptions*,
                                  const RgnOrientedFollowingAxes*,
                                  const RgnFollowingAvoidanceSettings*,
                                  RgnRevision frame,
                                  rgn::WorkBudget&,
                                  uint32_t replacedSections = 0);
bool groundInputWithinLimits(const RgnGroundInput&,
                             uint64_t triangleCount,
                             uint64_t moveCount) noexcept;
std::optional<rgn::GroundUpAxis> groundUpAxis(uint32_t) noexcept;
rgn::GroundBuildResult buildGroundGeometry(const RgnGroundInput&,
                                           rgn::SourceRevision,
                                           std::span<const RgnTriangle>,
                                           rgn::WorkBudget&,
                                           std::pmr::memory_resource&,
                                           const rgn::GroundMesh* resident = nullptr,
                                           bool topologyReuse = false);
rgn::VolumeBuildResult buildVolumeGeometry(const RgnVolumeRegionInput&,
                                           rgn::SourceRevision,
                                           RgnVolumeClassify,
                                           void*,
                                           rgn::WorkBudget&,
                                           std::pmr::memory_resource&);
RgnStatus wire(rgn::GroundBuildStatus) noexcept;
RgnStatus wire(rgn::VolumeStatus) noexcept;
RgnStatus buildGroundInputs(RgnPlan&,
                            const RgnGroundInput&,
                            std::span<const RgnTriangle>,
                            std::span<const RgnMove>,
                            std::vector<rgn::MovementChoice>&,
                            const std::shared_ptr<const rgn::MovementPoseSampler>& = {});
struct VolumeInputs {
    std::vector<rgn::VolumeMovementVariant> variants;
    std::vector<rgn::MovementChoice> choices;
};
RgnStatus buildVolumeInputs(RgnPlan&,
                            const RgnVolumeRegionInput&,
                            RgnVolumeClassify,
                            void*,
                            std::span<const RgnVolumeVariant>,
                            std::span<const RgnVolumeMove>,
                            VolumeInputs&,
                            const std::shared_ptr<const rgn::MovementPoseSampler>& = {});
rgn::NavigationSettings groundSettings(const RgnPlan&, const RgnGroundInput&, std::string_view);
rgn::NavigationSettings groundSettings(const RgnGroundInput&, std::string_view);
RgnStatus finishPlanning(RgnPlan&,
                         rgn::NavigationBuilder&,
                         const rgn::NavigationSettings&,
                         rgn::MovementBody,
                         RgnRevision request,
                         RgnState initial,
                         RgnState terminal,
                         NavigationOpenOptions = {});
RgnStatus openResolvedPlan(RgnPlan&,
                           rgn::NavigationBuilder&,
                           const rgn::NavigationConfiguration&,
                           rgn::MovementBody,
                           RgnRevision,
                           RgnState,
                           RgnState);
RgnStatus planReport(RgnPlanReport&, const RgnPlan&, RgnStatus) noexcept;
RgnStatus
configureSmoothing(rgn::NavigationSettings&, const RgnSmoothingSettings&, rgn::WorkBudget&);
RgnStatus configureSmoothing(std::optional<rgn::SmoothingSettings>&,
                             const RgnSmoothingSettings&,
                             rgn::WorkBudget&);
// Fixed parameters only; selection and semantic validation belong to the caller.
RgnStatus configureSmoothingParameters(std::optional<rgn::SmoothingSettings>&,
                                       const RgnSmoothingSettings&);

struct SessionInput {
    RgnRevision source, graph, request, world;
    RgnState initial, terminal;
    uint64_t body, searchScratchBytes, changedStates;
};
bool validSessionInput(const SessionInput&) noexcept;
std::string_view incrementalStrategyKey(uint32_t) noexcept;
RgnStatus finishSession(RgnPlan&,
                        rgn::NavigationBuilder&,
                        rgn::NavigationSettings,
                        const SessionInput&,
                        std::shared_ptr<HostWorld> planning,
                        RgnValidatePhase live,
                        void* liveUser,
                        NavigationOpenOptions = {});
RgnStatus openResolvedSession(RgnPlan&,
                              rgn::NavigationBuilder&,
                              const rgn::NavigationConfiguration&,
                              const SessionInput&,
                              std::shared_ptr<HostWorld> planning,
                              RgnValidatePhase live,
                              void* liveUser,
                              const RgnOrientedFollowingHost* following = nullptr,
                              const RgnSnapshotPoseHost* snapshotPose = nullptr);
RgnStatus
publishSession(std::unique_ptr<RgnPlan>&, RgnPlan**, RgnSessionReport&, RgnStatus) noexcept;

struct IncrementalPlan {
    std::shared_ptr<HostWorld> live;
    std::unique_ptr<rgn::WorkBudget> repairWork;
    std::unique_ptr<rgn::WorkBudget> executionWork;
    uint64_t changedStates{};
    RgnRevision snapshotRevision{};
    bool needsSnapshotPose{};
    std::unique_ptr<rgn::NavigationSession> session;
};
} // namespace rgn_java

struct RgnPlan {
    // Historical inputs share tolerance fields. Resolved profiles keep their
    // independent preparation/execution settings and sampling quota.
    // Copy O(1) values; never retain the borrowed profile pointer.
    RgnPlan(RgnGroundHost host,
            const RgnGroundInput& input,
            const rgn::NavigationConfiguration* profile = nullptr);
    RgnPlan(RgnVolumeHost host,
            const RgnVolumeInput& input,
            const rgn::NavigationConfiguration* profile = nullptr);
    RgnPlan(std::shared_ptr<rgn_java::HostWorld> world,
            const RgnGroundInput& input,
            const rgn::NavigationConfiguration* profile = nullptr);
    RgnPlan(std::shared_ptr<rgn::SteeringMovementWorld> world,
            const RgnSteeringPhaseInput& input,
            const rgn::NavigationConfiguration* profile = nullptr);

    RgnPlan(std::shared_ptr<rgn_java::HostWorld>,
            uint64_t work,
            const rgn::NavigationConfiguration&);
    const std::thread::id owner = std::this_thread::get_id();
    // Retired last, after native plans/executions/worlds that borrow setup callbacks.
    std::shared_ptr<const void> navigationInputs;
    std::variant<rgn_java::HostWorld,
                 std::shared_ptr<rgn_java::HostWorld>,
                 std::shared_ptr<rgn::SteeringMovementWorld>>
        worldStorage;
    rgn::WorkBudget work;
    std::shared_ptr<rgn::WorkBudget> regionalWork;
    const rgn::MovementExecutionSettings executionSettings;
    const rgn::MovementChecks checks;
    std::unique_ptr<rgn::GroundMesh> mesh;
    std::unique_ptr<rgn::Volume> volume;
    std::unique_ptr<rgn::NavigationPlan> plan;
    std::array<std::shared_ptr<const rgn::MovementModel>, 2> smoothingTransfers{};
    // Destroy execution/sequence before their endpoint provider and callback descriptor.
    std::unique_ptr<rgn::MovementEndpointQueries> declaredQueries;
    std::optional<RgnMovementSequenceReport> declarationReport;
    std::unique_ptr<rgn::MovementSequence> declared;
    std::optional<rgn::MovementExecution> execution;
    bool steeringBoundaryTransport{};
    std::unique_ptr<rgn_java::IncrementalPlan> incremental;
    std::optional<rgn_java::RegionalDestination> regionalDestination;
    std::shared_ptr<rgn::RegionalRouteRepair> regionalRepair;
    std::optional<rgn::RegionalRouteRefinement> regionalAttempt;

    const rgn::MovementSequence* prepared() const noexcept;
    rgn::SteeringMovementWorld* steeringWorld() const noexcept {
        const auto* stored =
            std::get_if<std::shared_ptr<rgn::SteeringMovementWorld>>(&worldStorage);
        return stored ? stored->get() : nullptr;
    }
    rgn_java::HostWorld& world() noexcept {
        if (auto* shared = std::get_if<std::shared_ptr<rgn_java::HostWorld>>(&worldStorage))
            return **shared;
        return std::get<rgn_java::HostWorld>(worldStorage);
    }
    const rgn_java::HostWorld& world() const noexcept {
        if (const auto* shared = std::get_if<std::shared_ptr<rgn_java::HostWorld>>(&worldStorage))
            return **shared;
        return std::get<rgn_java::HostWorld>(worldStorage);
    }
};
