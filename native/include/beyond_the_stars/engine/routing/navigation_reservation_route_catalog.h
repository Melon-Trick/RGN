#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_catalog.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace beyond_the_stars {
class MotionPlan;
/// Native profile-aware fine-route candidate generation, independent from CBS admission.
enum class NavigationReservationRouteAlgorithm : std::uint32_t {
    spatialExclusion = 0
};

struct NavigationReservationRouteCatalogSettings {
    NavigationReservationRouteAlgorithm algorithm{static_cast<NavigationReservationRouteAlgorithm>(
        configuration::defaults::runtime::reservationRouteCatalog::algorithm)};
    std::size_t maximumRoutes{
        configuration::defaults::runtime::reservationRouteCatalog::maximumRoutes};
    float exclusionRadius{
        configuration::defaults::runtime::reservationRouteCatalog::exclusionRadius};
    std::size_t maximumBytes{
        configuration::defaults::runtime::reservationRouteCatalog::maximumBytes};

    NavigationReservationRouteCatalogSettings&
    strategy(NavigationReservationRouteAlgorithm value) noexcept {
        algorithm = value;
        return *this;
    }
    NavigationReservationRouteCatalogSettings& routes(std::size_t value) noexcept {
        maximumRoutes = value;
        return *this;
    }
    NavigationReservationRouteCatalogSettings& radius(float value) noexcept {
        exclusionRadius = value;
        return *this;
    }
    NavigationReservationRouteCatalogSettings& bytes(std::size_t value) noexcept {
        maximumBytes = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return algorithm == NavigationReservationRouteAlgorithm::spatialExclusion
               && maximumRoutes > 0 && std::isfinite(exclusionRadius) && exclusionRadius > 0
               && maximumBytes > 0;
    }
};
struct NavigationReservationRouteCatalogResult {
    NavigationReservationCatalogRecovery catalog;
    std::size_t fineQueries{};
    std::size_t preparedRoutes{};
    /// Largest admitted retained preparation size observed between native queries/forecasts.
    /// Native query scratch continues to use the owning Engine's shared admission ledger.
    std::size_t peakRetainedPreparationBytes{};
};
/// Native shared candidate policy used by Engine and physical domain adapters such as Studio.
/// Option zero is the original query; positive indices attempt one bounded spatial alternative.
/// Null means no applicable continuous provider patch or an unsupported/invalid configuration.
[[nodiscard]] std::optional<QueryOptions>
makeReservationRouteCandidateQuery(const MotionPlan& plan,
                                   const QueryOptions& original,
                                   std::size_t candidate,
                                   const NavigationReservationRouteCatalogSettings& settings);
} // namespace beyond_the_stars
