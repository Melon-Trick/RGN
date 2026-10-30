#pragma once

#include <rgn/motion/control/navigation_reservation_recovery.h>

#include <limits>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "cbs_budget_json.h"
#include "cbs_search_json.h"
#include "keys/reservation_cbs_keys.h"

namespace rgn_editor {
namespace reservation_cbs_fields = rgn_editor::serialization_keys::reservation_cbs;
} // namespace rgn_editor

namespace rgn_editor {
inline nlohmann::json
reservationCbsJson(const rgn::NavigationReservationRecoverySettings& settings) {
    nlohmann::json result{
        {reservation_cbs_fields::algorithm,
         settings.algorithm == rgn::NavigationReservationAlgorithm::cbs ? "cbs" : "priority"},
        {reservation_cbs_fields::cbs,
         {{reservation_cbs_fields::maximum_nodes, settings.cbsSettings.maximumNodes},
          {reservation_cbs_fields::maximum_expansions, settings.cbsSettings.maximumExpansions},
          {reservation_cbs_fields::maximum_bytes, settings.cbsSettings.maximumBytes}}}};
    writeCbsSearchJson(result[reservation_cbs_fields::cbs], settings.cbsSettings);
    writeCbsBudgetJson(result[reservation_cbs_fields::cbs], settings.cbsSettings);
    return result;
}
inline void readReservationCbsJson(const nlohmann::json& input,
                                   rgn::NavigationReservationRecoverySettings& settings) {
    const auto algorithm = input.value(reservation_cbs_fields::algorithm, std::string("priority"));
    if (algorithm == "priority")
        settings.priority();
    else if (algorithm == "cbs")
        settings.cbs();
    else
        throw std::runtime_error("Algorithme de reservations inconnu");
    if (!input.contains(reservation_cbs_fields::cbs)) {
        readCbsSearchJson(nlohmann::json::object(), settings.cbsSettings);
        readCbsBudgetJson(nlohmann::json::object(), settings.cbsSettings);
        return;
    }
    const auto& cbs = input.at(reservation_cbs_fields::cbs);
    readCbsSearchJson(cbs, settings.cbsSettings);
    readCbsBudgetJson(cbs, settings.cbsSettings);
    const auto limit = [&](const char* key, std::size_t fallback, bool allowZero = false) {
        const auto value = cbs.value(key, nlohmann::json(fallback));
        if (!value.is_number_unsigned() || (!allowZero && value.get<std::uint64_t>() == 0)
            || value.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Budget CBS invalide");
        return value.get<std::size_t>();
    };
    const bool automatic =
        !rgn::reservationCbsBudgetCapabilities(settings.cbsSettings.budgetMode)->fixedCounts;
    settings.cbsSettings
        .nodes(limit(
            reservation_cbs_fields::maximum_nodes, settings.cbsSettings.maximumNodes, automatic))
        .expansions(limit(reservation_cbs_fields::maximum_expansions,
                          settings.cbsSettings.maximumExpansions,
                          automatic))
        .bytes(limit(reservation_cbs_fields::maximum_bytes, settings.cbsSettings.maximumBytes));
}
} // namespace rgn_editor
