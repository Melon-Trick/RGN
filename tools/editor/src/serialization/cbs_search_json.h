#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>

#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
namespace rgn_editor {
inline void writeCbsSearchJson(nlohmann::json& output,
                               const rgn::NavigationReservationCbsSettings& settings) {
    const auto* capability = rgn::reservationCbsSearchCapabilities(settings.searchAlgorithm);
    if (!capability || !capability->acceptsFactor(settings.maximumObjectiveFactor))
        throw std::runtime_error("Configuration de recherche CBS invalide");
    output["search_algorithm"] = capability->key;
    output["maximum_objective_factor"] = settings.maximumObjectiveFactor;
}
inline void readCbsSearchJson(const nlohmann::json& input,
                              rgn::NavigationReservationCbsSettings& settings) {
    const auto key = input.value("search_algorithm", std::string("exact"));
    const auto factor = input.value("maximum_objective_factor", 1.);
    for (const auto& capability : rgn::reservationCbsSearchAlgorithms)
        if (key == capability.key && capability.acceptsFactor(factor)) {
            settings.search(capability.algorithm).factor(factor);
            return;
        }
    throw std::runtime_error("Famille ou facteur de recherche CBS invalide");
}
} // namespace rgn_editor
