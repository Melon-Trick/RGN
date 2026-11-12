// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "preparation.h"
#include "model.h"
#include "wire.h"
#include "../declared_input.h"
#include "../search_query.h"
#include <rgn/support/quota_resource.h>
#include <vector>

using namespace rgn;
using namespace rgn_java;

MovementSequencePreparation rgn_java::prepareMovementSequence(RgnPlan& plan,
                                                              MovementSequenceRequest request,
                                                              std::span<const MovementPhase> phases,
                                                              SourceRevision revision,
                                                              MovementSequenceLimits limits) {
    return MovementSequenceBuilder()
        .phases(phases)
        .checks(plan.checks)
        .limits(limits)
        .prepare(request,
                 plan.world(),
                 plan.declaredQueries.get(),
                 revision,
                 plan.work,
                 *std::pmr::new_delete_resource());
}
namespace {
class EndpointQueries final : public MovementEndpointQueries {
public:
    explicit EndpointQueries(RgnMovementEndpointHost callbacks) noexcept : callbacks_(callbacks) {}
    SourceRevision revision() const noexcept override {
        if (failure_ != MovementStatus::ready)
            return {};
        try {
            const auto result = callbacks_.revision(callbacks_.user);
            if (!result.identity || !result.revision)
                failure_ = MovementStatus::invalidInput;
            return rgn_java::revision(result);
        } catch (...) {
            failure_ = MovementStatus::callbackFailure;
            return {};
        }
    }
    MovementStatus failure() const noexcept {
        return failure_;
    }
    MovementEndpointResult resolve(MovementEndpointQuery query,
                                   const MovementEndpointContext& context,
                                   WorkContext& work) override {
        const auto failed = [](MovementStatus status) {
            return MovementEndpointResult{status, MovementRefusal::none, {}};
        };
        if (!work.work.consume(1))
            return failed(MovementStatus::workLimit);
        search_wire::SourceScope scope(work);
        if (!scope.token)
            return failed(MovementStatus::numericRange);
        const RgnMovementEndpointContext input{wire(context.sequence.initial),
                                               wire(context.sequence.terminal),
                                               wire(context.initial),
                                               context.sequence.body.value,
                                               context.phase,
                                               context.elapsed,
                                               context.duration};
        RgnMovementEndpointResult output{};
        RgnStatus dispatch{};
        try {
            // O(1) stack records and scoped token; host query costs and scratch
            // use the existing context. No retained endpoint/context/geometry.
            dispatch =
                callbacks_.resolve(callbacks_.user, scope.token, query.value, &input, &output);
        } catch (const QuotaResource::LimitExceeded&) {
            return failed(MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            return failed(MovementStatus::allocationFailure);
        } catch (...) {
            return failed(MovementStatus::callbackFailure);
        }
        const auto failure = scope.status(SearchSourceStatus::ready);
        if (failure != SearchSourceStatus::ready)
            return failed(movementCallbackStatus(wire(failure)));
        if (dispatch != rgnReady)
            return failed(movementCallbackStatus(dispatch));
        const auto status = movement_wire::readDetail(output.detail);
        const auto refusal = movement_wire::readRefusal(output.refusal);
        if (!status || !refusal || output.hasState > 1 || output.reserved
            || (output.hasState && !valid(output.state)))
            return failed(MovementStatus::invalidInput);
        return {
            *status, *refusal, output.hasState ? std::optional{state(output.state)} : std::nullopt};
    }

private:
    const RgnMovementEndpointHost callbacks_;
    mutable MovementStatus failure_{MovementStatus::ready};
};
RgnGroundInput planInput(const RgnMovementSequenceInput& input) noexcept {
    RgnGroundInput value{};
    value.world = input.world;
    value.request = input.request;
    value.initial = input.initial;
    value.terminal = input.terminal;
    value.gravity = input.gravity;
    value.body = input.body;
    value.positionError = input.positionError;
    value.velocityError = input.velocityError;
    value.timeError = input.timeError;
    value.maximumStep = input.maximumStep;
    value.work = input.work;
    value.checkBytes = input.checkBytes;
    value.samplingBytes = input.samplingBytes;
    return value;
}
void statistics(RgnMovementSequenceReport& output, const MovementSequencePreparation& prepared) {
    output.detail = movement_wire::detail(prepared.status);
    output.refusal = movement_wire::refusal(prepared.refusal);
    const auto& stats = prepared.statistics;
    output.work = stats.work;
    output.preparedPhases = stats.preparedPhases;
    output.peakScratchBytes = stats.peakScratchBytes;
    output.residentBytes = stats.residentBytes;
    output.peakRetainedBytes = stats.peakRetainedBytes;
    output.controlBytes = stats.controlBytes;
    if (const auto& sequence = prepared.sequence) {
        output.hasSequence = 1;
        output.source = {sequence->sourceRevision().identity, sequence->sourceRevision().revision};
        if (const auto revision = sequence->queryRevision()) {
            output.hasQueries = 1;
            output.queries = {revision->identity, revision->revision};
        }
        output.duration = sequence->duration();
        output.cost = sequence->cost();
    }
}
}
RgnStatus rgnPrepareMovementSequence(const RgnMovementSequenceInput* input,
                                     const RgnMovementSequencePhase* phases,
                                     uint64_t count,
                                     const RgnGroundHost* host,
                                     const RgnMovementEndpointHost* endpoints,
                                     RgnPlan** output,
                                     RgnMovementSequenceReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || (count && !phases) || !host || !host->validate
        || (endpoints && (!endpoints->revision || !endpoints->resolve))
        || (input->pose && !input->pose->sample))
        return rgnInvalid;
    const auto values = planInput(*input);
    if (!validSequenceInput(values))
        return rgnInvalid;
    report->request = input->request;
    report->planBytes = sizeof(RgnPlan) + (endpoints ? sizeof(EndpointQueries) : 0)
                        + (input->pose ? sizeof(RgnSnapshotPoseHost) : 0);
    if (report->planBytes > input->maximumPlanBytes)
        return rgnMemoryLimit;
    if (count > input->maximumPhases) {
        report->detail = rgnTrajectoryPhaseLimit;
        return rgnMemoryLimit;
    }
    if (count > PTRDIFF_MAX / sizeof(MovementPhase)
        || count > PTRDIFF_MAX / sizeof(RgnMovementSequencePhase))
        return rgnMemoryLimit;
    const CallGuard guard;
    QuotaResource conversion(input->conversionBytes, *std::pmr::new_delete_resource());
    std::unique_ptr<RgnPlan> plan;
    const auto finish = [&](RgnStatus status) {
        report->conversionPeakBytes = conversion.peak();
        report->totalWork = plan ? plan->work.used() : 0;
        return status;
    };
    try {
        plan = std::make_unique<RgnPlan>(*host, values);
        if (input->pose)
            plan->world().configureSnapshotPose(*input->pose);
        if (endpoints) {
            auto queries = std::make_unique<EndpointQueries>(*endpoints);
            (void)queries->revision();
            if (const auto failure = queries->failure(); failure != MovementStatus::ready)
                return finish(wire(failure));
            plan->declaredQueries = std::move(queries);
        }
        if (!plan->work.consume(count))
            return finish(rgnWorkLimit);
        // P descriptors: O(P) conversion work and O(P) bounded PMR scratch.
        // The native builder owns its separate scratch/retained quotas. Shared
        // models, fixed plan/control and allocator costs are reported separately.
        std::pmr::vector<MovementPhase> converted(&conversion);
        converted.reserve(count);
        for (const auto& phase : std::span(phases, count)) {
            if (!phase.model || !phase.model->model || phase.reserved
                || phase.target > rgnMovementQuery)
                return finish(rgnInvalid);
            if (phase.model->owner != std::this_thread::get_id())
                return finish(rgnWrongThread);
            if ((phase.target != rgnMovementQuery && phase.query)
                || (phase.target == rgnMovementEndpoint && !valid(phase.endpoint)))
                return finish(rgnInvalid);
            converted.push_back({phase.model->model,
                                 phase.target == rgnMovementQuery
                                     ? std::optional{MovementEndpointQuery{phase.query}}
                                     : std::nullopt,
                                 phase.duration,
                                 phase.target == rgnMovementEndpoint
                                     ? std::optional{state(phase.endpoint)}
                                     : std::nullopt});
        }
        auto prepared = prepareMovementSequence(
            *plan,
            {state(input->initial), state(input->terminal), {input->body}},
            converted,
            revision(input->request),
            {input->maximumPhases, input->sequenceScratchBytes, input->sequenceBytes});
        statistics(*report, prepared);
        const auto status =
            prepared.refusal == MovementRefusal::collision ? rgnCollision : wire(prepared.status);
        finish(status);
        if (!prepared.sequence)
            return status;
        plan->declarationReport = *report;
        plan->declared = std::move(prepared.sequence);
        *output = plan.release();
        return status;
    } catch (const QuotaResource::LimitExceeded&) {
        return finish(rgnMemoryLimit);
    } catch (const std::bad_alloc&) {
        return finish(rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}
RgnStatus rgnPlanMovementPreparation(const RgnPlan* plan, RgnMovementSequenceReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(plan); status != rgnReady)
        return status;
    if (!plan->declarationReport)
        return rgnAbsent;
    *output = *plan->declarationReport;
    return rgnReady;
}
