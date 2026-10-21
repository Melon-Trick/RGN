#pragma once

#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>
#include <rgn_editor/coordination/cohorts/cohort_policy.h>

#include "movement_prediction_modes_json.h"
#include "settings_json.h"

namespace rgn_editor {
inline nlohmann::json stationaryCohortJson(const StationaryCohortPolicy& policy) {
    if (!policy.valid())
        throw std::runtime_error("Configuration de cohorte invalide");
    const auto& grant = policy.grant;
    return {{"enabled", policy.execution.enabled},
            {"maximum_bodies", grant.maximumBodies},
            {"maximum_orders", grant.maximumOrders},
            {"maximum_certificate_checks", grant.maximumCertificateChecks},
            {"tracking_margin", grant.trackingMargin},
            {"time_step", grant.forecast.timeStep},
            {"maximum_steps", grant.forecast.maximumSteps},
            {"goal_hold_seconds", grant.forecast.goalHoldSeconds},
            {"prediction_modes", movementPredictionModesJson(policy.modes)},
            {"maximum_workspace_bytes", policy.execution.maximumWorkspaceBytes},
            {"maximum_seconds", policy.execution.maximumSeconds}};
}
inline void readStationaryCohort(const nlohmann::json& source, StationaryCohortPolicy& policy) {
    if (!source.is_object())
        throw std::runtime_error("La cohorte attend un objet de configuration");
    StationaryCohortPolicy parsed;
    auto& grant = parsed.grant;
    parsed.execution.enabled = source.value("enabled", parsed.execution.enabled);
    grant.maximumBodies = readJsonSize(source, "maximum_bodies", grant.maximumBodies);
    grant.maximumOrders = readJsonSize(source, "maximum_orders", grant.maximumOrders);
    grant.maximumCertificateChecks =
        readJsonSize(source, "maximum_certificate_checks", grant.maximumCertificateChecks);
    grant.trackingMargin = source.value("tracking_margin", grant.trackingMargin);
    grant.forecast.timeStep = source.value("time_step", grant.forecast.timeStep);
    grant.forecast.maximumSteps =
        readJsonSize(source, "maximum_steps", grant.forecast.maximumSteps);
    grant.forecast.goalHoldSeconds =
        source.value("goal_hold_seconds", grant.forecast.goalHoldSeconds);
    if (source.contains("prediction_modes"))
        parsed.modes = readMovementPredictionModes(source.at("prediction_modes"));
    parsed.execution.maximumWorkspaceBytes =
        readJsonSize(source, "maximum_workspace_bytes", parsed.execution.maximumWorkspaceBytes);
    parsed.execution.maximumSeconds =
        source.value("maximum_seconds", parsed.execution.maximumSeconds);
    if (!parsed.valid())
        throw std::runtime_error("Configuration de cohorte invalide");
    policy = std::move(parsed);
}
} // namespace rgn_editor
