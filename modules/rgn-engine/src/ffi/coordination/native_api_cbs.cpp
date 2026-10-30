#include <rgn/ffi/coordination/native_api_prepared_shared.h>
#include <rgn/motion/control/navigation_cbs_reservations.h>
#include <rgn/native_api.h>

#include <cstdint>

using namespace rgn;
using namespace rgn::ffi_detail;
RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_preview_cbs(const RgnReservations* table,
                             const RgnPreparedReservation* agents,
                             uint64_t count,
                             const RgnReservationRecoverySettings* settings,
                             RgnReservationRecoveryBuffer* output) {
    return withPreparedReservations(
        table, agents, count, settings, output, [](auto& reservations, auto group, const auto& config) {
            return previewCbsMotionReservations(reservations, group, config, config.cbsSettings);
        });
}
