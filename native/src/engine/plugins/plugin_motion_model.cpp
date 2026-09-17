#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/motion/models/motion_model_validation.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace beyond_the_stars::plugin_detail {
namespace {
Vec3 convert(BtsVec3 v) noexcept {
    return {v.x, v.y, v.z};
}
BtsVec3 convert(Vec3 v) noexcept {
    return {v.x, v.y, v.z};
}
template <class T>
bool validStructure(const T* v, std::size_t size) noexcept {
    return v && v->struct_size >= size && v->struct_version == 1;
}
NavigationTransform convert(BtsPluginTransform value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
BtsPluginTransform convert(const NavigationTransform& value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
} // namespace
BtsPluginMotionState convert(const NavigationMotionState& state) noexcept {
    return {sizeof(BtsPluginMotionState),
            BTS_PLUGIN_STRUCT_VERSION_1,
            convert(state.transform),
            convert(state.linearVelocity),
            convert(state.angularVelocity),
            state.engineSpeedRadians,
            static_cast<int32_t>(state.gear)};
}

BtsPluginMotionControl convert(const NavigationMotionControl& control) noexcept {
    return {sizeof(BtsPluginMotionControl),
            BTS_PLUGIN_STRUCT_VERSION_1,
            control.throttle,
            control.brake,
            control.steering,
            control.pitch,
            control.yaw,
            control.roll,
            control.lift};
}

BtsPluginMotionEnvironment convert(const NavigationMotionEnvironment& environment) noexcept {
    return {sizeof(BtsPluginMotionEnvironment),
            BTS_PLUGIN_STRUCT_VERSION_1,
            convert(environment.gravity),
            convert(environment.surfaceNormal),
            environment.surfaceFriction,
            environment.fluidDensity,
            static_cast<uint32_t>(environment.grounded)};
}

NavigationMotionState convert(const BtsPluginMotionState& state) noexcept {
    return {convert(state.transform),
            convert(state.linear_velocity),
            convert(state.angular_velocity),
            state.engine_speed_radians,
            static_cast<int>(state.gear)};
}

namespace {
using beyond_the_stars::plugin_detail::convert;
class PluginMotionModel final : public INavigationMotionModel {
public:
    PluginMotionModel(BtsPluginMotionModelDescriptor descriptor,
                      std::string name,
                      std::shared_ptr<const void> lifetime)
        : descriptor_(descriptor), name_(std::move(name)), lifetime_(std::move(lifetime)) {}

    std::string_view name() const noexcept override {
        return name_;
    }
    bool valid() const noexcept override {
        return descriptor_.model != 0 && descriptor_.step && !name_.empty();
    }

    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl& control,
                              const NavigationMotionEnvironment& environment,
                              float deltaTime) const override {
        if (!motion_detail::validMotionRequest(state, control, environment, deltaTime))
            throw std::invalid_argument("invalid motion model request");
        const auto inputState = convert(state);
        const auto inputControl = convert(control);
        const auto inputEnvironment = convert(environment);
        BtsPluginMotionStep output{sizeof(BtsPluginMotionStep),
                                   BTS_PLUGIN_STRUCT_VERSION_1,
                                   inputState,
                                   {},
                                   {},
                                   0.0F,
                                   0.0F,
                                   0};
        try {
            if (descriptor_.step(descriptor_.user_data,
                                 &inputState,
                                 &inputControl,
                                 &inputEnvironment,
                                 deltaTime,
                                 &output)
                    != BTS_PLUGIN_SUCCESS
                || !validStructure(&output, sizeof(BtsPluginMotionStep))
                || !validStructure(&output.state, sizeof(BtsPluginMotionState))
                || output.stalled > 1)
                throw std::runtime_error("motion callback rejected input or failed");
        } catch (...) {
            throw std::runtime_error("motion callback rejected input or failed");
        }
        NavigationMotionStep converted{convert(output.state),
                                       convert(output.linear_acceleration),
                                       convert(output.angular_acceleration),
                                       output.traction_usage,
                                       output.rollover_risk,
                                       output.stalled != 0};
        motion_detail::requireValidMotionStep(converted);
        return converted;
    }

private:
    BtsPluginMotionModelDescriptor descriptor_{};
    std::string name_;
    std::shared_ptr<const void> lifetime_;
};
} // namespace

NavigationMotionControl convert(const BtsMotionControl& c) noexcept {
    return {c.throttle, c.brake, c.steering, c.pitch, c.yaw, c.roll, c.lift};
}
NavigationMotionEnvironment convert(const BtsMotionEnvironment& e) noexcept {
    return {convert(e.gravity),
            convert(e.surface_normal),
            e.surface_friction,
            e.fluid_density,
            e.grounded != 0};
}
BtsMotionStep convert(const NavigationMotionStep& s) noexcept {
    return {sizeof(BtsMotionStep),
            1,
            convert(s.state),
            convert(s.linearAcceleration),
            convert(s.angularAcceleration),
            s.tractionUsage,
            s.rolloverRisk,
            static_cast<uint32_t>(s.stalled)};
}

std::shared_ptr<const INavigationMotionModel> makeMotionModel(
    BtsPluginMotionModelDescriptor d, std::string name, std::shared_ptr<const void> lifetime) {
    return std::make_shared<PluginMotionModel>(d, std::move(name), std::move(lifetime));
}
} // namespace beyond_the_stars::plugin_detail
