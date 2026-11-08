// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include <rgn/support/quota_resource.h>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
RgnSteeringOwnedTarget wireTarget(const SteeringTargetObservation& target) noexcept {
    RgnSteeringOwnedTarget result{};
    result.position = wire(target.position);
    if (const auto& motion = target.motion) {
        result.hasMotion = 1;
        result.motion = {wire(motion->velocity),
                         wireRevision(motion->frame),
                         wireRevision(motion->observation),
                         motion->sampledAt,
                         motion->validUntil,
                         motion->timeModel == SteeringTargetTimeModel::linear
                             ? rgnSteeringLinearTarget
                             : rgnSteeringInstantaneousTarget,
                         0};
    }
    return result;
}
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

template <class Value, class Wire, class Convert, class Resolve>
SteeringStatus withCollection(const Wire* data,
                              std::size_t count,
                              const RgnSteeringTargetLimits& limits,
                              RgnSteeringTargetDiagnostics& diagnostics,
                              WorkBudget& work,
                              SteeringStatus entryLimit,
                              Convert&& convert,
                              Resolve&& resolve) noexcept {
    if ((count && !data)
        || count > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())
                       / sizeof(Wire))
        return SteeringStatus::invalidInput;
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
            values.push_back(convert(data[index]));
        diagnostics.conversionPeakBytes = quota.peak();
        return resolve(std::span<const Value>{values});
    } catch (const std::bad_alloc&) {
        return quota.exhausted() ? SteeringStatus::memoryLimit : SteeringStatus::allocationFailure;
    } catch (...) {
        return SteeringStatus::invalidInput;
    }
}

SteeringStatus storeTarget(RgnSteeringTargetReport& report,
                           SteeringStatus status,
                           const std::optional<SteeringTargetObservation>& result) noexcept {
    if (result)
        report.target = wireTarget(*result);
    return status;
}
} // namespace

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
