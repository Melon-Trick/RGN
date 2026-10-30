#pragma once
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>
#include <rgn_editor/dynamics_fields.h>

#include "keys/dynamics_keys.h"
#include "value_json.h"

namespace rgn_editor {
namespace dynamics_fields = rgn_editor::serialization_keys::dynamics;
} // namespace rgn_editor

namespace rgn_editor {
inline void to_json(nlohmann::json& j, const ActorDynamics& value) {
    j = {{dynamics_fields::kind, static_cast<int>(value.kind)},
         {dynamics_fields::modelName, value.modelName},
         {dynamics_fields::actionMotion, value.actionMotion},
         {dynamics_fields::forward, jsonValue(value.forward)},
         {dynamics_fields::up, jsonValue(value.up)},
         {dynamics_fields::horizon, value.driver.horizon},
         {dynamics_fields::predictionSteps, value.driver.predictionSteps},
         {dynamics_fields::sweeps, value.driver.sweeps},
         {dynamics_fields::orientationWeight, value.driver.orientationWeight},
         {dynamics_fields::angularVelocityWeight, value.driver.angularVelocityWeight}};
    const auto write = [&](const char* group) {
        return [&, group](const char* key, const char*, const auto& v) {
            j[group][key] = jsonValue(v);
        };
    };
    visitVehicle(value.vehicle, write(dynamics_fields::vehicle));
    visitSixDof(value.sixDof, write(dynamics_fields::sixDof));
    visitEnvironment(value.environment, write(dynamics_fields::environment));
}
inline void from_json(const nlohmann::json& j, ActorDynamics& value) {
    ActorDynamics result;
    result.kind = static_cast<DynamicsKind>(j.value(dynamics_fields::kind, 0));
    result.modelName = j.value(dynamics_fields::modelName, std::string{});
    result.actionMotion = j.value(dynamics_fields::actionMotion, false);
    result.driver.horizon = j.value(dynamics_fields::horizon, result.driver.horizon);
    result.driver.predictionSteps =
        j.value(dynamics_fields::predictionSteps, result.driver.predictionSteps);
    result.driver.sweeps = j.value(dynamics_fields::sweeps, result.driver.sweeps);
    result.driver.orientationWeight =
        j.value(dynamics_fields::orientationWeight, result.driver.orientationWeight);
    result.driver.angularVelocityWeight =
        j.value(dynamics_fields::angularVelocityWeight, result.driver.angularVelocityWeight);
    if (j.contains(dynamics_fields::forward))
        readJsonValue(j.at(dynamics_fields::forward), result.forward);
    if (j.contains(dynamics_fields::up))
        readJsonValue(j.at(dynamics_fields::up), result.up);
    const auto read = [&](const char* group) {
        return [&, group](const char* key, const char*, auto& v) {
            if (j.contains(group) && j.at(group).contains(key))
                readJsonValue(j.at(group).at(key), v);
        };
    };
    visitVehicle(result.vehicle, read(dynamics_fields::vehicle));
    visitSixDof(result.sixDof, read(dynamics_fields::sixDof));
    visitEnvironment(result.environment, read(dynamics_fields::environment));
    if (!result.valid())
        throw std::invalid_argument("Configuration dynamique invalide");
    value = std::move(result);
}
inline nlohmann::json dynamicsFrameJson(const DynamicsFrame& frame) {
    const auto& s = frame.motion.state;
    const auto& c = frame.control;
    nlohmann::json result{
        {dynamics_fields::position, jsonValue(s.transform.translation)},
        {dynamics_fields::forward, jsonValue(s.transform.forward)},
        {dynamics_fields::up, jsonValue(s.transform.up)},
        {dynamics_fields::velocity, jsonValue(s.linearVelocity)},
        {dynamics_fields::angular_velocity, jsonValue(s.angularVelocity)},
        {dynamics_fields::engine_speed_rad_s, s.engineSpeedRadians},
        {dynamics_fields::gear, s.gear},
        {dynamics_fields::acceleration, jsonValue(frame.motion.linearAcceleration)},
        {dynamics_fields::angular_acceleration, jsonValue(frame.motion.angularAcceleration)},
        {dynamics_fields::traction_usage, frame.motion.tractionUsage},
        {dynamics_fields::rollover_risk, frame.motion.rolloverRisk},
        {dynamics_fields::stalled, frame.motion.stalled},
        {dynamics_fields::model_steps, frame.modelSteps},
        {dynamics_fields::control,
         {{dynamics_fields::throttle, c.throttle},
          {dynamics_fields::brake, c.brake},
          {dynamics_fields::steering, c.steering},
          {dynamics_fields::pitch, c.pitch},
          {dynamics_fields::yaw, c.yaw},
          {dynamics_fields::roll, c.roll},
          {dynamics_fields::lift, c.lift}}}};
    if (frame.receipt) {
        const auto& receipt = *frame.receipt;
        nlohmann::json stamp = nullptr;
        if (receipt.constraint) {
            stamp = {{dynamics_fields::domain, receipt.constraint->domain.value()},
                     {dynamics_fields::source, receipt.constraint->source},
                     {dynamics_fields::revision, receipt.constraint->revision}};
        }
        // Native closed origin identities are serialized verbatim, not as
        // presentation labels or values inferred from model work/completion.
        result[dynamics_fields::step_receipt] = {
            {dynamics_fields::origin, static_cast<unsigned>(receipt.origin)},
            {dynamics_fields::constraint, std::move(stamp)}};
    }
    return result;
}
} // namespace rgn_editor
