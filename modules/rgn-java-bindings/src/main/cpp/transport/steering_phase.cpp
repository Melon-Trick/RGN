// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "navigation_profile.h"
#include "borrow_token.h"
#include "declared_input.h"
#include "execution_proposal.h"
#include "steering_wire.h"
#include "steering_program.h"
#include "steering_registry.h"
#include "steering_phase_host.h"
#include <rgn/movement/sampled_movement.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <utility>
#include <algorithm>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}
struct TrajectoryBorrow {
    uint64_t token;
    MovementTrajectory& trajectory;
};
thread_local TrajectoryBorrow* activeTrajectory{};

class ScopedTrajectory {
public:
    ScopedTrajectory(uint64_t token, MovementTrajectory& trajectory) noexcept
        : borrowed_{token, trajectory} {
        activeTrajectory = &borrowed_;
    }
    ScopedTrajectory(const ScopedTrajectory&) = delete;
    ScopedTrajectory& operator=(const ScopedTrajectory&) = delete;
    ~ScopedTrajectory() {
        activeTrajectory = nullptr;
    }

private:
    TrajectoryBorrow borrowed_;
};

template <class Output, class Read>
RgnStatus queryTrajectory(uint64_t token, Output* output, Read&& read) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!activeTrajectory || activeTrajectory->token != token)
        return rgnStale;
    // Sampling may call a host pose program. Hide this O(1) borrow during
    // the query so the pose callback cannot recursively sample the same token.
    struct RestoreBorrow {
        TrajectoryBorrow* value;
        ~RestoreBorrow() {
            activeTrajectory = value;
        }
    } borrow{std::exchange(activeTrajectory, nullptr)};
    try {
        return read(borrow.value->trajectory, *output);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnCallbackFailure;
    }
}

struct LocomotionWire {
    LocomotionWire(const SteeringLocomotionInput& input, SourceRevision frame) noexcept
        : value{wireObservation(input.observation),
                wireRevision(frame),
                nullptr,
                nullptr,
                nullptr,
                nullptr,
                input.duration,
                input.limits.maximumSpeed,
                input.limits.maximumAcceleration,
                input.limits.facing ? input.limits.facing->maximumAngularSpeed : 0,
                input.limits.facing ? input.limits.facing->maximumAngularAcceleration : 0} {
        if (const auto* facing = input.facing) {
            facing_ = {wire(facing->forward),
                       wire(facing->angularVelocity),
                       wireEpoch(facing->epoch),
                       nullptr};
            if (facing->upHint) {
                up_ = wire(*facing->upHint);
                facing_.upHint = &up_;
            }
            value.facing = &facing_;
        }
        if (input.velocity) {
            velocity_ = wire(*input.velocity);
            value.velocity = &velocity_;
        }
        if (input.angularVelocity) {
            angular_ = wire(*input.angularVelocity);
            value.angularVelocity = &angular_;
        }
        if (input.terminalSpeedLimit)
            value.terminalSpeedLimit = &*input.terminalSpeedLimit;
    }
    LocomotionWire(const LocomotionWire&) = delete;
    LocomotionWire& operator=(const LocomotionWire&) = delete;

    RgnSteeringLocomotion value;

private:
    RgnSteeringFacingObservation facing_{};
    RgnVec3 up_{}, velocity_{}, angular_{};
};

class SteeringHostWorld final : public SteeringMovementWorld {
public:
    struct Continuation {
        NavigationConfiguration configuration;
        uint64_t modelBytes, keyBytes, conversionBytes;
        bool profile{};
        uint64_t movementKeyBytes{};
    };

    SteeringHostWorld(const RgnSteeringPhaseInput& input,
                      const RgnSteeringPhaseHost& host,
                      const RgnSteeringBoundary* boundary,
                      const RgnSnapshotPoseHost* pose = nullptr) noexcept
        : source_(rgn_java::revision(input.world)), frame_(rgn_java::revision(input.frame)),
          gravity_(vector(input.gravity)), host_(host),
          boundary_(boundary ? boundary->validate : nullptr),
          pose_(pose ? std::optional{*pose} : std::nullopt) {}
    SourceRevision revision() const noexcept override {
        return source_;
    }
    SourceRevision steeringFrame() const noexcept override {
        return frame_;
    }
    Vec3 gravity() const noexcept override {
        return gravity_;
    }

    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double time,
                                  WorkContext& context) override {
        return pose_ ? sampleHostPose(pose_->sample, pose_->user, model, request, time, context)
                     : MovementPoseSample{MovementStatus::unsupported, {}};
    }

    bool publish(SourceRevision source, SourceRevision frame) noexcept {
        if (source.identity != source_.identity || source.revision <= source_.revision
            || !frame.identity || !frame.revision)
            return false;
        source_ = source;
        frame_ = frame;
        return true;
    }

    void retireCallbacks() noexcept {
        host_ = {};
        boundary_ = nullptr;
    }

    void borrowCallbacks(const RgnSteeringPhaseHost& host,
                         const RgnSteeringBoundary* boundary) noexcept {
        host_ = host;
        boundary_ = boundary ? boundary->validate : nullptr;
    }

    // O(1) owned setup for a retained phase. One-shot phases keep only the
    // pointer and allocate no continuation configuration.
    std::unique_ptr<const Continuation> continuation;

    MovementEndpointResult resolveSteering(const SteeringLocomotionInput& input,
                                           WorkContext& context) override {
        return resolveHostSteering(input, frame_, context, host_.user, host_.resolve);
    }

    MovementBodyCheck
    validate(const MovementCandidate&, MovementTrajectory&, WorkContext&) override {
        return {MovementStatus::unsupported, MovementRefusal::capability, {}, source_};
    }

    MovementBodyCheck validateSteering(const SteeringLocomotionInput& input,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& context) override {
        return validateHostSteering(
            input, candidate, trajectory, context, source_, frame_, host_.validate, host_.user);
    }

    MovementStatus validateSteeringBoundary(const SteeringLocomotionInput& input,
                                            const MovementCandidate& candidate,
                                            MovementTrajectory& trajectory,
                                            SourceRevision permit,
                                            WorkContext& context) override {
        if (!boundary_ || activeTrajectory)
            return MovementStatus::unsupported;
        const auto token = borrowToken();
        if (!token)
            return MovementStatus::numericRange;
        const LocomotionWire request(input, frame_);
        const auto phase = wire(candidate);
        const auto revision = wireRevision(permit);
        const ScopedTrajectory borrowed(token, trajectory);
        uint64_t spent{};
        const auto status = boundary_(host_.user,
                                      &request.value,
                                      &phase,
                                      token,
                                      &revision,
                                      context.work.limit() - context.work.used(),
                                      &spent);
        return context.work.consume(spent) ? movementCallbackStatus(status)
                                           : MovementStatus::workLimit;
    }

private:
    SourceRevision source_, frame_;
    Vec3 gravity_;
    RgnSteeringPhaseHost host_;
    RgnValidateSteeringBoundary boundary_;
    std::optional<RgnSnapshotPoseHost> pose_;
};

bool validPhaseModel(const auto& input) noexcept {
    return bool(input.model) != bool(input.sampledModel)
           && (input.sampledModel || (!input.sampledSteps && !input.sampledStepCount))
           && (input.model || !input.maximumControlAcceleration);
}

bool validPhaseInput(const RgnSteeringPhaseInput& input, bool requireModel = true) noexcept {
    return validRevision(input.world) && validRevision(input.frame)
           && validRevision(input.execution) && validRevision(input.observedSource)
           && validRevision(input.steering.configuration) && input.body && input.observedBody
           && input.observationVersion && input.steering.epoch && valid(input.steering.observed)
           && vector(input.gravity).finite() && !input.observedOwner.identity
           && !input.observedOwner.revision && (!requireModel || validPhaseModel(input));
}

MovementCreation makePhaseModel(const auto& input,
                                SourceRevision source,
                                MovementBody body,
                                double maximumStep,
                                uint64_t modelBytes,
                                WorkBudget& work) {
    if (input.model)
        return makeModel(*input.model,
                         input.maximumControlAcceleration
                             ? std::optional{*input.maximumControlAcceleration}
                             : std::nullopt);
    const auto& model = *input.sampledModel;
    if (!input.sampledSteps || model.firstStep || !model.stepCount || maximumStep < 1
        || model.stepCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnSampledStep)
        || model.stepCount != input.sampledStepCount)
        return {MovementStatus::invalidInput, {}};
    auto bytes = modelBytes;
    // For N ticks, conversion takes O(N) work and temporary bytes. Preflight
    // native decoded storage and the model's retained budget before allocation.
    // The model builder charges its verification under the same grant.
    if (!chargeBytes(bytes, model.stepCount, sizeof(SampledMovementStep))
        || model.maximumBytes > bytes)
        return {MovementStatus::memoryLimit, {}};
    if (!work.consume(model.stepCount))
        return {MovementStatus::workLimit, {}};
    return convertSampledMove(
        model, {input.sampledSteps, input.sampledStepCount}, source, work, body);
}
} // namespace

MovementEndpointResult rgn_java::resolveHostSteering(const SteeringLocomotionInput& input,
                                                     SourceRevision frame,
                                                     WorkContext& context,
                                                     void* user,
                                                     RgnResolveSteeringPhase resolve,
                                                     RgnResolveFollowingPhase guided) {
    if (!resolve && !guided)
        return {MovementStatus::unsupported, MovementRefusal::capability, {}};
    const LocomotionWire request(input, frame);
    if (guided && !input.guideEndpoint)
        return {MovementStatus::invalidInput, {}, {}};
    const auto guide = input.guideEndpoint ? wire(*input.guideEndpoint) : RgnState{};
    RgnState endpoint{};
    uint64_t spent{};
    const auto available = context.work.limit() - context.work.used();
    const auto status = guided ? guided(user, &request.value, &guide, &endpoint, available, &spent)
                               : resolve(user, &request.value, &endpoint, available, &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}, {}};
    if (status != rgnReady)
        return {movementCallbackStatus(status),
                status == rgnCollision ? MovementRefusal::collision : MovementRefusal::none,
                {}};
    if (!valid(endpoint))
        return {MovementStatus::invalidInput, {}, {}};
    return {MovementStatus::ready, {}, state(endpoint)};
}

MovementBodyCheck rgn_java::validateHostSteering(const SteeringLocomotionInput& input,
                                                 const MovementCandidate& candidate,
                                                 MovementTrajectory& trajectory,
                                                 WorkContext& context,
                                                 SourceRevision source,
                                                 SourceRevision frame,
                                                 RgnValidateSteeringPhase validate,
                                                 void* user) {
    if (!validate || activeTrajectory)
        return {MovementStatus::unsupported, MovementRefusal::capability, {}, source};
    const auto token = borrowToken();
    if (!token)
        return {MovementStatus::numericRange, {}, {}, source};
    const LocomotionWire request(input, frame);
    const auto phase = wire(candidate);
    const ScopedTrajectory borrowed(token, trajectory);
    RgnSteeringPhaseProof proof{};
    uint64_t spent{};
    const auto status = validate(user,
                                 &request.value,
                                 &phase,
                                 token,
                                 &proof,
                                 context.work.limit() - context.work.used(),
                                 &spent);
    if (!context.work.consume(spent))
        return {MovementStatus::workLimit, {}, {}, source};
    if (status != rgnReady)
        return {movementCallbackStatus(status),
                status == rgnCollision ? MovementRefusal::collision : MovementRefusal::none,
                {},
                source};
    if (proof.reserved || proof.coverage > rgnSteeringWholeMovement)
        return {MovementStatus::invalidInput, {}, {}, source};
    return {MovementStatus::ready,
            {},
            proof.coverage == rgnSteeringWholeMovement ? MovementCoverage::wholeMovement
                                                       : MovementCoverage::endpoints,
            rgn_java::revision(proof.source)};
}

RgnPlan::RgnPlan(std::shared_ptr<rgn::SteeringMovementWorld> world,
                 const RgnSteeringPhaseInput& input,
                 const rgn::NavigationConfiguration* profile)
    : worldStorage(std::move(world)), work(input.steering.work),
      executionSettings(profile ? profile->values().execution
                                : MovementExecutionSettings(input.positionError,
                                                            input.velocityError,
                                                            input.timeError,
                                                            input.maximumStep,
                                                            input.samplingBytes)),
      checks(profile ? profile->values().checks
                     : MovementChecks(input.checkBytes, input.positionError, input.velocityError)) {
}

namespace {
struct ReportWork {
    const WorkBudget& work;
    RgnSteeringPhaseReport& output;
    ~ReportWork() {
        output.work = work.used();
        if (output.hasExecution)
            output.execution.work = output.work;
    }
};

RgnStatus decodePhaseComposition(const RgnSteeringInput& input,
                                 const RgnSteeringExtendedComposition*& composition,
                                 Selection selection,
                                 WorkBudget& work,
                                 CompositionStorage& storage,
                                 SteeringComposition& decoded,
                                 RgnSteeringPhaseReport& output,
                                 RgnSteeringSelectedPhaseReport* selected,
                                 const SteeringRecipe* recipe,
                                 std::optional<BoundSteeringComposition>& bound,
                                 const SteeringRecipe* configuredRecipe = nullptr) {
    if (selection) {
        QuotaResource conversion(input.maximumConversionBytes, *std::pmr::new_delete_resource());
        const auto chosen = selectComposition(input, selection, work, conversion);
        output.preference.preference.conversionPeakBytes = conversion.peak();
        if (!chosen.branch) {
            output.preferenceStatus =
                reportStatus(chosen.status, output.preference.preference.issue);
            return output.preferenceStatus;
        }
        selected->branch = *chosen.branch;
        selected->hasBranch = 1;
        composition = &selection.choices()[*chosen.branch];
    }
    SteeringStatus status;
    if (recipe) {
        auto binding = bindRecipe(*recipe, input, composition, work);
        status = binding.status;
        bound = std::move(binding.composition);
        if (bound)
            decoded = bound->view();
    } else if (configuredRecipe) {
        status =
            decodeRecipeComposition(*configuredRecipe, input, composition, work, storage, decoded);
    } else {
        status = decodeComposition(input, &composition->axes, composition, work, storage, decoded);
    }
    if (status != SteeringStatus::ready) {
        output.preferenceStatus = reportStatus(status, output.preference.preference.issue);
        return output.preferenceStatus;
    }
    return rgnReady;
}

void writePreparation(RgnSteeringPhaseReport& output,
                      const SteeringExecutionBuild& built,
                      RgnSteeringSelectedPhaseReport* selected = nullptr) noexcept {
    output.preparationWork = built.preparation.work;
    output.preparationPeakBytes = built.preparation.peakBytes;
    if (selected && built.preference.branch) {
        selected->branch = *built.preference.branch;
        selected->hasBranch = 1;
    }
    if (built.preference.epoch || built.preference.branch || built.preference.configuration) {
        output.preferenceStatus =
            writePreference(built.preference, output.preference.preference, &output.preference);
        output.preference.preference.work = built.preference.statistics.work;
    }
}

RgnStatus preparationStatus(const SteeringExecutionBuild& built) noexcept {
    return built.refusal == MovementRefusal::collision ? rgnCollision : wire(built.status);
}

struct ProfilePhase {
    const NavigationConfiguration* configuration{};
    RgnSteeringKey movement{};
    uint64_t movementKeyBytes{};
    const AvoidancePhaseInput* avoidance{};
    const RgnSnapshotPoseHost* pose{};
};

MovementCreation selectedPhaseModel(const NavigationConfiguration& configuration,
                                    RgnSteeringKey input,
                                    uint64_t maximumKeyBytes,
                                    WorkBudget& work) {
    std::string_view key;
    const auto status = profileKey(input, maximumKeyBytes, key);
    if (status != rgnReady)
        return {status == rgnMemoryLimit ? MovementStatus::memoryLimit
                                         : MovementStatus::invalidInput,
                {}};
    // M selected entries and K key bytes: O(M*K) worst-case time, O(1)
    // temporary storage. Charge metadata and equal-length comparisons before
    // reading keys. Shared model ownership and the builder's physical checks
    // are separate; no catalogue copy or unbounded string allocation here.
    for (const auto& movement : configuration.movements()) {
        if (!work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto candidate = movement.entry->key();
        if (candidate.size() == key.size()) {
            if (!work.consume(key.size()))
                return {MovementStatus::workLimit, {}};
            if (candidate == key)
                return {MovementStatus::ready, movement.entry->choice().model};
        }
    }
    return {MovementStatus::unsupported, {}};
}

RgnStatus preparePhase(const RgnSteeringPhaseInput* input,
                       const RgnSteeringExtendedComposition* composition,
                       Selection selection,
                       const RgnSteeringPhaseHost* host,
                       const RgnSteeringBoundary* boundary,
                       RgnPlan** handle,
                       RgnSteeringPhaseReport* output,
                       RgnSteeringSelectedPhaseReport* selected,
                       const RgnSteeringSpringSettings* spring = nullptr,
                       const ProfilePhase* profile = nullptr,
                       const SteeringRecipe* recipe = nullptr,
                       ProgramSource observations = {},
                       const SteeringProgram* program = nullptr,
                       const RgnSteeringResponseSettings* responses = nullptr,
                       const SteeringRegistry* registry = nullptr) {
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->preferenceStatus = rgnAbsent;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!input || unsigned(bool(composition)) + bool(selection) + bool(observations) != 1
        || (recipe && (selection || observations)) || (observations && !observations.validCount())
        || (observations && !profile && !program) || !host || !host->resolve || !host->validate
        || (boundary && (!validRevision(boundary->permit) || !boundary->validate))
        || !validPhaseInput(*input, !profile))
        return rgnInvalid;
    const auto& steering = input->steering;
    const auto when = epoch(*steering.epoch);
    if (when.frame != revision(input->frame)
        || revision(input->observedSource) != revision(input->world))
        return rgnStale;
    const CallGuard call;
    try {
        auto world = std::make_shared<SteeringHostWorld>(
            *input, *host, boundary, profile ? profile->pose : nullptr);
        auto plan =
            std::make_unique<RgnPlan>(world, *input, profile ? profile->configuration : nullptr);
        const ReportWork reportWork{plan->work, *output};
        CompositionStorage storage;
        SteeringComposition decoded{};
        std::optional<BoundSteeringComposition> bound;
        if (!observations) {
            const auto status = decodePhaseComposition(
                steering,
                composition,
                selection,
                plan->work,
                storage,
                decoded,
                *output,
                selected,
                recipe,
                bound,
                profile
                    ? steering_wire::fixedRecipe(profile->configuration->values().steeringChoice)
                    : nullptr);
            if (status != rgnReady)
                return status;
        }
        RgnSteeringExtendedComposition response{};
        if (responses) {
            response.planeResponseTime = responses->planeResponseTime;
            response.rendezvousResponseTime = responses->rendezvousResponseTime;
            spring = responses->spring;
        }
        std::optional<NavigationConfiguration> standalone;
        if (!profile) {
            NavigationSettings values{
                std::string(searchAlgorithms::aStar),
                {0, 0, 0},
                plan->checks,
                {0, 0, 0},
                plan->executionSettings,
                0,
                {},
                settings(steering, observations ? &response : composition, spring),
                {},
                {}};
            if (program)
                values.steeringChoice = *program;
            const auto key = revision(steering.configuration);
            // Fixed configuration metadata and shared inherited keys. The local
            // synthetic routing key is structural, not a steering decode cap;
            // each selected key still obeys steering.maximumKeyBytes in acquire.
            // Unlike the legacy convenience resolver, program setup spends the
            // original phase grant, without a second budget or a node/key scan.
            auto configured = observations
                                  ? NavigationConfigurationBuilder()
                                        .common(values, key)
                                        .requestPolicy({})
                                        .resolve(key,
                                                 {std::max(values.strategy.size(),
                                                           program->statistics().maximumKeyBytes),
                                                  {}},
                                                 plan->work,
                                                 *std::pmr::new_delete_resource())
                                  : configuration(values, steering.configuration);
            if (!configured.configuration) {
                if (observations)
                    return configurationStatus(configured.status);
                if (spring && configured.status != ConfigurationStatus::allocationFailure)
                    output->preferenceStatus = reportStatus(SteeringStatus::invalidSettings,
                                                            output->preference.preference.issue);
                return configured.status == ConfigurationStatus::allocationFailure
                           ? rgnAllocationFailure
                           : rgnInvalid;
            }
            standalone = std::move(configured.configuration);
        }
        const auto& effective = profile ? *profile->configuration : *standalone;
        if (!effective.values().steering)
            return rgnMissingData;
        if (composition && profile
            && !matchingResponseSettings(*composition, *effective.values().steering))
            return rgnInvalid;
        std::optional<ProgramObservations> source;
        SteeringRequest request{decoded};
        if (observations) {
            const auto& choice = effective.values().steeringChoice;
            if (!choice || !std::holds_alternative<SteeringProgram>(*choice))
                return rgnInvalid;
            // O(1) source/variant adaptation; no pre-bind or branch table. The
            // native builder selects/acquires exactly once under this same grant.
            // Wire/context live through this call; the resulting binding owns
            // observations. Selection/decode/physics/allocator costs are separate.
            source.emplace(steering, observations, &*effective.values().steering);
            request = SteeringProgramQuery{observations.choices(std::get<SteeringProgram>(*choice)),
                                           *source};
        }
        auto model = profile
                         ? selectedPhaseModel(
                               effective, profile->movement, profile->movementKeyBytes, plan->work)
                         : makePhaseModel(*input,
                                          revision(input->world),
                                          {input->body},
                                          input->maximumStep,
                                          input->maximumModelBytes,
                                          plan->work);
        if (!model.model)
            return wire(model.status);
        const MovementObservation observed{{input->observedBody},
                                           revision(input->observedSource),
                                           input->observationVersion,
                                           when.time,
                                           state(steering.observed),
                                           {}};
        auto& memory = *std::pmr::new_delete_resource();
        auto builder = NavigationBuilder{};
        builder.body({input->body}, world).configuration(effective);
        const auto built = builder.buildSteeringExecution(
            plan->execution,
            *world,
            model.model,
            registry ? *registry : builtInSteeringRegistry(),
            request,
            observed,
            steering.interval,
            revision(input->execution),
            plan->work,
            memory,
            profile ? profile->avoidance : nullptr,
            boundary ? std::optional{revision(boundary->permit)} : std::nullopt);
        world->retireCallbacks();
        writePreparation(*output, built, selected);
        if (!plan->execution) {
            if (built.status == MovementStatus::ready)
                return rgnNativeFailure;
            return preparationStatus(built);
        }
        if (boundary)
            world->continuation = std::make_unique<const SteeringHostWorld::Continuation>(
                effective,
                input->maximumModelBytes,
                steering.maximumKeyBytes,
                steering.maximumConversionBytes,
                profile != nullptr,
                profile ? profile->movementKeyBytes : 0);
        executionReport(
            output->execution, *plan, {ExecutionEvent::none, plan->execution->report()});
        output->hasExecution = 1;
        plan->steeringBoundaryTransport = boundary != nullptr;
        *handle = plan.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
} // namespace

extern "C" RgnStatus rgnSteeringPreparePhase(const RgnSteeringPhaseInput* input,
                                             const RgnSteeringExtendedComposition* composition,
                                             const RgnSteeringPhaseHost* host,
                                             RgnPlan** handle,
                                             RgnSteeringPhaseReport* output) {
    return preparePhase(input, composition, {}, host, nullptr, handle, output, nullptr);
}

extern "C" RgnStatus rgnSteeringPrepareSelectedPhase(const RgnSteeringPhaseInput* input,
                                                     const RgnSteeringSelection* selection,
                                                     const RgnSteeringPhaseHost* host,
                                                     RgnPlan** handle,
                                                     RgnSteeringSelectedPhaseReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return preparePhase(input, nullptr, {selection}, host, nullptr, handle, &output->phase, output);
}

extern "C" RgnStatus
rgnSteeringPrepareRetainedPhase(const RgnSteeringPhaseInput* input,
                                const RgnSteeringExtendedComposition* composition,
                                const RgnSteeringSelection* selection,
                                const RgnSteeringPhaseHost* host,
                                const RgnSteeringBoundary* boundary,
                                RgnPlan** handle,
                                RgnSteeringSelectedPhaseReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!boundary) {
        if (handle)
            *handle = nullptr;
        output->phase.preferenceStatus = rgnAbsent;
        return rgnInvalid;
    }
    return preparePhase(
        input, composition, {selection}, host, boundary, handle, &output->phase, output);
}

extern "C" RgnStatus rgnSteeringPrepareGuardPhase(const RgnSteeringPhaseInput* input,
                                                  const RgnSteeringGuardSelection* selection,
                                                  const RgnSteeringPhaseHost* host,
                                                  const RgnSteeringBoundary* boundary,
                                                  RgnPlan** handle,
                                                  RgnSteeringSelectedPhaseReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return preparePhase(
        input, nullptr, {.guards = selection}, host, boundary, handle, &output->phase, output);
}

extern "C" RgnStatus rgnSteeringPreparePhaseWithSpring(const RgnSteeringPhaseInput* input,
                                                       const RgnSteeringSpringRequest* request,
                                                       const RgnSteeringPhaseHost* host,
                                                       const RgnSteeringBoundary* boundary,
                                                       RgnPlan** handle,
                                                       RgnSteeringSelectedPhaseReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!request || !validSpringIntent(*request)) {
        if (handle)
            *handle = nullptr;
        output->phase.preferenceStatus = rgnAbsent;
        return rgnInvalid;
    }
    return preparePhase(input,
                        request->composition,
                        {request->selection, request->guards},
                        host,
                        boundary,
                        handle,
                        &output->phase,
                        output,
                        &request->settings);
}

extern "C" RgnStatus rgnSteeringReadFrontier(const RgnPlan* plan, RgnSteeringFrontier* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    const auto* world = plan->steeringWorld();
    if (!plan->steeringBoundaryTransport || !world || !plan->execution)
        return rgnUnsupported;
    const auto observed = plan->execution->steeringFrontier();
    if (!observed)
        return rgnAbsent;
    if (observed->source != world->revision())
        return rgnStale;
    *output = {wireObservation(*observed),
               wireRevision(world->steeringFrame()),
               plan->work.exhausted() ? 0 : plan->work.limit() - plan->work.used()};
    return rgnReady;
}

namespace {
RgnStatus continuePhase(RgnPlan* plan,
                        const RgnSteeringNextPhase* input,
                        const RgnSteeringExtendedComposition* composition,
                        Selection selection,
                        const RgnSteeringPhaseHost* host,
                        const RgnSteeringBoundary* boundary,
                        RgnExecutionCommand* command,
                        RgnRevision* steeringBoundary,
                        RgnSteeringSelectedPhaseReport* output,
                        const ProfilePhase* profile = nullptr,
                        const SteeringRecipe* recipe = nullptr,
                        ProgramSource observations = {},
                        const SteeringRegistry* registry = nullptr) {
    if (!command || !steeringBoundary || !output)
        return rgnInvalid;
    *command = {};
    *steeringBoundary = {};
    *output = {};
    auto& phase = output->phase;
    phase.preferenceStatus = rgnAbsent;
    RgnSteeringFrontier frontier{};
    const auto available = rgnSteeringReadFrontier(plan, &frontier);
    if (available != rgnReady)
        return available;
    auto& owner = *plan->execution;
    const ReportWork reportWork{plan->work, phase};
    phase.hasExecution = 1;
    executionReport(phase.execution, *plan, {ExecutionEvent::none, owner.report()});
    if (!input || unsigned(bool(composition)) + bool(selection) + bool(observations) != 1
        || (recipe && (selection || observations)) || (observations && !observations.validCount())
        || !host || !host->resolve || !host->validate
        || (boundary && (!validRevision(boundary->permit) || !boundary->validate))
        || (!profile && !validPhaseModel(*input)) || !std::isfinite(input->duration)
        || input->duration <= 0)
        return rgnInvalid;
    if (revision(input->frame) != revision(frontier.frame)
        || revision(input->execution) != owner.executionRevision()
        || input->observationVersion != frontier.observed.version)
        return rgnStale;
    if (!frontier.remainingWork)
        return rgnWorkLimit;

    const CallGuard call;
    auto* world = static_cast<SteeringHostWorld*>(plan->steeringWorld());
    const auto& retained = *world->continuation;
    if (recipe && retained.configuration.values().steeringChoice)
        return rgnInvalid;
    if (retained.profile != bool(profile))
        return rgnUnsupported;
    try {
        RgnSteeringInput steering{};
        steering.observed = frontier.observed.state;
        steering.maximumKeyBytes = retained.keyBytes;
        steering.maximumConversionBytes = retained.conversionBytes;
        CompositionStorage storage;
        SteeringComposition decoded{};
        std::optional<BoundSteeringComposition> bound;
        if (!observations) {
            const auto status = decodePhaseComposition(
                steering,
                composition,
                selection,
                plan->work,
                storage,
                decoded,
                phase,
                output,
                recipe,
                bound,
                steering_wire::fixedRecipe(retained.configuration.values().steeringChoice));
            if (status != rgnReady)
                return status;
        }
        const auto& settings = *retained.configuration.values().steering;
        if (composition && !matchingResponseSettings(*composition, settings))
            return rgnInvalid;
        const RgnSteeringEpoch when{frontier.frame, frontier.observed.time};
        steering.epoch = &when;
        steering.interval = input->duration;
        steering.configuration = wireRevision(retained.configuration.provenance().effective);
        std::optional<ProgramObservations> source;
        SteeringRequest request{decoded};
        if (observations) {
            const auto& choice = retained.configuration.values().steeringChoice;
            if (!choice || !std::holds_alternative<SteeringProgram>(*choice))
                return rgnInvalid;
            source.emplace(steering, observations, &settings);
            request = SteeringProgramQuery{observations.choices(std::get<SteeringProgram>(*choice)),
                                           *source};
        }
        const auto observed = observation(frontier.observed);
        auto model = profile ? selectedPhaseModel(retained.configuration,
                                                  profile->movement,
                                                  retained.movementKeyBytes,
                                                  plan->work)
                             : makePhaseModel(*input,
                                              observed.source,
                                              observed.body,
                                              plan->executionSettings.maximumStep,
                                              retained.modelBytes,
                                              plan->work);
        if (!model.model)
            return wire(model.status);
        world->borrowCallbacks(*host, boundary);
        struct RetireCallbacks {
            SteeringHostWorld& world;
            ~RetireCallbacks() {
                world.retireCallbacks();
            }
        } retire{*world};
        NavigationBuilder builder;
        builder.body(observed.body, *world).configuration(retained.configuration);
        const auto continued = builder.continueSteeringExecution(
            owner,
            *world,
            model.model,
            registry ? *registry : builtInSteeringRegistry(),
            request,
            observed,
            input->duration,
            profile ? profile->avoidance : nullptr,
            boundary ? std::optional{revision(boundary->permit)} : std::nullopt);
        writePreparation(phase, continued.preparation, output);
        writeExecutionProposal(
            *plan, continued.proposal, *command, phase.execution, nullptr, steeringBoundary);
        if (continued.preparation.status == MovementStatus::ready && !continued.proposal.command)
            return continued.proposal.update.report.problem.movement == MovementStatus::ready
                       ? rgnNativeFailure
                       : wire(continued.proposal.update.report.problem.movement);
        return preparationStatus(continued.preparation);
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
} // namespace

extern "C" RgnStatus rgnSteeringContinuePhase(RgnPlan* plan,
                                              const RgnSteeringNextPhase* input,
                                              const RgnSteeringExtendedComposition* composition,
                                              const RgnSteeringSelection* selection,
                                              const RgnSteeringPhaseHost* host,
                                              const RgnSteeringBoundary* boundary,
                                              RgnExecutionCommand* command,
                                              RgnRevision* steeringBoundary,
                                              RgnSteeringSelectedPhaseReport* output) {
    return continuePhase(
        plan, input, composition, {selection}, host, boundary, command, steeringBoundary, output);
}

extern "C" RgnStatus rgnSteeringContinueGuardPhase(RgnPlan* plan,
                                                   const RgnSteeringNextPhase* input,
                                                   const RgnSteeringGuardSelection* selection,
                                                   const RgnSteeringPhaseHost* host,
                                                   const RgnSteeringBoundary* boundary,
                                                   RgnExecutionCommand* command,
                                                   RgnRevision* steeringBoundary,
                                                   RgnSteeringSelectedPhaseReport* output) {
    return continuePhase(plan,
                         input,
                         nullptr,
                         {.guards = selection},
                         host,
                         boundary,
                         command,
                         steeringBoundary,
                         output);
}

extern "C" RgnStatus rgnSteeringPublishWorld(RgnPlan* plan, RgnRevision source, RgnRevision frame) {
    if (const auto status = access(plan); status != rgnReady)
        return status;
    auto* world = static_cast<SteeringHostWorld*>(plan->steeringWorld());
    if (!world)
        return rgnUnsupported;
    return world->publish(revision(source), revision(frame)) ? rgnReady : rgnInvalid;
}

extern "C" RgnStatus
rgnSteeringTrajectorySample(uint64_t token, double time, RgnReferenceSample* output) {
    return queryTrajectory(token, output, [&](auto& trajectory, auto& out) {
        const auto result = trajectory.sample(time);
        if (result.status == MovementStatus::ready) {
            const auto& sample = result.sample;
            out = {wire(sample.position),
                   wire(sample.velocity),
                   wire(sample.acceleration),
                   sample.hostState};
        }
        return wire(result.status);
    });
}

extern "C" RgnStatus
rgnSteeringTrajectoryBounds(uint64_t token, double begin, double end, RgnBounds* output) {
    return queryTrajectory(token, output, [&](auto& trajectory, auto& out) {
        const auto result = trajectory.bounds(begin, end);
        if (result.bounds)
            out = {wire(result.bounds->minimum()), wire(result.bounds->maximum())};
        return wire(result.status);
    });
}

namespace {
RgnStatus borrowPhaseAvoidance(const RgnAvoidanceAttempt* input,
                               RgnRevision world,
                               std::optional<AvoidancePhaseInput>& output) noexcept {
    if (!input)
        return rgnReady;
    if (input->reserved || input->selfHullCoversPhase > 1)
        return rgnInvalid;
    if (input->permit)
        return rgnUnsupported;
    const AvoidancePopulation* population{};
    SourceRevision source{};
    const auto status = borrowPopulation(input->snapshot, population, &source);
    if (status != rgnReady)
        return status;
    if (source != revision(world))
        return rgnStale;
    std::optional<AvoidanceVelocityPlane> plane;
    if (input->velocityPlane)
        plane = AvoidanceVelocityPlane{vector(input->velocityPlane->normal),
                                       input->velocityPlane->offset,
                                       input->velocityPlane->maximumResidual};
    output.emplace(*population,
                   input->selfIndex,
                   std::span<const AvoidanceCommitment>{},
                   nullptr,
                   input->selfHullCoversPhase != 0,
                   plane);
    return rgnReady;
}

bool validProfileIntent(const RgnSteeringExtendedComposition* composition,
                        const RgnSteeringSelection* selection,
                        const RgnSteeringGuardSelection* guards,
                        ProgramSource observations = {}) noexcept {
    return unsigned(bool(composition)) + bool(selection) + bool(guards) + bool(observations) == 1;
}
}

namespace {
RgnStatus prepareProfilePhase(const RgnNavigationProfile* profile,
                              const RgnProfileSteeringPhaseInput* input,
                              const RgnSteeringExtendedComposition* composition,
                              const RgnSteeringSelection* selection,
                              const RgnSteeringGuardSelection* guards,
                              const RgnSteeringPhaseHost* host,
                              const RgnSnapshotPoseHost* pose,
                              const RgnAvoidanceAttempt* avoidance,
                              const RgnSteeringBoundary* boundary,
                              RgnPlan** handle,
                              RgnSteeringSelectedPhaseReport* output,
                              const SteeringRecipe* recipe = nullptr,
                              ProgramSource observations = {},
                              const SteeringRegistry* registry = nullptr) {
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    if (const auto status = access(profile); status != rgnReady)
        return status;
    if (recipe && profile->value.configuration.values().steeringChoice)
        return rgnInvalid;
    if (!input || !validProfileIntent(composition, selection, guards, observations)
        || !valid(input->observed) || input->observed.hasOwner || (pose && !pose->sample))
        return rgnInvalid;
    std::optional<AvoidancePhaseInput> population;
    if (const auto status = borrowPhaseAvoidance(avoidance, input->world, population);
        status != rgnReady)
        return status;
    const auto& configuration = profile->value.configuration;
    const RgnSteeringEpoch when{input->frame, input->observed.time};
    RgnSteeringPhaseInput carrier{};
    carrier.world = input->world;
    carrier.frame = input->frame;
    carrier.execution = input->execution;
    carrier.observedSource = input->observed.source;
    carrier.observedOwner = input->observed.owner;
    carrier.gravity = input->gravity;
    carrier.body = carrier.observedBody = input->observed.body;
    carrier.observationVersion = input->observed.version;
    carrier.steering.observed = input->observed.state;
    carrier.steering.configuration = wireRevision(configuration.provenance().effective);
    carrier.steering.epoch = &when;
    carrier.steering.interval = input->duration;
    carrier.steering.work = input->work;
    carrier.steering.maximumKeyBytes = input->maximumKeyBytes;
    carrier.steering.maximumConversionBytes = input->maximumConversionBytes;
    const ProfilePhase resolved{&configuration,
                                input->movement,
                                input->maximumMovementKeyBytes,
                                population ? &*population : nullptr,
                                pose};
    return preparePhase(&carrier,
                        composition,
                        {selection, guards},
                        host,
                        boundary,
                        handle,
                        &output->phase,
                        output,
                        nullptr,
                        &resolved,
                        recipe,
                        observations,
                        nullptr,
                        nullptr,
                        registry);
}

RgnStatus continueProfilePhase(RgnPlan* plan,
                               const RgnProfileSteeringNextPhase* input,
                               const RgnSteeringExtendedComposition* composition,
                               const RgnSteeringSelection* selection,
                               const RgnSteeringGuardSelection* guards,
                               const RgnSteeringPhaseHost* host,
                               const RgnAvoidanceAttempt* avoidance,
                               const RgnSteeringBoundary* boundary,
                               RgnExecutionCommand* command,
                               RgnRevision* permit,
                               RgnSteeringSelectedPhaseReport* output,
                               const SteeringRecipe* recipe = nullptr,
                               ProgramSource observations = {},
                               const SteeringRegistry* registry = nullptr) {
    if (!command || !permit || !output)
        return rgnInvalid;
    *command = {};
    *permit = {};
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    RgnSteeringFrontier frontier{};
    if (const auto status = rgnSteeringReadFrontier(plan, &frontier); status != rgnReady)
        return status;
    if (!input || !validProfileIntent(composition, selection, guards, observations))
        return rgnInvalid;
    std::optional<AvoidancePhaseInput> population;
    if (const auto status = borrowPhaseAvoidance(avoidance, frontier.observed.source, population);
        status != rgnReady)
        return status;
    const RgnSteeringNextPhase carrier{
        input->frame, input->execution, input->observationVersion, input->duration};
    const ProfilePhase resolved{
        nullptr, input->movement, 0, population ? &*population : nullptr, nullptr};
    return continuePhase(plan,
                         &carrier,
                         composition,
                         {selection, guards},
                         host,
                         boundary,
                         command,
                         permit,
                         output,
                         &resolved,
                         recipe,
                         observations,
                         registry);
}

} // namespace

extern "C" RgnStatus
rgnNavigationProfilePrepareSteeringPhase(const RgnNavigationProfile* profile,
                                         const RgnProfileSteeringPhaseInput* input,
                                         const RgnSteeringExtendedComposition* composition,
                                         const RgnSteeringSelection* selection,
                                         const RgnSteeringGuardSelection* guards,
                                         const RgnSteeringPhaseHost* host,
                                         const RgnSnapshotPoseHost* pose,
                                         const RgnAvoidanceAttempt* avoidance,
                                         const RgnSteeringBoundary* boundary,
                                         RgnPlan** handle,
                                         RgnSteeringSelectedPhaseReport* output) {
    return prepareProfilePhase(profile,
                               input,
                               composition,
                               selection,
                               guards,
                               host,
                               pose,
                               avoidance,
                               boundary,
                               handle,
                               output);
}
extern "C" RgnStatus
rgnSteeringContinueProfilePhase(RgnPlan* plan,
                                const RgnProfileSteeringNextPhase* input,
                                const RgnSteeringExtendedComposition* composition,
                                const RgnSteeringSelection* selection,
                                const RgnSteeringGuardSelection* guards,
                                const RgnSteeringPhaseHost* host,
                                const RgnAvoidanceAttempt* avoidance,
                                const RgnSteeringBoundary* boundary,
                                RgnExecutionCommand* command,
                                RgnRevision* permit,
                                RgnSteeringSelectedPhaseReport* output) {
    return continueProfilePhase(plan,
                                input,
                                composition,
                                selection,
                                guards,
                                host,
                                avoidance,
                                boundary,
                                command,
                                permit,
                                output);
}

extern "C" RgnStatus
rgnSteeringRecipePreparePhase(const RgnSteeringRecipe* handle,
                              const RgnSteeringPhaseInput* input,
                              const RgnSteeringExtendedComposition* composition,
                              const RgnSteeringSpringSettings* spring,
                              const RgnSteeringPhaseHost* host,
                              const RgnSteeringBoundary* boundary,
                              RgnPlan** plan,
                              RgnSteeringSelectedPhaseReport* output) {
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    return preparePhase(input,
                        composition,
                        {},
                        host,
                        boundary,
                        plan,
                        &output->phase,
                        output,
                        spring,
                        nullptr,
                        recipe);
}

extern "C" RgnStatus
rgnNavigationProfilePrepareSteeringRecipePhase(const RgnSteeringRecipe* handle,
                                               const RgnNavigationProfile* profile,
                                               const RgnProfileSteeringPhaseInput* input,
                                               const RgnSteeringExtendedComposition* composition,
                                               const RgnSteeringPhaseHost* host,
                                               const RgnSnapshotPoseHost* pose,
                                               const RgnAvoidanceAttempt* avoidance,
                                               const RgnSteeringBoundary* boundary,
                                               RgnPlan** plan,
                                               RgnSteeringSelectedPhaseReport* output) {
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    return prepareProfilePhase(profile,
                               input,
                               composition,
                               nullptr,
                               nullptr,
                               host,
                               pose,
                               avoidance,
                               boundary,
                               plan,
                               output,
                               recipe);
}

extern "C" RgnStatus
rgnSteeringRecipeContinuePhase(const RgnSteeringRecipe* handle,
                               RgnPlan* plan,
                               const RgnSteeringNextPhase* input,
                               const RgnSteeringExtendedComposition* composition,
                               const RgnSteeringPhaseHost* host,
                               const RgnSteeringBoundary* boundary,
                               RgnExecutionCommand* command,
                               RgnRevision* permit,
                               RgnSteeringSelectedPhaseReport* output) {
    if (!command || !permit || !output)
        return rgnInvalid;
    *command = {};
    *permit = {};
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    return continuePhase(
        plan, input, composition, {}, host, boundary, command, permit, output, nullptr, recipe);
}
extern "C" RgnStatus
rgnSteeringRecipeContinueProfilePhase(const RgnSteeringRecipe* handle,
                                      RgnPlan* plan,
                                      const RgnProfileSteeringNextPhase* input,
                                      const RgnSteeringExtendedComposition* composition,
                                      const RgnSteeringPhaseHost* host,
                                      const RgnAvoidanceAttempt* avoidance,
                                      const RgnSteeringBoundary* boundary,
                                      RgnExecutionCommand* command,
                                      RgnRevision* permit,
                                      RgnSteeringSelectedPhaseReport* output) {
    if (!command || !permit || !output)
        return rgnInvalid;
    *command = {};
    *permit = {};
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    return continueProfilePhase(plan,
                                input,
                                composition,
                                nullptr,
                                nullptr,
                                host,
                                avoidance,
                                boundary,
                                command,
                                permit,
                                output,
                                recipe);
}

extern "C" RgnStatus
rgnSteeringProgramPreparePhase(const RgnSteeringProgram* handle,
                               const RgnSteeringPhaseInput* input,
                               const RgnSteeringProgramObservations* observations,
                               const RgnSteeringResponseSettings* responses,
                               const RgnSteeringPhaseHost* host,
                               const RgnSteeringBoundary* boundary,
                               RgnPlan** plan,
                               RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    return preparePhase(input,
                        nullptr,
                        {},
                        host,
                        boundary,
                        plan,
                        &output->phase,
                        output,
                        nullptr,
                        nullptr,
                        nullptr,
                        observations,
                        program,
                        responses);
}
extern "C" RgnStatus
rgnSteeringProgramPrepareSourcePhase(const RgnSteeringProgram* handle,
                                     const RgnSteeringPhaseInput* input,
                                     const RgnSteeringDataSource* observations,
                                     const RgnSteeringResponseSettings* responses,
                                     const RgnSteeringPhaseHost* host,
                                     const RgnSteeringBoundary* boundary,
                                     RgnPlan** plan,
                                     RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    return preparePhase(input,
                        nullptr,
                        {},
                        host,
                        boundary,
                        plan,
                        &output->phase,
                        output,
                        nullptr,
                        nullptr,
                        nullptr,
                        observations,
                        program,
                        responses);
}
extern "C" RgnStatus
rgnNavigationProfilePrepareSteeringProgramPhase(const RgnNavigationProfile* profile,
                                                const RgnProfileSteeringPhaseInput* input,
                                                const RgnSteeringProgramObservations* observations,
                                                const RgnSteeringPhaseHost* host,
                                                const RgnSnapshotPoseHost* pose,
                                                const RgnAvoidanceAttempt* avoidance,
                                                const RgnSteeringBoundary* boundary,
                                                RgnPlan** plan,
                                                RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return prepareProfilePhase(profile,
                               input,
                               nullptr,
                               nullptr,
                               nullptr,
                               host,
                               pose,
                               avoidance,
                               boundary,
                               plan,
                               output,
                               nullptr,
                               observations);
}
extern "C" RgnStatus
rgnNavigationProfilePrepareSteeringProgramSourcePhase(const RgnNavigationProfile* profile,
                                                      const RgnProfileSteeringPhaseInput* input,
                                                      const RgnSteeringDataSource* observations,
                                                      const RgnSteeringPhaseHost* host,
                                                      const RgnSnapshotPoseHost* pose,
                                                      const RgnAvoidanceAttempt* avoidance,
                                                      const RgnSteeringBoundary* boundary,
                                                      RgnPlan** plan,
                                                      RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return prepareProfilePhase(profile,
                               input,
                               nullptr,
                               nullptr,
                               nullptr,
                               host,
                               pose,
                               avoidance,
                               boundary,
                               plan,
                               output,
                               nullptr,
                               observations);
}
extern "C" RgnStatus
rgnSteeringProgramContinuePhase(RgnPlan* plan,
                                const RgnSteeringNextPhase* input,
                                const RgnSteeringProgramObservations* observations,
                                const RgnSteeringPhaseHost* host,
                                const RgnSteeringBoundary* boundary,
                                RgnExecutionCommand* command,
                                RgnRevision* permit,
                                RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return continuePhase(plan,
                         input,
                         nullptr,
                         {},
                         host,
                         boundary,
                         command,
                         permit,
                         output,
                         nullptr,
                         nullptr,
                         observations);
}
extern "C" RgnStatus
rgnSteeringProgramContinueSourcePhase(RgnPlan* plan,
                                      const RgnSteeringNextPhase* input,
                                      const RgnSteeringDataSource* observations,
                                      const RgnSteeringPhaseHost* host,
                                      const RgnSteeringBoundary* boundary,
                                      RgnExecutionCommand* command,
                                      RgnRevision* permit,
                                      RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return continuePhase(plan,
                         input,
                         nullptr,
                         {},
                         host,
                         boundary,
                         command,
                         permit,
                         output,
                         nullptr,
                         nullptr,
                         observations);
}
extern "C" RgnStatus
rgnSteeringProgramContinueProfilePhase(RgnPlan* plan,
                                       const RgnProfileSteeringNextPhase* input,
                                       const RgnSteeringProgramObservations* observations,
                                       const RgnSteeringPhaseHost* host,
                                       const RgnAvoidanceAttempt* avoidance,
                                       const RgnSteeringBoundary* boundary,
                                       RgnExecutionCommand* command,
                                       RgnRevision* permit,
                                       RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return continueProfilePhase(plan,
                                input,
                                nullptr,
                                nullptr,
                                nullptr,
                                host,
                                avoidance,
                                boundary,
                                command,
                                permit,
                                output,
                                nullptr,
                                observations);
}
extern "C" RgnStatus
rgnSteeringProgramContinueSourceProfilePhase(RgnPlan* plan,
                                             const RgnProfileSteeringNextPhase* input,
                                             const RgnSteeringDataSource* observations,
                                             const RgnSteeringPhaseHost* host,
                                             const RgnAvoidanceAttempt* avoidance,
                                             const RgnSteeringBoundary* boundary,
                                             RgnExecutionCommand* command,
                                             RgnRevision* permit,
                                             RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return continueProfilePhase(plan,
                                input,
                                nullptr,
                                nullptr,
                                nullptr,
                                host,
                                avoidance,
                                boundary,
                                command,
                                permit,
                                output,
                                nullptr,
                                observations);
}

namespace {
enum class PhaseSelectionContext {
    standaloneOpening,
    profileOpening,
    continuation
};
struct RegisteredPhaseSelection {
    const SteeringRegistry* registry{};
    const SteeringRecipe* recipe{};
    const SteeringProgram* program{};
    ProgramSource source;
};
RgnStatus registeredPhaseSelection(const RgnSteeringPhaseIntent* input,
                                   PhaseSelectionContext context,
                                   RegisteredPhaseSelection& output) noexcept {
    if (!input || !input->registry
        || unsigned(bool(input->composition)) + bool(input->selection) + bool(input->guards)
                   + bool(input->source)
               != 1
        || (input->recipe && !input->composition))
        return rgnInvalid;
    const auto standalone = context == PhaseSelectionContext::standaloneOpening;
    if ((!standalone && (input->program || input->responses))
        || (standalone && bool(input->program) != bool(input->source))
        || (input->responses && !input->program
            && (input->responses->planeResponseTime || input->responses->rendezvousResponseTime)))
        return rgnInvalid;
    if (const auto status = borrowRegistry(input->registry, output.registry); status != rgnReady)
        return status;
    if (input->recipe)
        if (const auto status = borrowRecipe(input->recipe, output.recipe); status != rgnReady)
            return status;
    if (input->program)
        if (const auto status = borrowProgram(input->program, output.program); status != rgnReady)
            return status;
    // Fixed views and handle checks: O(1) time/storage, no copied keys or new
    // owner. All functions are borrowed through the enclosing operation only;
    // movement/model preparation, conversion and host costs remain separate.
    output.source = ProgramSource{input->source};
    return rgnReady;
}
}

extern "C" RgnStatus rgnSteeringPrepareRegisteredPhase(const RgnSteeringPhaseInput* input,
                                                       const RgnSteeringPhaseIntent* intent,
                                                       const RgnSteeringPhaseHost* host,
                                                       const RgnSteeringBoundary* boundary,
                                                       RgnPlan** plan,
                                                       RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    RegisteredPhaseSelection selected;
    if (const auto status =
            registeredPhaseSelection(intent, PhaseSelectionContext::standaloneOpening, selected);
        status != rgnReady)
        return status;
    return preparePhase(input,
                        intent->composition,
                        {intent->selection, intent->guards},
                        host,
                        boundary,
                        plan,
                        &output->phase,
                        output,
                        nullptr,
                        nullptr,
                        selected.recipe,
                        selected.source,
                        selected.program,
                        intent->responses,
                        selected.registry);
}

extern "C" RgnStatus
rgnNavigationProfilePrepareRegisteredSteeringPhase(const RgnNavigationProfile* profile,
                                                   const RgnProfileSteeringPhaseInput* input,
                                                   const RgnSteeringPhaseIntent* intent,
                                                   const RgnSteeringPhaseHost* host,
                                                   const RgnSnapshotPoseHost* pose,
                                                   const RgnAvoidanceAttempt* avoidance,
                                                   const RgnSteeringBoundary* boundary,
                                                   RgnPlan** plan,
                                                   RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!plan || !output)
        return rgnInvalid;
    *plan = nullptr;
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    RegisteredPhaseSelection selected;
    if (const auto status =
            registeredPhaseSelection(intent, PhaseSelectionContext::profileOpening, selected);
        status != rgnReady)
        return status;
    return prepareProfilePhase(profile,
                               input,
                               intent->composition,
                               intent->selection,
                               intent->guards,
                               host,
                               pose,
                               avoidance,
                               boundary,
                               plan,
                               output,
                               selected.recipe,
                               selected.source,
                               selected.registry);
}

extern "C" RgnStatus rgnSteeringContinueRegisteredPhase(RgnPlan* plan,
                                                        const RgnSteeringNextPhase* input,
                                                        const RgnSteeringPhaseIntent* intent,
                                                        const RgnSteeringPhaseHost* host,
                                                        const RgnSteeringBoundary* boundary,
                                                        RgnExecutionCommand* command,
                                                        RgnRevision* permit,
                                                        RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!command || !permit || !output)
        return rgnInvalid;
    *command = {};
    *permit = {};
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    RegisteredPhaseSelection selected;
    if (const auto status =
            registeredPhaseSelection(intent, PhaseSelectionContext::continuation, selected);
        status != rgnReady)
        return status;
    return continuePhase(plan,
                         input,
                         intent->composition,
                         {intent->selection, intent->guards},
                         host,
                         boundary,
                         command,
                         permit,
                         output,
                         nullptr,
                         selected.recipe,
                         selected.source,
                         selected.registry);
}

extern "C" RgnStatus
rgnSteeringContinueRegisteredProfilePhase(RgnPlan* plan,
                                          const RgnProfileSteeringNextPhase* input,
                                          const RgnSteeringPhaseIntent* intent,
                                          const RgnSteeringPhaseHost* host,
                                          const RgnAvoidanceAttempt* avoidance,
                                          const RgnSteeringBoundary* boundary,
                                          RgnExecutionCommand* command,
                                          RgnRevision* permit,
                                          RgnSteeringSelectedPhaseReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!command || !permit || !output)
        return rgnInvalid;
    *command = {};
    *permit = {};
    *output = {};
    output->phase.preferenceStatus = rgnAbsent;
    RegisteredPhaseSelection selected;
    if (const auto status =
            registeredPhaseSelection(intent, PhaseSelectionContext::continuation, selected);
        status != rgnReady)
        return status;
    return continueProfilePhase(plan,
                                input,
                                intent->composition,
                                intent->selection,
                                intent->guards,
                                host,
                                avoidance,
                                boundary,
                                command,
                                permit,
                                output,
                                selected.recipe,
                                selected.source,
                                selected.registry);
}
