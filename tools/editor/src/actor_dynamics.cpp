#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <stdexcept>

#include <bts_editor/actor_dynamics.h>

namespace bts_editor {
using namespace beyond_the_stars;
bool ActorDynamics::valid() const {
    NavigationTransform orientation;
    orientation.forward = forward;
    orientation.up = up;
    return kind >= DynamicsKind::kinematic && kind <= DynamicsKind::registered
           && (kind != DynamicsKind::registered || !modelName.empty()) && vehicle.valid()
           && sixDof.valid() && environment.valid() && orientation.valid() && std::isfinite(horizon)
           && horizon >= .01F && horizon <= 2.F && predictionSteps >= 1 && predictionSteps <= 16
           && sweeps >= 1 && sweeps <= 4;
}
std::shared_ptr<const INavigationMotionModel>
resolveModel(const ActorDynamics& settings, const NavigationMotionModelRegistry& registered) {
    if (!settings.valid())
        throw std::invalid_argument("Configuration dynamique invalide");
    if (settings.kind == DynamicsKind::kinematic)
        return {};
    if (settings.kind == DynamicsKind::registered) {
        auto model = registered.resolve(NavigationMotionModelId::fromName(settings.modelName));
        if (!model || !model->valid())
            throw std::invalid_argument("Modele dynamique non enregistre");
        return model;
    }
    if (settings.kind == DynamicsKind::vehicle)
        return std::make_shared<GroundVehicleMotionModel>(settings.vehicle);
    return std::make_shared<SixDofMotionModel>(settings.sixDof);
}
DynamicsFrame driveModel(const INavigationMotionModel& model,
                         const ActorDynamics& settings,
                         const NavigationMotionState& state,
                         NavigationMotionControl previous,
                         Vec3 desiredVelocity,
                         float deltaTime) {
    if (!settings.valid() || !state.valid() || !previous.valid() || !desiredVelocity.finite()
        || !model.valid() || !std::isfinite(deltaTime) || deltaTime <= 0)
        throw std::invalid_argument("Requete dynamique invalide");
    DynamicsFrame result;
    const auto run =
        [&](const NavigationMotionState& input, const NavigationMotionControl& control, float dt) {
            ++result.modelSteps;
            auto step = model.step(input, control, settings.environment, dt);
            if (!step.valid())
                throw std::runtime_error("Etat dynamique invalide");
            return step;
        };
    const float scale = std::max(1.F, desiredVelocity.lengthSquared());
    const auto desiredForward = desiredVelocity.lengthSquared() > .01F
                                    ? desiredVelocity.normalized()
                                    : state.transform.forward;
    const auto score = [&](const NavigationMotionControl& control) {
        auto predicted = state;
        const float dt = settings.horizon / static_cast<float>(settings.predictionSteps);
        for (int i = 0; i < settings.predictionSteps; ++i)
            predicted = run(predicted, control, dt).state;
        // The controller command is for this tick. Predicting its velocity over the whole
        // horizon would erase small jerk-limited commands and repeatedly stall at rest.
        const auto immediate = run(state, control, deltaTime);
        const double cost =
            (immediate.state.linearVelocity - desiredVelocity).lengthSquared() / scale
            + .1 * (predicted.transform.forward - desiredForward).lengthSquared()
            + .02 * predicted.angularVelocity.lengthSquared();
        if (!std::isfinite(cost))
            throw std::runtime_error("Prediction dynamique non finie");
        return cost;
    };
    auto best = previous;
    double cost = score(best);
    const auto accept = [&](NavigationMotionControl candidate, double candidateCost) {
        if (candidateCost < cost) {
            best = candidate;
            cost = candidateCost;
        }
    };
    accept({}, score({}));
    constexpr std::array fields{&NavigationMotionControl::throttle,
                                &NavigationMotionControl::brake,
                                &NavigationMotionControl::steering,
                                &NavigationMotionControl::pitch,
                                &NavigationMotionControl::yaw,
                                &NavigationMotionControl::roll,
                                &NavigationMotionControl::lift};
    for (int sweep = 0; sweep < settings.sweeps; ++sweep) {
        for (const auto field : fields) {
            const auto centre = best;
            auto zero = centre;
            zero.*field = 0;
            const auto zeroCost = score(zero);
            accept(zero, zeroCost);
            // Fit each sign separately: built-ins deliberately ignore negative throttle/brake.
            // A single parabola across that actuator dead zone can wrongly choose no movement.
            for (float sign : {-1.F, 1.F}) {
                constexpr float probe = .0625F;
                auto middle = centre, edge = centre, saturated = centre;
                middle.*field = sign * probe * .5F;
                edge.*field = sign * probe;
                saturated.*field = sign;
                accept(saturated, score(saturated));
                const auto middleCost = score(middle), edgeCost = score(edge);
                accept(middle, middleCost);
                accept(edge, edgeCost);
                const double a = 2 * (edgeCost - 2 * middleCost + zeroCost);
                const double b = edgeCost - zeroCost - a;
                if (a > 1.e-12) {
                    auto candidate = centre;
                    candidate.*field =
                        sign * static_cast<float>(std::clamp(probe * -b / (2 * a), 0., 1.));
                    accept(candidate, score(candidate));
                }
            }
        }
    }
    result.control = best;
    result.motion = run(state, best, deltaTime);
    return result;
}
} // namespace bts_editor
