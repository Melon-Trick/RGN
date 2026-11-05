// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace rgn {
namespace steeringAlgorithms {
inline constexpr std::string_view stop = "rgn.stop", seek = "rgn.seek", arrive = "rgn.arrive";
}
// Motion service: isotropic translation, in the observed world's length/time units.
// No defaults: zero speed/acceleration/quotas retain their literal meaning.
// maximumSpeed bounds the blended cruise preference. Acceleration regulation
// from an overspeed observation can leave the result above that cruise speed.
struct SteeringSettings {
    double maximumSpeed, maximumAcceleration, arrivalRadius, slowingRadius;
    std::size_t maximumTerms, maximumScratchBytes;
};
bool validSteeringSettings(const SteeringSettings&) noexcept;
struct SteeringTerm {
    std::string_view strategy;
    Vec3 target;
    double weight;
};
struct SteeringInput {
    const MovementState& observed;
    Vec3 target;
};
enum class SteeringStatus {
    ready,
    invalidInput,
    invalidSettings,
    unknownStrategy,
    termLimit,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure,
    numericRange
};
struct SteeringVelocity {
    SteeringStatus status;
    std::optional<Vec3> velocity;
};
// Synchronous preference, NOT actuation or a trajectory. No retained input,
// world effects or reentrancy. Extensions use the supplied cumulative credits
// and scratch, and own/bound their captured configuration separately.
// Captured configuration is immutable; successful output is reproducible for
// the same inputs/settings. Agent history cannot live in a shared closure.
using SteeringFunction =
    std::function<SteeringVelocity(const SteeringInput&, const SteeringSettings&, WorkContext&)>;
struct SteeringEvaluation {
    SteeringStatus status;
    std::optional<Vec3> velocity;
    MovementStatistics statistics{};
    // Populated by NavigationBuilder; absent for direct registry evaluations.
    // A configuration revision is NOT a world/body validity certificate.
    std::optional<SourceRevision> configuration;
};
// Host-owned setup registry/closures, outside per-evaluation quotas. No global
// state or agent history. Serialized owner-thread calls, no replacement of keys.
// Inputs immutable through evaluate. Returned values retain no registry/PMR/
// observation references; callback-local scratch cannot escape.
class SteeringRegistry {
public:
    SteeringRegistry();
    SteeringRegistry(const SteeringRegistry&) = delete;
    SteeringRegistry& operator=(const SteeringRegistry&) = delete;
    bool add(std::string, SteeringFunction);
    bool contains(std::string_view key) const noexcept {
        return functions_.find(key) != functions_.end();
    }
    SteeringEvaluation evaluate(std::span<const SteeringTerm>,
                                const MovementState&,
                                double interval,
                                const SteeringSettings&,
                                WorkBudget&,
                                std::pmr::memory_resource&) const noexcept;

private:
    std::map<std::string, SteeringFunction, std::less<>> functions_;
    mutable bool busy_{}, fault_{};
};
} // namespace rgn
