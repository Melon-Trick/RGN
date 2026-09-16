#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_settings.h> // IWYU pragma: export

#include <concepts>
#include <functional>
#include <utility>
namespace beyond_the_stars {
namespace avoidance_detail {
template <class Settings, class Setup, class Configure>
Settings configureSettings(Configure&& configure) {
    Settings settings;
    Setup setup{settings};
    std::invoke(std::forward<Configure>(configure), setup);
    return settings;
}
} // namespace avoidance_detail
/// Fluent native policy callback for AvoidanceSettings.
class OrcaSetup final {
public:
    explicit OrcaSetup(AvoidanceSettings& settings) : settings_(settings) {}
    OrcaSetup& timeStep(float value) {
        settings_.timeStep = value;
        return *this;
    }
    OrcaSetup& neighbourDistance(float value) {
        settings_.neighbourDistance = value;
        return *this;
    }
    OrcaSetup& maximumNeighbours(std::size_t value) {
        settings_.maximumNeighbours = value;
        return *this;
    }
    OrcaSetup& timeHorizon(float value) {
        settings_.timeHorizon = value;
        return *this;
    }
    OrcaSetup& defaultRadius(float value) {
        settings_.defaultRadius = value;
        return *this;
    }
    OrcaSetup& defaultMaximumSpeed(float value) {
        settings_.defaultMaximumSpeed = value;
        return *this;
    }

private:
    AvoidanceSettings& settings_;
};
/// Fluent native policy callback for AvoidanceAgentSettings.
class OrcaAgentSetup final {
public:
    explicit OrcaAgentSetup(AvoidanceAgentSettings& settings) : settings_(settings) {}
    OrcaAgentSetup& neighbourDistance(float value) {
        settings_.neighbourDistance = value;
        return *this;
    }
    OrcaAgentSetup& maximumNeighbours(std::size_t value) {
        settings_.maximumNeighbours = value;
        return *this;
    }
    OrcaAgentSetup& timeHorizon(float value) {
        settings_.timeHorizon = value;
        return *this;
    }
    OrcaAgentSetup& radius(float value) {
        settings_.radius = value;
        return *this;
    }
    OrcaAgentSetup& maximumSpeed(float value) {
        settings_.maximumSpeed = value;
        return *this;
    }
    OrcaAgentSetup& velocity(Vec3 value) {
        settings_.velocity = value;
        return *this;
    }
    OrcaAgentSetup& velocityPlaneNormal(Vec3 value) {
        settings_.velocityPlaneNormal = value;
        return *this;
    }
    OrcaAgentSetup& shape(NavigationShape value) {
        settings_.shape = value;
        return *this;
    }

private:
    AvoidanceAgentSettings& settings_;
};
/// Fluent native policy callback for ContextPairParameters.
class PairSetup final {
public:
    explicit PairSetup(ContextPairParameters& settings) : settings_(settings) {}
    PairSetup& avoidanceWeight(float value) {
        settings_.avoidanceWeight = value;
        return *this;
    }
    PairSetup& repulsionWeight(float value) {
        settings_.repulsionWeight = value;
        return *this;
    }
    PairSetup& cohesionWeight(float value) {
        settings_.cohesionWeight = value;
        return *this;
    }
    PairSetup& repulsionDistance(float value) {
        settings_.repulsionDistance = value;
        return *this;
    }
    PairSetup& cohesionDistance(float value) {
        settings_.cohesionDistance = value;
        return *this;
    }
    PairSetup& ignore(bool value) {
        settings_.ignore = value;
        return *this;
    }

private:
    ContextPairParameters& settings_;
};
/// Fluent native policy callback for ContextSteeringSettings.
class ContextSetup final {
public:
    explicit ContextSetup(ContextSteeringSettings& settings) : settings_(settings) {}
    ContextSetup& timeStep(float value) {
        settings_.timeStep = value;
        return *this;
    }
    ContextSetup& predictionTime(float value) {
        settings_.predictionTime = value;
        return *this;
    }
    ContextSetup& wallPadding(float value) {
        settings_.wallPadding = value;
        return *this;
    }
    ContextSetup& pathWeight(float value) {
        settings_.pathWeight = value;
        return *this;
    }
    ContextSetup& velocityContinuityWeight(float value) {
        settings_.velocityContinuityWeight = value;
        return *this;
    }
    ContextSetup& stuckSpeedThreshold(float value) {
        settings_.stuckSpeedThreshold = value;
        return *this;
    }
    ContextSetup& stuckDuration(float value) {
        settings_.stuckDuration = value;
        return *this;
    }
    ContextSetup& recoveryDuration(float value) {
        settings_.recoveryDuration = value;
        return *this;
    }
    ContextSetup& maximumNeighbours(std::size_t value) {
        settings_.maximumNeighbours = value;
        return *this;
    }
    ContextSetup& defaultPair(ContextPairParameters value) {
        settings_.defaultPair = value;
        return *this;
    }

private:
    ContextSteeringSettings& settings_;
};
/// Fluent native policy callback for ContextSteeringAgentSettings.
class ContextAgentSetup final {
public:
    explicit ContextAgentSetup(ContextSteeringAgentSettings& settings) : settings_(settings) {}
    ContextAgentSetup& radius(float value) {
        settings_.radius = value;
        return *this;
    }
    ContextAgentSetup& maximumSpeed(float value) {
        settings_.maximumSpeed = value;
        return *this;
    }
    ContextAgentSetup& maximumAcceleration(float value) {
        settings_.maximumAcceleration = value;
        return *this;
    }
    ContextAgentSetup& priority(float value) {
        settings_.priority = value;
        return *this;
    }
    ContextAgentSetup& group(SteeringGroupId value) {
        settings_.group = value;
        return *this;
    }
    ContextAgentSetup& externallyControlled(bool value) {
        settings_.externallyControlled = value;
        return *this;
    }
    ContextAgentSetup& shape(NavigationShape value) {
        settings_.shape = value;
        return *this;
    }

private:
    ContextSteeringAgentSettings& settings_;
};
} // namespace beyond_the_stars
