// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "steering_wire.h"
#include "steering_recipe.h"
#include "steering_program.h"
#include "steering_registry.h"
#include "../motion/steering/standalone.h"
#include <rgn/support/quota_resource.h>
#include <array>
#include <cmath>
#include <limits>

namespace rgn_java::steering_wire {
using namespace rgn;
using namespace rgn_java;

RgnRevision wireRevision(SourceRevision value) noexcept {
    return {value.identity, value.revision};
}
RgnSteeringEpoch wireEpoch(const SteeringEpoch& value) noexcept {
    return {wireRevision(value.frame), value.time};
}
SteeringEpoch epoch(const RgnSteeringEpoch& value) noexcept {
    return {revision(value.frame), value.time};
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
RgnSteeringKey wireBuiltinKey(std::string_view key) noexcept {
    return {key.data(), key.size()};
}
RgnSteeringPlaneCorrection wirePlaneCorrection(const SteeringPlaneRequest& plane) noexcept {
    const auto& target = plane.target;
    return {wireBuiltinKey(plane.strategy),
            wire(target.origin),
            wire(target.normal),
            target.signedDistance,
            wireEpoch(target.epoch)};
}
std::optional<RgnSteeringDrive> wireVelocityDrive(const SteeringDriveRequest& drive) noexcept {
    const auto* velocity = std::get_if<SteeringVelocityTarget>(&drive.target);
    if (!velocity || drive.strategy != steeringAlgorithms::moveVelocity)
        return {};
    RgnSteeringDrive result{};
    result.strategy = wireBuiltinKey(drive.strategy);
    result.epoch = wireEpoch(drive.epoch);
    result.kind = rgnSteeringDriveVelocity;
    result.value.velocity = wire(velocity->velocity);
    return result;
}
std::optional<Vec3> optionalVector(const RgnVec3* value) noexcept {
    return value ? std::optional{vector(*value)} : std::nullopt;
}
std::optional<double> optionalScalar(const double* value) noexcept {
    return value ? std::optional{*value} : std::nullopt;
}
std::optional<std::string_view> optionalKey(RgnSteeringKey value) noexcept {
    return value.data ? std::optional{std::string_view(value.data, value.bytes)} : std::nullopt;
}
SteeringStatus checkKey(RgnSteeringKey key,
                        const RgnSteeringInput& input,
                        WorkBudget& work,
                        bool required) noexcept {
    if (!key.data || !key.bytes)
        return !required && !key.data && !key.bytes ? SteeringStatus::ready
                                                    : SteeringStatus::invalidInput;
    if (key.bytes > input.maximumKeyBytes
        || key.bytes > static_cast<uint64_t>(std::numeric_limits<std::ptrdiff_t>::max()))
        return SteeringStatus::invalidInput;
    return work.consume(key.bytes) ? SteeringStatus::ready : SteeringStatus::workLimit;
}
std::string_view keyView(RgnSteeringKey value) noexcept {
    return {value.data, static_cast<std::size_t>(value.bytes)};
}
bool validMotion(const RgnSteeringTargetMotion* value) noexcept {
    return !value || (value->reserved == 0 && value->timeModel <= rgnSteeringInstantaneousTarget);
}
SteeringTargetMotion motion(const RgnSteeringTargetMotion& value) noexcept {
    return {vector(value.velocity),
            revision(value.frame),
            revision(value.observation),
            value.sampledAt,
            value.validUntil,
            value.timeModel == rgnSteeringLinearTarget ? SteeringTargetTimeModel::linear
                                                       : SteeringTargetTimeModel::instantaneous};
}
SteeringTarget target(const RgnSteeringTarget& value,
                      std::optional<SteeringTargetMotion>& storage) noexcept {
    if (value.motion)
        storage = motion(*value.motion);
    return {vector(value.position), storage ? &*storage : nullptr};
}
SteeringPredictionSettings predictionSettings(const RgnSteeringPredictionSettings& value) noexcept {
    return {value.maximumTime, optionalScalar(value.maximumAcceleration)};
}
SteeringLeadPrediction leadPrediction(const RgnSteeringLead& value) noexcept {
    return {vector(value.acceleration), value.anticipation, value.modelUntil};
}
SteeringFrameObservation frameObservation(const RgnSteeringFrame& value) noexcept {
    return {vector(value.origin),
            vector(value.forward),
            vector(value.upHint),
            vector(value.linearVelocity),
            vector(value.angularVelocity),
            epoch(value.epoch),
            revision(value.observation)};
}
SteeringSettings settings(const RgnSteeringInput& value,
                          const RgnSteeringExtendedComposition* extension,
                          const RgnSteeringSpringSettings* spring) noexcept {
    SteeringSettings result{value.maximumSpeed,
                            value.maximumAcceleration,
                            value.arrivalRadius,
                            value.slowingRadius,
                            value.maximumTerms,
                            value.maximumScratchBytes,
                            {},
                            {},
                            {}};
    if (value.fleeDistance)
        result.flee = FleeSettings{*value.fleeDistance};
    if (value.prediction)
        result.prediction = predictionSettings(*value.prediction);
    if (const auto* r = value.range)
        result.range = SteeringRangeSettings{
            r->minimumDistance, r->preferredDistance, r->maximumDistance, r->responseTime};
    if (value.tangentialSpeed)
        result.tangential = SteeringTangentialSettings{*value.tangentialSpeed};
    if (const auto* f = value.facing)
        result.facing =
            SteeringFacingSettings{f->responseTime, f->maximumSpeed, f->maximumAcceleration};
    if (extension) {
        if (extension->planeResponseTime)
            result.plane = SteeringPlaneSettings{*extension->planeResponseTime};
        result.rendezvousResponseTime = optionalScalar(extension->rendezvousResponseTime);
    }
    if (spring)
        result.spring = SteeringSpringSettings{spring->stiffness,
                                               spring->damping,
                                               spring->maximumInterval,
                                               optionalScalar(spring->preferredDistance)};
    return result;
}

RgnStatus reportStatus(SteeringStatus value, RgnSteeringIssue& issue) noexcept {
    switch (value) {
        case SteeringStatus::ready:
            return rgnReady;
        case SteeringStatus::invalidInput:
            issue = rgnSteeringInvalidInput;
            return rgnInvalid;
        case SteeringStatus::invalidSettings:
            issue = rgnSteeringInvalidSettings;
            return rgnInvalid;
        case SteeringStatus::unknownStrategy:
            issue = rgnSteeringUnknownStrategy;
            return rgnUnsupported;
        case SteeringStatus::termLimit:
            issue = rgnSteeringTermLimit;
            return rgnMemoryLimit;
        case SteeringStatus::workLimit:
            return rgnWorkLimit;
        case SteeringStatus::memoryLimit:
            return rgnMemoryLimit;
        case SteeringStatus::allocationFailure:
            return rgnAllocationFailure;
        case SteeringStatus::callbackFailure:
            return rgnCallbackFailure;
        case SteeringStatus::numericRange:
            return rgnNumericRange;
        case SteeringStatus::missingTargetMotion:
            issue = rgnSteeringMissingTargetMotion;
            return rgnMissingData;
        case SteeringStatus::missingFieldSample:
            issue = rgnSteeringMissingFieldSample;
            return rgnMissingData;
        case SteeringStatus::staleTarget:
            issue = rgnSteeringStaleTarget;
            return rgnStale;
        case SteeringStatus::incompatibleFrame:
            issue = rgnSteeringIncompatibleFrame;
            return rgnInvalid;
        case SteeringStatus::incompatibleInterval:
            issue = rgnSteeringIncompatibleInterval;
            return rgnInvalid;
        case SteeringStatus::undefinedDirection:
            issue = rgnSteeringUndefinedDirection;
            return rgnRefused;
        case SteeringStatus::missingPlane:
            issue = rgnSteeringMissingPlane;
            return rgnMissingData;
        case SteeringStatus::missingFacingObservation:
            issue = rgnSteeringMissingFacingObservation;
            return rgnMissingData;
        case SteeringStatus::staleFacing:
            issue = rgnSteeringStaleFacing;
            return rgnStale;
        case SteeringStatus::incompatibleAxis:
            issue = rgnSteeringIncompatibleAxis;
            return rgnInvalid;
        case SteeringStatus::missingDisplacementPrediction:
            issue = rgnSteeringMissingDisplacement;
            return rgnMissingData;
        case SteeringStatus::staleDisplacementPrediction:
            issue = rgnSteeringStaleDisplacement;
            return rgnStale;
        case SteeringStatus::predictionHorizonExceeded:
            issue = rgnSteeringPredictionHorizonExceeded;
            return rgnRefused;
        default:
            issue = rgnSteeringOtherIssue;
            return rgnUnsupported;
    }
}
RgnStatus writePreference(const SteeringEvaluation& result,
                          RgnSteeringReport& output,
                          RgnSteeringExtendedReport* extended) noexcept {
    output.scratchPeakBytes = result.statistics.peakBytes;
    if (result.configuration)
        output.configuration = {result.configuration->identity, result.configuration->revision};
    if (result.epoch) {
        output.epoch = wireEpoch(*result.epoch);
        output.hasEpoch = 1;
    }
    if (result.status == SteeringStatus::ready) {
        if (extended) {
            extended->passiveTranslation = result.passiveTranslation;
            if (result.terminalSpeedLimit) {
                extended->terminalSpeedLimit = *result.terminalSpeedLimit;
                extended->hasTerminalSpeedLimit = 1;
            }
        }
        if (result.velocity) {
            output.velocity = wire(*result.velocity);
            output.hasVelocity = 1;
        }
        if (result.angularVelocity) {
            output.angularVelocity = wire(*result.angularVelocity);
            output.hasAngularVelocity = 1;
        }
    }
    return reportStatus(result.status, output.issue);
}
} // namespace rgn_java::steering_wire

namespace rgn_java::steering {
StandaloneWireLayout standaloneWireLayout() noexcept {
    return {sizeof(RgnSteeringInput),
            sizeof(RgnSteeringEpoch),
            sizeof(double),
            sizeof(RgnSteeringPredictionSettings),
            sizeof(RgnSteeringRangeSettings),
            sizeof(RgnSteeringFacingSettings),
            sizeof(RgnSteeringReport),
            sizeof(RgnSteeringTerm),
            sizeof(RgnSteeringTargetMotion),
            sizeof(RgnSteeringSpringSettings),
            {sizeof(RgnSteeringComposition),
             sizeof(RgnSteeringExtendedComposition),
             sizeof(RgnSteeringExtendedReport),
             sizeof(RgnSteeringSelectionReport),
             sizeof(RgnSteeringSpringRequest),
             sizeof(RgnVec3),
             sizeof(RgnSteeringTarget),
             sizeof(RgnSteeringFacing),
             sizeof(RgnSteeringFacingObservation),
             sizeof(RgnSteeringDisplacement),
             sizeof(RgnSteeringPlaneCorrection),
             sizeof(RgnSteeringDrive),
             sizeof(RgnSteeringNormalVelocity),
             sizeof(RgnSteeringRadiusProgram),
             sizeof(RgnSteeringEllipse),
             sizeof(RgnSteeringFrame),
             sizeof(RgnSteeringLead),
             sizeof(RgnSteeringAngularVelocity)},
            {sizeof(RgnSteeringSelection),
             sizeof(RgnSteeringGuardSelection),
             sizeof(RgnSteeringCondition),
             sizeof(RgnSteeringGuardNode)}};
}
}

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;

SteeringEvaluation evaluate(const RgnSteeringInput& input,
                            std::span<const SteeringTerm> terms,
                            const SteeringComposition* composition,
                            WorkBudget& work,
                            const RgnSteeringExtendedComposition* extension,
                            const RgnSteeringSpringSettings* spring,
                            const SteeringRegistry* selectedRegistry = nullptr) {
    const auto when = input.epoch ? std::optional{epoch(*input.epoch)} : std::nullopt;
    return rgn_java::steering::evaluateStandalone(settings(input, extension, spring),
                                                  revision(input.configuration),
                                                  state(input.observed),
                                                  input.interval,
                                                  when,
                                                  terms,
                                                  composition,
                                                  work,
                                                  selectedRegistry);
}

template <class Evaluation>
RgnStatus call(const RgnSteeringInput* input,
               RgnSteeringReport* output,
               Evaluation&& run,
               RgnSteeringExtendedReport* extended = nullptr) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!input || !valid(input->observed) || !input->configuration.identity
        || !input->configuration.revision || !std::isfinite(input->interval)
        || input->interval <= 0)
        return reportStatus(SteeringStatus::invalidInput, output->issue);
    WorkBudget work(input->work);
    QuotaResource conversion(input->maximumConversionBytes, *std::pmr::new_delete_resource());
    struct ReportResources {
        RgnSteeringReport& output;
        WorkBudget& work;
        QuotaResource& conversion;
        ~ReportResources() {
            output.work = work.used();
            output.conversionPeakBytes = conversion.peak();
        }
    } reportResources{*output, work, conversion};
    try {
        const auto result = run(*input, work, conversion);
        return writePreference(result, *output, extended);
    } catch (const std::bad_alloc&) {
        return conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}

SteeringEvaluation evaluateTerms(const RgnSteeringInput& input,
                                 const RgnSteeringTerm* terms,
                                 std::size_t count,
                                 WorkBudget& work,
                                 QuotaResource& conversion,
                                 const RgnSteeringSpringSettings* spring,
                                 const SteeringRegistry* registry = nullptr) {
    if ((count && !terms)
        || count > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())
                       / sizeof(RgnSteeringTerm))
        return {SteeringStatus::invalidInput, {}};
    if (count > input.maximumTerms)
        return {SteeringStatus::termLimit, {}};
    if (!rgn_java::steering::weightedTermsFit(count, input.maximumConversionBytes))
        return {SteeringStatus::memoryLimit, {}};
    if (!work.consume(count))
        return {SteeringStatus::workLimit, {}};
    // O(N) preflight and conversion for N terms, O(N + M) live bytes for
    // terms and M moving targets. Key bytes stay borrowed; charge their
    // lengths before passing them to the registry. Kernel scratch is separate.
    std::size_t motionCount = 0;
    for (std::size_t index = 0; index < count; ++index) {
        const auto& term = terms[index];
        const auto status = checkKey(term.strategy, input, work, true);
        if (status != SteeringStatus::ready)
            return {status, {}};
        if (!validMotion(term.target.motion))
            return {SteeringStatus::invalidInput, {}};
        motionCount += term.target.motion != nullptr;
    }
    if (!rgn_java::steering::weightedMotionsFit(count, motionCount, input.maximumConversionBytes))
        return {SteeringStatus::memoryLimit, {}};
    std::pmr::vector<SteeringTerm> converted(&conversion);
    std::pmr::vector<SteeringTargetMotion> motions(&conversion);
    converted.reserve(count);
    motions.reserve(motionCount);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& term = terms[index];
        if (term.target.motion)
            motions.push_back(motion(*term.target.motion));
        converted.push_back({keyView(term.strategy),
                             vector(term.target.position),
                             term.weight,
                             term.target.motion ? &motions.back() : nullptr});
    }
    return evaluate(input, converted, nullptr, work, nullptr, spring, registry);
}

SteeringFacingObservation facingObservation(const RgnSteeringFacingObservation& value) noexcept {
    return {vector(value.forward),
            vector(value.angularVelocity),
            epoch(value.epoch),
            optionalVector(value.upHint)};
}

std::optional<SteeringDriveTarget> driveTarget(const RgnSteeringDrive& drive) noexcept {
    if (drive.reserved)
        return {};
    const auto& value = drive.value;
    switch (drive.kind) {
        case rgnSteeringDriveDirection:
            return SteeringDirectionTarget{vector(value.direction.direction),
                                           value.direction.speed};
        case rgnSteeringDriveVelocity:
            return SteeringVelocityTarget{vector(value.velocity)};
        case rgnSteeringDriveDirectedAcceleration:
            return SteeringDirectedAccelerationTarget{vector(value.directedAcceleration.direction),
                                                      value.directedAcceleration.magnitude};
        case rgnSteeringDriveAcceleration:
            return SteeringAccelerationTarget{vector(value.acceleration)};
        case rgnSteeringDriveBrake:
            return SteeringBrakeTarget{value.deceleration};
        case rgnSteeringDriveCoast:
            return SteeringCoastTarget{};
        default:
            return {};
    }
}

SteeringStatus extendComposition(SteeringComposition& composition,
                                 CompositionStorage& storage,
                                 const RgnSteeringExtendedComposition& extension,
                                 const RgnSteeringInput& input,
                                 WorkBudget& work) noexcept {
    for (const auto key : {extension.linear,
                           extension.normal ? extension.normal->strategy : RgnSteeringKey{},
                           extension.drive ? extension.drive->strategy : RgnSteeringKey{}}) {
        const auto status = checkKey(key, input, work, false);
        if (status != SteeringStatus::ready)
            return status;
    }
    if ((extension.normal && !extension.normal->strategy.data)
        || (extension.drive && !extension.drive->strategy.data)
        || ((extension.attitudeTarget || extension.angularVelocityTarget) && !composition.facing))
        return SteeringStatus::invalidInput;
    composition.linear = optionalKey(extension.linear);
    if (const auto* normal = extension.normal) {
        composition.normal = SteeringPlaneRequest{keyView(normal->strategy),
                                                  {vector(normal->origin),
                                                   vector(normal->normal),
                                                   normal->signedDistance,
                                                   epoch(normal->epoch)}};
    }
    if (const auto* drive = extension.drive) {
        const auto requested = driveTarget(*drive);
        if (!requested)
            return SteeringStatus::invalidInput;
        composition.drive =
            SteeringDriveRequest{keyView(drive->strategy), *requested, epoch(drive->epoch)};
    }
    if (const auto* normal = extension.normalVelocity) {
        composition.normalVelocity = SteeringNormalVelocityTarget{
            vector(normal->normal), normal->signedSpeed, epoch(normal->epoch)};
    }
    composition.terminalSpeedLimit = optionalScalar(extension.terminalSpeedLimit);
    composition.linearPlaneNormal = optionalVector(extension.linearPlaneNormal);
    if (const auto* radius = extension.radiusProgram) {
        composition.radiusProgram = SteeringRadiusProgram{
            epoch(radius->begin), radius->endTime, radius->initialRadius, radius->finalRadius};
    }
    if (const auto* ellipse = extension.ellipse) {
        composition.ellipse = SteeringEllipse{
            vector(ellipse->firstAxis), ellipse->firstRadius, ellipse->secondRadius};
    }
    if (const auto* frame = extension.orbitFrame) {
        storage.orbitFrame = frameObservation(*frame);
        composition.orbitFrame = &*storage.orbitFrame;
    }
    if (extension.lead)
        composition.lead = leadPrediction(*extension.lead);
    if (const auto* attitude = extension.attitudeTarget) {
        storage.attitude = facingObservation(*attitude);
        composition.facing->attitudeTarget = &*storage.attitude;
    }
    if (const auto* angular = extension.angularVelocityTarget) {
        storage.angularVelocity =
            SteeringAngularVelocityTarget{vector(angular->velocity), epoch(angular->epoch)};
        composition.facing->angularVelocityTarget = &*storage.angularVelocity;
    }
    return SteeringStatus::ready;
}

} // namespace

SteeringStatus
rgn_java::steering_wire::decodeComposition(const RgnSteeringInput& input,
                                           const RgnSteeringComposition* value,
                                           const RgnSteeringExtendedComposition* extension,
                                           WorkBudget& work,
                                           CompositionStorage& storage,
                                           SteeringComposition& composition) noexcept {
    if (!value || !validMotion(value->target.motion)
        || (value->facing && value->facing->target && !validMotion(value->facing->target->motion)))
        return SteeringStatus::invalidInput;
    const auto radial = checkKey(value->radial, input, work, false);
    if (radial != SteeringStatus::ready)
        return radial;
    const auto tangential = checkKey(value->tangential, input, work, false);
    if (tangential != SteeringStatus::ready)
        return tangential;
    // A bounded set of axes uses O(1) conversion time and stack storage.
    // The key contents remain borrowed and charged under the same work grant.

    composition = SteeringComposition{target(value->target, storage.targetMotion)};
    composition.radial = optionalKey(value->radial);
    composition.tangential = optionalKey(value->tangential);
    composition.tangentNormal = optionalVector(value->tangentNormal);
    if (const auto* facing = value->facing) {
        const auto status = checkKey(facing->strategy, input, work, true);
        if (status != SteeringStatus::ready)
            return status;
        if (const auto* observed = facing->observed)
            storage.observed = facingObservation(*observed);
        if (const auto* forecast = facing->prediction)
            storage.prediction = {
                vector(forecast->displacement), forecast->horizon, epoch(forecast->epoch)};
        composition.facing = SteeringFacingRequest{
            keyView(facing->strategy),
            storage.observed ? &*storage.observed : nullptr,
            optionalVector(facing->planeNormal),
            optionalVector(facing->reversalAxis),
            facing->target ? std::optional{target(*facing->target, storage.facingMotion)}
                           : std::nullopt,
            storage.prediction ? &*storage.prediction : nullptr};
    }
    if (extension) {
        const auto status = extendComposition(composition, storage, *extension, input, work);
        if (status != SteeringStatus::ready)
            return status;
    }
    return SteeringStatus::ready;
}

namespace {
SteeringEvaluation evaluateComposition(const RgnSteeringInput& input,
                                       const RgnSteeringComposition* value,
                                       WorkBudget& work,
                                       const RgnSteeringExtendedComposition* extension = nullptr,
                                       const RgnSteeringSpringSettings* spring = nullptr,
                                       const SteeringRegistry* registry = nullptr) {
    CompositionStorage storage;
    SteeringComposition composition{};
    const auto status = decodeComposition(input, value, extension, work, storage, composition);
    if (status != SteeringStatus::ready)
        return {status, {}};
    return evaluate(input, {}, &composition, work, extension, spring, registry);
}
} // namespace

namespace {
std::optional<SteeringCondition> readCondition(const RgnSteeringCondition& wire) noexcept {
    SteeringSupportCondition support;
    switch (wire.support) {
        case rgnSteeringSupportAny:
            support = SteeringSupportCondition::any;
            break;
        case rgnSteeringSupportPresent:
            support = SteeringSupportCondition::present;
            break;
        case rgnSteeringSupportAbsent:
            support = SteeringSupportCondition::absent;
            break;
        default:
            return {};
    }
    if (wire.hasMaximumSpeed > 1)
        return {};
    return SteeringCondition{
        support, wire.hasMaximumSpeed ? std::optional{wire.maximumSpeed} : std::nullopt};
}

SteeringBranchSelection selectSimple(const RgnSteeringInput& input,
                                     const RgnSteeringSelection& selection,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& conversion) {
    if (!selection.choices || !selection.choiceCount
        || selection.conditionCount != selection.choiceCount - 1
        || (selection.conditionCount && !selection.conditions)
        || selection.choiceCount > PTRDIFF_MAX / sizeof(RgnSteeringExtendedComposition)
        || selection.conditionCount > PTRDIFF_MAX / sizeof(RgnSteeringCondition))
        return {SteeringStatus::invalidInput, {}};
    const auto count = selection.conditionCount;
    if (count > selection.maximumConditions)
        return {SteeringStatus::termLimit, {}};
    if (count > input.maximumConversionBytes / sizeof(SteeringCondition))
        return {SteeringStatus::memoryLimit, {}};
    if (!work.consume(count))
        return {SteeringStatus::workLimit, {}};
    // Convert N fixed descriptors in O(N) work and quota-backed bytes.
    // Composition decoding borrows only the selected payload and is charged separately.
    std::pmr::vector<SteeringCondition> conditions(&conversion);
    conditions.reserve(count);
    for (const auto& wire : std::span{selection.conditions, count}) {
        const auto condition = readCondition(wire);
        if (!condition)
            return {SteeringStatus::invalidInput, {}};
        conditions.push_back(*condition);
    }
    return selectSteeringBranch(
        conditions, selection.maximumConditions, state(input.observed), work);
}

SteeringBranchSelection selectGuards(const RgnSteeringInput& input,
                                     const RgnSteeringGuardSelection& selection,
                                     WorkBudget& work,
                                     std::pmr::memory_resource& conversion) {
    const auto count = selection.nodeCount;
    if (!selection.choices || !selection.choiceCount || (count && !selection.nodes)
        || selection.choiceCount > PTRDIFF_MAX / sizeof(RgnSteeringExtendedComposition)
        || count > PTRDIFF_MAX / sizeof(RgnSteeringGuardNode))
        return {SteeringStatus::invalidInput, {}};
    const auto conditions = selection.choiceCount - 1;
    if (count > selection.maximumNodes || conditions > selection.maximumConditions)
        return {SteeringStatus::termLimit, {}};
    if (count > input.maximumConversionBytes / sizeof(SteeringGuardNode))
        return {SteeringStatus::memoryLimit, {}};
    std::pmr::vector<SteeringGuardNode> nodes(&conversion);
    const auto status =
        readGuardNodes({selection.nodes, static_cast<std::size_t>(count)}, nodes, work);
    if (status != SteeringStatus::ready)
        return {status, {}};
    return selectSteeringBranch({nodes, selection.maximumNodes, selection.maximumDepth},
                                conditions,
                                selection.maximumConditions,
                                state(input.observed),
                                work);
}
} // namespace

namespace rgn_java::steering_wire {
bool matchingResponseSettings(const RgnSteeringExtendedComposition& composition,
                              const SteeringSettings& settings) noexcept {
    return (!composition.planeResponseTime
            || (settings.plane && *composition.planeResponseTime == settings.plane->responseTime))
           && (!composition.rendezvousResponseTime
               || (settings.rendezvousResponseTime
                   && *composition.rendezvousResponseTime == *settings.rendezvousResponseTime));
}

SteeringStatus readGuardNodes(std::span<const RgnSteeringGuardNode> input,
                              std::pmr::vector<SteeringGuardNode>& nodes,
                              WorkBudget& work) {
    const auto count = input.size();
    if (!work.consume(count))
        return SteeringStatus::workLimit;
    nodes.clear();
    constexpr std::array kinds{SteeringGuardKind::predicate,
                               SteeringGuardKind::all,
                               SteeringGuardKind::any,
                               SteeringGuardKind::negate};
    // O(N) conversion work and quota-backed temporary bytes for N wire
    // nodes. The validated kernel walk needs no separate evaluation scratch.
    nodes.reserve(count);
    for (const auto& wire : input) {
        const auto condition = readCondition(wire.predicate);
        if (wire.reserved || wire.kind >= kinds.size() || !condition || wire.parent >= count
            || wire.end > count)
            return SteeringStatus::invalidInput;
        nodes.push_back({kinds[wire.kind],
                         static_cast<std::size_t>(wire.parent),
                         static_cast<std::size_t>(wire.end),
                         *condition});
    }
    return SteeringStatus::ready;
}
} // namespace rgn_java::steering_wire

SteeringBranchSelection
rgn_java::steering_wire::selectComposition(const RgnSteeringInput& input,
                                           Selection selection,
                                           WorkBudget& work,
                                           std::pmr::memory_resource& conversion) {
    if (bool(selection.simple) == bool(selection.guards))
        return {SteeringStatus::invalidInput, {}};
    return selection.guards ? selectGuards(input, *selection.guards, work, conversion)
                            : selectSimple(input, *selection.simple, work, conversion);
}

extern "C" RgnStatus rgnSteeringEvaluate(const RgnSteeringInput* input,
                                         const RgnSteeringTerm* terms,
                                         uint64_t termCount,
                                         RgnSteeringReport* output) {
    return rgnSteeringEvaluateWithSpring(input, terms, termCount, nullptr, output);
}

extern "C" RgnStatus rgnSteeringEvaluateWithSpring(const RgnSteeringInput* input,
                                                   const RgnSteeringTerm* terms,
                                                   uint64_t termCount,
                                                   const RgnSteeringSpringSettings* spring,
                                                   RgnSteeringReport* output) {
    return call(input, output, [&](const auto& value, auto& work, auto& conversion) {
        return evaluateTerms(value, terms, termCount, work, conversion, spring);
    });
}

extern "C" RgnStatus rgnSteeringCompose(const RgnSteeringInput* input,
                                        const RgnSteeringComposition* composition,
                                        RgnSteeringReport* output) {
    return call(input, output, [&](const auto& value, auto& work, auto&) {
        return evaluateComposition(value, composition, work);
    });
}

extern "C" RgnStatus rgnSteeringComposeExtended(const RgnSteeringInput* input,
                                                const RgnSteeringExtendedComposition* composition,
                                                RgnSteeringExtendedReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return call(
        input,
        &output->preference,
        [&](const auto& value, auto& work, auto&) {
            return evaluateComposition(
                value, composition ? &composition->axes : nullptr, work, composition);
        },
        output);
}

namespace {
RgnStatus composeSelection(const RgnSteeringInput* input,
                           Selection selection,
                           RgnSteeringSelectionReport* output,
                           const RgnSteeringSpringSettings* spring = nullptr,
                           const RgnSteeringExtendedComposition* direct = nullptr) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return call(
        input,
        &output->selected.preference,
        [&](const auto& value, auto& work, auto& conversion) -> SteeringEvaluation {
            if (direct)
                return evaluateComposition(value, &direct->axes, work, direct, spring);
            const auto chosen = selectComposition(value, selection, work, conversion);
            if (!chosen.branch)
                return {chosen.status, {}};
            output->branch = *chosen.branch;
            output->hasBranch = 1;
            const auto& composition = selection.choices()[*chosen.branch];
            return evaluateComposition(value, &composition.axes, work, &composition, spring);
        },
        &output->selected);
}
} // namespace

extern "C" RgnStatus rgnSteeringComposeSelection(const RgnSteeringInput* input,
                                                 const RgnSteeringSelection* selection,
                                                 RgnSteeringSelectionReport* output) {
    return composeSelection(input, {selection}, output);
}

extern "C" RgnStatus rgnSteeringComposeGuardSelection(const RgnSteeringInput* input,
                                                      const RgnSteeringGuardSelection* selection,
                                                      RgnSteeringSelectionReport* output) {
    return composeSelection(input, {.guards = selection}, output);
}

extern "C" RgnStatus rgnSteeringComposeWithSpring(const RgnSteeringInput* input,
                                                  const RgnSteeringSpringRequest* request,
                                                  RgnSteeringSelectionReport* output) {
    if (!output)
        return rgnInvalid;
    if (!request || !validSpringIntent(*request)) {
        *output = {};
        return reportStatus(SteeringStatus::invalidInput, output->selected.preference.issue);
    }
    return composeSelection(input,
                            {request->selection, request->guards},
                            output,
                            &request->settings,
                            request->composition);
}

extern "C" RgnStatus rgnSteeringRecipeCompose(const RgnSteeringRecipe* handle,
                                              const RgnSteeringInput* input,
                                              const RgnSteeringExtendedComposition* observations,
                                              const RgnSteeringSpringSettings* spring,
                                              RgnSteeringExtendedReport* output) {
    return rgnSteeringRegistryComposeRecipe(nullptr, handle, input, observations, spring, output);
}

extern "C" RgnStatus
rgnSteeringRegistryComposeRecipe(const RgnSteeringRegistry* registryHandle,
                                 const RgnSteeringRecipe* handle,
                                 const RgnSteeringInput* input,
                                 const RgnSteeringExtendedComposition* observations,
                                 const RgnSteeringSpringSettings* spring,
                                 RgnSteeringExtendedReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringRecipe* recipe{};
    if (const auto status = borrowRecipe(handle, recipe); status != rgnReady)
        return status;
    const SteeringRegistry* registry{};
    if (registryHandle)
        if (const auto status = borrowRegistry(registryHandle, registry); status != rgnReady)
            return status;
    const CallGuard guard;
    return call(
        input,
        &output->preference,
        [&](const auto& value, auto& work, auto&) {
            const auto bound = bindRecipe(*recipe, value, observations, work);
            if (!bound.composition)
                return SteeringEvaluation{bound.status, {}};
            const auto composition = bound.composition->view();
            return evaluate(value, {}, &composition, work, observations, spring, registry);
        },
        output);
}

namespace {
RgnStatus composeProgram(const RgnSteeringProgram* handle,
                         const RgnSteeringInput* input,
                         ProgramSource observations,
                         const RgnSteeringSpringSettings* spring,
                         RgnSteeringSelectionReport* output,
                         const SteeringRegistry* registry = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    if (!observations || !observations.callable() || !observations.validCount())
        return rgnInvalid;
    const CallGuard guard;
    return call(
        input,
        &output->selected.preference,
        [&](const auto& value, auto& work, auto&) -> SteeringEvaluation {
            ProgramObservations source(value, observations);
            auto bound = program->bind(SteeringProgramQuery{observations.choices(*program), source},
                                       state(value.observed),
                                       work);
            if (bound.branch) {
                output->branch = *bound.branch;
                output->hasBranch = 1;
            }
            if (!bound.composition)
                return SteeringEvaluation{bound.status, {}};
            const auto composition = bound.composition->view();
            auto result =
                evaluate(value, {}, &composition, work, &source.current(), spring, registry);
            result.branch = bound.branch;
            result.statistics.work += bound.work;
            return result;
        },
        &output->selected);
}

}
extern "C" RgnStatus rgnSteeringProgramCompose(const RgnSteeringProgram* handle,
                                               const RgnSteeringInput* input,
                                               const RgnSteeringProgramObservations* observations,
                                               const RgnSteeringSpringSettings* spring,
                                               RgnSteeringSelectionReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return composeProgram(handle, input, observations, spring, output);
}
extern "C" RgnStatus rgnSteeringProgramComposeSource(const RgnSteeringProgram* handle,
                                                     const RgnSteeringInput* input,
                                                     const RgnSteeringDataSource* observations,
                                                     const RgnSteeringSpringSettings* spring,
                                                     RgnSteeringSelectionReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    return composeProgram(handle, input, observations, spring, output);
}

extern "C" RgnStatus rgnSteeringRegistryEvaluate(const RgnSteeringRegistry* handle,
                                                 const RgnSteeringInput* input,
                                                 const RgnSteeringTerm* terms,
                                                 uint64_t count,
                                                 const RgnSteeringSpringSettings* spring,
                                                 RgnSteeringReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringRegistry* registry{};
    if (const auto status = borrowRegistry(handle, registry); status != rgnReady)
        return status;
    const CallGuard guard;
    return call(input, output, [&](const auto& value, auto& work, auto& conversion) {
        return evaluateTerms(value, terms, count, work, conversion, spring, registry);
    });
}

extern "C" RgnStatus rgnSteeringRegistryCompose(const RgnSteeringRegistry* handle,
                                                const RgnSteeringInput* input,
                                                const RgnSteeringExtendedComposition* composition,
                                                const RgnSteeringSpringSettings* spring,
                                                RgnSteeringExtendedReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringRegistry* registry{};
    if (const auto status = borrowRegistry(handle, registry); status != rgnReady)
        return status;
    const CallGuard guard;
    return call(
        input,
        &output->preference,
        [&](const auto& value, auto& work, auto&) {
            return evaluateComposition(value,
                                       composition ? &composition->axes : nullptr,
                                       work,
                                       composition,
                                       spring,
                                       registry);
        },
        output);
}

extern "C" RgnStatus rgnSteeringRegistryComposeProgram(const RgnSteeringRegistry* handle,
                                                       const RgnSteeringProgram* program,
                                                       const RgnSteeringInput* input,
                                                       const RgnSteeringDataSource* observations,
                                                       const RgnSteeringSpringSettings* spring,
                                                       RgnSteeringSelectionReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringRegistry* registry{};
    if (const auto status = borrowRegistry(handle, registry); status != rgnReady)
        return status;
    return composeProgram(program, input, observations, spring, output, registry);
}
