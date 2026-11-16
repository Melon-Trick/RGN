// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include "revisable_graph.h"
#include "../navigation/field/table_wire.h"
#include <rgn/motion/steering_field.h>
#include <rgn/support/quota_resource.h>

using namespace rgn;
using namespace rgn_java;

namespace rgn_java::destination {
TableWireLayout tableWireLayout() noexcept {
    return {{sizeof(RgnRevision),
             sizeof(RgnRevisableGraph),
             sizeof(uint64_t) + sizeof(void*),
             sizeof(RgnSearchPresence),
             sizeof(RgnSearchBound),
             sizeof(uint32_t),
             sizeof(RgnSearchArc)},
            sizeof(RgnDestinationTableInput),
            sizeof(void*),
            sizeof(RgnDestinationTableReport),
            sizeof(RgnDestinationLookupReport)};
}
}

namespace {
// Source borrows geometry/sampler; graph owns source/world. Reverse destruction
// order releases every borrower first. No query workspace or execution owner.
struct DestinationOwner {
    const std::thread::id thread = std::this_thread::get_id();
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<Volume> volume;
    std::shared_ptr<HostWorld> world;
    std::shared_ptr<MovementSource> source;
    std::optional<MovementSearchGraph> graph;
    std::optional<DestinationField> field;
    RgnDestinationTableReport table{};
};

void tableStatistics(DestinationOwner& owner,
                     uint64_t destination,
                     const DestinationFieldBuild& built) {
    const auto& value = built.statistics;
    owner.table = {};
    owner.table.destination = destination;
    owner.table.status = search_wire::queryStatus(built.status);
    owner.table.problem = static_cast<uint32_t>(built.status);
    owner.table.traversal = search_wire::statistics(value.traversal);
    owner.table.work = value.work;
    owner.table.states = value.states;
    owner.table.residentBytes = value.residentBytes;
    owner.table.peakBytes = value.peakBytes;
    owner.table.quotaControlBytes = value.quotaControlBytes;
    if (built.field) {
        const auto revision = built.field->revision();
        owner.table.graph = {revision.identity, revision.revision};
    }
}

bool validRevision(RgnRevision value) noexcept {
    return value.identity && value.revision;
}

template <class Input>
bool validInput(const Input& input, const RgnSessionRevisions* revisions) noexcept {
    return revisions && validRevision(revisions->source) && validRevision(revisions->graph)
           && validRevision(input.world) && valid(input.initial) && valid(input.terminal)
           && vector(input.gravity).finite() && input.body;
}

template <class Statistics>
void sourceStatistics(RgnDestinationFieldReport& output, const Statistics& statistics) noexcept {
    output.sourceBytes = statistics.residentBytes;
    output.sourcePeakBytes = statistics.peakBytes;
    output.sourceControlBytes = statistics.controlBytes;
}

template <class Statistics>
void geometryStatistics(RgnDestinationFieldReport& output, const Statistics& statistics) noexcept {
    output.geometryBytes = statistics.retainedBytes;
    output.geometryPeakBytes = statistics.peakRetainedBytes;
    output.geometryControlBytes = statistics.controlBytes;
}

template <class Input>
RgnStatus finish(DestinationOwner& owner,
                 const Input& input,
                 const RgnSessionRevisions& revisions,
                 WorkBudget& work,
                 RgnDestinationFieldReport& output) {
    auto& upstream = *std::pmr::new_delete_resource();
    owner.graph.emplace(owner.source,
                        owner.world,
                        MovementChecks{input.checkBytes, input.positionError, input.velocityError},
                        revision(revisions.graph));
    const auto built =
        buildDestinationField(*owner.graph,
                              {output.destination},
                              {input.searchStates, input.queueEntries, input.searchBytes},
                              work,
                              upstream);
    tableStatistics(owner, output.destination, built);
    output.states = built.statistics.states;
    output.tableBytes = built.statistics.residentBytes;
    output.tablePeakBytes = built.statistics.peakBytes;
    output.tableControlBytes = built.statistics.quotaControlBytes;
    output.source = revisions.source;
    output.graph = revisions.graph;
    output.world = input.world;
    if (!built.field)
        return wire(built.status);
    owner.field = *built.field;
    return rgnReady;
}
} // namespace

struct RgnDestinationField {
    std::shared_ptr<DestinationOwner> owner;
};

namespace {
RgnStatus access(const RgnDestinationField* handle) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !handle->owner)
        return rgnInvalid;
    return handle->owner->thread == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

template <class Report, class Build>
RgnStatus
create(uint64_t credits, RgnDestinationField** handle, Report* output, Build&& build) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    WorkBudget work(credits);
    const CallGuard guard;
    RgnStatus status;
    try {
        auto owner = std::make_shared<DestinationOwner>();
        // O(1) control ownership. Dynamic source/geometry/table payloads are
        // reported separately; shared_ptr allocator overhead and host-owned
        // callback data are excluded from these byte counts.
        // Include the one retained native callback adapter as well as the
        // initial handle. Extra aliases own another handle each; VM stubs,
        // model allocations and shared_ptr control blocks remain separate.
        output->ownerBytes = sizeof(DestinationOwner) + sizeof(RgnDestinationField);
        status = build(*owner, work, *output);
        if (owner->world)
            output->ownerBytes += sizeof(HostWorld);
        owner->table.ownerBytes = output->ownerBytes;
        if (status == rgnReady)
            *handle = new RgnDestinationField{std::move(owner)};
    } catch (const std::bad_alloc&) {
        status = rgnAllocationFailure;
    } catch (...) {
        status = rgnNativeFailure;
    }
    output->work = work.used();
    return status;
}
} // namespace

extern "C" RgnStatus rgnDestinationFieldGround(const RgnGroundInput* input,
                                               const RgnSessionRevisions* revisions,
                                               const RgnTriangle* triangles,
                                               uint64_t triangleCount,
                                               const RgnMove* moves,
                                               uint64_t moveCount,
                                               const RgnGroundHost* host,
                                               RgnDestinationField** handle,
                                               RgnDestinationFieldReport* output) {
    return create(
        input ? input->work : 0,
        handle,
        output,
        [&](DestinationOwner& owner,
            WorkBudget& work,
            RgnDestinationFieldReport& report) -> RgnStatus {
            if (!input || !validInput(*input, revisions) || !triangles || !triangleCount || !moves
                || !moveCount || !host || !host->sample || !host->validate)
                return rgnInvalid;
            if (!groundInputWithinLimits(*input, triangleCount, moveCount))
                return rgnMemoryLimit;
            if (!work.consume(triangleCount) || !work.consume(moveCount))
                return rgnWorkLimit;
            auto& upstream = *std::pmr::new_delete_resource();
            auto mesh = buildGroundGeometry(
                *input, revision(input->world), {triangles, triangleCount}, work, upstream);
            geometryStatistics(report, mesh.statistics);
            if (!mesh.mesh)
                return wire(mesh.status);
            owner.mesh = std::move(mesh.mesh);
            owner.world = std::make_shared<HostWorld>(*host, input->world, input->gravity);
            std::vector<MovementChoice> choices;
            choices.reserve(moveCount);
            // O(M) conversion time and temporary choice storage, bounded by
            // movementChoices/inputBytes before allocation. Native source
            // copies durations/model references under its own quota.
            for (const auto& move : std::span(moves, moveCount)) {
                auto model = makeModel(move);
                if (!model.model)
                    return wire(model.status);
                choices.push_back(
                    {std::move(model.model), move.generationDistance, {&move.duration, 1}});
            }
            const std::array anchors{state(input->initial), state(input->terminal)};
            auto source = buildGroundMovementSource(*owner.mesh,
                                                    *owner.world,
                                                    choices,
                                                    {input->body},
                                                    {input->edgeSpacing, input->projectionDistance},
                                                    {input->sourceStates, input->sourceBytes},
                                                    revision(revisions->source),
                                                    work,
                                                    upstream,
                                                    anchors);
            sourceStatistics(report, source.statistics);
            if (!source.source)
                return wire(source.status);
            owner.source = std::move(source.source);
            report.initial = 0;
            report.destination = anchors[0] == anchors[1] ? 0 : 1;
            return finish(owner, *input, *revisions, work, report);
        });
}

extern "C" RgnStatus rgnDestinationFieldVolume(const RgnVolumeInput* input,
                                               const RgnSessionRevisions* revisions,
                                               const RgnVolumeVariant* variants,
                                               uint64_t variantCount,
                                               const RgnVolumeMove* moves,
                                               uint64_t moveCount,
                                               const RgnVolumeHost* host,
                                               RgnDestinationField** handle,
                                               RgnDestinationFieldReport* output) {
    return create(
        input ? input->work : 0,
        handle,
        output,
        [&](DestinationOwner& owner,
            WorkBudget& work,
            RgnDestinationFieldReport& report) -> RgnStatus {
            if (!input || !validInput(*input, revisions) || input->initial.hasSupport
                || input->terminal.hasSupport || !variants || !variantCount || !moves || !moveCount
                || !host || !host->classify || !host->validate)
                return rgnInvalid;
            if (moveCount > input->movementChoices
                || variantCount > input->inputBytes / sizeof(VolumeMovementVariant)
                || moveCount > (input->inputBytes - variantCount * sizeof(VolumeMovementVariant))
                                   / sizeof(MovementChoice))
                return rgnMemoryLimit;
            if (!work.consume(variantCount) || !work.consume(moveCount))
                return rgnWorkLimit;
            auto& upstream = *std::pmr::new_delete_resource();
            const RgnVolumeRegionInput region{input->origin,
                                              input->localBounds,
                                              input->maximumDepth,
                                              0,
                                              input->volumeTemporaryBytes,
                                              input->volumeRetainedBytes,
                                              input->volumeCells,
                                              input->sourceBytes,
                                              input->sourceScratchBytes,
                                              input->proposalsPerState};
            auto volume = buildVolumeGeometry(
                region, revision(input->world), host->classify, host->user, work, upstream);
            geometryStatistics(report, volume.statistics);
            if (!volume.volume)
                return wire(volume.status);
            owner.volume = std::move(volume.volume);
            owner.world = std::make_shared<HostWorld>(
                RgnGroundHost{nullptr, host->validate, host->user}, input->world, input->gravity);
            std::vector<VolumeMovementVariant> converted;
            converted.reserve(variantCount);
            for (const auto& variant : std::span(variants, variantCount))
                converted.push_back({vector(variant.velocity), variant.hostState});
            std::vector<MovementChoice> choices;
            choices.reserve(moveCount);
            // O(V+M) bounded conversion without per-cell edge storage. Native
            // source owns its copied configuration and model references.
            for (const auto& move : std::span(moves, moveCount)) {
                auto model = makeModel(move.movement, move.maximumControlAcceleration);
                if (!model.model)
                    return wire(model.status);
                choices.push_back({std::move(model.model),
                                   move.movement.generationDistance,
                                   {&move.movement.duration, 1}});
            }
            auto source = buildVolumeMovementSource(
                *owner.volume,
                state(input->initial),
                state(input->terminal),
                converted,
                choices,
                {input->body},
                {input->sourceBytes, input->sourceScratchBytes, input->proposalsPerState},
                revision(revisions->source),
                work,
                upstream);
            sourceStatistics(report, source.statistics);
            if (!source.source)
                return wire(source.status);
            owner.source = std::move(source.source);
            report.initial = source.initialState.value;
            report.destination = source.goalState.value;
            return finish(owner, *input, *revisions, work, report);
        });
}
extern "C" RgnStatus rgnDestinationFieldShare(const RgnDestinationField* handle,
                                              RgnDestinationField** output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = nullptr;
    if (const auto status = access(handle); status != rgnReady)
        return status;
    try {
        *output = new RgnDestinationField{handle->owner};
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

extern "C" RgnStatus rgnDestinationFieldDestroy(RgnDestinationField* handle) {
    if (const auto status = access(handle); status != rgnReady)
        return status;
    delete handle;
    return rgnReady;
}

RgnStatus rgnDestinationTableBuild(const RgnDestinationTableInput* input,
                                   RgnDestinationField** handle,
                                   RgnDestinationTableReport* output) {
    const auto status = create(input ? input->work : 0,
                               handle,
                               output,
                               [input](DestinationOwner& owner,
                                       WorkBudget& work,
                                       RgnDestinationTableReport& report) -> RgnStatus {
                                   report.problem = rgnSearchInvalidSource;
                                   if (!input || !search_wire::validGraph(input->graph))
                                       return rgnInvalid;
                                   report.destination = input->destination;
                                   search_wire::CallbackGraph graph(input->graph);
                                   // Graph is borrowed for this one synchronous traversal. The native
                                   // result owns its compact table; no graph/callback/source is pinned.
                                   auto built =
                                       buildDestinationField(graph,
                                                             {input->destination},
                                                             {input->limits.maximumStates,
                                                              input->limits.maximumQueuedEntries,
                                                              input->limits.maximumBytes},
                                                             work,
                                                             *std::pmr::new_delete_resource());
                                   if (graph.failure()) {
                                       built.status = *graph.failure();
                                       built.field.reset();
                                   }
                                   tableStatistics(owner, input->destination, built);
                                   const auto control = report.ownerBytes;
                                   report = owner.table;
                                   report.ownerBytes = control;
                                   if (built.field)
                                       owner.field = std::move(*built.field);
                                   return search_wire::queryStatus(built.status);
                               });
    if (output && status != rgnReentrant)
        output->status = status;
    return status;
}

RgnStatus rgnDestinationTableInspect(const RgnDestinationField* handle,
                                     RgnDestinationTableReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(handle); status != rgnReady)
        return output->status = status;
    // Fixed build statistics: O(1) time/stack, no callback or new payload.
    *output = handle->owner->table;
    return rgnReady;
}

extern "C" RgnStatus rgnDestinationFieldLookup(const RgnDestinationField* handle,
                                               uint64_t from,
                                               RgnRevision expected,
                                               uint64_t credits,
                                               RgnDestinationLookupReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(handle); status != rgnReady)
        return status;
    WorkBudget work(credits);
    const auto result = handle->owner->field->lookup({from}, revision(expected), work);
    output->work = work.used();
    if (result.step) {
        output->hasStep = 1;
        output->target = result.step->target.value;
        output->action = result.step->action.value;
    }
    return result.status == SearchStatus::found ? rgnReady : wire(result.status);
}

extern "C" RgnStatus rgnDestinationFieldState(const RgnDestinationField* handle,
                                              uint64_t from,
                                              uint64_t credits,
                                              uint64_t scratchBytes,
                                              RgnDestinationStateReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(handle); status != rgnReady)
        return status;
    if (!handle->owner->source)
        return rgnUnsupported;
    const CallGuard guard;
    WorkBudget work(credits);
    QuotaResource scratch(scratchBytes, *std::pmr::new_delete_resource());
    WorkContext context{work, scratch};
    RgnStatus status;
    try {
        const auto result = handle->owner->source->state({from}, context);
        status = scratch.exhausted()          ? rgnMemoryLimit
                 : scratch.allocationFailed() ? rgnAllocationFailure
                                              : wire(result.status);
        if (status == rgnReady && result.state) {
            output->hasState = 1;
            output->state = wire(*result.state);
        } else if (status == rgnReady)
            status = rgnNativeFailure;
    } catch (const std::bad_alloc&) {
        status = scratch.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        status = rgnCallbackFailure;
    }
    output->work = work.used();
    output->scratchPeakBytes = scratch.peak();
    return status;
}

extern "C" RgnStatus rgnDestinationFieldFollow(const RgnDestinationField* handle,
                                               uint64_t from,
                                               const RgnSteeringFieldObservation* location,
                                               const RgnSteeringFieldObservation* current,
                                               double speed,
                                               uint64_t credits,
                                               uint64_t scratchBytes,
                                               RgnSteeringSampleReport* output) {
    using namespace steering_wire;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(handle); status != rgnReady)
        return status;
    if (!handle->owner->source || !handle->owner->graph)
        return rgnUnsupported;
    if (!location || !current || !valid(location->body) || !valid(current->body))
        return rgnInvalid;
    const CallGuard guard;
    WorkBudget work(credits);
    QuotaResource scratch(scratchBytes, *std::pmr::new_delete_resource());
    WorkContext context{work, scratch};
    RgnStatus status;
    try {
        const auto sampledBody = observation(location->body), body = observation(current->body);
        const SteeringFieldObservation sampled{sampledBody,
                                               {epoch(location->epoch), revision(location->field)}};
        const SteeringFieldObservation observed{body,
                                                {epoch(current->epoch), revision(current->field)}};
        const auto result = followFlowField(*handle->owner->field,
                                            *handle->owner->graph,
                                            {sampled, {from}},
                                            observed,
                                            speed,
                                            context);
        const auto issue = scratch.exhausted()          ? SteeringStatus::memoryLimit
                           : scratch.allocationFailed() ? SteeringStatus::allocationFailure
                                                        : result.status;
        status = reportStatus(issue, output->issue);
        if (status == rgnReady) {
            const auto drive = result.drive ? wireVelocityDrive(*result.drive) : std::nullopt;
            if (!drive)
                status = rgnNativeFailure;
            else {
                output->value.drive = *drive;
                output->hasPreference = 1;
            }
        }
    } catch (const std::bad_alloc&) {
        status = reportStatus(scratch.exhausted() ? SteeringStatus::memoryLimit
                                                  : SteeringStatus::allocationFailure,
                              output->issue);
    } catch (...) {
        status = reportStatus(SteeringStatus::callbackFailure, output->issue);
    }
    output->work = work.used();
    return status;
}
