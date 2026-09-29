#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/native_api_schedule_shared.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <limits>
#include <optional>
namespace beyond_the_stars::ffi_detail {
std::optional<NavigationMotionScheduleSettings>
motionScheduleSettings(const BtsMotionScheduleSettings* settings) {
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_steps > std::numeric_limits<std::size_t>::max() - 2
        || settings->braking > 1 || settings->reserved || settings->reserved2
        || settings->reserved3)
        return std::nullopt;
    auto config = NavigationMotionScheduleSettings{}
                      .start(settings->start_seconds)
                      .step(settings->time_step)
                      .steps(static_cast<std::size_t>(settings->maximum_steps))
                      .hold(settings->goal_hold_seconds)
                      .offset(convert(settings->center_offset))
                      .brake(settings->braking != 0);
    return config.valid() ? std::optional{config} : std::nullopt;
}
} // namespace beyond_the_stars::ffi_detail
