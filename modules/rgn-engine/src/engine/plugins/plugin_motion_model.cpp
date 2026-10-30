#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace rgn::plugin_detail {
namespace {
template <class T>
bool validStructure(const T* v, std::size_t size) noexcept {
    return v && v->struct_size >= size && v->struct_version == 1;
}
} // namespace
RgnPluginMotionState convert(const NavigationMotionState& state) noexcept {
    return {sizeof(RgnPluginMotionState),
            RGN_PLUGIN_STRUCT_VERSION_1,
            convert(state.transform),
            convert(state.linearVelocity),
            convert(state.angularVelocity),
            state.engineSpeedRadians,
            static_cast<int32_t>(state.gear)};
}

RgnPluginMotionControl convert(const NavigationMotionControl& control) noexcept {
    return {sizeof(RgnPluginMotionControl),
            RGN_PLUGIN_STRUCT_VERSION_1,
            control.throttle,
            control.brake,
            control.steering,
            control.pitch,
            control.yaw,
            control.roll,
            control.lift};
}

RgnPluginMotionEnvironment convert(const NavigationMotionEnvironment& environment) noexcept {
    return {sizeof(RgnPluginMotionEnvironment),
            RGN_PLUGIN_STRUCT_VERSION_1,
            convert(environment.gravity),
            convert(environment.surfaceNormal),
            environment.surfaceFriction,
            environment.fluidDensity,
            static_cast<uint32_t>(environment.grounded)};
}

NavigationMotionState convert(const RgnPluginMotionState& state) noexcept {
    return {convert(state.transform),
            convert(state.linear_velocity),
            convert(state.angular_velocity),
            state.engine_speed_radians,
            static_cast<int>(state.gear)};
}

namespace {
using rgn::plugin_detail::convert;
class PluginMotionModel final : public INavigationMotionModel {
public:
    PluginMotionModel(RgnPluginMotionModelDescriptor descriptor,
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
        RgnPluginMotionStep output{sizeof(RgnPluginMotionStep),
                                   RGN_PLUGIN_STRUCT_VERSION_1,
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
                    != RGN_PLUGIN_SUCCESS
                || !validStructure(&output, sizeof(RgnPluginMotionStep))
                || !validStructure(&output.state, sizeof(RgnPluginMotionState))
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
    RgnPluginMotionModelDescriptor descriptor_{};
    std::string name_;
    std::shared_ptr<const void> lifetime_;
};
} // namespace

NavigationMotionControl convert(const RgnMotionControl& c) noexcept {
    return {c.throttle, c.brake, c.steering, c.pitch, c.yaw, c.roll, c.lift};
}
NavigationMotionEnvironment convert(const RgnMotionEnvironment& e) noexcept {
    return {convert(e.gravity),
            convert(e.surface_normal),
            e.surface_friction,
            e.fluid_density,
            e.grounded != 0};
}
RgnMotionStep convert(const NavigationMotionStep& s) noexcept {
    return {sizeof(RgnMotionStep),
            1,
            convert(s.state),
            convert(s.linearAcceleration),
            convert(s.angularAcceleration),
            s.tractionUsage,
            s.rolloverRisk,
            static_cast<uint32_t>(s.stalled)};
}

std::shared_ptr<const INavigationMotionModel> makeMotionModel(
    RgnPluginMotionModelDescriptor d, std::string name, std::shared_ptr<const void> lifetime) {
    return std::make_shared<PluginMotionModel>(d, std::move(name), std::move(lifetime));
}
} // namespace rgn::plugin_detail
