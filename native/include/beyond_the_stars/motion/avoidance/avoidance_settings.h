#pragma once
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace beyond_the_stars {
/// Application-defined group used to select pairwise steering policy.
using SteeringGroupId = std::uint64_t;
struct AvoidanceSettings {
    float timeStep{configuration::defaults::avoidance::orca::timeStep};
    float neighbourDistance{configuration::defaults::avoidance::orca::neighbourDistance};
    std::size_t maximumNeighbours{configuration::defaults::avoidance::orca::maximumNeighbours};
    float timeHorizon{configuration::defaults::avoidance::orca::timeHorizon};
    float defaultRadius{configuration::defaults::avoidance::orca::defaultRadius};
    float defaultMaximumSpeed{configuration::defaults::avoidance::orca::defaultMaximumSpeed};

    [[nodiscard]] bool valid() const noexcept;
};

struct AvoidanceAgentSettings {
    float neighbourDistance{configuration::defaults::avoidance::orcaAgent::neighbourDistance};
    std::size_t maximumNeighbours{configuration::defaults::avoidance::orcaAgent::maximumNeighbours};
    float timeHorizon{configuration::defaults::avoidance::orcaAgent::timeHorizon};
    float radius{configuration::defaults::avoidance::orcaAgent::radius};
    std::optional<NavigationShape> shape;
    float maximumSpeed{configuration::defaults::avoidance::orcaAgent::maximumSpeed};
    Vec3 velocity{};
    /// Zero allows spatial avoidance. Otherwise preserve the preferred velocity component
    /// along this normal while solving reciprocal avoidance within the orthogonal plane.
    Vec3 velocityPlaneNormal{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationShape collisionShape() const noexcept {
        return shape.value_or(NavigationShape::sphere(radius));
    }
};

struct ContextPairParameters {
    float avoidanceWeight{configuration::defaults::avoidance::pair::avoidanceWeight};
    float repulsionWeight{configuration::defaults::avoidance::pair::repulsionWeight};
    float cohesionWeight{configuration::defaults::avoidance::pair::cohesionWeight};
    float repulsionDistance{configuration::defaults::avoidance::pair::repulsionDistance};
    float cohesionDistance{configuration::defaults::avoidance::pair::cohesionDistance};
    bool ignore{};

    [[nodiscard]] bool valid() const noexcept;
};

struct ContextSteeringSettings {
    float timeStep{configuration::defaults::avoidance::context::timeStep};
    float predictionTime{configuration::defaults::avoidance::context::predictionTime};
    float wallPadding{configuration::defaults::avoidance::context::wallPadding};
    float pathWeight{configuration::defaults::avoidance::context::pathWeight};
    float velocityContinuityWeight{
        configuration::defaults::avoidance::context::velocityContinuityWeight};
    float stuckSpeedThreshold{configuration::defaults::avoidance::context::stuckSpeedThreshold};
    float stuckDuration{configuration::defaults::avoidance::context::stuckDuration};
    float recoveryDuration{configuration::defaults::avoidance::context::recoveryDuration};
    std::size_t maximumNeighbours{configuration::defaults::avoidance::context::maximumNeighbours};
    ContextPairParameters defaultPair{};

    [[nodiscard]] bool valid() const noexcept;
};

struct ContextSteeringAgentSettings {
    float radius{configuration::defaults::avoidance::contextAgent::radius};
    std::optional<NavigationShape> shape;
    float maximumSpeed{configuration::defaults::avoidance::contextAgent::maximumSpeed};
    float maximumAcceleration{
        configuration::defaults::avoidance::contextAgent::maximumAcceleration};
    float priority{configuration::defaults::avoidance::contextAgent::priority};
    SteeringGroupId group{};
    bool externallyControlled{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationShape collisionShape() const noexcept {
        return shape.value_or(NavigationShape::sphere(radius));
    }
    [[nodiscard]] float wallClearance() const noexcept {
        return collisionShape().boundingRadius();
    }
};
} // namespace beyond_the_stars
