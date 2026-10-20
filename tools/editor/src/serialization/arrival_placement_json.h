#pragma once

#include <rgn/planning/coordination/navigation_arrival_placement.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>
#include <rgn_editor/coordination/arrival/placement.h>

#include "settings_json.h"
namespace rgn_editor {
inline std::string_view arrivalPlacementName(rgn::NavigationArrivalPlacementAlgorithm algorithm) {
    for (const auto& [value, name] : arrivalPlacementNames)
        if (value == algorithm)
            return name;
    throw std::runtime_error("Algorithme de placement inconnu");
}
inline nlohmann::json arrivalPlacementJson(const ArrivalPlacementPolicy& policy) {
    nlohmann::json result{{"enabled", policy.enabled},
                          {"allow_rested_retarget", policy.allowRestedRetarget},
                          {"allow_stationary_guidance", policy.allowStationaryGuidance},
                          {"guidance_pair_checks", policy.guidancePairChecks},
                          {"algorithm", arrivalPlacementName(policy.algorithm)},
                          {"option", policy.option},
                          {"maximum_options", policy.maximumOptions},
                          {"margin", policy.margin},
                          {"maximum_agents", policy.maximumAgents},
                          {"maximum_preparation_bytes", policy.maximumPreparationBytes}};
    if (policy.guidanceRouting)
        result["guidance_routing"] = *policy.guidanceRouting;
    for (const auto& [value, name] : stationaryVisibilityNames)
        if (value == policy.guidanceVisibilityPolicy)
            result["guidance_visibility"] = name;
    if (policy.guidancePredictionModes) {
        auto& modes = result["guidance_prediction_modes"] = nlohmann::json::array();
        for (const auto mode : *policy.guidancePredictionModes)
            modes.push_back(static_cast<std::int32_t>(mode));
    }
    return result;
}
inline void readArrivalPlacement(const nlohmann::json& source, ArrivalPlacementPolicy& policy) {
    const auto algorithm =
        source.value("algorithm", std::string(arrivalPlacementName(policy.algorithm)));
    bool found{};
    for (const auto& [value, name] : arrivalPlacementNames)
        if (algorithm == name) {
            policy.algorithm = value;
            found = true;
        }
    if (!found)
        throw std::runtime_error("Algorithme de placement inconnu");
    const auto size = [&](const char* name, std::size_t fallback) {
        const auto value = readJsonSize(source, name, fallback);
        if (value == 0)
            throw std::runtime_error("Plafond de placement invalide");
        return value;
    };
    policy.enabled = source.value("enabled", policy.enabled);
    policy.allowRestedRetarget = source.value("allow_rested_retarget", policy.allowRestedRetarget);
    policy.allowStationaryGuidance =
        source.value("allow_stationary_guidance", policy.allowStationaryGuidance);
    policy.guidancePairChecks = size("guidance_pair_checks", policy.guidancePairChecks);
    if (source.contains("guidance_visibility")) {
        bool matched{};
        const auto name = source.at("guidance_visibility").get<std::string>();
        for (const auto& [value, label] : stationaryVisibilityNames)
            if (name == label) {
                policy.guidanceVisibilityPolicy = value;
                matched = true;
            }
        if (!matched)
            throw std::runtime_error("Politique de visibilite de guidance inconnue");
    }
    if (source.contains("guidance_prediction_modes")) {
        const auto& modes = source.at("guidance_prediction_modes");
        policy.guidancePredictionModes.reset();
        if (!modes.is_null()) {
            if (!modes.is_array())
                throw std::runtime_error("Les modes de guidance attendent une liste ordonnee");
            auto& selected = policy.guidancePredictionModes.emplace();
            selected.reserve(modes.size());
            for (const auto& mode : modes) {
                if (!mode.is_number_integer() || mode < std::numeric_limits<std::int32_t>::min()
                    || mode > std::numeric_limits<std::int32_t>::max())
                    throw std::runtime_error("Identite de prevision invalide");
                selected.push_back(
                    static_cast<rgn::MovementPredictionMode>(mode.get<std::int32_t>()));
            }
        }
    }
    if (source.contains("guidance_routing")) {
        if (source.at("guidance_routing").is_null())
            policy.guidanceRouting.reset();
        else
            policy.guidanceRouting =
                source.at("guidance_routing").get<rgn::NavigationIncrementalSettings>();
    }
    policy.option = size("option", policy.option);
    policy.maximumOptions = size("maximum_options", policy.maximumOptions);
    policy.maximumAgents = size("maximum_agents", policy.maximumAgents);
    policy.maximumPreparationBytes =
        size("maximum_preparation_bytes", policy.maximumPreparationBytes);
    policy.margin = source.value("margin", policy.margin);
    if (!policy.valid())
        throw std::runtime_error("Configuration de placement invalide");
}
} // namespace rgn_editor
