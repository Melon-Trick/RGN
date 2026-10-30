#include <rgn/engine/plugins/plugin_motion_model.h>
#include <rgn/engine/registry/navigation_motion_model_registry.h>
#include <rgn/ffi/engine/native_registry_helpers.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/native_motion_model_handle.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct RgnMotionModelRegistry {
    rgn::NavigationMotionModelRegistry value;
};

namespace {
using namespace rgn;
using namespace rgn::ffi_detail;

template <class Model, class Settings>
RgnNavigationStatus createModel(Settings settings, RgnMotionModel** output) {
    if (!settings.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion settings");
    auto handle = std::make_unique<RgnMotionModel>();
    handle->value = std::make_shared<Model>(std::move(settings));
    *output = handle.release();
    return RGN_NAVIGATION_SUCCESS;
}
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_ground_vehicle(
    const RgnGroundVehicleMotionSettings* settings, RgnMotionModel** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (settings
        && (!validStructure(settings, sizeof(*settings)) || !settings->gear_ratios
            || settings->gear_count == 0 || settings->gear_count > 1024))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid gear array or settings header");
    return protect([&]() -> RgnNavigationStatus {
        GroundVehicleMotionSettings value;
        if (settings) {
            value = {settings->mass,
                     settings->wheel_base,
                     settings->track_width,
                     settings->center_of_mass_height,
                     settings->wheel_radius,
                     settings->maximum_engine_force,
                     settings->maximum_brake_force,
                     settings->aerodynamic_drag,
                     settings->rolling_resistance,
                     settings->maximum_steering_radians,
                     settings->final_drive_ratio,
                     settings->idle_engine_speed,
                     settings->redline_engine_speed,
                     {settings->gear_ratios, settings->gear_ratios + settings->gear_count}};
        }
        return createModel<GroundVehicleMotionModel>(std::move(value), output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_six_dof(const RgnSixDofMotionSettings* settings, RgnMotionModel** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (settings && !validStructure(settings, sizeof(*settings)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion settings header");
    return protect([&]() -> RgnNavigationStatus {
        SixDofMotionSettings value;
        if (settings)
            value = {settings->mass,
                     convert(settings->inertia),
                     settings->maximum_thrust,
                     settings->maximum_lift,
                     settings->wing_area,
                     settings->lift_coefficient,
                     settings->drag_coefficient,
                     convert(settings->maximum_control_torque),
                     settings->stall_speed,
                     settings->gravity_scale};
        return createModel<SixDofMotionModel>(value, output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_custom(const RgnMotionModelSettings* settings,
                                                            RgnMotionModel** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !settings->name || settings->name_size == 0
        || settings->name_size > 1024 || !settings->step || !validCallbackOwnership(*settings))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion callback or ownership");
    return protect([&]() -> RgnNavigationStatus {
        auto lifetime = std::make_shared<RetainedHostCallback<RgnMotionModelSettings>>(*settings);
        RgnPluginMotionModelDescriptor descriptor{sizeof(RgnPluginMotionModelDescriptor),
                                                  1,
                                                  {settings->name, settings->name_size},
                                                  1,
                                                  settings->user_data,
                                                  settings->step};
        auto result = std::make_unique<RgnMotionModel>();
        result->value = plugin_detail::makeMotionModel(
            descriptor, std::string(settings->name, settings->name_size), std::move(lifetime));
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_copy_name(const RgnMotionModel* model,
                                                               char* output,
                                                               size_t capacity,
                                                               size_t* count) {
    if (!model || !model->value || !count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid model name output");
    return copyText(model->value->name(), output, capacity, count);
}
void RGN_NATIVE_CALL rgn_motion_model_destroy(RgnMotionModel* model) {
    delete model;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_step(const RgnMotionModel* model,
                                                          const RgnMotionState* state,
                                                          const RgnMotionControl* control,
                                                          const RgnMotionEnvironment* environment,
                                                          float deltaTime,
                                                          RgnMotionStep* output) {
    if (!model || !model->value || !validStructure(state, sizeof(*state))
        || !validStructure(control, sizeof(*control))
        || !validStructure(environment, sizeof(*environment))
        || !validStructure(output, sizeof(*output)) || environment->grounded > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion step request");
    const auto s = plugin_detail::convert(*state);
    const auto c = plugin_detail::convert(*control);
    const auto e = plugin_detail::convert(*environment);
    if (!motion_detail::validMotionRequest(s, c, e, deltaTime))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "invalid motion state, controls or environment");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = model->value->step(s, c, e, deltaTime);
        motion_detail::requireValidMotionStep(result);
        *output = plugin_detail::convert(result);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_drive(const RgnMotionModel* model,
                                                           const RgnMotionDriverSettings* settings,
                                                           const RgnMotionEnvironment* environment,
                                                           const RgnMotionState* state,
                                                           const RgnMotionControl* previous,
                                                           const RgnVec3* desired,
                                                           float deltaTime,
                                                           RgnMotionDriverResult* output) {
    if (!model || !model->value || !validStructure(state, sizeof(*state))
        || !validStructure(previous, sizeof(*previous))
        || !validStructure(environment, sizeof(*environment))
        || !validStructure(output, sizeof(*output)) || !desired || environment->grounded > 1
        || (settings && !validStructure(settings, sizeof(*settings))))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion driver descriptor");
    NavigationMotionDriverSettings config;
    if (settings)
        config = {settings->horizon,
                  settings->prediction_steps,
                  settings->sweeps,
                  settings->orientation_weight,
                  settings->angular_velocity_weight};
    const auto s = plugin_detail::convert(*state);
    const auto c = plugin_detail::convert(*previous);
    const auto e = plugin_detail::convert(*environment);
    const auto v = convert(*desired);
    if (!config.valid() || !motion_detail::validMotionRequest(s, c, e, deltaTime) || !v.finite())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion driver request");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = driveMotionModel(*model->value, config, e, s, c, v, deltaTime);
        const RgnMotionDriverResult encoded{sizeof(RgnMotionDriverResult),
                                            1,
                                            plugin_detail::convert(result.motion),
                                            plugin_detail::convert(result.control),
                                            result.modelSteps};
        *output = encoded;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_create(RgnMotionModelRegistry** output) {
    return createRegistry(output);
}
void RGN_NATIVE_CALL rgn_motion_model_registry_destroy(RgnMotionModelRegistry* registry) {
    delete registry;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_registry_register(
    RgnMotionModelRegistry* registry, uint64_t id, const RgnMotionModel* model) {
    if (!registry || !model || !model->value || id == 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid motion registration");
    return protect([&]() -> RgnNavigationStatus {
        return registry->value.registerModel(NavigationMotionModelId::fromValue(id), model->value)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "duplicate or invalid model");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_unregister(RgnMotionModelRegistry* registry, uint64_t id) {
    if (!registry || id == 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid model id");
    return protect([&]() -> RgnNavigationStatus {
        return registry->value.unregisterModel(NavigationMotionModelId::fromValue(id))
                   ? RGN_NAVIGATION_SUCCESS
                   : RGN_NAVIGATION_NOT_READY;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_registry_resolve(
    const RgnMotionModelRegistry* registry, uint64_t id, RgnMotionModel** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (!registry || id == 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid model id");
    return protect([&]() -> RgnNavigationStatus {
        auto value = registry->value.resolve(NavigationMotionModelId::fromValue(id));
        if (!value)
            return RGN_NAVIGATION_NOT_READY;
        *output = new RgnMotionModel{std::move(value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_registry_copy_ids(
    const RgnMotionModelRegistry* registry, uint64_t* output, size_t capacity, size_t* count) {
    if (!registry || !count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid model id output");
    return protect([&]() -> RgnNavigationStatus {
        const auto ids = registry->value.ids();
        *count = ids.size();
        if (!output && capacity == 0)
            return RGN_NAVIGATION_SUCCESS;
        if (capacity < ids.size())
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
        for (std::size_t i = 0; i < ids.size(); ++i)
            output[i] = ids[i].value();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_clear(RgnMotionModelRegistry* registry) {
    return clearRegistry(registry);
}
}
