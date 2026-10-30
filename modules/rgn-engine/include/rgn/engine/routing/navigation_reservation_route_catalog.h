#pragma once

#include <rgn/motion/control/navigation_reservation_catalog.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace rgn {
class MotionPlan;
/// Native profile-aware fine-route candidate generation, independent from CBS admission.
/// Engine/Studio group catalogs bias alternatives away from other bodies' start/goal regions
/// using unit additive spatial pressure in fixed-world provider spans. The original candidate
/// stays available; only continuous physical CBS admission certifies separation. C/Java group
/// entry points use the same native composition and settings.
enum class NavigationReservationRouteAlgorithm : std::uint32_t {
    spatialExclusion = 0,
    /// Pack smaller arrival regions around a shared Ground goal, then requery each target.
    /// Uses user waypoint precision, body bounds and tracking margin; every selected region
    /// stays inside the original arrival tolerance. Fixed-world single-span Ground only.
    arrivalSubregions = 1
};

struct NavigationReservationRouteCatalogSettings {
    NavigationReservationRouteAlgorithm algorithm{static_cast<NavigationReservationRouteAlgorithm>(
        configuration::defaults::runtime::reservationRouteCatalog::algorithm)};
    /// Upper bound per member, including its mandatory original route. Preparation
    /// admits every base before optional routes, then visits members by option ordinal.
    /// A certified optional point-grant exhaustion stops acquisition and is reported
    /// by the result; other resource/source/control failures still refuse the group.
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
        return (algorithm == NavigationReservationRouteAlgorithm::spatialExclusion
                || (algorithm == NavigationReservationRouteAlgorithm::arrivalSubregions
                    && maximumRoutes > 1))
               && maximumRoutes > 0 && std::isfinite(exclusionRadius) && exclusionRadius > 0
               && maximumBytes > 0;
    }
};
struct NavigationReservationCatalogPreparation {
    std::size_t preparedAgents{}, suppliedPoints{};
    /// Complete base cohort retained; optional acquisition stopped at the common point
    /// grant. CBS still certifies only the supplied finite catalog, never omitted routes.
    bool pointLimited{};
};
struct NavigationReservationRouteCatalogResult {
    NavigationReservationCatalogRecovery catalog;
    std::size_t fineQueries{};
    std::size_t preparedRoutes{};
    /// Largest admitted retained preparation size observed between native queries/forecasts.
    /// Native query scratch continues to use the owning Engine's shared admission ledger.
    std::size_t peakRetainedPreparationBytes{};
    NavigationReservationCatalogPreparation preparation;
};
/// Native shared candidate policy used by Engine and physical domain adapters such as Studio.
/// Group catalogs retain option zero as the original query; this adapter attempts positive indices.
/// Query-only entry point for spatialExclusion; arrivalSubregions requires group observations
/// and is composed by Engine/Studio. Null means no applicable continuous provider patch or an
/// unsupported/invalid configuration.
[[nodiscard]] std::optional<QueryOptions>
makeReservationRouteCandidateQuery(const MotionPlan& plan,
                                   const QueryOptions& original,
                                   std::size_t candidate,
                                   const NavigationReservationRouteCatalogSettings& settings);
} // namespace rgn
