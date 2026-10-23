#pragma once

#include <rgn/engine/routing/navigation_reservation_route_catalog.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "keys/reservation_route_catalog_keys.h"

namespace rgn_editor {
namespace reservation_route_catalog_fields =
    rgn_editor::serialization_keys::reservation_route_catalog;
} // namespace rgn_editor

namespace rgn_editor {
inline constexpr std::array reservationRouteNames{
    std::pair{rgn::NavigationReservationRouteAlgorithm::spatialExclusion,
              std::string_view{"spatial_exclusion"}},
    std::pair{rgn::NavigationReservationRouteAlgorithm::arrivalSubregions,
              std::string_view{"arrival_subregions"}}};

inline nlohmann::json
reservationRouteCatalogJson(bool enabled,
                            const rgn::NavigationReservationRouteCatalogSettings& settings) {
    std::string_view algorithm;
    for (const auto& [value, name] : reservationRouteNames)
        if (value == settings.algorithm)
            algorithm = name;
    if (algorithm.empty())
        throw std::runtime_error("Algorithme de catalogue inconnu");
    return {{reservation_route_catalog_fields::enabled, enabled},
            {reservation_route_catalog_fields::algorithm, algorithm},
            {reservation_route_catalog_fields::maximum_routes, settings.maximumRoutes},
            {reservation_route_catalog_fields::exclusion_radius, settings.exclusionRadius},
            {reservation_route_catalog_fields::maximum_bytes, settings.maximumBytes}};
}
inline void
readReservationRouteCatalogJson(const nlohmann::json& source,
                                bool& enabled,
                                rgn::NavigationReservationRouteCatalogSettings& settings) {
    enabled = source.value(reservation_route_catalog_fields::enabled, false);
    const auto algorithm =
        source.value(reservation_route_catalog_fields::algorithm, std::string("spatial_exclusion"));
    bool found{};
    for (const auto& [value, name] : reservationRouteNames)
        if (algorithm == name) {
            settings.strategy(value);
            found = true;
        }
    if (!found)
        throw std::runtime_error("Algorithme de catalogue inconnu");
    const auto size = [&](const char* key, std::size_t fallback) {
        const auto value = source.value(key, nlohmann::json(fallback));
        if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0
            || value.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Budget catalogue invalide");
        return value.get<std::size_t>();
    };
    settings.routes(size(reservation_route_catalog_fields::maximum_routes, settings.maximumRoutes))
        .bytes(size(reservation_route_catalog_fields::maximum_bytes, settings.maximumBytes))
        .radius(source.value(reservation_route_catalog_fields::exclusion_radius,
                             settings.exclusionRadius));
    if (!settings.valid())
        throw std::runtime_error("Configuration catalogue invalide");
}
} // namespace rgn_editor
