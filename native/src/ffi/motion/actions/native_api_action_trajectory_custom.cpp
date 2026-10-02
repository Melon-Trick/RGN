#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_trajectory_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/motion/actions/navigation_action_trajectory.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
class HostTrajectory final : public NavigationActionTrajectory,
                             private RetainedHostCallback<RgnActionTrajectoryCallbacks> {
public:
    explicit HostTrajectory(const RgnActionTrajectoryCallbacks& callbacks)
        : RetainedHostCallback(callbacks) {}
    float duration() const noexcept override {
        return settings_.duration;
    }
    std::optional<MovementState> sample(float seconds) const override {
        if (!std::isfinite(seconds) || seconds < 0 || seconds > duration())
            return {};
        RgnMovementState output = RGN_MOVEMENT_STATE_INIT;
        if (settings_.sample(settings_.user_data, seconds, &output) != RGN_NAVIGATION_SUCCESS
            || !validStructure(&output, sizeof(output)))
            return {};
        const auto state = convertMovementState(output);
        return state.valid() ? std::optional{state} : std::nullopt;
    }
};
} // namespace
RgnNavigationStatus RGN_NATIVE_CALL rgn_action_trajectory_custom(
    const RgnActionTrajectoryCallbacks* callbacks, RgnActionTrajectory** output) {
    if (output)
        *output = nullptr;
    if (!output || !validStructure(callbacks, sizeof(*callbacks)) || !callbacks->sample
        || callbacks->reserved || !std::isfinite(callbacks->duration) || callbacks->duration <= 0
        || !validCallbackOwnership(*callbacks))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid pure action callback descriptor");
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnActionTrajectory>();
        result->value = std::make_shared<HostTrajectory>(*callbacks);
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
