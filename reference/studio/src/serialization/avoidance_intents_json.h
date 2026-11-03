#pragma once
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/avoidance_intents.h>

#include "keys/avoidance_intents_keys.h"

namespace rgn_editor {
namespace avoidance_intents_fields = rgn_editor::serialization_keys::avoidance_intents;
} // namespace rgn_editor

namespace rgn_editor {
inline nlohmann::json avoidanceIntentsJson(const AvoidanceIntentPolicy& policy) {
    const auto& settings = policy.settings;
    return {{avoidance_intents_fields::mode,
             policy.mode == AvoidanceIntentMode::certifiedRecovery ? "certified_recovery"
                                                                   : "reactive_only"},
            {avoidance_intents_fields::maximumAgents, settings.maximumAgents},
            {avoidance_intents_fields::maximumForecastSteps, settings.maximumForecastSteps},
            {avoidance_intents_fields::maximumPairChecks, settings.maximumPairChecks},
            {avoidance_intents_fields::maximumBytes, settings.maximumBytes},
            {avoidance_intents_fields::retrySteps, settings.retrySteps},
            {avoidance_intents_fields::forecastAlgorithm,
             static_cast<unsigned>(settings.forecastAlgorithm)}};
}
inline void readAvoidanceIntents(const nlohmann::json& value, AvoidanceIntentPolicy& target) {
    const auto mode =
        value.value(avoidance_intents_fields::mode, std::string("certified_recovery"));
    if (mode != "certified_recovery" && mode != "reactive_only")
        throw std::invalid_argument("invalid avoidance intent mode");
    auto& settings = target.settings;
    settings.maximumAgents =
        value.value(avoidance_intents_fields::maximumAgents, settings.maximumAgents);
    settings.maximumForecastSteps =
        value.value(avoidance_intents_fields::maximumForecastSteps, settings.maximumForecastSteps);
    settings.maximumPairChecks =
        value.value(avoidance_intents_fields::maximumPairChecks, settings.maximumPairChecks);
    settings.maximumBytes =
        value.value(avoidance_intents_fields::maximumBytes, settings.maximumBytes);
    settings.retrySteps = value.value(avoidance_intents_fields::retrySteps, settings.retrySteps);
    const auto algorithm = value.value(avoidance_intents_fields::forecastAlgorithm,
                                       static_cast<unsigned>(settings.forecastAlgorithm));
    if (algorithm > static_cast<unsigned>(rgn::AvoidanceForecastAlgorithm::stopping))
        throw std::invalid_argument("invalid avoidance forecast algorithm");
    settings.forecast(static_cast<rgn::AvoidanceForecastAlgorithm>(algorithm));
    if (!settings.maximumAgents || !settings.maximumForecastSteps || !settings.maximumPairChecks
        || !settings.maximumBytes)
        throw std::invalid_argument("invalid avoidance intent budget");
    target.mode = mode == "certified_recovery" ? AvoidanceIntentMode::certifiedRecovery
                                               : AvoidanceIntentMode::reactiveOnly;
}
inline nlohmann::json avoidanceIntentAuditJson(const AvoidanceIntentAudit& audit) {
    constexpr std::array physicalStatuses{"success",
                                          "invalid_input",
                                          "unsupported_capability",
                                          "budget_exhausted",
                                          "terrain_rejected",
                                          "collision_rejected"};
    constexpr std::array names{"not_requested",
                               "success",
                               "invalid_input",
                               "unsupported_capability",
                               "stale",
                               "forecast_rejected",
                               "conflict",
                               "budget_exhausted",
                               "interrupted",
                               "physical_rejected"};
    constexpr std::array admissions{"none", "reactive", "forecast", "retained_forecast"};
    nlohmann::json results = nlohmann::json::object(), counts = nlohmann::json::object();
    for (std::size_t i = 0; i < names.size(); ++i)
        results[names[i]] = audit.outcomes[i];
    for (std::size_t i = 0; i < admissions.size(); ++i)
        counts[admissions[i]] = audit.admissions[i];
    return {
        {avoidance_intents_fields::admissions, counts},
        {avoidance_intents_fields::outcomes, results},
        {avoidance_intents_fields::forecast_steps, audit.forecastSteps},
        {avoidance_intents_fields::pair_checks, audit.pairChecks},
        {avoidance_intents_fields::peak_retained_bytes, audit.peakRetainedBytes},
        {avoidance_intents_fields::paced_refusals, audit.pacedRefusals},
        {avoidance_intents_fields::last,
         {{avoidance_intents_fields::admission,
           admissions[static_cast<std::size_t>(audit.last.admission)]},
          {avoidance_intents_fields::status, names[static_cast<std::size_t>(audit.last.status)]},
          {avoidance_intents_fields::forecast_status,
           static_cast<unsigned>(audit.last.forecastStatus)},
          {avoidance_intents_fields::reactive,
           {{avoidance_intents_fields::status,
             physicalStatuses.at(static_cast<std::size_t>(audit.last.reactive.status))},
            {avoidance_intents_fields::agent, audit.last.reactive.agent},
            {avoidance_intents_fields::iterations, audit.last.reactive.iterations}}},
          {avoidance_intents_fields::agent, audit.last.agent},
          {avoidance_intents_fields::other_agent, audit.last.otherAgent},
          {avoidance_intents_fields::reused_refusal, audit.last.reusedRefusal},
          {avoidance_intents_fields::conflict_seconds, audit.last.conflictSeconds}}}};
}
} // namespace rgn_editor
