#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_action_trajectory_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
namespace {
class HostTrajectory final : public NavigationActionTrajectory,
                             private RetainedHostCallback<BtsActionTrajectoryCallbacks> {
public:
    explicit HostTrajectory(const BtsActionTrajectoryCallbacks& callbacks)
        : RetainedHostCallback(callbacks) {}
    float duration() const noexcept override {
        return settings_.duration;
    }
    std::optional<MovementState> sample(float seconds) const override {
        if (!std::isfinite(seconds) || seconds < 0 || seconds > duration())
            return {};
        BtsMovementState output = BTS_MOVEMENT_STATE_INIT;
        if (settings_.sample(settings_.user_data, seconds, &output) != BTS_NAVIGATION_SUCCESS
            || !validStructure(&output, sizeof(output)))
            return {};
        const auto state = convertMovementState(output);
        return state.valid() ? std::optional{state} : std::nullopt;
    }
};
} // namespace
BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_custom(
    const BtsActionTrajectoryCallbacks* callbacks, BtsActionTrajectory** output) {
    if (output)
        *output = nullptr;
    if (!output || !validStructure(callbacks, sizeof(*callbacks)) || !callbacks->sample
        || callbacks->reserved || !std::isfinite(callbacks->duration) || callbacks->duration <= 0
        || !validCallbackOwnership(*callbacks))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid pure action callback descriptor");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsActionTrajectory>();
        result->value = std::make_shared<HostTrajectory>(*callbacks);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
