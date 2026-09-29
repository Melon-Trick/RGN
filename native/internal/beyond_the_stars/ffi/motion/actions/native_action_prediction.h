#pragma once
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/motion/actions/navigation_action_prediction.h>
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
