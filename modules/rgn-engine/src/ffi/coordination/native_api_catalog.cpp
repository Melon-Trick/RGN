#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/ffi/coordination/native_api_prepared_shared.h>
#include <rgn/ffi/coordination/native_api_reservation_shared.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_prediction.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
RgnNavigationStatus
outputStatus(const RgnReservationCatalogBuffer* output, std::uint64_t count, std::uint64_t points) {
    if (!validStructure(output, offsetof(RgnReservationCatalogBuffer, prepared_agents)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid catalog output");
    const auto status = recoveryBufferStatus(output->recovery, count, points);
    if (status != RGN_NAVIGATION_SUCCESS)
        return status;
    if (!output->selected_routes || output->selected_capacity < count)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "catalog selection output capacity");
    return RGN_NAVIGATION_SUCCESS;
}
void copyPreparation(const NavigationReservationCatalogPreparation& preparation,
                     RgnReservationCatalogBuffer& output) noexcept {
    if (hasField(&output,
                 offsetof(RgnReservationCatalogBuffer, point_limited),
                 sizeof(output.point_limited))) {
        output.prepared_agents = preparation.preparedAgents;
        output.supplied_points = preparation.suppliedPoints;
        output.point_limited = preparation.pointLimited;
    }
}
void copyCatalog(const NavigationReservationCatalogRecovery& result,
                 RgnReservationCatalogBuffer& output) noexcept {
    copyRecovery(result.recovery, *output.recovery);
    output.selected_count = result.selectedRoutes.size();
    for (std::size_t i = 0; i < result.selectedRoutes.size(); ++i)
        output.selected_routes[i] = result.selectedRoutes[i];
    output.high_level_admissions = result.metrics.highLevelAdmissions;
    output.expansions = result.metrics.expansions;
    output.conflict_witnesses = result.metrics.conflictWitnesses;
    output.peak_admitted_bytes = result.metrics.peakAdmittedBytes;
    output.total_arrival_seconds = result.metrics.totalArrivalSeconds;
    output.fine_queries = output.prepared_routes = output.peak_retained_preparation_bytes = 0;
    copyPreparation({}, output);
}
template <class Operation>
RgnNavigationStatus preparedCatalog(const RgnReservations* table,
                                    const RgnPreparedReservationCatalog* input,
                                    std::uint64_t count,
                                    const RgnReservationRecoverySettings* settings,
                                    RgnReservationCatalogBuffer* output,
                                    Operation operation) {
    const auto config = recoverySettings(settings);
    if (!table || !table->value || !input || !count || !config || count > config->maximumAgents)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid prepared catalog");
    const auto checked = outputStatus(output, count, config->maximumPoints);
    if (checked != RGN_NAVIGATION_SUCCESS)
        return checked;
    return protect([&]() -> RgnNavigationStatus {
        std::size_t totalRoutes{};
        for (std::size_t i = 0; i < count; ++i) {
            if (!input[i].routes || !input[i].route_count)
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "empty route catalog");
            // Every valid forecast has at least two knots. Reject before allocating transport.
            if (input[i].route_count > config->maximumPoints / 2 - totalRoutes)
                return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "catalog input point quota");
            totalRoutes += static_cast<std::size_t>(input[i].route_count);
        }
        std::vector<NavigationPreparedReservation> prepared(totalRoutes);
        std::vector<NavigationPreparedReservationCatalog> catalogs;
        catalogs.reserve(static_cast<std::size_t>(count));
        std::size_t offset{}, points{};
        for (std::size_t i = 0; i < count; ++i) {
            const auto routes = static_cast<std::size_t>(input[i].route_count);
            for (std::size_t j = 0; j < routes; ++j) {
                const auto status = decodePreparedReservation(
                    *table, input[i].routes[j], *config, points, prepared[offset + j]);
                if (status != RGN_NAVIGATION_SUCCESS)
                    return status;
            }
            catalogs.push_back(
                {std::span<const NavigationPreparedReservation>{prepared}.subspan(offset, routes)});
            if (input[i].destination)
                catalogs.back().destination = NavigationReservationDestination{
                    convert(input[i].destination->position), input[i].destination->tolerance};
            offset += routes;
        }
        const auto result = operation(*table->value, catalogs, *config, config->cbsSettings);
        copyCatalog(result, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
std::optional<NavigationReservationRouteCatalogSettings>
routeSettings(const RgnReservationRouteCatalogSettings* input) {
    if (!validStructure(input, sizeof(*input))
        || input->maximum_routes > std::numeric_limits<std::size_t>::max()
        || input->maximum_bytes > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    auto result = NavigationReservationRouteCatalogSettings{}
                      .routes(static_cast<std::size_t>(input->maximum_routes))
                      .bytes(static_cast<std::size_t>(input->maximum_bytes))
                      .radius(input->exclusion_radius);
    result.algorithm = static_cast<NavigationReservationRouteAlgorithm>(input->algorithm);
    return result.valid() ? std::optional{result} : std::nullopt;
}
RgnNavigationStatus engineCatalog(RgnNavigationEngine* engine,
                                  RgnReservations* table,
                                  const RgnReservationModelObservation* input,
                                  std::uint64_t count,
                                  const RgnVec3* destinations,
                                  const RgnReservationRouteCatalogSettings* routes,
                                  const RgnReservationRecoverySettings* recovery,
                                  RgnReservationCatalogBuffer* output,
                                  const RgnActionPredictionCallback* predictors,
                                  void* const* contexts) {
    const auto config = routeSettings(routes);
    const auto settings = recoverySettings(recovery);
    if (!engine || !engine->value || !table || !table->value || !input || !count || !config
        || !settings || count > settings->maximumAgents
        || ((predictors == nullptr) != (contexts == nullptr)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine route catalog");
    const auto checked = outputStatus(output, count, settings->maximumPoints);
    if (checked != RGN_NAVIGATION_SUCCESS)
        return checked;
    return protect([&]() -> RgnNavigationStatus {
        auto observations = recoveryObservations(input, static_cast<std::size_t>(count));
        if (!observations)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid catalog observation");
        if (predictors)
            for (std::size_t i = 0; i < count; ++i)
                (*observations)[i].actionPrediction = actionPredictor(predictors[i], contexts[i]);
        std::vector<Vec3> goals;
        if (destinations) {
            goals.reserve(static_cast<std::size_t>(count));
            for (std::size_t i = 0; i < count; ++i)
                goals.push_back(convert(destinations[i]));
        }
        const auto result = destinations
                                ? engine->value->navigateReservationCatalog(
                                      *table->value, *observations, goals, *config, *settings)
                                : engine->value->replanReservationCatalog(
                                      *table->value, *observations, *config, *settings);
        copyCatalog(result.catalog, *output);
        output->fine_queries = result.fineQueries;
        output->prepared_routes = result.preparedRoutes;
        output->peak_retained_preparation_bytes = result.peakRetainedPreparationBytes;
        copyPreparation(result.preparation, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_preview_catalog(const RgnReservations* table,
                                 const RgnPreparedReservationCatalog* input,
                                 uint64_t count,
                                 const RgnReservationRecoverySettings* settings,
                                 RgnReservationCatalogBuffer* output) {
    return preparedCatalog(
        table,
        input,
        count,
        settings,
        output,
        [](const auto& source, auto agents, const auto& recovery, const auto& cbs) {
            return previewCbsReservationCatalog(source, agents, recovery, cbs);
        });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_publish_catalog(RgnReservations* table,
                                 const RgnPreparedReservationCatalog* input,
                                 uint64_t count,
                                 const RgnReservationRecoverySettings* settings,
                                 RgnReservationCatalogBuffer* output) {
    return preparedCatalog(table,
                           input,
                           count,
                           settings,
                           output,
                           [](auto& source, auto agents, const auto& recovery, const auto& cbs) {
                               return publishCbsReservationCatalog(source, agents, recovery, cbs);
                           });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_catalog(RgnNavigationEngine* engine,
                                     RgnReservations* table,
                                     const RgnReservationModelObservation* observations,
                                     uint64_t count,
                                     const RgnReservationRouteCatalogSettings* routes,
                                     const RgnReservationRecoverySettings* recovery,
                                     RgnReservationCatalogBuffer* output,
                                     const RgnActionPredictionCallback* predictors,
                                     void* const* contexts) {
    return engineCatalog(engine,
                         table,
                         observations,
                         count,
                         nullptr,
                         routes,
                         recovery,
                         output,
                         predictors,
                         contexts);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_catalog(RgnNavigationEngine* engine,
                                       RgnReservations* table,
                                       const RgnReservationModelObservation* observations,
                                       uint64_t count,
                                       const RgnVec3* destinations,
                                       const RgnReservationRouteCatalogSettings* routes,
                                       const RgnReservationRecoverySettings* recovery,
                                       RgnReservationCatalogBuffer* output,
                                       const RgnActionPredictionCallback* predictors,
                                       void* const* contexts) {
    if (!destinations)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "catalog destinations required");
    return engineCatalog(engine,
                         table,
                         observations,
                         count,
                         destinations,
                         routes,
                         recovery,
                         output,
                         predictors,
                         contexts);
}
}
