#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_motion_model_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstring>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
} // namespace
int main() {
    try {
        const auto volume = Volume::empty({{-12, -8, -3}, {12, 8, 3}}, {.5F, 0});
        require(static_cast<bool>(volume), "volume");
        auto support =
            std::make_shared<VolumeTrajectoryConstraint>(volume.volume->immutableSnapshot());
        Path path;
        path.points = {{{-4, 0, 0}}, {{4, 0, 0}}};
        BtsMovementController controller{std::make_unique<MovementController>()};
        require(controller.value->setMotionPlan(MotionPlan::buildConstrained(path, support, 1)),
                "plan");
        BtsMotionModel model{std::make_shared<GroundVehicleMotionModel>()};
        const BtsMotionDriverSettings driver = BTS_MOTION_DRIVER_SETTINGS_INIT;
        BtsDrivenSettings config{sizeof(BtsDrivenSettings),
                                 1,
                                 driver,
                                 plugin_detail::convert(NavigationMotionEnvironment{}),
                                 1,
                                 .001F,
                                 .001F};
        NavigationMotionStep initial;
        initial.state.transform.translation = {-4, 0, 0};
        BtsDrivenState observed{sizeof(BtsDrivenState),
                                1,
                                plugin_detail::convert(initial),
                                plugin_detail::convert(NavigationMotionControl{}),
                                {},
                                0};
        BtsDrivenInput input{sizeof(BtsDrivenInput), 1, &controller, &model, &config, &observed};
        BtsDrivenMovement output{};
        output.struct_size = sizeof(output);
        output.struct_version = 1;
        output.model_steps = 987;
        std::array<std::byte, sizeof(output)> original{};
        std::memcpy(original.data(), &output, sizeof(output));
        config.parking_enabled = 2;
        const auto refused = bts_driven_step(&input, .02F, &output);
        std::array<std::byte, sizeof(output)> after{};
        std::memcpy(after.data(), &output, sizeof(output));
        require(refused == BTS_NAVIGATION_INVALID_ARGUMENT && after == original,
                "invalid bool preserves output");
        config.parking_enabled = 1;
        observed.motion.state.struct_version = 99;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "nested state descriptor");
        observed.motion.state.struct_version = 1;
        observed.motion.stalled = 2;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "nested motion bool");
        observed.motion.stalled = 0;
        observed.support = 99;
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_INVALID_ARGUMENT,
                "support enum");
        observed.support = 0;
        auto settings = BtsMotionScheduleSettings BTS_MOTION_SCHEDULE_SETTINGS_INIT;
        settings.time_step = .02F;
        settings.maximum_steps = 4096;
        BtsDrivenScheduleInfo info{};
        info.struct_size = sizeof(info);
        info.struct_version = 1;
        std::array<BtsTimedPoint, 1> points{};
        points[0].seconds = 123;
        require(bts_driven_schedule(&input, &settings, points.data(), points.size(), &info)
                        == BTS_NAVIGATION_BUDGET_EXCEEDED
                    && info.point_count > 1 && points[0].seconds == 123,
                "capacity probe must not write partial points");
        require(bts_driven_schedule(&input, &settings, nullptr, 0, &info)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED,
                "null zero-capacity query returns required count");
        require(bts_driven_step(&input, .02F, &output) == BTS_NAVIGATION_SUCCESS
                    && output.status == BTS_DRIVEN_ADVANCED && output.movement.valid,
                "valid physical step");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
