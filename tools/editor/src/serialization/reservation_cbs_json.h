#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>

#include <limits>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

namespace bts_editor {
inline nlohmann::json
reservationCbsJson(const beyond_the_stars::NavigationReservationRecoverySettings& settings) {
    return {{"algorithm",
             settings.algorithm == beyond_the_stars::NavigationReservationAlgorithm::cbs
                 ? "cbs"
                 : "priority"},
            {"cbs",
             {{"maximum_nodes", settings.cbsSettings.maximumNodes},
              {"maximum_expansions", settings.cbsSettings.maximumExpansions},
              {"maximum_bytes", settings.cbsSettings.maximumBytes}}}};
}
inline void
readReservationCbsJson(const nlohmann::json& input,
                       beyond_the_stars::NavigationReservationRecoverySettings& settings) {
    const auto algorithm = input.value("algorithm", std::string("priority"));
    if (algorithm == "priority")
        settings.priority();
    else if (algorithm == "cbs")
        settings.cbs();
    else
        throw std::runtime_error("Algorithme de reservations inconnu");
    if (!input.contains("cbs"))
        return;
    const auto& cbs = input.at("cbs");
    const auto limit = [&](const char* key, std::size_t fallback) {
        const auto value = cbs.value(key, nlohmann::json(fallback));
        if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0
            || value.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Budget CBS invalide");
        return value.get<std::size_t>();
    };
    settings.cbsSettings.nodes(limit("maximum_nodes", settings.cbsSettings.maximumNodes))
        .expansions(limit("maximum_expansions", settings.cbsSettings.maximumExpansions))
        .bytes(limit("maximum_bytes", settings.cbsSettings.maximumBytes));
}
} // namespace bts_editor
