#pragma once

#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/intent/steering_agents.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace rgn {
/// Borrowed for one synchronous step. A null controller explicitly promises stationary
/// occupation and requires observed velocity and acceleration to be zero. Change revision
/// when the host changes an intention without replacing its immutable plan.
struct AvoidanceMotionIntent {
    std::uint64_t agent{};
    const MovementController* controller{};
    std::uint64_t revision{};
};
/// Terminal forecast strategy; both certify exact rest and collective occupancy.
enum class AvoidanceForecastAlgorithm : std::uint32_t {
    destination,
    stopping
};
/// Bounds forecast capture, all rollout steps, pair checks and retained cache payload.
/// Reactive preparation has the solver's own neighbour/projection budgets; these limits
/// do not replace them. Shared immutable input plans/support and allocator bookkeeping
/// are excluded. Cancellation is checked during capture, rollout, pairs and before commit.
struct AvoidanceIntentSettings {
    std::size_t maximumAgents{configuration::defaults::avoidance::intent::maximumAgents};
    std::size_t maximumForecastSteps{
        configuration::defaults::avoidance::intent::maximumForecastSteps};
    std::size_t maximumPairChecks{configuration::defaults::avoidance::intent::maximumPairChecks};
    std::size_t maximumBytes{configuration::defaults::avoidance::intent::maximumBytes};
    /// Certified reactive ticks between optional failed forecasts; zero disables pacing.
    std::size_t retrySteps{configuration::defaults::avoidance::intent::retrySteps};
    QueryControl execution;
    AvoidanceForecastAlgorithm forecastAlgorithm{AvoidanceForecastAlgorithm::destination};
    AvoidanceIntentSettings& forecast(AvoidanceForecastAlgorithm value) noexcept {
        forecastAlgorithm = value;
        return *this;
    }
    AvoidanceIntentSettings& agents(std::size_t value) noexcept {
        maximumAgents = value;
        return *this;
    }
    AvoidanceIntentSettings& steps(std::size_t value) noexcept {
        maximumForecastSteps = value;
        return *this;
    }
    AvoidanceIntentSettings& checks(std::size_t value) noexcept {
        maximumPairChecks = value;
        return *this;
    }
    AvoidanceIntentSettings& memory(std::size_t value) noexcept {
        maximumBytes = value;
        return *this;
    }
    AvoidanceIntentSettings& retry(std::size_t value) noexcept {
        retrySteps = value;
        return *this;
    }
    AvoidanceIntentSettings& control(QueryControl value) {
        execution = std::move(value);
        return *this;
    }
};
enum class AvoidanceIntentStatus : std::uint32_t {
    notRequested,
    success,
    invalidInput,
    unsupportedCapability,
    stale,
    forecastRejected,
    conflict,
    budgetExhausted,
    interrupted,
    physicalRejected
};
enum class AvoidanceAdmission : std::uint32_t {
    none,
    reactive,
    forecast,
    retainedForecast
};
struct AvoidanceIntentResult {
    AvoidanceAdmission admission{AvoidanceAdmission::none};
    AvoidanceIntentStatus status{AvoidanceIntentStatus::notRequested};
    PathStatus forecastStatus{PathStatus::invalidRequest};
    AvoidanceStepResult reactive;
    std::uint64_t agent{}, otherAgent{};
    std::size_t forecastSteps{}, pairChecks{}, retainedBytes{};
    double conflictSeconds{};
    /// Reports a previous refusal during retry pacing, not a new collision certificate.
    bool reusedRefusal{};
    [[nodiscard]] bool applied() const noexcept {
        return admission != AvoidanceAdmission::none;
    }
};
/// Optional composition of reactive avoidance and certified retained physical intentions.
/// The owner serializes all calls, including observations and destruction. Every solver
/// participant must appear once. Inputs/controllers are borrowed only until return; retained
/// forecasts own their snapshots and states. A valid cache precedes reactive selection; otherwise
/// reactive selection is attempted first. Refused motion, opposing acceleration, or a
/// corrected heading leaving the controller support over its configured preview may
/// request physical recovery. This trigger is not itself a continuation certificate.
/// Destination forecasts follow the requested route to rest. Stopping forecasts first
/// certify collective braking, then admit requested first steps whose braking tails
/// remain mutually safe. Exhausting optional improvement work retains the certified stop;
/// success certifies safety, not eventual arrival. Forecasts include exact terminal rest
/// and common-horizon occupancy. The same individual and
/// collective actual-step certificates precede atomic publication. A forecast refusal remains
/// visible in the result; it is never reported as a successful forecast.
class IPhysicalAvoidanceIntents {
public:
    IPhysicalAvoidanceIntents() = default;
    virtual ~IPhysicalAvoidanceIntents() = default;
    IPhysicalAvoidanceIntents(const IPhysicalAvoidanceIntents&) = default;
    IPhysicalAvoidanceIntents& operator=(const IPhysicalAvoidanceIntents&) = default;
    IPhysicalAvoidanceIntents(IPhysicalAvoidanceIntents&&) = default;
    IPhysicalAvoidanceIntents& operator=(IPhysicalAvoidanceIntents&&) = default;
    [[nodiscard]] virtual AvoidanceIntentResult
    stepWithIntents(std::span<const AvoidanceMotionIntent> intents,
                    const AvoidanceIntentSettings& settings = {}) = 0;
};
[[nodiscard]] inline IPhysicalAvoidanceIntents*
queryPhysicalAvoidanceIntents(ISteeringAgents& solver) noexcept {
    return dynamic_cast<IPhysicalAvoidanceIntents*>(&solver);
}
} // namespace rgn
