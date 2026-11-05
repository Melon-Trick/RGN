// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "../support/quota_resource.h"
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
SteeringVelocity
towards(const SteeringInput& input, const SteeringSettings& settings, bool arrival) {
    const auto offset = input.target - input.observed.position;
    if (!offset.finite())
        return {SteeringStatus::numericRange, {}};
    const auto distance = offset.length();
    if (!std::isfinite(distance))
        return {SteeringStatus::numericRange, {}};
    if (distance == 0 || (arrival && distance <= settings.arrivalRadius))
        return {SteeringStatus::ready, Vec3{}};
    const auto scale = arrival && distance < settings.slowingRadius
                           ? (distance - settings.arrivalRadius)
                                 / (settings.slowingRadius - settings.arrivalRadius)
                           : 1.;
    const auto direction = offset.unit();
    return {SteeringStatus::ready, *direction * (settings.maximumSpeed * scale)};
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
            return true;
    }
    return false;
}
}
bool validSteeringSettings(const SteeringSettings& v) noexcept {
    return nonnegative(v.maximumSpeed) && nonnegative(v.maximumAcceleration)
           && nonnegative(v.arrivalRadius) && std::isfinite(v.slowingRadius)
           && v.slowingRadius > v.arrivalRadius;
}
SteeringRegistry::SteeringRegistry() {
    functions_.emplace(steeringAlgorithms::stop, [](const auto&, const auto&, auto&) {
        return SteeringVelocity{SteeringStatus::ready, Vec3{}};
    });
    functions_.emplace(steeringAlgorithms::seek,
                       [](const auto& i, const auto& s, auto&) { return towards(i, s, false); });
    functions_.emplace(steeringAlgorithms::arrive,
                       [](const auto& i, const auto& s, auto&) { return towards(i, s, true); });
}
bool SteeringRegistry::add(std::string key, SteeringFunction function) {
    if (busy_) {
        fault_ = true;
        return false;
    }
    return !key.empty() && function
           && functions_.emplace(std::move(key), std::move(function)).second;
}
SteeringEvaluation SteeringRegistry::evaluate(std::span<const SteeringTerm> terms,
                                              const MovementState& observed,
                                              double interval,
                                              const SteeringSettings& settings,
                                              WorkBudget& work,
                                              std::pmr::memory_resource& upstream) const noexcept {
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
    const auto health = [&] {
        require(!fault_, SteeringStatus::invalidInput);
        require(!work.exhausted(), SteeringStatus::workLimit);
        require(!quota.exhausted(), SteeringStatus::memoryLimit);
        require(!quota.allocationFailed(), SteeringStatus::allocationFailure);
    };
    try {
        health();
        require(validSteeringSettings(settings), SteeringStatus::invalidSettings);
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
            require(functions_.find(term.strategy) != functions_.end(),
                    SteeringStatus::unknownStrategy);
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
                functions_.find(term.strategy)->second({observed, term.target}, settings, context);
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
