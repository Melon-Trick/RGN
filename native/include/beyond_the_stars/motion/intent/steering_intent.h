#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

namespace beyond_the_stars {
enum class SteeringMode : std::uint32_t {
    stop,
    seek,
    arrive,
    flee,
    pursue,
    evade,
    orbit,
    matchVelocity
};

/// An intent, not a collision certificate. Feed its result to local avoidance and the world's
/// retained movement constraint. Targets are host observations, never pointers to another agent.
struct SteeringIntentSettings {
    SteeringMode mode{SteeringMode::arrive};
    Vec3 target{};
    Vec3 targetVelocity{};
    Vec3 up{0, 0, 1};
    float maximumSpeed{configuration::defaults::steering::intent::maximumSpeed};
    float stoppingDistance{configuration::defaults::steering::intent::stoppingDistance};
    float slowingDistance{configuration::defaults::steering::intent::slowingDistance};
    float safeDistance{configuration::defaults::steering::intent::safeDistance};
    float predictionSeconds{configuration::defaults::steering::intent::predictionSeconds};
    float orbitRadius{configuration::defaults::steering::intent::orbitRadius};
    float responseSeconds{configuration::defaults::steering::intent::responseSeconds};
    bool clockwise{};
    [[nodiscard]] bool valid() const noexcept;
};
struct SteeringObservation {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 forward{1, 0, 0};
    [[nodiscard]] bool valid() const noexcept;
};

/// Callback-local fluent configuration; evaluation validates the complete settings.
class SteeringSetup final {
public:
    SteeringSetup& mode(SteeringMode v) {
        settings_.mode = v;
        return *this;
    }
    SteeringSetup& target(Vec3 v) {
        settings_.target = v;
        return *this;
    }
    SteeringSetup& targetVelocity(Vec3 v) {
        settings_.targetVelocity = v;
        return *this;
    }
    SteeringSetup& up(Vec3 v) {
        settings_.up = v;
        return *this;
    }
    SteeringSetup& maximumSpeed(float v) {
        settings_.maximumSpeed = v;
        return *this;
    }
    SteeringSetup& stoppingDistance(float v) {
        settings_.stoppingDistance = v;
        return *this;
    }
    SteeringSetup& slowingDistance(float v) {
        settings_.slowingDistance = v;
        return *this;
    }
    SteeringSetup& safeDistance(float v) {
        settings_.safeDistance = v;
        return *this;
    }
    SteeringSetup& predictionSeconds(float v) {
        settings_.predictionSeconds = v;
        return *this;
    }
    SteeringSetup& orbitRadius(float v) {
        settings_.orbitRadius = v;
        return *this;
    }
    SteeringSetup& responseSeconds(float v) {
        settings_.responseSeconds = v;
        return *this;
    }
    SteeringSetup& clockwise(bool v) {
        settings_.clockwise = v;
        return *this;
    }

private:
    friend class SteeringIntent;
    SteeringIntentSettings settings_;
};

/// Stateless O(1) evaluation, without heap allocation or hidden simulation time.
class SteeringIntent final {
public:
    [[nodiscard]] static std::optional<Vec3>
    evaluate(const SteeringObservation& observation,
             const SteeringIntentSettings& settings) noexcept;
    template <class Configure>
        requires std::invocable<Configure, SteeringSetup&>
    [[nodiscard]] static std::optional<Vec3> evaluate(const SteeringObservation& observation,
                                                      Configure&& configure) {
        SteeringSetup setup;
        std::invoke(std::forward<Configure>(configure), setup);
        return evaluate(observation, setup.settings_);
    }
};
} // namespace beyond_the_stars
