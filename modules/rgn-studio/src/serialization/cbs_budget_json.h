#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "keys/cbs_budget_keys.h"

namespace rgn_editor {
namespace cbs_budget_fields = rgn_editor::serialization_keys::cbs_budget;
} // namespace rgn_editor

namespace rgn_editor {
inline void writeCbsBudgetJson(nlohmann::json& output,
                               const rgn::NavigationReservationCbsSettings& settings) {
    const auto* capability = rgn::reservationCbsBudgetCapabilities(settings.budgetMode);
    if (!capability || !capability->acceptsSeconds(settings.maximumSeconds))
        throw std::runtime_error("Configuration de budget CBS invalide");
    output[cbs_budget_fields::budget_mode] = capability->key;
    output[cbs_budget_fields::maximum_seconds] = settings.maximumSeconds;
}
inline void readCbsBudgetJson(const nlohmann::json& input,
                              rgn::NavigationReservationCbsSettings& settings) {
    // Old scenes preserve fixed counts independently of future product defaults.
    const auto key = input.value(cbs_budget_fields::budget_mode, std::string("fixed"));
    const auto seconds = input.value(cbs_budget_fields::maximum_seconds, settings.maximumSeconds);
    for (const auto& capability : rgn::reservationCbsBudgetModes)
        if (key == capability.key && capability.acceptsSeconds(seconds)) {
            settings.budget(capability.mode).seconds(seconds);
            return;
        }
    throw std::runtime_error("Politique ou duree de budget CBS invalide");
}
} // namespace rgn_editor
