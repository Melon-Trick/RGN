#pragma once
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/actions/navigation_action_prediction.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::ffi_detail {
inline NavigationActionPredictor actionPredictor(RgnActionPredictionCallback predict,
                                                 void* userData) {
    NavigationActionPredictor predictor;
    if (predict)
        predictor = [=](const NavigationPendingAction& pending,
                        const MovementState& observed,
                        float dt) -> std::optional<NavigationActionPrediction> {
            const RgnNavigationAction request{pending};
            RgnMovementState input = RGN_MOVEMENT_STATE_INIT;
            RgnMovementState output = RGN_MOVEMENT_STATE_INIT;
            copyMovementState(observed, input);
            uint32_t complete{};
            if (predict(userData, &request, &input, dt, &output, &complete)
                    != RGN_NAVIGATION_SUCCESS
                || complete > 1 || !validStructure(&output, movementStateSize))
                return {};
            return NavigationActionPrediction{convertMovementState(output), complete != 0};
        };
    return predictor;
}
} // namespace rgn::ffi_detail
