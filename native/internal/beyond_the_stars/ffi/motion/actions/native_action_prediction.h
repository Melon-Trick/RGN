#pragma once
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/actions/navigation_action_prediction.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <optional>
namespace beyond_the_stars::ffi_detail {
inline NavigationActionPredictor actionPredictor(BtsActionPredictionCallback predict,
                                                 void* userData) {
    NavigationActionPredictor predictor;
    if (predict)
        predictor = [=](const NavigationPendingAction& pending,
                        const MovementState& observed,
                        float dt) -> std::optional<NavigationActionPrediction> {
            const BtsNavigationAction request{pending};
            BtsMovementState input = BTS_MOVEMENT_STATE_INIT;
            BtsMovementState output = BTS_MOVEMENT_STATE_INIT;
            copyMovementState(observed, input);
            uint32_t complete{};
            if (predict(userData, &request, &input, dt, &output, &complete)
                    != BTS_NAVIGATION_SUCCESS
                || complete > 1 || !validStructure(&output, movementStateSize))
                return {};
            return NavigationActionPrediction{convertMovementState(output), complete != 0};
        };
    return predictor;
}
} // namespace beyond_the_stars::ffi_detail
