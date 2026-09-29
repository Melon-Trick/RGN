#include <beyond_the_stars/engine/plugins/plugin_motion_model.h>
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/ffi/engine/native_registry_helpers.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/native_motion_model_handle.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/models/motion_model_validation.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct BtsMotionModelRegistry {
    beyond_the_stars::NavigationMotionModelRegistry value;
};

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

template <class Model, class Settings>
BtsNavigationStatus createModel(Settings settings, BtsMotionModel** output) {
    if (!settings.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion settings");
    auto handle = std::make_unique<BtsMotionModel>();
    handle->value = std::make_shared<Model>(std::move(settings));
    *output = handle.release();
    return BTS_NAVIGATION_SUCCESS;
}
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_ground_vehicle(
    const BtsGroundVehicleMotionSettings* settings, BtsMotionModel** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (settings
        && (!validStructure(settings, sizeof(*settings)) || !settings->gear_ratios
            || settings->gear_count == 0 || settings->gear_count > 1024))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid gear array or settings header");
    return protect([&]() -> BtsNavigationStatus {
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_model_six_dof(const BtsSixDofMotionSettings* settings, BtsMotionModel** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (settings && !validStructure(settings, sizeof(*settings)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion settings header");
    return protect([&]() -> BtsNavigationStatus {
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
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_custom(const BtsMotionModelSettings* settings,
                                                            BtsMotionModel** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !settings->name || settings->name_size == 0
        || settings->name_size > 1024 || !settings->step || !validCallbackOwnership(*settings))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion callback or ownership");
    return protect([&]() -> BtsNavigationStatus {
        auto lifetime = std::make_shared<RetainedHostCallback<BtsMotionModelSettings>>(*settings);
        BtsPluginMotionModelDescriptor descriptor{sizeof(BtsPluginMotionModelDescriptor),
                                                  1,
                                                  {settings->name, settings->name_size},
                                                  1,
                                                  settings->user_data,
                                                  settings->step};
        auto result = std::make_unique<BtsMotionModel>();
        result->value = plugin_detail::makeMotionModel(
            descriptor, std::string(settings->name, settings->name_size), std::move(lifetime));
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_copy_name(const BtsMotionModel* model,
                                                               char* output,
                                                               size_t capacity,
                                                               size_t* count) {
    if (!model || !model->value || !count || (!output && capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid model name output");
    return copyText(model->value->name(), output, capacity, count);
}
void BTS_NATIVE_CALL bts_motion_model_destroy(BtsMotionModel* model) {
    delete model;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_step(const BtsMotionModel* model,
                                                          const BtsMotionState* state,
                                                          const BtsMotionControl* control,
                                                          const BtsMotionEnvironment* environment,
                                                          float deltaTime,
                                                          BtsMotionStep* output) {
    if (!model || !model->value || !validStructure(state, sizeof(*state))
        || !validStructure(control, sizeof(*control))
        || !validStructure(environment, sizeof(*environment))
        || !validStructure(output, sizeof(*output)) || environment->grounded > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion step request");
    const auto s = plugin_detail::convert(*state);
    const auto c = plugin_detail::convert(*control);
    const auto e = plugin_detail::convert(*environment);
    if (!motion_detail::validMotionRequest(s, c, e, deltaTime))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "invalid motion state, controls or environment");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = model->value->step(s, c, e, deltaTime);
        motion_detail::requireValidMotionStep(result);
        *output = plugin_detail::convert(result);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_drive(const BtsMotionModel* model,
                                                           const BtsMotionDriverSettings* settings,
                                                           const BtsMotionEnvironment* environment,
                                                           const BtsMotionState* state,
                                                           const BtsMotionControl* previous,
                                                           const BtsVec3* desired,
                                                           float deltaTime,
                                                           BtsMotionDriverResult* output) {
    if (!model || !model->value || !validStructure(state, sizeof(*state))
        || !validStructure(previous, sizeof(*previous))
        || !validStructure(environment, sizeof(*environment))
        || !validStructure(output, sizeof(*output)) || !desired || environment->grounded > 1
        || (settings && !validStructure(settings, sizeof(*settings))))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion driver descriptor");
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
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion driver request");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = driveMotionModel(*model->value, config, e, s, c, v, deltaTime);
        const BtsMotionDriverResult encoded{sizeof(BtsMotionDriverResult),
                                            1,
                                            plugin_detail::convert(result.motion),
                                            plugin_detail::convert(result.control),
                                            result.modelSteps};
        *output = encoded;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_model_registry_create(BtsMotionModelRegistry** output) {
    return createRegistry(output);
}
void BTS_NATIVE_CALL bts_motion_model_registry_destroy(BtsMotionModelRegistry* registry) {
    delete registry;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_register(
    BtsMotionModelRegistry* registry, uint64_t id, const BtsMotionModel* model) {
    if (!registry || !model || !model->value || id == 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid motion registration");
    return protect([&]() -> BtsNavigationStatus {
        return registry->value.registerModel(NavigationMotionModelId::fromValue(id), model->value)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "duplicate or invalid model");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_model_registry_unregister(BtsMotionModelRegistry* registry, uint64_t id) {
    if (!registry || id == 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid model id");
    return protect([&]() -> BtsNavigationStatus {
        return registry->value.unregisterModel(NavigationMotionModelId::fromValue(id))
                   ? BTS_NAVIGATION_SUCCESS
                   : BTS_NAVIGATION_NOT_READY;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_resolve(
    const BtsMotionModelRegistry* registry, uint64_t id, BtsMotionModel** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null model output");
    *output = nullptr;
    if (!registry || id == 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid model id");
    return protect([&]() -> BtsNavigationStatus {
        auto value = registry->value.resolve(NavigationMotionModelId::fromValue(id));
        if (!value)
            return BTS_NAVIGATION_NOT_READY;
        *output = new BtsMotionModel{std::move(value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_copy_ids(
    const BtsMotionModelRegistry* registry, uint64_t* output, size_t capacity, size_t* count) {
    if (!registry || !count || (!output && capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid model id output");
    return protect([&]() -> BtsNavigationStatus {
        const auto ids = registry->value.ids();
        *count = ids.size();
        if (!output && capacity == 0)
            return BTS_NAVIGATION_SUCCESS;
        if (capacity < ids.size())
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        for (std::size_t i = 0; i < ids.size(); ++i)
            output[i] = ids[i].value();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_model_registry_clear(BtsMotionModelRegistry* registry) {
    return clearRegistry(registry);
}
}
