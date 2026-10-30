#pragma once

#include <stdexcept>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/actions/settings.h>

#include "keys/actor_actions_keys.h"
#include "size_json.h"

namespace rgn_editor {
namespace actor_actions_fields = rgn_editor::serialization_keys::actor_actions;
inline void to_json(nlohmann::json& json, const ActorActionSettings& value) {
    if (!value.valid())
        throw std::invalid_argument("Configuration d'action invalide");
    json = {{actor_actions_fields::timeout_seconds, value.timeoutSeconds},
            {actor_actions_fields::gravity_acceleration, value.gravityAcceleration},
            {actor_actions_fields::sample_seconds, value.sampleSeconds},
            {actor_actions_fields::maximum_action_points, value.maximumActionPoints},
            {actor_actions_fields::maximum_plan_points, value.maximumPlanPoints},
            {actor_actions_fields::upper_edge_clearance, value.upperEdgeClearance},
            {actor_actions_fields::access_projection_cells, value.accessProjectionCells}};
}
inline void from_json(const nlohmann::json& json, ActorActionSettings& value) {
    ActorActionSettings result;
    result.timeoutSeconds =
        json.value(actor_actions_fields::timeout_seconds, result.timeoutSeconds);
    result.gravityAcceleration =
        json.value(actor_actions_fields::gravity_acceleration, result.gravityAcceleration);
    result.sampleSeconds = json.value(actor_actions_fields::sample_seconds, result.sampleSeconds);
    result.maximumActionPoints =
        readJsonSize(json, actor_actions_fields::maximum_action_points, result.maximumActionPoints);
    result.maximumPlanPoints =
        readJsonSize(json, actor_actions_fields::maximum_plan_points, result.maximumPlanPoints);
    result.upperEdgeClearance =
        json.value(actor_actions_fields::upper_edge_clearance, result.upperEdgeClearance);
    result.accessProjectionCells =
        json.value(actor_actions_fields::access_projection_cells, result.accessProjectionCells);
    if (!result.valid())
        throw std::invalid_argument("Configuration d'action invalide");
    value = result;
}
} // namespace rgn_editor
