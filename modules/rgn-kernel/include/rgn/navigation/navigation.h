// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>
#include <rgn/planning/search_registry.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/volume_movement.h>

namespace rgn {
enum class NavigationPhase { planning,ready,failed,cancelled };
enum class NavigationIssue { none,invalidSettings,invalidInput,source,strategy,search,path,movement,stale,
    workLimit,memoryLimit,allocationFailure,callbackFailure,unsupported };
struct NavigationProblem {
    NavigationIssue issue{NavigationIssue::none};
    SearchSourceStatus source{SearchSourceStatus::ready};
    SearchCreationStatus strategy{SearchCreationStatus::ready};
    MovementStatus movement{MovementStatus::ready};MovementRefusal refusal{MovementRefusal::none};
};
struct NavigationReport {
    NavigationPhase phase;NavigationProblem problem;SearchReport search;
    MovementSequenceStatistics sequence;
    // Source bytes cover GENERATED sources only; advanced borrowed source/world
    // storage remains caller-owned, not zero-memory. Control/config are separate.
    // These are stage snapshots, not summed current RSS after retirement.
    std::size_t peakPathBytes{},peakAssemblyBytes{},sourceResidentBytes{},sourcePeakBytes{},sourceControlBytes{},controlBytes{};
};
// One planning attempt, not a scheduler/actuator or another search engine.
// All source/world/model/profile frame semantics must agree explicitly.
// World, work and upstream outlive the plan and any transferred execution.
// Generated sources are owned; advanced borrowed sources outlive this plan.
// Owner-thread, non-reentrant. One advance invokes one common search slice,
// then (on found) assembles/prepares the whole result under cumulative quotas.
// Copy/take data never actuate. Cancellation/destruction never stops a host.
class NavigationPlan {
public:
    virtual ~NavigationPlan()=default;
    virtual const NavigationConfiguration& configuration()const noexcept=0;
    virtual NavigationReport report()const noexcept=0;
    virtual NavigationReport advance(std::uint64_t maximumExpansions)=0;
    virtual void cancel()noexcept=0;
    virtual std::unique_ptr<MovementSequence> takeSequence()noexcept=0;
    // One transfer, no new heap/control object. Same authority as direct users.
    virtual std::optional<MovementExecution> execution(SourceRevision)=0;
};
struct NavigationBuild {NavigationProblem problem;std::unique_ptr<NavigationPlan> plan;};
// Borrowed setup inputs through build. A configuration snapshot is copied into
// the resulting plan; later builder/config edits never mutate a live attempt.
// body() selects the host geometry/contact/physics definition via MovementWorld,
// not an implicit point/sphere substitute. Nonempty movements require host body
// validation; an empty result still needs exact observation at execution admission.
// Each domain selects an existing source builder, shared search and validation.
// No fake smoothing/steering/avoidance options for services not yet implemented.
class NavigationBuilder {
public:
    NavigationBuilder& body(MovementBody,MovementWorld&)noexcept;
    NavigationBuilder& configuration(const NavigationConfiguration&)noexcept;
    NavigationBuilder& search(const SearchRegistry&)noexcept;
    // Choices configure GENERATED Ground/Volume sources. Combining this with
    // source() is invalid, including an explicit empty span, in either order.
    // Also exclusive with a configuration that resolves movements, even empty.
    NavigationBuilder& movements(std::span<const MovementChoice>)noexcept;
    NavigationBuilder& ground(const GroundMesh&,GroundStateSampler&,GroundMovementSettings,GroundMovementLimits)noexcept;
    NavigationBuilder& volume(const Volume&,std::span<const VolumeMovementVariant>,VolumeMovementLimits)noexcept;
    // Advanced sources own their transitions/models and are not reconfigured.
    // Resolved movement profiles require an application contract not supplied
    // by this borrowed-source overload; build reports unsupported before callbacks.
    NavigationBuilder& source(MovementSource&,SearchState initial,SearchState terminal)noexcept;
    NavigationBuild build(MovementState initial,MovementState terminal,SourceRevision,
        WorkBudget&,std::pmr::memory_resource&)const;
private:
    struct GroundInput {const GroundMesh* mesh;GroundStateSampler* sampler;GroundMovementSettings settings;GroundMovementLimits limits;};
    struct VolumeInput {const Volume* volume;std::span<const VolumeMovementVariant> variants;VolumeMovementLimits limits;};
    struct SourceInput {MovementSource* source;SearchState initial,terminal;};
    MovementWorld* world_{};std::optional<MovementBody> body_;const NavigationConfiguration* configuration_{};
    const SearchRegistry* search_{};std::span<const MovementChoice> choices_;bool movementsSelected_{};
    std::optional<GroundInput> ground_;std::optional<VolumeInput> volume_;std::optional<SourceInput> source_;
    mutable bool busy_{},fault_{};
};
} // namespace rgn
