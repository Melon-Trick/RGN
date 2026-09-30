#pragma once
#include <stdexcept>
#include <utility>

#include <bts_editor/dynamics_fields.h>
#include <nlohmann/json.hpp>

#include "value_json.h"
namespace bts_editor {
inline void to_json(nlohmann::json& j, const ActorDynamics& value) {
    j = {{"kind", static_cast<int>(value.kind)},
         {"modelName", value.modelName},
         {"actionMotion", value.actionMotion},
         {"forward", jsonValue(value.forward)},
         {"up", jsonValue(value.up)},
         {"horizon", value.driver.horizon},
         {"predictionSteps", value.driver.predictionSteps},
         {"sweeps", value.driver.sweeps},
         {"orientationWeight", value.driver.orientationWeight},
         {"angularVelocityWeight", value.driver.angularVelocityWeight}};
    const auto write = [&](const char* group) {
        return [&, group](const char* key, const char*, const auto& v) {
            j[group][key] = jsonValue(v);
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
    result.actionMotion = j.value("actionMotion", false);
    result.driver.horizon = j.value("horizon", result.driver.horizon);
    result.driver.predictionSteps = j.value("predictionSteps", result.driver.predictionSteps);
    result.driver.sweeps = j.value("sweeps", result.driver.sweeps);
    result.driver.orientationWeight = j.value("orientationWeight", result.driver.orientationWeight);
    result.driver.angularVelocityWeight =
        j.value("angularVelocityWeight", result.driver.angularVelocityWeight);
    if (j.contains("forward"))
        readJsonValue(j.at("forward"), result.forward);
    if (j.contains("up"))
        readJsonValue(j.at("up"), result.up);
    const auto read = [&](const char* group) {
        return [&, group](const char* key, const char*, auto& v) {
            if (j.contains(group) && j.at(group).contains(key))
                readJsonValue(j.at(group).at(key), v);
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
    return {{"position", jsonValue(s.transform.translation)},
            {"forward", jsonValue(s.transform.forward)},
            {"up", jsonValue(s.transform.up)},
            {"velocity", jsonValue(s.linearVelocity)},
            {"angular_velocity", jsonValue(s.angularVelocity)},
            {"engine_speed_rad_s", s.engineSpeedRadians},
            {"gear", s.gear},
            {"acceleration", jsonValue(frame.motion.linearAcceleration)},
            {"angular_acceleration", jsonValue(frame.motion.angularAcceleration)},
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
