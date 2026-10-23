#pragma once

#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>
#include <rgn_editor/coordination/cohorts/cohort_policy.h>

#include "keys/cohort_policy_keys.h"
#include "movement_prediction_modes_json.h"
#include "settings_json.h"

namespace rgn_editor {
namespace cohort_policy_fields = rgn_editor::serialization_keys::cohort_policy;
} // namespace rgn_editor

namespace rgn_editor {
inline nlohmann::json stationaryCohortJson(const StationaryCohortPolicy& policy) {
    if (!policy.valid())
        throw std::runtime_error("Configuration de cohorte invalide");
    const auto& grant = policy.grant;
    return {{cohort_policy_fields::enabled, policy.execution.enabled},
            {cohort_policy_fields::maximum_bodies, grant.maximumBodies},
            {cohort_policy_fields::maximum_orders, grant.maximumOrders},
            {cohort_policy_fields::maximum_certificate_checks, grant.maximumCertificateChecks},
            {cohort_policy_fields::tracking_margin, grant.trackingMargin},
            {cohort_policy_fields::time_step, grant.forecast.timeStep},
            {cohort_policy_fields::maximum_steps, grant.forecast.maximumSteps},
            {cohort_policy_fields::goal_hold_seconds, grant.forecast.goalHoldSeconds},
            {cohort_policy_fields::prediction_modes, movementPredictionModesJson(policy.modes)},
            {cohort_policy_fields::maximum_workspace_bytes, policy.execution.maximumWorkspaceBytes},
            {cohort_policy_fields::maximum_seconds, policy.execution.maximumSeconds}};
}
inline void readStationaryCohort(const nlohmann::json& source, StationaryCohortPolicy& policy) {
    if (!source.is_object())
        throw std::runtime_error("La cohorte attend un objet de configuration");
    StationaryCohortPolicy parsed;
    auto& grant = parsed.grant;
    parsed.execution.enabled =
        source.value(cohort_policy_fields::enabled, parsed.execution.enabled);
    grant.maximumBodies =
        readJsonSize(source, cohort_policy_fields::maximum_bodies, grant.maximumBodies);
    grant.maximumOrders =
        readJsonSize(source, cohort_policy_fields::maximum_orders, grant.maximumOrders);
    grant.maximumCertificateChecks = readJsonSize(
        source, cohort_policy_fields::maximum_certificate_checks, grant.maximumCertificateChecks);
    grant.trackingMargin =
        source.value(cohort_policy_fields::tracking_margin, grant.trackingMargin);
    grant.forecast.timeStep =
        source.value(cohort_policy_fields::time_step, grant.forecast.timeStep);
    grant.forecast.maximumSteps =
        readJsonSize(source, cohort_policy_fields::maximum_steps, grant.forecast.maximumSteps);
    grant.forecast.goalHoldSeconds =
        source.value(cohort_policy_fields::goal_hold_seconds, grant.forecast.goalHoldSeconds);
    if (source.contains(cohort_policy_fields::prediction_modes))
        parsed.modes =
            readMovementPredictionModes(source.at(cohort_policy_fields::prediction_modes));
    parsed.execution.maximumWorkspaceBytes =
        readJsonSize(source,
                     cohort_policy_fields::maximum_workspace_bytes,
                     parsed.execution.maximumWorkspaceBytes);
    parsed.execution.maximumSeconds =
        source.value(cohort_policy_fields::maximum_seconds, parsed.execution.maximumSeconds);
    if (!parsed.valid())
        throw std::runtime_error("Configuration de cohorte invalide");
    policy = std::move(parsed);
}
} // namespace rgn_editor
