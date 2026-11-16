// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include "steering_wire.h"
#include "../motion/steering/fixed_wire.h"
#include <rgn/motion/formation.h>
#include <rgn/support/quota_resource.h>
#include <limits>

rgn_java::steering::TargetWireLayout rgn_java::steering::targetWireLayout() noexcept {
    return {sizeof(RgnSteeringLeadReport),
            sizeof(RgnSteeringInterceptionReport),
            sizeof(RgnSteeringTargetReport),
            sizeof(RgnSteeringPoseReport),
            sizeof(RgnSteeringTarget),
            sizeof(RgnSteeringTargetMotion),
            sizeof(RgnSteeringEpoch),
            sizeof(RgnSteeringLead),
            sizeof(RgnSteeringPredictionSettings),
            sizeof(double),
            sizeof(RgnVec3),
            sizeof(RgnSteeringFrame),
            sizeof(RgnSteeringLocalPose)};
}

rgn_java::steering::CollectionTargetWireLayout
rgn_java::steering::collectionTargetWireLayout() noexcept {
    return {sizeof(RgnSteeringTrailInput),
            sizeof(RgnSteeringTrailSample),
            sizeof(RgnSteeringRegionInput),
            sizeof(RgnSteeringTargetReport),
            sizeof(RgnSteeringDestinationInput),
            sizeof(RgnSteeringRandomPointReport),
            sizeof(RgnSteeringWanderInput),
            sizeof(RgnSteeringWanderReport),
            sizeof(RgnVec3)};
}

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

RgnStatus targetStatus(SteeringStatus status, RgnSteeringIssue& issue) noexcept {
    switch (status) {
        case SteeringStatus::noInterception:
            issue = rgnSteeringNoInterception;
            return rgnNoPath;
        case SteeringStatus::trailSampleLimit:
            issue = rgnSteeringTrailSampleLimit;
            return rgnMemoryLimit;
        case SteeringStatus::discontinuousTrail:
            issue = rgnSteeringDiscontinuousTrail;
            return rgnRefused;
        case SteeringStatus::insufficientTrail:
            issue = rgnSteeringInsufficientTrail;
            return rgnMissingData;
        case SteeringStatus::missingRegionCandidate:
            issue = rgnSteeringMissingRegionCandidate;
            return rgnMissingData;
        case SteeringStatus::missingFormationTarget:
            return rgnAbsent;
        default:
            return reportStatus(status, issue);
    }
}

template <class Report, class Resolve>
RgnStatus resolveTarget(Report* output, uint64_t maximumWork, Resolve&& resolve) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    WorkBudget work(maximumWork);
    const auto status = resolve(*output, work);
    output->diagnostics.work = work.used();
    output->diagnostics.hasTarget = status == SteeringStatus::ready;
    return targetStatus(status, output->diagnostics.issue);
}

template <class Wire>
bool validCollection(const Wire* data, uint64_t count) noexcept {
    return (!count || data)
           && count <= static_cast<uint64_t>(std::numeric_limits<std::ptrdiff_t>::max())
                           / sizeof(Wire);
}

template <class Value, class Convert, class Resolve>
SteeringStatus withConverted(std::size_t count,
                             const RgnSteeringTargetLimits& limits,
                             RgnSteeringTargetDiagnostics& diagnostics,
                             WorkBudget& work,
                             SteeringStatus entryLimit,
                             Convert&& convert,
                             Resolve&& resolve) noexcept {
    if (count > limits.maximumEntries)
        return entryLimit;
    if (count > limits.maximumConversionBytes / sizeof(Value))
        return SteeringStatus::memoryLimit;
    if (!work.consume(count))
        return SteeringStatus::workLimit;

    // N wire entries use O(N) time and N*sizeof(Value) requested temporary
    // bytes. Charge the copy before allocation. The native resolver then spends
    // its own credits from the same grant. No input survives this call.
    QuotaResource quota(limits.maximumConversionBytes, *std::pmr::new_delete_resource());
    try {
        std::pmr::vector<Value> values(&quota);
        values.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            values.push_back(convert(index));
        diagnostics.conversionPeakBytes = quota.peak();
        return resolve(std::span<const Value>{values});
    } catch (const std::bad_alloc&) {
        return quota.exhausted() ? SteeringStatus::memoryLimit : SteeringStatus::allocationFailure;
    } catch (...) {
        return SteeringStatus::invalidInput;
    }
}

template <class Value, class Wire, class Convert, class Resolve>
SteeringStatus withCollection(const Wire* data,
                              uint64_t count,
                              const RgnSteeringTargetLimits& limits,
                              RgnSteeringTargetDiagnostics& diagnostics,
                              WorkBudget& work,
                              SteeringStatus entryLimit,
                              Convert&& convert,
                              Resolve&& resolve) noexcept {
    if (!validCollection(data, count))
        return SteeringStatus::invalidInput;
    return withConverted<Value>(
        count,
        limits,
        diagnostics,
        work,
        entryLimit,
        [&](std::size_t index) { return convert(data[index]); },
        std::forward<Resolve>(resolve));
}

FormationSlot formationSlot(const RgnFormationSlot& slot) noexcept {
    return {slot.identity, vector(slot.offset)};
}

bool validFormationInput(const RgnFormationInput* input,
                         const NeighborSource& source,
                         uint64_t count) noexcept {
    return input && count == source.observations().size() && input->bodyIndex < count;
}

SteeringStatus storeTarget(RgnSteeringTargetReport& report,
                           SteeringStatus status,
                           const std::optional<SteeringTargetObservation>& result) noexcept {
    if (result)
        report.target = wireTarget(*result);
    return status;
}

RgnStatus resolveFormationMember(const RgnAvoidanceSnapshot* snapshot,
                                 const RgnFormationInput* input,
                                 uint64_t body,
                                 uint64_t assignmentCount,
                                 RgnSteeringTargetReport* output,
                                 auto selectSlot) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    const auto& source = *population->source();
    return resolveTarget(output, input ? input->limits.work : 0, [&](auto& report, auto& work) {
        if (!validFormationInput(input, source, assignmentCount))
            return SteeringStatus::invalidInput;
        const auto* slot = selectSlot(input->bodyIndex);
        if (!slot)
            return SteeringStatus::invalidInput;
        if (assignmentCount > input->limits.maximumEntries)
            return SteeringStatus::termLimit;
        if (sizeof(FormationSlot) > input->limits.maximumConversionBytes)
            return SteeringStatus::memoryLimit;
        if (!work.consume(1))
            return SteeringStatus::workLimit;

        // Convert one fixed-size entry in O(1) time and stack bytes for any
        // roster size. Report the conversion payload, including on subsequent
        // native refusal. The snapshot and its index already belong to the caller.
        report.diagnostics.conversionPeakBytes = sizeof(FormationSlot);
        const auto result =
            resolveAssignedFormationMember(source,
                                           frameObservation(input->frame),
                                           {revision(input->assignmentFormation),
                                            revision(input->population),
                                            static_cast<std::size_t>(assignmentCount),
                                            formationSlot(*slot)},
                                           input->bodyIndex,
                                           MovementBody{body},
                                           {epoch(input->epoch), revision(input->formation)},
                                           work);
        return storeTarget(report, result.status, result.target);
    });
}
} // namespace

extern "C" RgnStatus rgnSteeringResolveFormationCenter(const RgnAvoidanceSnapshot* snapshot,
                                                       const RgnFormationCenterInput* input,
                                                       const uint64_t* indices,
                                                       uint64_t count,
                                                       RgnSteeringTargetReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    const auto& source = *population->source();
    const auto actorCount = source.observations().size();
    return resolveTarget(output, input ? input->limits.work : 0, [&](auto& report, auto& work) {
        if (!input || count > actorCount)
            return SteeringStatus::invalidInput;
        return withCollection<std::size_t>(
            indices,
            count,
            input->limits,
            report.diagnostics,
            work,
            SteeringStatus::termLimit,
            [actorCount](uint64_t index) {
                // Preserve an out-of-range index as a native refusal even if
                // the ABI's unsigned index is wider than size_t.
                return index < actorCount ? static_cast<std::size_t>(index) : actorCount;
            },
            [&](std::span<const std::size_t> members) {
                const auto result = resolveFormationCenter(
                    source,
                    {revision(input->rosterFormation), revision(input->population), members},
                    {epoch(input->epoch), revision(input->formation)},
                    work);
                return storeTarget(report, result.status, result.target);
            });
    });
}

extern "C" RgnStatus rgnSteeringSelectFormationSlot(const RgnAvoidanceSnapshot* snapshot,
                                                    const RgnFormationInput* input,
                                                    const RgnObservation* observed,
                                                    const RgnFormationSlot* assignments,
                                                    uint64_t assignmentCount,
                                                    const RgnFormationSlot* candidates,
                                                    uint64_t candidateCount,
                                                    double clearance,
                                                    RgnFormationPlacementReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    const auto& source = *population->source();
    if (!validFormationInput(input, source, assignmentCount) || !observed || !valid(*observed)
        || !validCollection(assignments, assignmentCount)
        || !validCollection(candidates, candidateCount)
        || candidateCount > std::numeric_limits<std::size_t>::max() - assignmentCount)
        return targetStatus(SteeringStatus::invalidInput, output->diagnostics.issue);

    WorkBudget work(input->limits.work);
    FormationPlacementResult result{NeighborStatus::invalidInput, {}};
    // A assignments and C candidates share one allocation and one conversion
    // grant. Copy in O(A+C) time and temporary slots. Snapshot bytes are owned
    // separately, and neither converted array survives the call.
    const auto conversion = withConverted<FormationSlot>(
        assignmentCount + candidateCount,
        input->limits,
        output->diagnostics,
        work,
        SteeringStatus::termLimit,
        [&](std::size_t index) {
            return formationSlot(index < assignmentCount ? assignments[index]
                                                         : candidates[index - assignmentCount]);
        },
        [&](std::span<const FormationSlot> slots) {
            result = selectFreeFormationSlot(source,
                                             frameObservation(input->frame),
                                             {{epoch(input->epoch), revision(input->formation)},
                                              {revision(input->assignmentFormation),
                                               revision(input->population),
                                               slots.first(assignmentCount)},
                                              slots.subspan(assignmentCount),
                                              input->bodyIndex,
                                              observation(*observed),
                                              clearance},
                                             work);
            return SteeringStatus::ready;
        });
    output->diagnostics.work = work.used();
    if (conversion != SteeringStatus::ready)
        return targetStatus(conversion, output->diagnostics.issue);
    if (result.status != NeighborStatus::ready)
        return neighborStatus(result.status);
    if (!result.placement)
        return rgnAbsent;

    const auto& value = *result.placement;
    output->diagnostics.hasTarget = 1;
    output->target = wireTarget(value.target);
    output->epoch = wireEpoch(value.epoch.steering);
    output->formation = wireRevision(value.epoch.formation);
    output->population = wireRevision(value.population);
    output->world = wireRevision(value.world);
    output->slot = value.slot;
    output->body = value.body.value;
    output->observationVersion = value.observationVersion;
    return rgnReady;
}

extern "C" RgnStatus rgnSteeringResolveAssignedFormationSlot(const RgnAvoidanceSnapshot* snapshot,
                                                             const RgnFormationInput* input,
                                                             uint64_t body,
                                                             const RgnFormationSlot* assignments,
                                                             uint64_t assignmentCount,
                                                             RgnSteeringTargetReport* output) {
    return resolveFormationMember(
        snapshot, input, body, assignmentCount, output, [&](std::size_t index) {
            return validCollection(assignments, assignmentCount) ? &assignments[index] : nullptr;
        });
}

extern "C" RgnStatus rgnSteeringResolveAssignedFormationMember(const RgnAvoidanceSnapshot* snapshot,
                                                               const RgnFormationInput* input,
                                                               uint64_t body,
                                                               const RgnFormationSlot* slot,
                                                               uint64_t assignmentCount,
                                                               RgnSteeringTargetReport* output) {
    return resolveFormationMember(
        snapshot, input, body, assignmentCount, output, [slot](std::size_t) { return slot; });
}

extern "C" RgnStatus rgnSteeringPredictLead(const RgnSteeringTarget* observed,
                                            const RgnSteeringEpoch* when,
                                            const RgnSteeringLead* lead,
                                            const RgnSteeringPredictionSettings* limits,
                                            uint64_t maximumWork,
                                            RgnSteeringLeadReport* output) {
    return resolveTarget(output, maximumWork, [&](auto& report, auto& work) {
        if (!observed || !when || !lead || !limits || !validMotion(observed->motion))
            return SteeringStatus::invalidInput;
        std::optional<SteeringTargetMotion> storage;
        const auto result = predictSteeringLead(target(*observed, storage),
                                                epoch(*when),
                                                leadPrediction(*lead),
                                                predictionSettings(*limits),
                                                work);
        if (const auto& value = result.prediction) {
            report.position = wire(value->position);
            report.velocity = wire(value->velocity);
            report.anticipation = value->anticipation;
        }
        return result.status;
    });
}

extern "C" RgnStatus rgnSteeringPredictInterception(const RgnVec3* observer,
                                                    const RgnSteeringTarget* observed,
                                                    const RgnSteeringEpoch* when,
                                                    double maximumSpeed,
                                                    double horizon,
                                                    uint64_t maximumWork,
                                                    RgnSteeringInterceptionReport* output) {
    return resolveTarget(output, maximumWork, [&](auto& report, auto& work) {
        if (!observer || !observed || !validMotion(observed->motion))
            return SteeringStatus::invalidInput;
        std::optional<SteeringTargetMotion> storage;
        const auto result =
            predictSteeringInterception(vector(*observer),
                                        target(*observed, storage),
                                        when ? std::optional{epoch(*when)} : std::nullopt,
                                        maximumSpeed,
                                        horizon,
                                        work);
        if (const auto& value = result.interception) {
            report.position = wire(value->position);
            report.duration = value->duration;
        }
        return result.status;
    });
}

extern "C" RgnStatus rgnSteeringResolveOffset(const RgnSteeringFrame* frame,
                                              const RgnVec3* offset,
                                              const RgnSteeringEpoch* expected,
                                              uint64_t maximumWork,
                                              RgnSteeringTargetReport* output) {
    return resolveTarget(output, maximumWork, [&](auto& report, auto& work) {
        if (!frame || !offset || !expected)
            return SteeringStatus::invalidInput;
        const auto result = resolveSteeringOffset(
            frameObservation(*frame), vector(*offset), epoch(*expected), work);
        return storeTarget(report, result.status, result.target);
    });
}

extern "C" RgnStatus rgnSteeringResolvePose(const RgnSteeringFrame* frame,
                                            const RgnSteeringLocalPose* pose,
                                            const RgnSteeringEpoch* expected,
                                            uint64_t maximumWork,
                                            RgnSteeringPoseReport* output) {
    return resolveTarget(output, maximumWork, [&](auto& report, auto& work) {
        if (!frame || !pose || !expected)
            return SteeringStatus::invalidInput;
        const auto result =
            resolveSteeringPose(frameObservation(*frame),
                                {vector(pose->offset), vector(pose->forward), vector(pose->upHint)},
                                epoch(*expected),
                                work);
        if (const auto& value = result.target) {
            report.translation = wireTarget(value->translation);
            const auto& attitude = value->attitude;
            report.forward = wire(attitude.forward);
            report.angularVelocity = wire(attitude.angularVelocity);
            report.epoch = wireEpoch(attitude.epoch);
            if (attitude.upHint) {
                report.hasUpHint = 1;
                report.upHint = wire(*attitude.upHint);
            }
        }
        return result.status;
    });
}

extern "C" RgnStatus rgnSteeringResolveTrail(const RgnSteeringTrailInput* input,
                                             const RgnSteeringTrailSample* samples,
                                             uint64_t count,
                                             RgnSteeringTargetReport* output) {
    return resolveTarget(output, input ? input->limits.work : 0, [&](auto& report, auto& work) {
        if (!input)
            return SteeringStatus::invalidInput;
        return withCollection<SteeringTrailSample>(
            samples,
            count,
            input->limits,
            report.diagnostics,
            work,
            SteeringStatus::trailSampleLimit,
            [](const RgnSteeringTrailSample& sample) {
                return SteeringTrailSample{vector(sample.position), sample.time};
            },
            [&](std::span<const SteeringTrailSample> converted) {
                const auto result = resolveSteeringTrail({converted,
                                                          revision(input->frame),
                                                          revision(input->observation),
                                                          input->advanceSpeed},
                                                         epoch(input->expected),
                                                         {input->distanceBehind,
                                                          input->maximumAge,
                                                          input->maximumSegmentLength,
                                                          input->limits.maximumEntries},
                                                         work);
                return storeTarget(report, result.status, result.target);
            });
    });
}

extern "C" RgnStatus rgnSteeringResolveRegion(const RgnSteeringRegionInput* input,
                                              const RgnVec3* candidates,
                                              uint64_t count,
                                              RgnSteeringTargetReport* output) {
    return resolveTarget(output, input ? input->limits.work : 0, [&](auto& report, auto& work) {
        if (!input || input->reserved || input->relation > rgnSteeringRegionOutside)
            return SteeringStatus::invalidInput;
        const auto relation = input->relation == rgnSteeringRegionInside ? PointRelation::inside
                                                                         : PointRelation::outside;
        const auto resolve = [&](std::span<const Vec3> points) {
            const auto result = resolveSteeringRegion({vector(input->position),
                                                       relation,
                                                       points,
                                                       epoch(input->epoch),
                                                       revision(input->observation)},
                                                      vector(input->observedPosition),
                                                      epoch(input->expected),
                                                      work);
            return storeTarget(report, result.status, result.target);
        };
        if (relation == PointRelation::inside)
            return resolve({});
        return withCollection<Vec3>(candidates,
                                    count,
                                    input->limits,
                                    report.diagnostics,
                                    work,
                                    SteeringStatus::termLimit,
                                    vector,
                                    resolve);
    });
}

extern "C" RgnStatus rgnSteeringProposeWander(const RgnSteeringWanderInput* input,
                                              RgnSteeringWanderReport* output) {
    return resolveTarget(output, input ? input->work : 0, [&](auto& report, auto& work) {
        if (!input)
            return SteeringStatus::invalidInput;
        const auto result = proposeSteeringWander(vector(input->previousHeading),
                                                  optionalVector(input->planeNormal),
                                                  {input->speed, input->maximumTurn},
                                                  {input->sample.seed, input->sample.offset},
                                                  work);
        report.nextOffset = result.nextOffset;
        if (result.target)
            report.target = {wire(result.target->direction), result.target->speed};
        return result.status;
    });
}

extern "C" RgnStatus rgnSteeringSelectRandomPoint(const RgnSteeringDestinationInput* input,
                                                  const RgnVec3* points,
                                                  uint64_t count,
                                                  RgnSteeringRandomPointReport* output) {
    return resolveTarget(output, input ? input->limits.work : 0, [&](auto& report, auto& work) {
        if (!input)
            return SteeringStatus::invalidInput;
        report.nextOffset = input->sample.offset;
        return withCollection<Vec3>(
            points,
            count,
            input->limits,
            report.diagnostics,
            work,
            SteeringStatus::termLimit,
            vector,
            [&](std::span<const Vec3> converted) {
                const auto result = selectSteeringRandomPoint(
                    {converted, epoch(input->epoch), revision(input->observation)},
                    epoch(input->expected),
                    {input->sample.seed, input->sample.offset},
                    work);
                report.nextOffset = result.nextOffset;
                if (result.target) {
                    report.target = wireTarget(result.target->observation);
                    report.index = result.target->index;
                }
                return result.status;
            });
    });
}
