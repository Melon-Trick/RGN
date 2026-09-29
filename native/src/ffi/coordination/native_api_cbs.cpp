#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/ffi/coordination/native_api_prepared_shared.h>
#include <beyond_the_stars/motion/control/navigation_cbs_reservations.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
BtsNavigationStatus BTS_NATIVE_CALL
bts_reservations_preview_cbs(const BtsReservations* table,
                             const BtsPreparedReservation* agents,
                             uint64_t count,
                             const BtsReservationRecoverySettings* settings,
                             BtsReservationRecoveryBuffer* output) {
    return withPreparedReservations(
        table, agents, count, settings, output, [](auto& table, auto group, const auto& config) {
            return previewCbsMotionReservations(table, group, config, config.cbsSettings);
        });
}
