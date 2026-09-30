#pragma once
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>

#include <bts_editor/avoidance_intents.h>
#include <nlohmann/json.hpp>

namespace bts_editor {
inline nlohmann::json avoidanceIntentsJson(const AvoidanceIntentPolicy& policy) {
    const auto& settings = policy.settings;
    return {{"mode",
             policy.mode == AvoidanceIntentMode::certifiedRecovery ? "certified_recovery"
                                                                   : "reactive_only"},
            {"maximumAgents", settings.maximumAgents},
            {"maximumForecastSteps", settings.maximumForecastSteps},
            {"maximumPairChecks", settings.maximumPairChecks},
            {"maximumBytes", settings.maximumBytes},
            {"retrySteps", settings.retrySteps},
            {"forecastAlgorithm", static_cast<unsigned>(settings.forecastAlgorithm)}};
}
inline void readAvoidanceIntents(const nlohmann::json& value, AvoidanceIntentPolicy& target) {
    const auto mode = value.value("mode", std::string("certified_recovery"));
    if (mode != "certified_recovery" && mode != "reactive_only")
        throw std::invalid_argument("invalid avoidance intent mode");
    auto& settings = target.settings;
    settings.maximumAgents = value.value("maximumAgents", settings.maximumAgents);
    settings.maximumForecastSteps =
        value.value("maximumForecastSteps", settings.maximumForecastSteps);
    settings.maximumPairChecks = value.value("maximumPairChecks", settings.maximumPairChecks);
    settings.maximumBytes = value.value("maximumBytes", settings.maximumBytes);
    settings.retrySteps = value.value("retrySteps", settings.retrySteps);
    const auto algorithm =
        value.value("forecastAlgorithm", static_cast<unsigned>(settings.forecastAlgorithm));
    if (algorithm > static_cast<unsigned>(beyond_the_stars::AvoidanceForecastAlgorithm::stopping))
        throw std::invalid_argument("invalid avoidance forecast algorithm");
    settings.forecast(static_cast<beyond_the_stars::AvoidanceForecastAlgorithm>(algorithm));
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
        {"admissions", counts},
        {"outcomes", results},
        {"forecast_steps", audit.forecastSteps},
        {"pair_checks", audit.pairChecks},
        {"peak_retained_bytes", audit.peakRetainedBytes},
        {"paced_refusals", audit.pacedRefusals},
        {"last",
         {{"admission", admissions[static_cast<std::size_t>(audit.last.admission)]},
          {"status", names[static_cast<std::size_t>(audit.last.status)]},
          {"forecast_status", static_cast<unsigned>(audit.last.forecastStatus)},
          {"reactive",
           {{"status", physicalStatuses.at(static_cast<std::size_t>(audit.last.reactive.status))},
            {"agent", audit.last.reactive.agent},
            {"iterations", audit.last.reactive.iterations}}},
          {"agent", audit.last.agent},
          {"other_agent", audit.last.otherAgent},
          {"reused_refusal", audit.last.reusedRefusal},
          {"conflict_seconds", audit.last.conflictSeconds}}}};
}
} // namespace bts_editor
