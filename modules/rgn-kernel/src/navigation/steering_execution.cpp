// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "../support/quota_resource.h"
#include "detail/steering_world.h"
#include "steering_status.h"
#include <algorithm>
#include <cmath>

namespace rgn {
namespace {
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};

}

SteeringExecutionBuild NavigationBuilder::buildSteeringExecution(
    std::optional<MovementExecution>& output,
    SteeringMovementWorld& locomotion,
    const std::shared_ptr<const MovementModel>& requestedModel,
    const SteeringRegistry& registry,
    const SteeringComposition& composition,
    const MovementObservation& observed,
    double duration,
    SourceRevision execution,
    WorkBudget& work,
    std::pmr::memory_resource& memory,
    const AvoidancePhaseInput* avoidanceInput) const {
    if (busy_) {
        fault_ = true;
        return {MovementStatus::invalidInput};
    }
    SteeringExecutionBuild result;
    if (!configuration_ || !configuration_->values().steering || !body_ || world_ != &locomotion)
        return result;
    const auto observation = observed;
    auto model = requestedModel;
    if (output || !model || model.use_count() == 0 || !execution.identity || !execution.revision
        || observation.body.value != body_->value || observation.owner
        || !std::isfinite(observation.time) || !std::isfinite(duration) || duration <= 0)
        return {MovementStatus::invalidInput};

    busy_ = true;
    fault_ = false;
    Leave leave{busy_};
    const auto& config = *configuration_;
    const auto& values = config.values();
    const auto endTime = observation.time + duration;
    if (!std::isfinite(endTime) || endTime <= observation.time
        || observation.time + std::min(duration, values.execution.maximumStep) <= observation.time)
        return {MovementStatus::numericRange};
    const auto beforeSelection = work.used();
    std::optional<SourceRevision> selectedRevision;
    if (config.hasMovements()) {
        // M selected entries: at most O(M) credits and O(1) extra storage.
        // Use the selected profile's owner, excluding host/model setup costs.
        for (const auto& entry : config.movements()) {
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
    if (bool(avoidanceInput) != values.steeringAvoidance.has_value())
        return {avoidanceInput ? MovementStatus::unsupported : MovementStatus::missingData};
    std::optional<navigation_detail::PhaseAvoidance> avoidance;
    if (avoidanceInput) {
        if (values.steeringAvoidance->frame != frame)
            return {MovementStatus::stale};
        avoidance.emplace(*values.steeringAvoidance, *avoidanceInput, observation, true);
    }
    if (selectedRevision && modelRevision != *selectedRevision) {
        result.status = MovementStatus::stale;
        return result;
    }
    const auto health = [&] {
        if (fault_ || output)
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

    result.preference = registry.compose(composition,
                                         observation.state,
                                         duration,
                                         *values.steering,
                                         work,
                                         memory,
                                         SteeringEpoch{frame, observation.time});
    result.preference.configuration = config.provenance().effective;
    result.status = health();
    if (result.status != MovementStatus::ready)
        return result;
    result.status = navigation_detail::movementStatus(result.preference.status);
    if (result.status != MovementStatus::ready)
        return result;
    if (!result.preference.velocity && !result.preference.angularVelocity) {
        result.status = MovementStatus::invalidInput;
        return result;
    }

    SteeringLocomotionInput input{observation,
                                  *values.steering,
                                  composition.facing ? composition.facing->observed : nullptr,
                                  result.preference.velocity,
                                  result.preference.angularVelocity,
                                  duration};
    const auto reach = avoidance ? std::optional{avoidance->reach(input.limits.maximumAcceleration,
                                                                  duration,
                                                                  values.checks.velocityTolerance)}
                                 : std::nullopt;
    const auto resolve = [&](WorkContext& context) -> MovementEndpointResult {
        if (avoidance) {
            if (!input.velocity)
                return {MovementStatus::unsupported, MovementRefusal::capability, {}};
            const auto check = avoidance->preflight(duration, work);
            if (check.status != MovementStatus::ready)
                return {check.status, check.refusal, {}};
            // One projection of K shared ORCA constraints, worst O(K^3) in
            // space or O(K^2) on a disk, with O(K) scratch under the quota. No hidden trial
            // or new grant. Host trajectory and collision costs are separate.
            std::pmr::vector<avoidance_detail::VelocityPlane> planes(&context.memory);
            const auto constraints =
                avoidance->constrain(*input.velocity, input.limits.maximumSpeed, planes, context);
            const auto proposal = avoidance_detail::projectOrca(
                constraints, planes, *input.velocity, work, avoidanceInput->velocityPlane, reach);
            if (!proposal.velocity) {
                const auto failure = navigation_detail::avoidanceFailure(proposal.status);
                return {failure.status, failure.refusal, {}};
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
        detail::QuotaResource quota(values.checks.maximumBytes, memory);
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
        locomotion, input, avoidance ? &*avoidance : nullptr);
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
        output.emplace(std::move(model),
                       *prepared.candidate,
                       locomotion,
                       values.execution,
                       execution,
                       work,
                       memory,
                       observation);
        if (avoidance) {
            result.avoidedVelocity = input.velocity;
            if (avoidanceInput->permit)
                output->coordination_ = avoidanceInput->permit->revision;
        }
    }
    return result;
}
} // namespace rgn
