#pragma once
#include <rgn/native_api.h>

#include <stdint.h>

#include "c_api_test_check.h"
// Public transport and lifecycle contracts; every check executes independently.
static int verifyCbsPrefixes(const RgnReservations* table,
                             const RgnPreparedReservation* agents,
                             RgnReservationRecoverySettings* config,
                             RgnReservationRecoveryBuffer* output,
                             RgnReservationCbsSettings* cbs,
                             RgnExecutionControl* execution) {
    int ok = 1;
    cbs->struct_size = 40; /* Published ABI1.116 prefix must ignore the appended control. */
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, config, output)
                                == RGN_NAVIGATION_SUCCESS
                            && output->info->path_status == RGN_PATH_SUCCESS);
    cbs->struct_size = 44; /* A partial pointer tail is never dereferenced. */
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, config, output)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    cbs->struct_size = 48; /* ABI1.117 prefix still carries execution but ignores the new family. */
    cbs->search_algorithm = UINT32_MAX;
    cbs->maximum_objective_factor = 0;
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, config, output)
                                == RGN_NAVIGATION_SUCCESS
                            && output->info->path_status == RGN_PATH_CANCELLED);
    cbs->execution = NULL;
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, config, output)
                                == RGN_NAVIGATION_SUCCESS
                            && output->info->path_status == RGN_PATH_SUCCESS);
    for (uint32_t size = 49; size < sizeof(*cbs); ++size) {
        cbs->struct_size = size;
        rgn_test_accumulate(&ok,
                            rgn_reservations_preview_cbs(table, agents, 2, config, output)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
    }
    cbs->search_algorithm = RGN_RESERVATION_CBS_SEARCH_EXACT;
    cbs->maximum_objective_factor = 1.;
    cbs->execution = execution;
    cbs->struct_size = sizeof(*cbs);
    return ok;
}
static int verifyCbsExecution(RgnReservations* table,
                              const RgnPreparedReservation* agents,
                              RgnReservationRecoverySettings* config,
                              RgnReservationRecoveryBuffer* output,
                              RgnReservationCbsSettings* cbs) {
    int ok = 1;
    RgnCancellationToken* token = NULL;
    RgnExecutionControl execution = RGN_EXECUTION_CONTROL_INIT;
    rgn_test_accumulate(&ok, rgn_navigation_cancellation_create(&token) == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(&ok, rgn_navigation_cancellation_cancel(token) == RGN_NAVIGATION_SUCCESS);
    execution.cancellation = token;
    cbs->execution = &execution;
    rgn_test_accumulate(
        &ok,
        rgn_reservations_preview_cbs(table, agents, 2, config, output) == RGN_NAVIGATION_SUCCESS
            && output->info->path_status == RGN_PATH_CANCELLED && output->info->point_count == 0);
    rgn_test_accumulate(&ok, verifyCbsPrefixes(table, agents, config, output, cbs, &execution));
    execution.cancellation = NULL;
    execution.maximum_seconds = 1e-300;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, config, output)
                                == RGN_NAVIGATION_SUCCESS
                            && output->info->path_status == RGN_PATH_TIMED_OUT
                            && output->info->point_count == 0);
    RgnReservationInfo empty = RGN_RESERVATION_INFO_INIT;
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &empty) == RGN_NAVIGATION_SUCCESS
                            && empty.agents == 0 && empty.points == 0);
    cbs->execution = NULL;
    rgn_navigation_cancellation_destroy(token);
    return ok;
}
static int verifyBoundedCbsCatalog(const RgnReservations* table,
                                   const RgnPreparedReservationCatalog* catalogs,
                                   RgnReservationRecoverySettings* config,
                                   RgnReservationCatalogBuffer* catalog,
                                   RgnReservationCbsSettings* cbs) {
    int ok = 1;
    cbs->search_algorithm = RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL;
    const double factors[2] = {1., 1.25};
    for (unsigned index = 0; index < 2; ++index) {
        const double factor = factors[index];
        cbs->maximum_objective_factor = factor;
        rgn_test_accumulate(&ok,
                            rgn_reservations_preview_catalog(table, catalogs, 2, config, catalog)
                                    == RGN_NAVIGATION_SUCCESS
                                && catalog->recovery->info->path_status == RGN_PATH_SUCCESS
                                && catalog->total_arrival_seconds >= 10
                                && catalog->total_arrival_seconds <= 10 * factor);
    }
    const uint32_t unsupported[2] = {2, UINT32_MAX}; /* Retired identity and unknown identity. */
    for (unsigned index = 0; index < 2; ++index) {
        cbs->search_algorithm = unsupported[index];
        rgn_test_accumulate(&ok,
                            rgn_reservations_preview_catalog(table, catalogs, 2, config, catalog)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
    }
    cbs->search_algorithm = RGN_RESERVATION_CBS_SEARCH_EXACT;
    rgn_test_accumulate(
        &ok,
        rgn_reservations_preview_catalog(table, catalogs, 2, config, catalog)
            == RGN_NAVIGATION_INVALID_ARGUMENT); /* Exact cannot advertise factor1.25. */
    cbs->maximum_objective_factor = 1.;
    return ok;
}
