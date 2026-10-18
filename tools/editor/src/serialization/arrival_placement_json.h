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
namespace rgn_editor {
inline std::string_view arrivalPlacementName(rgn::NavigationArrivalPlacementAlgorithm algorithm) {
    for (const auto& [value, name] : arrivalPlacementNames)
        if (value == algorithm)
            return name;
    throw std::runtime_error("Algorithme de placement inconnu");
}
inline nlohmann::json arrivalPlacementJson(const ArrivalPlacementPolicy& policy) {
    return {{"enabled", policy.enabled},
            {"allow_rested_retarget", policy.allowRestedRetarget},
            {"allow_stationary_guidance", policy.allowStationaryGuidance},
            {"guidance_pair_checks", policy.guidancePairChecks},
            {"algorithm", arrivalPlacementName(policy.algorithm)},
            {"option", policy.option},
            {"maximum_options", policy.maximumOptions},
            {"margin", policy.margin},
            {"maximum_agents", policy.maximumAgents},
            {"maximum_preparation_bytes", policy.maximumPreparationBytes}};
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
        const auto value = source.value(name, nlohmann::json(fallback));
        if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0
            || value.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Plafond de placement invalide");
        return value.get<std::size_t>();
    };
    policy.enabled = source.value("enabled", policy.enabled);
    policy.allowRestedRetarget = source.value("allow_rested_retarget", policy.allowRestedRetarget);
    policy.allowStationaryGuidance =
        source.value("allow_stationary_guidance", policy.allowStationaryGuidance);
    policy.guidancePairChecks = size("guidance_pair_checks", policy.guidancePairChecks);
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
