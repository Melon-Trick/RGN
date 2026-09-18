#pragma once
#include <stdexcept>
#include <utility>

#include <bts_editor/dynamics_fields.h>
#include <nlohmann/json.hpp>
namespace bts_editor {
inline nlohmann::json dynamicsValue(beyond_the_stars::Vec3 v) {
    return {v.x, v.y, v.z};
}
template <class T>
nlohmann::json dynamicsValue(const T& v) {
    return v;
}
inline void readDynamicsValue(const nlohmann::json& j, beyond_the_stars::Vec3& v) {
    if (!j.is_array() || j.size() != 3)
        throw std::invalid_argument("Un vecteur attend trois composantes");
    v = {j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>()};
}
template <class T>
void readDynamicsValue(const nlohmann::json& j, T& v) {
    j.get_to(v);
}
inline void to_json(nlohmann::json& j, const ActorDynamics& value) {
    j = {{"kind", static_cast<int>(value.kind)},
         {"modelName", value.modelName},
         {"forward", dynamicsValue(value.forward)},
         {"up", dynamicsValue(value.up)},
         {"horizon", value.horizon},
         {"predictionSteps", value.predictionSteps},
         {"sweeps", value.sweeps}};
    const auto write = [&](const char* group) {
        return [&, group](const char* key, const char*, const auto& v) {
            j[group][key] = dynamicsValue(v);
        };
    };
    visitVehicle(value.vehicle, write("vehicle"));
    visitSixDof(value.sixDof, write("sixDof"));
    visitEnvironment(value.environment, write("environment"));
}
inline void from_json(const nlohmann::json& j, ActorDynamics& value) {
    ActorDynamics result;
    result.kind = static_cast<DynamicsKind>(j.value("kind", 0));
    result.modelName = j.value("modelName", std::string{});
    result.horizon = j.value("horizon", result.horizon);
    result.predictionSteps = j.value("predictionSteps", result.predictionSteps);
    result.sweeps = j.value("sweeps", result.sweeps);
    if (j.contains("forward"))
        readDynamicsValue(j.at("forward"), result.forward);
    if (j.contains("up"))
        readDynamicsValue(j.at("up"), result.up);
    const auto read = [&](const char* group) {
        return [&, group](const char* key, const char*, auto& v) {
            if (j.contains(group) && j.at(group).contains(key))
                readDynamicsValue(j.at(group).at(key), v);
        };
    };
    visitVehicle(result.vehicle, read("vehicle"));
    visitSixDof(result.sixDof, read("sixDof"));
    visitEnvironment(result.environment, read("environment"));
    if (!result.valid())
        throw std::invalid_argument("Configuration dynamique invalide");
    value = std::move(result);
}
inline nlohmann::json dynamicsFrameJson(const DynamicsFrame& frame) {
    const auto& s = frame.motion.state;
    const auto& c = frame.control;
    return {{"position", dynamicsValue(s.transform.translation)},
            {"forward", dynamicsValue(s.transform.forward)},
            {"up", dynamicsValue(s.transform.up)},
            {"velocity", dynamicsValue(s.linearVelocity)},
            {"angular_velocity", dynamicsValue(s.angularVelocity)},
            {"engine_speed_rad_s", s.engineSpeedRadians},
            {"gear", s.gear},
            {"acceleration", dynamicsValue(frame.motion.linearAcceleration)},
            {"angular_acceleration", dynamicsValue(frame.motion.angularAcceleration)},
            {"traction_usage", frame.motion.tractionUsage},
            {"rollover_risk", frame.motion.rolloverRisk},
            {"stalled", frame.motion.stalled},
            {"model_steps", frame.modelSteps},
            {"control",
             {{"throttle", c.throttle},
              {"brake", c.brake},
              {"steering", c.steering},
              {"pitch", c.pitch},
              {"yaw", c.yaw},
              {"roll", c.roll},
              {"lift", c.lift}}}};
}
} // namespace bts_editor
