// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
#include "detail/steering_world.h"
#include "detail/execution_settings.h"
#include "steering_status.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};

MovementStatus
checkCoastingVelocity(Vec3 initial, Vec3 terminal, double maximumSpeed, double tolerance) {
    const auto initialSpeed = initial.length();
    const auto speed = terminal.length();
    if (!std::isfinite(speed))
        return MovementStatus::numericRange;
    if (speed - std::min(initialSpeed, maximumSpeed) > tolerance)
        return MovementStatus::refused;
    if (speed <= tolerance)
        return MovementStatus::ready;
    const auto direction = initial.unit();
    if (!direction)
        return MovementStatus::refused;
    const auto forward = dot(*direction, terminal);
    const auto lateral = cross(*direction, terminal).length();
    if (!std::isfinite(forward) || !std::isfinite(lateral))
        return MovementStatus::numericRange;
    return forward < -tolerance || lateral > tolerance ? MovementStatus::refused
                                                       : MovementStatus::ready;
}

}

std::optional<SteeringConfiguration> NavigationBuilder::steeringConfiguration() const {
    if (!configuration_ || !configuration_->values().steering)
        return {};
    const auto& values = configuration_->values();
    // Fixed value snapshot: O(1) stack/reference counts, no table or payload
    // clone. A movement catalogue remains in the original profile restriction.
    return SteeringConfiguration{configuration_->provenance().effective,
                                 values.checks,
                                 values.execution,
                                 *values.steering,
                                 values.steeringChoice,
                                 values.steeringAvoidance};
}

SteeringExecutionBuild NavigationBuilder::buildSteeringExecution(
    std::optional<MovementExecution>& output,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    SourceRevision execution,
    WorkBudget& work,
    std::pmr::memory_resource& memory,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    auto values = steeringConfiguration();
    return buildSteeringExecutionImpl(output,
                                      values ? &*values : nullptr,
                                      configuration_ ? &*configuration_ : nullptr,
                                      locomotion,
                                      requestedModel,
                                      registry,
                                      composition,
                                      observed,
                                      duration,
                                      execution,
                                      work,
                                      memory,
                                      avoidanceInput,
                                      boundary);
}

SteeringExecutionBuild NavigationBuilder::buildSteeringExecution(
    std::optional<MovementExecution>& output,
    const SteeringConfiguration& configured,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    SourceRevision execution,
    WorkBudget& work,
    std::pmr::memory_resource& memory,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    const auto snapshot = configured;
    return buildSteeringExecutionImpl(output,
                                      configuration_ ? nullptr : &snapshot,
                                      nullptr,
                                      locomotion,
                                      requestedModel,
                                      registry,
                                      composition,
                                      observed,
                                      duration,
                                      execution,
                                      work,
                                      memory,
                                      avoidanceInput,
                                      boundary);
}

SteeringExecutionBuild NavigationBuilder::buildSteeringExecutionImpl(
    std::optional<MovementExecution>& output,
    const SteeringConfiguration* configured,
    const NavigationConfiguration* restriction,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    SourceRevision execution,
    WorkBudget& work,
    std::pmr::memory_resource& memory,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    if (busy_) {
        fault_ = true;
        return {MovementStatus::invalidInput};
    }
    if (output || !execution.identity || !execution.revision || observed.owner)
        return {MovementStatus::invalidInput};
    busy_ = true;
    fault_ = false;
    Leave leave{busy_};
    const auto observation = observed;
    PreparedSteeringPhase prepared{requestedModel};
    const auto result = prepareSteeringPhase(prepared,
                                             configured,
                                             restriction,
                                             locomotion,
                                             registry,
                                             composition,
                                             observation,
                                             duration,
                                             work,
                                             memory,
                                             avoidanceInput,
                                             boundary);
    if (output)
        return {MovementStatus::invalidInput};
    if (result.status == MovementStatus::ready) {
        output.emplace(std::move(prepared.model),
                       *prepared.candidate,
                       locomotion,
                       configured->execution,
                       execution,
                       work,
                       memory,
                       observation);
        output->coordination_ = prepared.coordination;
        output->steeringBoundary_ = boundary;
        output->steeringConfiguration_ = configured->revision;
    }
    return result;
}

SteeringSelectedExecutionBuild
NavigationBuilder::buildSteeringExecution(std::optional<MovementExecution>& output,
                                          SteeringMovementWorld& locomotion,
                                          const std::shared_ptr<const MovementModel>& model,
                                          const SteeringRegistry& registry,
                                          const SteeringSelection& selection,
                                          const MovementObservation& observed,
                                          double duration,
                                          SourceRevision execution,
                                          WorkBudget& work,
                                          std::pmr::memory_resource& memory,
                                          const AvoidancePhaseInput* avoidance,
                                          std::optional<SourceRevision> boundary) const {
    if (busy_) {
        fault_ = true;
        return {{MovementStatus::invalidInput}, {}};
    }
    if (!selection.hasFallback() || output || !execution.identity || !execution.revision
        || observed.owner)
        return {{MovementStatus::invalidInput}, {}};
    if (configuration_ && configuration_->values().steeringChoice
        && std::holds_alternative<SteeringProgram>(*configuration_->values().steeringChoice))
        return {{MovementStatus::invalidInput}, {}};
    const auto epoch = selection.guardTarget
                           ? std::optional{SteeringEpoch{locomotion.steeringFrame(), observed.time}}
                           : std::nullopt;
    const auto chosen = selectSteeringBranch(selection, observed.state, work, epoch);
    if (!chosen.branch) {
        SteeringExecutionBuild result{navigation_detail::movementStatus(chosen.status)};
        result.preference.status = chosen.status;
        return {result, {}};
    }
    return {buildSteeringExecution(output,
                                   locomotion,
                                   model,
                                   registry,
                                   selection.choices[*chosen.branch],
                                   observed,
                                   duration,
                                   execution,
                                   work,
                                   memory,
                                   avoidance,
                                   boundary),
            chosen.branch};
}

SteeringExecutionContinuation NavigationBuilder::continueSteeringExecution(
    MovementExecution& owner,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    auto values = steeringConfiguration();
    return continueSteeringExecutionImpl(owner,
                                         values ? &*values : nullptr,
                                         configuration_ ? &*configuration_ : nullptr,
                                         locomotion,
                                         requestedModel,
                                         registry,
                                         composition,
                                         observed,
                                         duration,
                                         avoidanceInput,
                                         boundary);
}

SteeringExecutionContinuation NavigationBuilder::continueSteeringExecution(
    MovementExecution& owner,
    const SteeringConfiguration& configured,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    const auto snapshot = configured;
    return continueSteeringExecutionImpl(owner,
                                         configuration_ ? nullptr : &snapshot,
                                         nullptr,
                                         locomotion,
                                         requestedModel,
                                         registry,
                                         composition,
                                         observed,
                                         duration,
                                         avoidanceInput,
                                         boundary);
}

SteeringExecutionContinuation NavigationBuilder::continueSteeringExecutionImpl(
    MovementExecution& owner,
    const SteeringConfiguration* configured,
    const NavigationConfiguration* restriction,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringRequest& composition,
    const MovementObservation& observed,
    double duration,
    const AvoidancePhaseInput* avoidanceInput,
    std::optional<SourceRevision> boundary) const {
    if (busy_) {
        fault_ = true;
        return {{MovementStatus::invalidInput}, {owner.update(ExecutionEvent::none), {}}};
    }
    if (owner.busy_)
        return {{MovementStatus::invalidInput}, {owner.fail({ExecutionIssue::invalidInput}), {}}};
    if (owner.pending_)
        return {{MovementStatus::invalidInput},
                {owner.update(ExecutionEvent::awaitingReceipt), {}}};
    const auto confirmed = owner.steeringFrontier();
    if (!confirmed || &owner.world_ != &locomotion)
        return {{MovementStatus::invalidInput}, {owner.update(ExecutionEvent::none), {}}};

    owner.busy_ = true;
    MovementExecution::Leave settle{owner};
    busy_ = true;
    fault_ = false;
    Leave leave{busy_};
    SteeringExecutionBuild result;
    const auto reject = [&](MovementStatus status, ExecutionIssue issue) {
        result.status = status;
        result.avoidedVelocity.reset();
        return SteeringExecutionContinuation{result, {owner.fail({issue, status}), {}}};
    };
    const auto observation = observed;
    if (observation.body.value != confirmed->body.value || observation.source != confirmed->source
        || observation.version != confirmed->version || observation.time != confirmed->time
        || observation.owner != confirmed->owner || observation.state != confirmed->state)
        return reject(MovementStatus::stale, ExecutionIssue::staleObservation);
    if (!configured || configured->revision != owner.steeringConfiguration_
        || (boundary && boundary->identity == owner.steeringBoundary_->identity
            && boundary->revision <= owner.steeringBoundary_->revision))
        return reject(MovementStatus::stale, ExecutionIssue::movementFailure);
    if (const auto problem = owner.coherent(); problem.issue != ExecutionIssue::none)
        return {{problem.movement == MovementStatus::ready ? MovementStatus::invalidInput
                                                           : problem.movement},
                {owner.fail(problem), {}}};

    PreparedSteeringPhase prepared{requestedModel};
    result = prepareSteeringPhase(prepared,
                                  configured,
                                  restriction,
                                  locomotion,
                                  registry,
                                  composition,
                                  observation,
                                  duration,
                                  owner.work_,
                                  owner.upstream_,
                                  avoidanceInput,
                                  boundary);
    if (owner.problem_.issue != ExecutionIssue::none || owner.interruptRequested_) {
        if (result.status == MovementStatus::ready)
            result.status = MovementStatus::invalidInput;
        result.avoidedVelocity.reset();
        return {result, {owner.update(ExecutionEvent::failed), {}}};
    }
    if (result.status != MovementStatus::ready)
        return {result,
                {owner.fail({ExecutionIssue::movementFailure, result.status, result.refusal}), {}}};
    if (const auto problem = owner.coherent(); problem.issue != ExecutionIssue::none) {
        result.status = problem.movement == MovementStatus::ready ? MovementStatus::invalidInput
                                                                  : problem.movement;
        result.avoidedVelocity.reset();
        return {result, {owner.fail(problem), {}}};
    }
    if (prepared.model->revision() != prepared.candidate->modelRevision()
        || locomotion.revision() != prepared.candidate->sourceRevision())
        return reject(MovementStatus::stale, ExecutionIssue::movementFailure);
    if (fault_ || owner.problem_.issue != ExecutionIssue::none || owner.interruptRequested_)
        return reject(MovementStatus::invalidInput, ExecutionIssue::invalidInput);
    const auto begin = owner.phaseBegin_ + owner.elapsed_;
    const auto end = begin + duration;
    if (owner.movementIndex_ == std::numeric_limits<std::size_t>::max() || !std::isfinite(end)
        || begin <= owner.phaseBegin_ || end <= begin)
        return reject(MovementStatus::numericRange, ExecutionIssue::movementFailure);
    // One candidate in the existing pending slot, O(1) retained metadata
    // and no guide copy or new owner. Preparation/model costs are separate.
    auto proposal = owner.issue(MovementCommandKind::transition,
                                observation,
                                0,
                                std::move(prepared.model),
                                *prepared.candidate,
                                prepared.coordination,
                                boundary);
    return {result, std::move(proposal)};
}

SteeringExecutionBuild
NavigationBuilder::prepareSteeringPhase(PreparedSteeringPhase& output,
                                        const SteeringConfiguration* configured,
                                        const NavigationConfiguration* restriction,
                                        SteeringMovementWorld& locomotion,
                                        const SteeringRegistry& registry,
                                        const SteeringRequest& requestedComposition,
                                        const MovementObservation& observation,
                                        double duration,
                                        WorkBudget& work,
                                        std::pmr::memory_resource& memory,
                                        const AvoidancePhaseInput* avoidanceInput,
                                        std::optional<SourceRevision> boundary) const {
    SteeringExecutionBuild result;
    if (!configured || !configured->revision.identity || !configured->revision.revision
        || !navigation_detail::validMovementChecks(configured->checks)
        || !navigation_detail::validExecutionSettings(configured->execution)
        || !validSteeringSettings(configured->steering)
        || (configured->choice && !navigation_detail::validSteeringChoice(*configured->choice))
        || (configured->avoidance
            && !navigation_detail::validPhaseAvoidance(*configured->avoidance))
        || !body_ || world_ != &locomotion)
        return result;
    auto& model = output.model;
    if (!model || model.use_count() == 0 || observation.body.value != body_->value
        || !std::isfinite(observation.time) || !std::isfinite(duration) || duration <= 0
        || (boundary && (!boundary->identity || !boundary->revision)))
        return {MovementStatus::invalidInput};
    const auto& values = *configured;
    const auto endTime = observation.time + duration;
    if (!std::isfinite(endTime) || endTime <= observation.time
        || observation.time + std::min(duration, values.execution.maximumStep) <= observation.time)
        return {MovementStatus::numericRange};
    const auto beforeSelection = work.used();
    std::optional<SourceRevision> selectedRevision;
    if (restriction && restriction->hasMovements()) {
        // M selected entries: at most O(M) credits and O(1) extra storage.
        // Use the selected profile's owner, excluding host/model setup costs.
        for (const auto& entry : restriction->movements()) {
            if (!work.consume(1))
                break;
            auto choice = entry.entry->choice();
            if (choice.model == model) {
                model = std::move(choice.model);
                selectedRevision = entry.entry->modelRevision();
                break;
            }
        }
        result.preparation.work = work.used() - beforeSelection;
        if (work.exhausted()) {
            result.status = MovementStatus::workLimit;
            return result;
        }
        if (!selectedRevision) {
            result.status = MovementStatus::unsupported;
            result.refusal = MovementRefusal::capability;
            return result;
        }
    }

    const auto frame = locomotion.steeringFrame();
    const auto source = locomotion.revision();
    const auto modelRevision = model->revision();
    if (bool(avoidanceInput) != values.avoidance.has_value())
        return {avoidanceInput ? MovementStatus::unsupported : MovementStatus::missingData};
    std::optional<navigation_detail::PhaseAvoidance> avoidance;
    if (avoidanceInput) {
        if (values.avoidance->frame != frame)
            return {MovementStatus::stale};
        avoidance.emplace(*values.avoidance, *avoidanceInput, observation, true);
    }
    if (selectedRevision && modelRevision != *selectedRevision) {
        result.status = MovementStatus::stale;
        return result;
    }
    const auto health = [&] {
        if (fault_)
            return MovementStatus::invalidInput;
        if (work.exhausted())
            return MovementStatus::workLimit;
        if (locomotion.revision() != source || locomotion.steeringFrame() != frame
            || model->revision() != modelRevision || observation.source != source)
            return MovementStatus::stale;
        return MovementStatus::ready;
    };
    if (!frame.identity || !frame.revision || !source.identity || !source.revision
        || !modelRevision.identity || !modelRevision.revision) {
        result.status = MovementStatus::invalidInput;
        return result;
    }
    result.status = health();
    if (result.status != MovementStatus::ready)
        return result;

    std::optional<BoundSteeringComposition> bound;
    std::uint64_t bindingWork{};
    std::optional<std::size_t> branch;
    if (values.choice) {
        auto binding = bindSteeringChoice(*values.choice,
                                          requestedComposition,
                                          observation.state,
                                          work,
                                          SteeringEpoch{frame, observation.time});
        bindingWork = binding.work;
        branch = binding.branch;
        if (!binding.composition) {
            result.status = navigation_detail::movementStatus(binding.status);
            result.preference.status = binding.status;
            result.preference.statistics.work = bindingWork;
            result.preference.configuration = values.revision;
            result.preference.branch = branch;
            return result;
        }
        bound = std::move(binding.composition);
    }
    const auto* direct = std::get_if<SteeringComposition>(&requestedComposition);
    if (!bound && !direct)
        return {MovementStatus::invalidInput};
    // The same fixed-size snapshot feeds preference AND physical endpoint
    // validation. O(N + K) for N guard nodes and K supplied key characters, O(1)
    // inline storage/no allocation; model/world/evaluation work is separate.
    // Retain it through preparation, never rebind or renew the execution grant.
    const auto composition = bound ? bound->view() : *direct;
    result.preference = registry.compose(composition,
                                         observation.state,
                                         duration,
                                         values.steering,
                                         work,
                                         memory,
                                         SteeringEpoch{frame, observation.time});
    result.preference.statistics.work += bindingWork;
    result.preference.branch = branch;
    result.preference.configuration = values.revision;
    result.status = health();
    if (result.status != MovementStatus::ready)
        return result;
    result.status = navigation_detail::movementStatus(result.preference.status);
    if (result.status != MovementStatus::ready)
        return result;
    const auto coasting = result.preference.passiveTranslation;
    if (!coasting && !result.preference.velocity && !result.preference.angularVelocity) {
        result.status = MovementStatus::invalidInput;
        return result;
    }
    if (coasting != model->passiveTranslation()) {
        result.status = MovementStatus::unsupported;
        result.refusal = MovementRefusal::capability;
        return result;
    }

    SteeringLocomotionInput input{observation,
                                  values.steering,
                                  composition.facing ? composition.facing->observed : nullptr,
                                  result.preference.velocity,
                                  result.preference.angularVelocity,
                                  duration,
                                  nullptr,
                                  coasting,
                                  result.preference.terminalSpeedLimit};
    const auto reach = avoidance || coasting || input.terminalSpeedLimit
                           ? std::optional{avoidance_detail::VelocityReach{
                                 observation.state.velocity,
                                 input.limits.maximumAcceleration * duration,
                                 values.checks.velocityTolerance}}
                           : std::nullopt;
    const auto resolve = [&](WorkContext& context) -> MovementEndpointResult {
        if (avoidance) {
            if (!input.velocity && !coasting)
                return {MovementStatus::unsupported, MovementRefusal::capability, {}};
            const auto check = avoidance->preflight(duration, work);
            if (check.status != MovementStatus::ready)
                return {check.status, check.refusal, {}};
        }
        if (coasting)
            return locomotion.resolveCoasting(input, *model, context);
        if (avoidance) {
            // One projection of K shared ORCA constraints, worst O(K^3) in
            // space or O(K^2) on a disk, with O(K) scratch under the quota. No hidden trial
            // or new grant. Host trajectory and collision costs are separate.
            std::pmr::vector<avoidance_detail::VelocityPlane> planes(&context.memory);
            const auto maximumSpeed = input.terminalSpeedLimit.value_or(input.limits.maximumSpeed);
            const auto constraints =
                avoidance->constrain(*input.velocity, maximumSpeed, planes, context);
            const auto proposal = avoidance_detail::projectOrca(
                constraints, planes, *input.velocity, work, avoidanceInput->velocityPlane, reach);
            if (!proposal.velocity) {
                const auto failure = navigation_detail::avoidanceFailure(proposal.status);
                return {failure.status, failure.refusal, {}};
            }
            input.velocity = proposal.velocity;
        } else if (input.terminalSpeedLimit
                   && !avoidance_detail::certifyVelocitySpeed(*input.velocity,
                                                              *input.terminalSpeedLimit)
                           .value_or(false)) {
            // Two velocity balls, no planes. Constant-dimensional projection
            // uses O(1) charged work and scratch, with no host callback or retry.
            // Reserve the configured numerical allowance inside the cap. A
            // tolerance at least as large as the cap must not collapse it.
            const auto cap = *input.terminalSpeedLimit;
            const auto tolerance = values.checks.velocityTolerance;
            const auto allowance = tolerance < cap ? tolerance : 0.;
            const auto speed = allowance > 0 ? interval_detail::down(cap - allowance) : cap;
            const auto proposal = avoidance_detail::projectVelocity(
                {{}, *input.velocity, speed, allowance, 0, {}, reach}, work);
            if (!proposal.velocity) {
                using Status = avoidance_detail::ProjectionStatus;
                if (proposal.status == Status::workLimit)
                    return {MovementStatus::workLimit, MovementRefusal::none, {}};
                if (proposal.status == Status::noCandidate)
                    return {MovementStatus::refused, MovementRefusal::velocity, {}};
                return {MovementStatus::numericRange, MovementRefusal::none, {}};
            }
            input.velocity = proposal.velocity;
        }
        return locomotion.resolveSteering(input, context);
    };
    const auto before = work.used();
    MovementEndpointResult endpoint{MovementStatus::invalidInput, MovementRefusal::none, {}};
    {
        // Resolution scratch retires before the physical attempt. Peak memory
        // is max(resolution, preparation), independent of search state size.
        QuotaResource quota(values.checks.maximumBytes, memory);
        try {
            if (work.consume(1)) {
                std::pmr::monotonic_buffer_resource scratch(&quota);
                WorkContext context{work, scratch};
                endpoint = resolve(context);
            }
        } catch (const std::bad_alloc&) {
            endpoint = {MovementStatus::allocationFailure, MovementRefusal::none, {}};
        } catch (...) {
            endpoint = {MovementStatus::callbackFailure, MovementRefusal::none, {}};
        }
        result.preparation.peakBytes = quota.peak();
        if (quota.exhausted())
            endpoint = {MovementStatus::memoryLimit, MovementRefusal::none, {}};
        else if (quota.allocationFailed())
            endpoint = {MovementStatus::allocationFailure, MovementRefusal::none, {}};
    }
    result.preparation.work += work.used() - before;
    result.status = health();
    if (result.status != MovementStatus::ready)
        return result;
    if (static_cast<unsigned>(endpoint.status) > static_cast<unsigned>(MovementStatus::phaseLimit)
        || static_cast<unsigned>(endpoint.refusal)
               > static_cast<unsigned>(MovementRefusal::endpoint)
        || bool(endpoint.state) != (endpoint.status == MovementStatus::ready)
        || (endpoint.status == MovementStatus::ready
            && endpoint.refusal != MovementRefusal::none)) {
        result.status = MovementStatus::invalidInput;
        return result;
    }
    result.status = endpoint.status;
    if (result.status != MovementStatus::ready) {
        if (result.status == MovementStatus::refused
            || result.status == MovementStatus::unsupported)
            result.refusal = endpoint.refusal;
        return result;
    }
    if (input.velocity
        && (endpoint.state->velocity - *input.velocity).length()
               > values.checks.velocityTolerance) {
        result.status = MovementStatus::refused;
        result.refusal = MovementRefusal::velocity;
        return result;
    }
    if (input.terminalSpeedLimit) {
        if (!work.consume(1)) {
            result.status = MovementStatus::workLimit;
            return result;
        }
        ++result.preparation.work;
        const auto within = avoidance_detail::certifyVelocitySpeed(endpoint.state->velocity,
                                                                   *input.terminalSpeedLimit);
        if (!within || !*within) {
            result.status = within ? MovementStatus::refused : MovementStatus::numericRange;
            result.refusal = within ? MovementRefusal::velocity : MovementRefusal::none;
            return result;
        }
    }
    if (coasting) {
        result.status = checkCoastingVelocity(observation.state.velocity,
                                              endpoint.state->velocity,
                                              input.limits.maximumSpeed,
                                              values.checks.velocityTolerance);
        if (result.status != MovementStatus::ready) {
            if (result.status == MovementStatus::refused)
                result.refusal = MovementRefusal::velocity;
            return result;
        }
    }
    if (reach) {
        if (!work.consume(1)) {
            result.status = MovementStatus::workLimit;
            return result;
        }
        ++result.preparation.work;
        const auto reached =
            avoidance_detail::certifyVelocityReach(*reach, endpoint.state->velocity);
        if (!reached || !*reached) {
            result.status = reached ? MovementStatus::refused : MovementStatus::numericRange;
            result.refusal = reached ? MovementRefusal::acceleration : MovementRefusal::none;
            return result;
        }
    }

    navigation_detail::SteeringWorldView checked(
        locomotion, input, avoidance ? &*avoidance : nullptr, boundary);
    const auto prepared =
        prepareMovement(*model,
                        {observation.state, *endpoint.state, observation.body, duration},
                        checked,
                        values.checks,
                        work,
                        memory);
    result.preparation.work += prepared.statistics.work;
    result.preparation.peakBytes =
        std::max(result.preparation.peakBytes, prepared.statistics.peakBytes);
    result.status = health();
    if (result.status != MovementStatus::ready)
        return result;
    result.status = prepared.status;
    result.refusal = prepared.refusal;
    if (result.status == MovementStatus::ready) {
        output.candidate = prepared.candidate;
        if (avoidance) {
            result.avoidedVelocity = input.velocity;
            if (avoidanceInput->permit)
                output.coordination = avoidanceInput->permit->revision;
        }
    }
    return result;
}
} // namespace rgn
