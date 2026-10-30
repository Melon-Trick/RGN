#pragma once

#include <rgn/motion/control/navigation_cbs_reservations.h>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace rgn {
/// Measured work for this synchronous search, including a refused search. Conflict witnesses
/// may repeat across states; admitted bytes exclude borrowed inputs and allocator metadata.
struct NavigationReservationCbsMetrics {
    std::size_t highLevelAdmissions{}, expansions{}, conflictWitnesses{}, peakAdmittedBytes{};
    double totalArrivalSeconds{};
};
/// Explicit common destination region; every physical terminal must lie inside it.
/// Use the application's existing arrival tolerance, never to waive geometry or separation.
struct NavigationReservationDestination {
    Vec3 position;
    float tolerance{};
};
/// Borrowed complete physical predictions for one agent. Every option shares its owner,
/// revision, body, observed movement state and physical destination. The caller certifies
/// each terrain/capability/action forecast; no intermediate retiming is introduced here.
struct NavigationPreparedReservationCatalog {
    std::span<const NavigationPreparedReservation> routes;
    /// Omitted: terminal positions must match exactly. Engine supplies its captured controller
    /// goal.
    std::optional<NavigationReservationDestination> destination = std::nullopt;
};

/// A finite-catalog result. Each selectedRoutes entry identifies the exact input forecast
/// whose internal motion was retained, with only an optional departure wait added.
struct NavigationReservationCatalogRecovery {
    NavigationReservationRecovery recovery;
    std::vector<std::size_t> selectedRoutes;
    NavigationReservationCbsMetrics metrics;
};

/// Shared physical CBS over a finite catalog. Exact search minimizes the sum of
/// prepared physical arrival times; boundedArrival guarantees at most the configured
/// maximumObjectiveFactor times that finite-catalog optimum. This does not bound
/// observed execution latency or prove global optimality outside the supplied routes.
/// maximumPoints bounds all supplied forecast knots, including unselected alternatives;
/// CBS byte/work/node quotas include catalog enumeration and the common search frontier.
/// This is complete only within the supplied routes and the configured departure horizon.
[[nodiscard]] NavigationReservationCatalogRecovery
previewCbsReservationCatalog(const NavigationReservations& table,
                             std::span<const NavigationPreparedReservationCatalog> agents,
                             const NavigationReservationRecoverySettings& recovery = {},
                             const NavigationReservationCbsSettings& settings = {},
                             const QueryControl& control = {});

/// Revalidate route generations before calling; publish all selected schedules atomically.
/// Engine uses the checked internal transaction to validate again and install the selected
/// controllers without allocation after successful table publication.
[[nodiscard]] NavigationReservationCatalogRecovery
publishCbsReservationCatalog(NavigationReservations& table,
                             std::span<const NavigationPreparedReservationCatalog> agents,
                             const NavigationReservationRecoverySettings& recovery = {},
                             const NavigationReservationCbsSettings& settings = {},
                             const QueryControl& control = {});
} // namespace rgn
