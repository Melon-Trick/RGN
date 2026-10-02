#pragma once

#include <rgn/engine/routing/navigation_reservation_route_catalog.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

namespace rgn_editor {
inline nlohmann::json
reservationRouteCatalogJson(bool enabled,
                            const rgn::NavigationReservationRouteCatalogSettings& settings) {
    return {{"enabled", enabled},
            {"algorithm", "spatial_exclusion"},
            {"maximum_routes", settings.maximumRoutes},
            {"exclusion_radius", settings.exclusionRadius},
            {"maximum_bytes", settings.maximumBytes}};
}
inline void
readReservationRouteCatalogJson(const nlohmann::json& source,
                                bool& enabled,
                                rgn::NavigationReservationRouteCatalogSettings& settings) {
    enabled = source.value("enabled", false);
    if (source.value("algorithm", std::string("spatial_exclusion")) != "spatial_exclusion")
        throw std::runtime_error("Algorithme de catalogue inconnu");
    const auto size = [&](const char* key, std::size_t fallback) {
        const auto value = source.value(key, nlohmann::json(fallback));
        if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0
            || value.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Budget catalogue invalide");
        return value.get<std::size_t>();
    };
    settings.routes(size("maximum_routes", settings.maximumRoutes))
        .bytes(size("maximum_bytes", settings.maximumBytes))
        .radius(source.value("exclusion_radius", settings.exclusionRadius));
    if (!settings.valid())
        throw std::runtime_error("Configuration catalogue invalide");
}
} // namespace rgn_editor
