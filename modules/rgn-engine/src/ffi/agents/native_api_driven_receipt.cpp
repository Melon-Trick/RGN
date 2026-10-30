#include <rgn/ffi/agents/native_api_driven_shared.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/native_api.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstdint>
#include <optional>

namespace rgn::ffi_detail {
// Persisted C identities must agree with their single native producer contract.
static_assert(static_cast<uint32_t>(NavigationDrivenStepOrigin::model) == RGN_DRIVEN_STEP_MODEL);
static_assert(static_cast<uint32_t>(NavigationDrivenStepOrigin::hostParking)
              == RGN_DRIVEN_STEP_HOST_PARKING);
static_assert(static_cast<uint32_t>(NavigationDrivenStepOrigin::reservedHold)
              == RGN_DRIVEN_STEP_RESERVED_HOLD);
static_assert(static_cast<uint32_t>(NavigationDrivenStepOrigin::actionPrediction)
              == RGN_DRIVEN_STEP_ACTION_PREDICTION);
static_assert(static_cast<uint32_t>(NavigationDrivenStepOrigin::observedActionAcknowledgement)
              == RGN_DRIVEN_STEP_OBSERVED_ACTION_ACKNOWLEDGEMENT);

RgnDrivenStepReceipt
encodeDrivenReceipt(std::optional<NavigationDrivenStepOrigin> origin,
                    std::optional<TrajectoryConstraintStamp> constraint) noexcept {
    // O(1) time/stack for fixed-size metadata; no allocation, callback, query,
    // retained agent state or work refund. Native fitting/admission and host
    // actuation keep their owners/costs. This is transport, not an optimization.
    RgnDrivenStepReceipt result = RGN_DRIVEN_STEP_RECEIPT_INIT;
    if (origin) {
        result.present = 1;
        result.origin = static_cast<uint32_t>(*origin);
        if (constraint) {
            result.has_constraint = 1;
            result.constraint = {
                constraint->domain.value(), constraint->source, constraint->revision};
        }
    }
    return result;
}
bool clearDrivenReceipt(RgnDrivenStepReceipt* output) noexcept {
    if (!validStructure(output, sizeof(*output)))
        return false;
    *output = encodeDrivenReceipt(std::nullopt);
    return true;
}
} // namespace rgn::ffi_detail
