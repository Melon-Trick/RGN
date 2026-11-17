// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "builtins.h"
#include "detail/frame_observation.h"
#include "detail/target_geometry.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>

namespace rgn {
namespace {
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
struct Failure {
    SteeringStatus status;
};
void require(bool condition, SteeringStatus status) {
    if (!condition)
        throw Failure{status};
}
Vec3 limited(Vec3 value, double maximum) {
    require(value.finite(), SteeringStatus::numericRange);
    const auto length = value.length();
    require(std::isfinite(length), SteeringStatus::numericRange);
    return length > maximum ? value * (maximum / length) : value;
}
bool known(SteeringStatus status) {
    switch (status) {
        case SteeringStatus::ready:
        case SteeringStatus::invalidInput:
        case SteeringStatus::invalidSettings:
        case SteeringStatus::unknownStrategy:
        case SteeringStatus::termLimit:
        case SteeringStatus::workLimit:
        case SteeringStatus::memoryLimit:
        case SteeringStatus::allocationFailure:
        case SteeringStatus::callbackFailure:
        case SteeringStatus::numericRange:
        case SteeringStatus::missingTargetMotion:
        case SteeringStatus::staleTarget:
        case SteeringStatus::incompatibleFrame:
        case SteeringStatus::incompatibleInterval:
        case SteeringStatus::undefinedDirection:
        case SteeringStatus::missingPlane:
        case SteeringStatus::missingFacingObservation:
        case SteeringStatus::staleFacing:
        case SteeringStatus::incompatibleAxis:
        case SteeringStatus::missingDisplacementPrediction:
        case SteeringStatus::staleDisplacementPrediction:
        case SteeringStatus::predictionHorizonExceeded:
        case SteeringStatus::missingRegionCandidate:
        case SteeringStatus::missingFormationTarget:
        case SteeringStatus::noInterception:
        case SteeringStatus::trailSampleLimit:
        case SteeringStatus::discontinuousTrail:
        case SteeringStatus::insufficientTrail:
            return true;
    }
    return false;
}
bool usableAs(SteeringAxis selected, SteeringAxis requested) {
    return selected == requested
           || (requested == SteeringAxis::linear && selected == SteeringAxis::radial);
}
}
bool validSteeringSettings(const SteeringSettings& v) noexcept {
    return nonnegative(v.maximumSpeed) && nonnegative(v.maximumAcceleration)
           && nonnegative(v.arrivalRadius) && std::isfinite(v.slowingRadius)
           && v.slowingRadius > v.arrivalRadius && (!v.flee || nonnegative(v.flee->safeDistance))
           && (!v.prediction || steering_detail::validTargetPredictionSettings(*v.prediction))
           && (!v.range
               || (nonnegative(v.range->minimumDistance)
                   && std::isfinite(v.range->preferredDistance)
                   && std::isfinite(v.range->maximumDistance)
                   && v.range->minimumDistance <= v.range->preferredDistance
                   && v.range->preferredDistance <= v.range->maximumDistance
                   && std::isfinite(v.range->responseTime) && v.range->responseTime > 0))
           && (!v.tangential || std::isfinite(v.tangential->speed))
           && (!v.facing
               || (std::isfinite(v.facing->responseTime) && v.facing->responseTime > 0
                   && nonnegative(v.facing->maximumAngularSpeed)
                   && nonnegative(v.facing->maximumAngularAcceleration)))
           && (!v.plane || (std::isfinite(v.plane->responseTime) && v.plane->responseTime > 0))
           && (!v.rendezvousResponseTime
               || (std::isfinite(*v.rendezvousResponseTime) && *v.rendezvousResponseTime > 0))
           && (!v.spring
               || (std::isfinite(v.spring->stiffness) && v.spring->stiffness > 0
                   && nonnegative(v.spring->damping) && std::isfinite(v.spring->maximumInterval)
                   && v.spring->maximumInterval > 0
                   && (!v.spring->preferredDistance || nonnegative(*v.spring->preferredDistance))));
}
SteeringRegistry::SteeringRegistry() {
    add(std::string(steeringAlgorithms::stop), steering_detail::stop);
    add(std::string(steeringAlgorithms::seek), steering_detail::seek);
    add(std::string(steeringAlgorithms::arrive), steering_detail::arrive);
    add(std::string(steeringAlgorithms::flee),
        steering_detail::flee,
        steering_detail::validateFlee);
    add(std::string(steeringAlgorithms::matchVelocity),
        steering_detail::matchVelocity,
        steering_detail::validateMotion);
    add(std::string(steeringAlgorithms::pursue),
        steering_detail::pursue,
        steering_detail::validatePrediction);
    add(std::string(steeringAlgorithms::intercept),
        steering_detail::intercept,
        steering_detail::validateInterception);
    add(std::string(steeringAlgorithms::leadTarget),
        steering_detail::leadTarget,
        steering_detail::validateLeadTarget);
    add(std::string(steeringAlgorithms::rendezvous),
        steering_detail::rendezvous,
        steering_detail::validateRendezvous);
    add(std::string(steeringAlgorithms::spring),
        steering_detail::spring,
        steering_detail::validateSpring);
    add(std::string(steeringAlgorithms::elasticFollow),
        steering_detail::elasticFollow,
        steering_detail::validateSpring,
        SteeringAxis::radial);
    add(std::string(steeringAlgorithms::evade),
        steering_detail::evade,
        steering_detail::validateEvasion);
    add(std::string(steeringAlgorithms::maintainRange),
        steering_detail::maintainRange,
        steering_detail::validateRange,
        SteeringAxis::radial);
    add(std::string(steeringAlgorithms::maintainBand),
        steering_detail::maintainBand,
        steering_detail::validateRange,
        SteeringAxis::radial);
    add(std::string(steeringAlgorithms::strafe),
        steering_detail::strafe,
        {},
        SteeringAxis::tangential);
    add(std::string(steeringAlgorithms::orbit),
        steering_detail::orbit,
        steering_detail::validateOrbit);
    add(std::string(steeringAlgorithms::ellipticOrbit),
        steering_detail::ellipticOrbit,
        steering_detail::validateEllipticOrbit);
    add(std::string(steeringAlgorithms::faceTarget),
        steering_detail::faceTarget,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::faceVelocity),
        steering_detail::faceVelocity,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::lookAhead),
        steering_detail::lookAhead,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::matchAttitude),
        steering_detail::matchAttitude,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::alignOrientation),
        steering_detail::alignOrientation,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::matchAngularVelocity),
        steering_detail::matchAngularVelocity,
        {},
        SteeringAxis::angular);
    add(std::string(steeringAlgorithms::maintainPlane),
        steering_detail::maintainPlane,
        steering_detail::validatePlane,
        SteeringAxis::normal);
    add(std::string(steeringAlgorithms::moveDirection),
        steering_detail::moveDirection,
        steering_detail::validateDirectionTarget,
        SteeringAxis::drive);
    add(std::string(steeringAlgorithms::moveVelocity),
        steering_detail::moveVelocity,
        steering_detail::validateVelocityTarget,
        SteeringAxis::drive);
    add(std::string(steeringAlgorithms::accelerate),
        steering_detail::accelerate,
        steering_detail::validateDirectedAccelerationTarget,
        SteeringAxis::drive);
    add(std::string(steeringAlgorithms::matchAcceleration),
        steering_detail::matchAcceleration,
        steering_detail::validateAccelerationTarget,
        SteeringAxis::drive);
    add(std::string(steeringAlgorithms::brake),
        steering_detail::brake,
        steering_detail::validateBrakeTarget,
        SteeringAxis::drive);
    functions_.emplace(steeringAlgorithms::coast,
                       Strategy{steering_detail::coast, {}, SteeringAxis::drive, true});
}
bool SteeringRegistry::add(std::string key,
                           SteeringFunction function,
                           SteeringValidation validation,
                           SteeringAxis axis) {
    if (busy_) {
        fault_ = true;
        return false;
    }
    return !key.empty() && function
           && static_cast<unsigned>(axis) <= static_cast<unsigned>(SteeringAxis::drive)
           && functions_
                  .emplace(std::move(key),
                           Strategy{std::move(function), std::move(validation), axis})
                  .second;
}
SteeringStatus SteeringRegistry::Strategy::roleStatus(SteeringAxis requested,
                                                      bool correctsTranslation) const noexcept {
    return usableAs(axis, requested) && !(alwaysPassive && correctsTranslation)
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleAxis;
}
SteeringStatus SteeringRegistry::roleStatus(std::string_view key,
                                            SteeringAxis requested,
                                            bool correctsTranslation) const noexcept {
    const auto found = functions_.find(key);
    return found == functions_.end() ? SteeringStatus::unknownStrategy
                                     : found->second.roleStatus(requested, correctsTranslation);
}
bool SteeringRegistry::contains(std::string_view key, SteeringAxis axis) const noexcept {
    return roleStatus(key, axis, false) == SteeringStatus::ready;
}
SteeringEvaluation SteeringRegistry::evaluate(std::span<const SteeringTerm> terms,
                                              const MovementState& observed,
                                              double interval,
                                              const SteeringSettings& settings,
                                              WorkBudget& work,
                                              std::pmr::memory_resource& upstream,
                                              std::optional<SteeringEpoch> epoch) const noexcept {
    return evaluateImpl(terms, nullptr, observed, interval, settings, work, upstream, epoch);
}
SteeringEvaluation SteeringRegistry::compose(const SteeringComposition& composition,
                                             const MovementState& observed,
                                             double interval,
                                             const SteeringSettings& settings,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& upstream,
                                             std::optional<SteeringEpoch> epoch) const noexcept {
    return evaluateImpl({}, &composition, observed, interval, settings, work, upstream, epoch);
}
SteeringEvaluation
SteeringRegistry::evaluateImpl(std::span<const SteeringTerm> terms,
                               const SteeringComposition* composition,
                               const MovementState& observed,
                               double interval,
                               const SteeringSettings& settings,
                               WorkBudget& work,
                               std::pmr::memory_resource& upstream,
                               std::optional<SteeringEpoch> epoch) const noexcept {
    if (busy_) {
        fault_ = true;
        return {SteeringStatus::invalidInput, {}};
    }
    busy_ = true;
    fault_ = false;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    const auto before = work.used();
    QuotaResource quota(settings.maximumScratchBytes, upstream);
    SteeringEvaluation result{SteeringStatus::ready, {}};
    result.epoch = epoch;
    const auto health = [&] {
        require(!fault_, SteeringStatus::invalidInput);
        require(!work.exhausted(), SteeringStatus::workLimit);
        require(!quota.exhausted(), SteeringStatus::memoryLimit);
        require(!quota.allocationFailed(), SteeringStatus::allocationFailure);
    };
    try {
        std::pmr::monotonic_buffer_resource scratch(&quota);
        WorkContext context{work, scratch};
        health();
        require(validSteeringSettings(settings), SteeringStatus::invalidSettings);
        require(
            !epoch
                || (epoch->frame.identity && epoch->frame.revision && std::isfinite(epoch->time)),
            SteeringStatus::invalidInput);
        require(observed.position.finite() && observed.velocity.finite() && std::isfinite(interval)
                    && interval > 0,
                SteeringStatus::invalidInput);
        const auto speed = observed.velocity.length();
        require(std::isfinite(speed), SteeringStatus::numericRange);
        const auto inputFor = [&](SteeringTarget target) {
            return SteeringInput{observed, target.position, target.motion, epoch, interval};
        };
        const auto validate = [&](std::string_view key,
                                  const SteeringInput& input,
                                  SteeringAxis axis,
                                  double weight = 1.,
                                  bool correctsTranslation = false) -> const Strategy& {
            require(work.consume(1), SteeringStatus::workLimit);
            require(input.target.finite() && nonnegative(weight), SteeringStatus::invalidInput);
            const auto found = functions_.find(key);
            require(found != functions_.end(), SteeringStatus::unknownStrategy);
            const auto role = found->second.roleStatus(axis, correctsTranslation);
            require(role == SteeringStatus::ready, role);
            const auto targetStatus = steering_detail::targetObservationStatus(input.motion, epoch);
            require(targetStatus == SteeringStatus::ready, targetStatus);
            if (found->second.validate) {
                const auto status = found->second.validate(input, settings, context);
                health();
                require(known(status), SteeringStatus::invalidInput);
                require(status == SteeringStatus::ready, status);
            }
            return found->second;
        };
        const auto calculate = [&](const Strategy& strategy, const SteeringInput& input) {
            require(work.consume(1), SteeringStatus::workLimit);
            const auto value = strategy.calculate(input, settings, context);
            health();
            const auto hasVelocity = value.velocity.has_value();
            require(known(value.status) && !(hasVelocity && value.passiveTranslation)
                        && (hasVelocity || value.passiveTranslation)
                               == (value.status == SteeringStatus::ready)
                        && (!value.passiveTranslation || strategy.axis == SteeringAxis::drive),
                    SteeringStatus::invalidInput);
            require(value.status == SteeringStatus::ready, value.status);
            require(!value.velocity || value.velocity->finite(), SteeringStatus::invalidInput);
            return value;
        };
        // Acceleration has precedence over the cruise-speed preference:
        // the current velocity need not already be inside its speed ball.
        const auto regulate =
            [&](Vec3 current, Vec3 preferred, double maximumSpeed, double maximumAcceleration) {
                const auto change = maximumAcceleration * interval;
                require(std::isfinite(change), SteeringStatus::numericRange);
                const auto velocity =
                    current + limited(limited(preferred, maximumSpeed) - current, change);
                require(velocity.finite(), SteeringStatus::numericRange);
                return velocity;
            };
        if (composition) {
            const auto& c = *composition;
            const auto bases = unsigned(bool(c.linear)) + bool(c.radial) + bool(c.drive);
            require(bases <= 1, SteeringStatus::invalidInput);
            require(!(c.normal && c.normalVelocity), SteeringStatus::incompatibleAxis);
            const auto hasNormal = c.normal || c.normalVelocity;
            const auto count = bases + bool(c.tangential) + bool(c.facing) + hasNormal;
            require(count > 0, SteeringStatus::invalidInput);
            require(count <= settings.maximumTerms, SteeringStatus::termLimit);
            if (c.terminalSpeedLimit) {
                require(nonnegative(*c.terminalSpeedLimit), SteeringStatus::invalidInput);
                require(bases || c.tangential || hasNormal, SteeringStatus::incompatibleAxis);
                require(work.consume(1), SteeringStatus::workLimit);
                result.terminalSpeedLimit = std::min(*c.terminalSpeedLimit, settings.maximumSpeed);
            }
            auto target = c.target;
            std::optional<SteeringTargetMotion> frameCenter;
            if (const auto* frame = c.orbitFrame) {
                require(c.linear && !target.motion && target.position == Vec3{},
                        SteeringStatus::incompatibleAxis);
                require(epoch.has_value(), SteeringStatus::invalidInput);
                require(work.consume(1), SteeringStatus::workLimit);
                const auto status = steering_detail::validateFrameObservation(*frame, *epoch);
                require(status == SteeringStatus::ready, status);
                frameCenter = steering_detail::framePointMotion(*frame, frame->linearVelocity);
                target = {frame->origin, &*frameCenter};
            }
            auto translation = inputFor(target);
            translation.orbitFrame = c.orbitFrame;
            if (c.lead) {
                require(c.linear && !c.orbitFrame, SteeringStatus::incompatibleAxis);
                translation.lead = &*c.lead;
            }
            auto angular = inputFor(c.facing && c.facing->target ? *c.facing->target : target);
            std::optional<SteeringInput> direct;
            std::optional<SteeringPlaneTarget> planeTarget;
            std::optional<SteeringInput> normal;
            std::optional<Vec3> normalAxis;
            const auto requireTargetEpoch = [&](const SteeringEpoch& targetEpoch) {
                require(epoch && targetEpoch.frame.identity && targetEpoch.frame.revision
                            && std::isfinite(targetEpoch.time),
                        SteeringStatus::invalidInput);
                require(targetEpoch.frame == epoch->frame, SteeringStatus::incompatibleFrame);
                require(targetEpoch.time == epoch->time, SteeringStatus::staleTarget);
            };
            if (c.drive) {
                const auto& setpoint = *c.drive;
                requireTargetEpoch(setpoint.epoch);
                direct.emplace(inputFor({}));
                direct->drive = &setpoint.target;
            }
            if (c.tangential) {
                require(c.tangentNormal.has_value(), SteeringStatus::missingPlane);
                translation.planeNormal = c.tangentNormal->unit();
                require(translation.planeNormal.has_value(), SteeringStatus::invalidInput);
            }
            if (c.linearPlaneNormal) {
                require(c.linear.has_value(), SteeringStatus::incompatibleAxis);
                translation.linearPlaneNormal = c.linearPlaneNormal->unit();
                require(translation.linearPlaneNormal.has_value(), SteeringStatus::invalidInput);
            }
            if (c.radiusProgram || c.ellipse) {
                require(c.linear.has_value(), SteeringStatus::incompatibleAxis);
                translation.radiusProgram = c.radiusProgram ? &*c.radiusProgram : nullptr;
                translation.ellipse = c.ellipse ? &*c.ellipse : nullptr;
            }
            if (c.facing) {
                require(settings.facing.has_value(), SteeringStatus::invalidSettings);
                const auto* facing = c.facing->observed;
                require(facing != nullptr, SteeringStatus::missingFacingObservation);
                require(epoch && facing->epoch.frame.identity && facing->epoch.frame.revision
                            && std::isfinite(facing->epoch.time) && facing->forward.finite()
                            && facing->angularVelocity.finite()
                            && (!facing->upHint || facing->upHint->finite()),
                        SteeringStatus::invalidInput);
                require(facing->epoch.frame == epoch->frame, SteeringStatus::incompatibleFrame);
                require(facing->epoch.time == epoch->time, SteeringStatus::staleFacing);
                angular.facing = facing;
                angular.displacementPrediction = c.facing->prediction;
                angular.attitudeTarget = c.facing->attitudeTarget;
                if (const auto* rate = c.facing->angularVelocityTarget) {
                    require(!c.facing->target && !c.facing->attitudeTarget && !c.facing->prediction
                                && !c.facing->planeNormal && !c.facing->reversalAxis,
                            SteeringStatus::incompatibleAxis);
                    requireTargetEpoch(rate->epoch);
                    require(rate->velocity.finite(), SteeringStatus::invalidInput);
                    angular.angularVelocityTarget = rate;
                }
                if (c.facing->planeNormal) {
                    angular.planeNormal = c.facing->planeNormal->unit();
                    require(angular.planeNormal && !c.facing->reversalAxis,
                            SteeringStatus::invalidInput);
                }
                if (c.facing->reversalAxis) {
                    angular.reversalAxis = c.facing->reversalAxis->unit();
                    require(angular.reversalAxis.has_value(), SteeringStatus::invalidInput);
                }
            }
            if (c.normal) {
                const auto& plane = c.normal->target;
                normalAxis = plane.normal.unit();
                require(plane.origin.finite() && std::isfinite(plane.signedDistance) && normalAxis,
                        SteeringStatus::invalidInput);
                requireTargetEpoch(plane.epoch);
                planeTarget = SteeringPlaneTarget{
                    plane.origin, *normalAxis, plane.signedDistance, plane.epoch};
                normal.emplace(inputFor({plane.origin}));
                normal->plane = &*planeTarget;
            } else if (c.normalVelocity) {
                require(work.consume(1), SteeringStatus::workLimit);
                const auto& velocity = *c.normalVelocity;
                normalAxis = velocity.normal.unit();
                require(normalAxis && std::isfinite(velocity.signedSpeed),
                        SteeringStatus::invalidInput);
                requireTargetEpoch(velocity.epoch);
            }
            const auto* base = c.linear   ? &validate(*c.linear, translation, SteeringAxis::linear)
                               : c.radial ? &validate(*c.radial, translation, SteeringAxis::radial)
                               : c.drive  ? &validate(c.drive->strategy,
                                                      *direct,
                                                      SteeringAxis::drive,
                                                      1.,
                                                      c.tangential || hasNormal)
                                          : nullptr;
            const auto* tangent =
                c.tangential ? &validate(*c.tangential, translation, SteeringAxis::tangential)
                             : nullptr;
            const auto* facing =
                c.facing ? &validate(c.facing->strategy, angular, SteeringAxis::angular) : nullptr;
            const auto* correction =
                c.normal ? &validate(c.normal->strategy, *normal, SteeringAxis::normal) : nullptr;
            const auto baseValue =
                base ? std::optional{calculate(*base, direct ? *direct : translation)}
                     : std::nullopt;
            if (baseValue && baseValue->passiveTranslation) {
                require(!tangent && !hasNormal, SteeringStatus::incompatibleAxis);
                result.passiveTranslation = true;
            } else if (base || tangent || hasNormal) {
                // At most four typed lookups and fixed-dimensional vector arithmetic:
                // O(K log R) lookup cost for K key characters/R strategies,
                // O(1) composition scratch plus quota-bounded callback work.
                // A base strategy defines its own handling of target drift.
                auto preferred = observed.velocity;
                if (baseValue)
                    preferred = *baseValue->velocity;
                else if (tangent)
                    preferred = c.target.motion ? c.target.motion->velocity : Vec3{};
                if (tangent)
                    preferred = preferred + *calculate(*tangent, translation).velocity;
                if (normalAxis) {
                    const auto axis = *normalAxis;
                    const auto speed = c.normalVelocity
                                           ? c.normalVelocity->signedSpeed
                                           : dot(*calculate(*correction, *normal).velocity, axis);
                    preferred = (preferred - axis * dot(preferred, axis)) + axis * speed;
                }
                require(work.consume(1), SteeringStatus::workLimit);
                result.velocity =
                    regulate(observed.velocity,
                             preferred,
                             result.terminalSpeedLimit.value_or(settings.maximumSpeed),
                             settings.maximumAcceleration);
            }
            if (facing) {
                const auto preferred = *calculate(*facing, angular).velocity;
                require(work.consume(1), SteeringStatus::workLimit);
                result.angularVelocity = regulate(angular.facing->angularVelocity,
                                                  preferred,
                                                  settings.facing->maximumAngularSpeed,
                                                  settings.facing->maximumAngularAcceleration);
            }
            health();
        } else {
            require(terms.size() <= settings.maximumTerms, SteeringStatus::termLimit);
            require(!terms.empty(), SteeringStatus::invalidInput);
            // N terms, R registered functions, at most K characters compared per
            // lookup: O(N*K*log(R)) time plus callback work, O(1) local/retained
            // storage plus quota-bounded callback scratch. Transparent lookups avoid
            // allocating/copying keys per agent. Registration/closure storage and
            // upstream allocator costs are excluded. Two-pass weight normalization
            // avoids overflow for finite DBL_MAX weights without storing N outputs.
            double largest{};
            for (const auto& term : terms) {
                validate(term.strategy,
                         inputFor({term.target, term.motion}),
                         SteeringAxis::linear,
                         term.weight);
                largest = std::max(largest, term.weight);
            }
            require(largest > 0, SteeringStatus::invalidInput);
            double total{};
            for (const auto& term : terms)
                total += term.weight / largest;
            Vec3 preferred{};
            for (const auto& term : terms) {
                if (term.weight == 0)
                    continue;
                const auto value = *calculate(functions_.find(term.strategy)->second,
                                              inputFor({term.target, term.motion}))
                                        .velocity;
                preferred =
                    preferred
                    + limited(value, settings.maximumSpeed) * ((term.weight / largest) / total);
            }
            require(work.consume(1), SteeringStatus::workLimit);
            health();
            result.velocity = regulate(
                observed.velocity, preferred, settings.maximumSpeed, settings.maximumAcceleration);
        }
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            quota.exhausted() ? SteeringStatus::memoryLimit : SteeringStatus::allocationFailure;
    } catch (...) {
        result.status = SteeringStatus::callbackFailure;
    }
    // The upstream resource can reenter while the arena retires. Keep the
    // barrier active through that callback and discard both axes on failure.
    if (fault_)
        result.status = SteeringStatus::invalidInput;
    if (result.status != SteeringStatus::ready) {
        result.velocity.reset();
        result.angularVelocity.reset();
        result.passiveTranslation = false;
        result.terminalSpeedLimit.reset();
    }
    result.statistics = {work.used() - before, quota.peak()};
    return result;
}
} // namespace rgn
