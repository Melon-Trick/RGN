#pragma once
#include <beyond_the_stars/motion/intent/steering_intent.h>

#include <optional>

namespace beyond_the_stars::steering_detail {
struct Context {
    const SteeringObservation& observation;
    const SteeringIntentSettings& settings;
    Vec3 offset;
};
using Algorithm = std::optional<Vec3> (*)(const Context&) noexcept;
/// Immutable built-in dispatch. No registration order, allocation or mutable global state.
[[nodiscard]] Algorithm algorithm(SteeringMode mode) noexcept;
[[nodiscard]] Vec3 bounded(Vec3 value, float maximum) noexcept;
[[nodiscard]] std::optional<Context> predicted(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> stop(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> seek(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> arrive(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> flee(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> pursue(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> evade(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> orbit(const Context& context) noexcept;
[[nodiscard]] std::optional<Vec3> matchVelocity(const Context& context) noexcept;
} // namespace beyond_the_stars::steering_detail
