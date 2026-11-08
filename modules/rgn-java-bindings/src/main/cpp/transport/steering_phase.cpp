// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "borrow_token.h"
#include "declared_input.h"
#include "execution_proposal.h"
#include "steering_wire.h"
#include "steering_phase_host.h"
#include <rgn/movement/sampled_movement.h>
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <utility>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}
RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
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
    };

    SteeringHostWorld(const RgnSteeringPhaseInput& input,
                      const RgnSteeringPhaseHost& host,
                      const RgnSteeringBoundary* boundary) noexcept
        : source_(rgn_java::revision(input.world)), frame_(rgn_java::revision(input.frame)),
          gravity_(vector(input.gravity)), host_(host),
          boundary_(boundary ? boundary->validate : nullptr) {}
    SourceRevision revision() const noexcept override {
        return source_;
    }
    SourceRevision steeringFrame() const noexcept override {
        return frame_;
    }
    Vec3 gravity() const noexcept override {
        return gravity_;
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
        return context.work.consume(spent) ? steeringHostStatus(status) : MovementStatus::workLimit;
    }

private:
    SourceRevision source_, frame_;
    Vec3 gravity_;
    RgnSteeringPhaseHost host_;
    RgnValidateSteeringBoundary boundary_;
};

bool validPhaseModel(const auto& input) noexcept {
    return bool(input.model) != bool(input.sampledModel)
           && (input.sampledModel || (!input.sampledSteps && !input.sampledStepCount))
           && (input.model || !input.maximumControlAcceleration);
}

bool validPhaseInput(const RgnSteeringPhaseInput& input) noexcept {
    return validRevision(input.world) && validRevision(input.frame)
           && validRevision(input.execution) && validRevision(input.observedSource)
           && validRevision(input.steering.configuration) && input.body && input.observedBody
           && input.observationVersion && input.steering.epoch && valid(input.steering.observed)
           && vector(input.gravity).finite() && !input.observedOwner.identity
           && !input.observedOwner.revision && validPhaseModel(input);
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

MovementStatus rgn_java::steeringHostStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return MovementStatus::ready;
        case rgnCollision:
        case rgnRefused:
            return MovementStatus::refused;
        case rgnUnsupported:
            return MovementStatus::unsupported;
        case rgnInvalid:
            return MovementStatus::invalidInput;
        case rgnStale:
            return MovementStatus::stale;
        case rgnWorkLimit:
            return MovementStatus::workLimit;
        case rgnMemoryLimit:
            return MovementStatus::memoryLimit;
        case rgnAllocationFailure:
            return MovementStatus::allocationFailure;
        case rgnNumericRange:
            return MovementStatus::numericRange;
        case rgnMissingData:
            return MovementStatus::missingData;
        default:
            return MovementStatus::callbackFailure;
    }
}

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
        return {steeringHostStatus(status),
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
        return {steeringHostStatus(status),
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
                 const RgnSteeringPhaseInput& input)
    : worldStorage(std::move(world)), work(input.steering.work),
      executionSettings(input.positionError,
                        input.velocityError,
                        input.timeError,
                        input.maximumStep,
                        input.samplingBytes),
      checks(input.checkBytes, input.positionError, input.velocityError) {}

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
                                 RgnSteeringSelectedPhaseReport* selected) {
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
    const auto status =
        decodeComposition(input, &composition->axes, composition, work, storage, decoded);
    if (status != SteeringStatus::ready) {
        output.preferenceStatus = reportStatus(status, output.preference.preference.issue);
        return output.preferenceStatus;
    }
    return rgnReady;
}

void writePreparation(RgnSteeringPhaseReport& output,
                      const SteeringExecutionBuild& built) noexcept {
    output.preparationWork = built.preparation.work;
    output.preparationPeakBytes = built.preparation.peakBytes;
    if (built.preference.epoch) {
        output.preferenceStatus =
            writePreference(built.preference, output.preference.preference, &output.preference);
        output.preference.preference.work = built.preference.statistics.work;
    }
}

RgnStatus preparationStatus(const SteeringExecutionBuild& built) noexcept {
    return built.refusal == MovementRefusal::collision ? rgnCollision : wire(built.status);
}

RgnStatus preparePhase(const RgnSteeringPhaseInput* input,
                       const RgnSteeringExtendedComposition* composition,
                       Selection selection,
                       const RgnSteeringPhaseHost* host,
                       const RgnSteeringBoundary* boundary,
                       RgnPlan** handle,
                       RgnSteeringPhaseReport* output,
                       RgnSteeringSelectedPhaseReport* selected,
                       const RgnSteeringSpringSettings* spring = nullptr) {
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->preferenceStatus = rgnAbsent;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!input || bool(composition) == bool(selection) || !host || !host->resolve || !host->validate
        || (boundary && (!validRevision(boundary->permit) || !boundary->validate))
        || !validPhaseInput(*input))
        return rgnInvalid;
    const auto& steering = input->steering;
    const auto when = epoch(*steering.epoch);
    if (when.frame != revision(input->frame)
        || revision(input->observedSource) != revision(input->world))
        return rgnStale;
    const CallGuard call;
    try {
        auto world = std::make_shared<SteeringHostWorld>(*input, *host, boundary);
        auto plan = std::make_unique<RgnPlan>(world, *input);
        const ReportWork reportWork{plan->work, *output};
        CompositionStorage storage;
        SteeringComposition decoded{};
        const auto status = decodePhaseComposition(
            steering, composition, selection, plan->work, storage, decoded, *output, selected);
        if (status != rgnReady)
            return status;
        const NavigationSettings values{std::string(searchAlgorithms::aStar),
                                        {0, 0, 0},
                                        plan->checks,
                                        {0, 0, 0},
                                        plan->executionSettings,
                                        0,
                                        {},
                                        settings(steering, composition, spring),
                                        {},
                                        {}};
        auto configured = configuration(values, steering.configuration);
        if (!configured.configuration) {
            if (spring && configured.status != ConfigurationStatus::allocationFailure)
                output->preferenceStatus = reportStatus(SteeringStatus::invalidSettings,
                                                        output->preference.preference.issue);
            return configured.status == ConfigurationStatus::allocationFailure
                       ? rgnAllocationFailure
                       : rgnInvalid;
        }
        auto model = makePhaseModel(*input,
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
        builder.body({input->body}, world).configuration(*configured.configuration);
        const auto built = builder.buildSteeringExecution(
            plan->execution,
            *world,
            model.model,
            builtInSteeringRegistry(),
            decoded,
            observed,
            steering.interval,
            revision(input->execution),
            plan->work,
            memory,
            nullptr,
            boundary ? std::optional{revision(boundary->permit)} : std::nullopt);
        world->retireCallbacks();
        writePreparation(*output, built);
        if (!plan->execution) {
            if (built.status == MovementStatus::ready)
                return rgnNativeFailure;
            return preparationStatus(built);
        }
        if (boundary)
            world->continuation = std::make_unique<const SteeringHostWorld::Continuation>(
                std::move(*configured.configuration),
                input->maximumModelBytes,
                steering.maximumKeyBytes,
                steering.maximumConversionBytes);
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
                        RgnSteeringSelectedPhaseReport* output) {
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
    if (!input || bool(composition) == bool(selection) || !host || !host->resolve || !host->validate
        || (boundary && (!validRevision(boundary->permit) || !boundary->validate))
        || !validPhaseModel(*input) || !std::isfinite(input->duration) || input->duration <= 0)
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
    try {
        RgnSteeringInput steering{};
        steering.observed = frontier.observed.state;
        steering.maximumKeyBytes = retained.keyBytes;
        steering.maximumConversionBytes = retained.conversionBytes;
        CompositionStorage storage;
        SteeringComposition decoded{};
        const auto status = decodePhaseComposition(
            steering, composition, selection, plan->work, storage, decoded, phase, output);
        if (status != rgnReady)
            return status;
        const auto& settings = *retained.configuration.values().steering;
        if ((composition->planeResponseTime
             && (!settings.plane
                 || *composition->planeResponseTime != settings.plane->responseTime))
            || (composition->rendezvousResponseTime
                && (!settings.rendezvousResponseTime
                    || *composition->rendezvousResponseTime != *settings.rendezvousResponseTime)))
            return rgnInvalid;
        const auto observed = observation(frontier.observed);
        auto model = makePhaseModel(*input,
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
            builtInSteeringRegistry(),
            decoded,
            observed,
            input->duration,
            nullptr,
            boundary ? std::optional{revision(boundary->permit)} : std::nullopt);
        writePreparation(phase, continued.preparation);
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
