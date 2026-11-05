// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "builtins.h"
#include "../../support/quota_resource.h"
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
            return true;
    }
    return false;
}
}
bool validSteeringSettings(const SteeringSettings& v) noexcept {
    return nonnegative(v.maximumSpeed) && nonnegative(v.maximumAcceleration)
           && nonnegative(v.arrivalRadius) && std::isfinite(v.slowingRadius)
           && v.slowingRadius > v.arrivalRadius && (!v.flee || nonnegative(v.flee->safeDistance))
           && (!v.prediction || nonnegative(v.prediction->maximumPredictionTime))
           && (!v.range
               || (nonnegative(v.range->minimumDistance)
                   && std::isfinite(v.range->preferredDistance)
                   && std::isfinite(v.range->maximumDistance)
                   && v.range->minimumDistance <= v.range->preferredDistance
                   && v.range->preferredDistance <= v.range->maximumDistance
                   && std::isfinite(v.range->responseTime) && v.range->responseTime > 0));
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
    add(std::string(steeringAlgorithms::evade),
        steering_detail::evade,
        steering_detail::validateEvasion);
    add(std::string(steeringAlgorithms::maintainRange),
        steering_detail::maintainRange,
        steering_detail::validateRange);
    add(std::string(steeringAlgorithms::maintainBand),
        steering_detail::maintainBand,
        steering_detail::validateRange);
}
bool SteeringRegistry::add(std::string key,
                           SteeringFunction function,
                           SteeringValidation validation) {
    if (busy_) {
        fault_ = true;
        return false;
    }
    return !key.empty() && function
           && functions_
                  .emplace(std::move(key), Strategy{std::move(function), std::move(validation)})
                  .second;
}
SteeringEvaluation SteeringRegistry::evaluate(std::span<const SteeringTerm> terms,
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
    detail::QuotaResource quota(settings.maximumScratchBytes, upstream);
    std::pmr::monotonic_buffer_resource scratch(&quota);
    WorkContext context{work, scratch};
    SteeringEvaluation result{SteeringStatus::ready, {}};
    result.epoch = epoch;
    const auto health = [&] {
        require(!fault_, SteeringStatus::invalidInput);
        require(!work.exhausted(), SteeringStatus::workLimit);
        require(!quota.exhausted(), SteeringStatus::memoryLimit);
        require(!quota.allocationFailed(), SteeringStatus::allocationFailure);
    };
    try {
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
            require(work.consume(1), SteeringStatus::workLimit);
            require(term.target.finite() && nonnegative(term.weight), SteeringStatus::invalidInput);
            const auto found = functions_.find(term.strategy);
            require(found != functions_.end(), SteeringStatus::unknownStrategy);
            if (term.motion) {
                const auto& motion = *term.motion;
                require(epoch && motion.velocity.finite() && motion.frame.identity
                            && motion.frame.revision && motion.observation.identity
                            && motion.observation.revision && std::isfinite(motion.sampledAt)
                            && std::isfinite(motion.validUntil)
                            && motion.validUntil >= motion.sampledAt,
                        SteeringStatus::invalidInput);
                require(motion.frame == epoch->frame, SteeringStatus::incompatibleFrame);
                require(motion.sampledAt <= epoch->time && epoch->time <= motion.validUntil,
                        SteeringStatus::staleTarget);
                require(std::isfinite(epoch->time - motion.sampledAt),
                        SteeringStatus::numericRange);
            }
            if (found->second.validate) {
                const auto status = found->second.validate(
                    {observed, term.target, term.motion, epoch, interval}, settings, context);
                health();
                require(known(status), SteeringStatus::invalidInput);
                require(status == SteeringStatus::ready, status);
            }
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
            require(work.consume(1), SteeringStatus::workLimit);
            const auto value =
                functions_.find(term.strategy)
                    ->second.calculate(
                        {observed, term.target, term.motion, epoch, interval}, settings, context);
            health();
            require(known(value.status)
                        && bool(value.velocity) == (value.status == SteeringStatus::ready),
                    SteeringStatus::invalidInput);
            require(value.status == SteeringStatus::ready, value.status);
            require(value.velocity->finite(), SteeringStatus::invalidInput);
            preferred = preferred
                        + limited(*value.velocity, settings.maximumSpeed)
                              * ((term.weight / largest) / total);
        }
        require(work.consume(1), SteeringStatus::workLimit);
        health();
        preferred = limited(preferred, settings.maximumSpeed);
        // Acceleration has precedence over the cruise-speed preference: an
        // already overspeed observation must decelerate over time, not snap to
        // a velocity ball it cannot reach this interval. Physical model limits
        // still decide whether the resulting proposal can actually be prepared.
        const auto change = settings.maximumAcceleration * interval;
        require(std::isfinite(change), SteeringStatus::numericRange);
        const auto velocity = observed.velocity + limited(preferred - observed.velocity, change);
        require(velocity.finite(), SteeringStatus::numericRange);
        result.velocity = velocity;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            quota.exhausted() ? SteeringStatus::memoryLimit : SteeringStatus::allocationFailure;
    } catch (...) {
        result.status = SteeringStatus::callbackFailure;
    }
    if (result.status != SteeringStatus::ready)
        result.velocity.reset();
    result.statistics = {work.used() - before, quota.peak()};
    return result;
}
} // namespace rgn
