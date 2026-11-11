// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "declared_input.h"
#include "steering_wire.h"
#include "steering_program.h"
#include "steering_registry.h"
#include <algorithm>
#include <rgn/support/quota_resource.h>

namespace {
using namespace rgn;
using namespace rgn_java;

class FollowingProgramSource final : public PathSteeringProgramSource {
public:
    FollowingProgramSource(RgnFollowingProgramSource source,
                           SteeringSettings settings,
                           std::size_t maximumKeyBytes) noexcept
        : source_(source), settings_(settings), maximumKeyBytes_(maximumKeyBytes) {}

    SourceRevision frame() const noexcept override {
        RgnRevision result{};
        try {
            source_.frame(source_.user, &result);
        } catch (...) {
            return {};
        }
        return revision(result);
    }
    PathSteeringRecipeObservation acquire(const PathSteeringRecipeQuery& query,
                                          const SteeringRecipe& recipe,
                                          WorkContext& context) override {
        using namespace steering_wire;
        auto& work = context.work;
        const auto failure = [](SteeringStatus status) {
            return PathSteeringRecipeObservation{{status, {}, 0}, {}, {}, 0, {}};
        };
        if (!work.consume(1))
            return failure(SteeringStatus::workLimit);
        const RgnFollowingProgramQuery input{wireObservation(query.observed),
                                             wireEpoch(query.epoch),
                                             wire(query.guidePoint),
                                             query.duration,
                                             query.phase,
                                             query.branch};
        const auto selected = recipeInfo(recipe);
        RgnFollowingProgramObservation output{};
        RgnSteeringIssue issue{};
        uint64_t spent{};
        RgnStatus status;
        try {
            status = source_.acquire(source_.user,
                                     &input,
                                     &selected,
                                     work.limit() - work.used(),
                                     &spent,
                                     &issue,
                                     &output);
        } catch (...) {
            if (!work.consume(spent))
                return failure(SteeringStatus::workLimit);
            throw;
        }
        if (!work.consume(spent))
            return failure(SteeringStatus::workLimit);
        const auto decoded = observationStatus(status, issue);
        if (decoded != SteeringStatus::ready)
            return failure(decoded);
        if (!matchingResponseSettings(output.composition, settings_))
            return failure(SteeringStatus::invalidSettings);
        // Fixed query, snapshot and recipe metadata: O(1) storage/time before
        // key decoding. Host work and the O(B) work for B key bytes share the
        // native grant; no allocation, retained snapshot or duplicate selection.
        RgnSteeringInput bounds{};
        bounds.maximumKeyBytes = maximumKeyBytes_;
        return {bindRecipe(recipe, bounds, &output.composition, work),
                {output.body},
                revision(output.source),
                output.version,
                epoch(output.epoch)};
    }

private:
    RgnFollowingProgramSource source_;
    SteeringSettings settings_;
    std::size_t maximumKeyBytes_;
};

RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}
NavigationSession* session(const RgnPlan& plan) noexcept {
    return plan.incremental ? plan.incremental->session.get() : nullptr;
}
const NavigationConfiguration* ownerConfiguration(const RgnPlan& plan) noexcept {
    if (const auto* owner = session(plan))
        return &owner->configuration();
    return plan.plan ? &plan.plan->configuration() : nullptr;
}
uint64_t episode(const RgnPlan& plan) noexcept {
    const auto* owner = session(plan);
    return owner ? owner->report().search.episode : 0;
}
bool occupied(const RgnPlan& plan) noexcept {
    const auto* owner = session(plan);
    if (!owner)
        return plan.execution.has_value();
    const auto report = owner->execution();
    if (!report)
        return false;
    using enum ExecutionPhase;
    const bool terminal =
        report->phase == completed || report->phase == interrupted || report->phase == failed;
    return !terminal || owner->pending() || report->authority != ExecutionAuthority::notOwned;
}
RgnStatus admissionStatus(const NavigationAdmission& value) noexcept {
    if (value.status == NavigationAdmissionStatus::ready)
        return rgnReady;
    if (value.status == NavigationAdmissionStatus::authorityUnresolved)
        return rgnAuthorityUnresolved;
    return value.problem.issue == NavigationIssue::none ? rgnRefused : wire(value.problem);
}
void reportPolicy(RgnFollowingAdmissionReport& output,
                  const NavigationFollowingReport& value) noexcept {
    output.guide = wireRevision(value.input);
    output.policy = wireRevision(value.policy);
    output.permissions = wireRevision(value.permissions);
    output.configuration = wireRevision(value.configuration);
    output.policyStatus = wire(value.status);
    output.policyWork = value.statistics.work;
    output.residentBytes = value.statistics.residentBytes;
    output.peakBytes = value.statistics.peakBytes;
    output.quotaControlBytes = value.statistics.quotaControlBytes;
    output.hasPolicyReport = 1;
}

RgnStatus admit(RgnPlan& plan,
                const RgnFollowingAdmissionInput& input,
                RgnFollowingAdmissionReport& output,
                NavigationFollowingInput following,
                WorkBudget& work,
                std::unique_ptr<WorkBudget>& sessionWork) {
    auto* owner = session(plan);
    auto result = owner
                      ? owner->follow(revision(input.execution), std::move(following), work)
                      : plan.plan->follow(
                            plan.execution, revision(input.execution), std::move(following), work);
    if (result.committed && owner)
        plan.incremental->executionWork = std::move(sessionWork);
    output.admission.committed = result.committed;
    if (const auto report = owner            ? owner->execution()
                            : plan.execution ? std::optional{plan.execution->report()}
                                             : std::nullopt) {
        executionReport(output.admission.execution, plan, {ExecutionEvent::none, *report});
        output.admission.hasExecution = 1;
    }
    if (result.following)
        reportPolicy(output, *result.following);
    return admissionStatus(result);
}
} // namespace

RgnStatus rgn_java::configurationStatus(ConfigurationStatus status) noexcept {
    switch (status) {
        case ConfigurationStatus::ready:
            return rgnReady;
        case ConfigurationStatus::forbiddenOverride:
            return rgnRefused;
        case ConfigurationStatus::workLimit:
            return rgnWorkLimit;
        case ConfigurationStatus::memoryLimit:
        case ConfigurationStatus::collectionLimit:
        case ConfigurationStatus::keyLimit:
            return rgnMemoryLimit;
        case ConfigurationStatus::allocationFailure:
            return rgnAllocationFailure;
        case ConfigurationStatus::callbackFailure:
            return rgnCallbackFailure;
        default:
            return rgnInvalid;
    }
}

RgnStatus rgn_java::configureOptions(NavigationSettings& values,
                                     NavigationOpenOptions opening,
                                     WorkBudget& work) {
    if (opening.requiresOrientation
        && (!opening.oriented || !validFollowingHost(opening.oriented->live)))
        return rgnInvalid;
    const auto* oriented = opening.oriented;
    return configureProfileOptions(values,
                                   opening.common,
                                   oriented ? &oriented->axes : nullptr,
                                   opening.avoidance,
                                   oriented ? oriented->live.frame : RgnRevision{},
                                   work);
}

bool rgn_java::validFollowingHost(const RgnOrientedFollowingHost& host) noexcept {
    return validRevision(host.frame) && host.observe && host.resolve && host.validate
           && host.samplePose;
}

RgnStatus rgn_java::configureProfileOptions(NavigationSettings& values,
                                            const RgnNavigationOptions* options,
                                            const RgnOrientedFollowingAxes* orientation,
                                            const RgnFollowingAvoidanceSettings* avoidance,
                                            RgnRevision frame,
                                            WorkBudget& work,
                                            uint32_t replacedSections) {
    const bool readFollowing = !(replacedSections & rgnProfileRequestFollowing);
    const bool readSteering = !(replacedSections & rgnProfileRequestSteering);
    if ((orientation
         && (!validRevision(frame)
             || ((readFollowing || readSteering) && (!options || !options->following))))
        || (readFollowing && avoidance && !orientation))
        return rgnInvalid;
    if (!options)
        return rgnReady;
    if (options->smoothing && !(replacedSections & rgnProfileRequestSmoothing)) {
        const auto status = configureSmoothing(values, *options->smoothing, work);
        if (status != rgnReady)
            return status;
    }
    const auto* following = options->following;
    if (!following || (!readFollowing && !readSteering))
        return rgnReady;
    const auto& input = *following;
    const auto wellFormed = [](RgnSteeringKey key) {
        return (key.data != nullptr) == (key.bytes != 0);
    };
    if (readFollowing) {
        if (!wellFormed(input.strategy) || (input.weights != nullptr) != (input.weightCount != 0)
            || (!orientation && (!input.strategy.bytes || !input.weightCount)))
            return rgnInvalid;

        // Only the linear key is copied here. Axis keys and weights are borrowed
        // until the resolver owns them under maximumConfigurationBytes. For K
        // linear key bytes this conversion uses O(K) work and temporary storage.
        auto keyBytes = input.maximumKeyBytes;
        if (!chargeBytes(keyBytes, input.strategy.bytes, sizeof(char))
            || input.strategy.bytes > PTRDIFF_MAX || input.weightCount > input.maximumCandidates
            || input.weightCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(double))
            return rgnMemoryLimit;
        if (!work.consume(input.strategy.bytes))
            return rgnWorkLimit;
    }
    RgnSteeringInput steering{};
    steering.maximumSpeed = input.maximumSpeed;
    steering.maximumAcceleration = input.maximumAcceleration;
    steering.arrivalRadius = input.arrivalRadius;
    steering.slowingRadius = input.slowingRadius;
    steering.maximumTerms = input.maximumSteeringTerms;
    steering.maximumScratchBytes = input.maximumSteeringScratchBytes;
    steering.fleeDistance = input.fleeDistance;
    if (orientation) {
        const auto& axes = *orientation;
        if (readFollowing
            && (axes.reserved || axes.facingTarget > rgnFollowingFaceIndependent
                || !axes.facing.bytes || !wellFormed(axes.facing) || !wellFormed(axes.radial)
                || !wellFormed(axes.tangential)))
            return rgnInvalid;
        if (readFollowing)
            for (const auto key : {axes.radial, axes.tangential, axes.facing}) {
                if (key.bytes > input.maximumKeyBytes || key.bytes > PTRDIFF_MAX)
                    return rgnMemoryLimit;
            }
        steering.prediction = axes.prediction;
        steering.range = axes.range;
        steering.tangentialSpeed = axes.tangentialSpeed;
        steering.facing = &axes.angular;
    }
    if (readSteering)
        values.steering = steering_wire::settings(steering);
    if (readFollowing) {
        values.following = NavigationFollowingSettings{
            {input.strategy.bytes ? std::string(input.strategy.data, input.strategy.bytes)
                                  : std::string{},
             input.lookAheadDistance,
             input.maximumPhaseCost,
             input.maximumLookAheadPhases,
             input.maximumModels,
             input.maximumFixedJunctions,
             input.maximumCandidates,
             input.maximumKeyBytes,
             input.maximumScratchBytes,
             {},
             input.maximumRecoveryPhases},
            input.weightCount ? std::span{input.weights, input.weightCount}
                              : std::span<const double>{},
            input.maximumPolicyBytes};
        if (orientation) {
            const auto& axes = *orientation;
            const auto view = [](RgnSteeringKey key) {
                return key.bytes ? std::string_view(key.data, key.bytes) : std::string_view{};
            };
            values.following->oriented = PathSteeringAxes{
                view(axes.radial),
                view(axes.tangential),
                view(axes.facing),
                steering_wire::optionalVector(axes.tangentNormal),
                steering_wire::optionalVector(axes.facingNormal),
                steering_wire::optionalVector(axes.reversalAxis),
                axes.facingTarget == rgnFollowingFaceIndependent ? PathFacingTarget::independent
                                                                 : PathFacingTarget::translation};
        }
        if (avoidance) {
            if (avoidance->reserved || !input.strategy.bytes)
                return rgnInvalid;
            values.following->selection.avoidance =
                AvoidancePhaseSettings{revision(frame),
                                       avoidance->trackingError,
                                       avoidance->maximumNeighbors,
                                       avoidance->maximumSubdivision};
        }
    }
    return (!readSteering || validSteeringSettings(*values.steering))
                   && (!readFollowing || orientation
                       || validPathFollowingSettings(values.following->selection))
               ? rgnReady
               : rgnInvalid;
}

NavigationConfigurationResult rgn_java::configuration(const NavigationSettings& settings,
                                                      RgnRevision request,
                                                      WorkBudget& work,
                                                      const RgnNavigationOptions* options) {
    if (!options || !options->following)
        return configuration(settings, request);
    const auto& limits = *options->following;
    auto maximumKeyBytes =
        std::max(settings.strategy.size(), static_cast<std::size_t>(limits.maximumKeyBytes));
    if (settings.smoothing) {
        for (const auto& key : settings.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, key.size());
    }
    const auto revision = rgn_java::revision(request);
    return NavigationConfigurationBuilder()
        .common(settings, revision)
        .requestPolicy({})
        .resolve(revision,
                 {maximumKeyBytes, {}, limits.maximumCandidates, limits.maximumConfigurationBytes},
                 work,
                 *std::pmr::new_delete_resource());
}

extern "C" RgnStatus rgnFollowingGuide(RgnPlan* plan, RgnFollowingGuide* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto* configured = ownerConfiguration(*plan);
    if (!configured || !configured->values().following)
        return rgnUnsupported;
    const auto* guide = plan->prepared();
    if (!guide)
        return rgnAbsent;
    *output = {wireRevision(guide->revision()), guide->phases().size(), episode(*plan)};
    return rgnReady;
}

extern "C" RgnStatus rgnFollowingAdmit(RgnPlan* plan,
                                       const RgnFollowingAdmissionInput* input,
                                       RgnFollowingAdmissionReport* output) {
    return rgnFollowingAdmitWithProgramSource(plan, input, nullptr, output);
}

extern "C" RgnStatus rgnFollowingAdmitWithProgramSource(RgnPlan* plan,
                                                        const RgnFollowingAdmissionInput* input,
                                                        const RgnFollowingProgramSource* source,
                                                        RgnFollowingAdmissionReport* output) {
    return rgnFollowingAdmitWithRegistry(plan, input, source, nullptr, output);
}

extern "C" RgnStatus rgnFollowingAdmitWithRegistry(RgnPlan* plan,
                                                   const RgnFollowingAdmissionInput* input,
                                                   const RgnFollowingProgramSource* source,
                                                   const RgnSteeringRegistry* registryHandle,
                                                   RgnFollowingAdmissionReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    std::shared_ptr<const SteeringRegistry> registry;
    if (registryHandle)
        if (const auto status = steering_wire::shareRegistry(registryHandle, registry);
            status != rgnReady)
            return status;
    const auto* configured = ownerConfiguration(*plan);
    if (!configured || !configured->values().following)
        return rgnUnsupported;
    if (source
        && (!source->frame || !source->acquire
            || !configured->values().following->useSteeringProgram
            || !configured->values().steering))
        return rgnInvalid;
    if (!input || !validRevision(input->guide) || !validRevision(input->permissions)
        || !validRevision(input->policy) || !validRevision(input->execution)
        || (input->modelCount && !input->modelPhases)
        || (input->junctionCount && !input->fixedJunctions))
        return rgnInvalid;
    if (occupied(*plan))
        return rgnAuthorityUnresolved;
    const auto* guide = plan->prepared();
    if (guide && (guide->revision() != revision(input->guide) || episode(*plan) != input->episode))
        return rgnStale;
    const auto& limits = configured->values().following->selection;
    auto remaining = input->maximumPermissionBytes;
    if (guide
        && (input->modelCount > limits.maximumModels
            || input->junctionCount > limits.maximumFixedJunctions
            || !chargeBytes(
                remaining, input->modelCount, sizeof(std::shared_ptr<const MovementModel>))
            || !chargeBytes(remaining, input->junctionCount, sizeof(std::size_t))))
        return rgnMemoryLimit;
    const CallGuard call;
    QuotaResource conversion(input->maximumPermissionBytes, *std::pmr::new_delete_resource());
    try {
        WorkBudget planWork(input->work);
        auto sessionWork = session(*plan) ? std::make_unique<WorkBudget>(input->work) : nullptr;
        auto& work = sessionWork ? *sessionWork : planWork;
        // The session can adopt this budget. Its native execution still owns
        // it when the report is written. Plan preparation uses a local grant.
        struct ReportWork {
            const WorkBudget& work;
            uint64_t& output;
            ~ReportWork() {
                output = work.used();
            }
        } report{work, output->work};
        if (!guide)
            return admit(*plan, *input, *output, {}, work, sessionWork);
        if (!work.consume(input->modelCount) || !work.consume(input->junctionCount))
            return rgnWorkLimit;
        // M model representatives and F fences take O(M+F) work and bounded
        // temporary references/indices. Resolve against the actual guide;
        // the native policy validates unique models and ordered fences.
        std::pmr::vector<std::shared_ptr<const MovementModel>> models(&conversion);
        std::pmr::vector<std::size_t> fixed(&conversion);
        models.reserve(input->modelCount);
        fixed.reserve(input->junctionCount);
        const auto phases = guide->phases();
        for (std::size_t index = 0; index < input->modelCount; ++index) {
            const auto representative = input->modelPhases[index];
            if (representative >= phases.size())
                return rgnInvalid;
            models.push_back(phases[representative].model);
        }
        for (std::size_t index = 0; index < input->junctionCount; ++index)
            fixed.push_back(input->fixedJunctions[index]);
        std::shared_ptr<PathSteeringProgramSource> observations;
        if (source) {
            if (!work.consume(1))
                return rgnWorkLimit;
            observations = std::make_shared<FollowingProgramSource>(
                *source, *configured->values().steering, limits.maximumKeyBytes);
        }
        return admit(*plan,
                     *input,
                     *output,
                     {registry ? registry : steering_wire::sharedBuiltInSteeringRegistry(),
                      {revision(input->permissions), revision(input->guide), models, fixed},
                      revision(input->policy),
                      std::move(observations)},
                     work,
                     sessionWork);
    } catch (const std::bad_alloc&) {
        return conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
