#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <stddef.h>
#include <stdint.h>

static RgnPluginPathStatus plan(void* user_data, const RgnPluginPathRequest* request) {
    (void)user_data;
    if (request == NULL || request->writer.append == NULL)
        return RGN_PLUGIN_PATH_INVALID_REQUEST;
    if (request->control.cancelled != NULL && request->control.cancelled(request->control.context))
        return RGN_PLUGIN_PATH_CANCELLED;
    if (request->control.remaining_time_nanoseconds == 0)
        return RGN_PLUGIN_PATH_TIMED_OUT;
    const RgnVec3 direction = {request->goal.x - request->start.x,
                               request->goal.y - request->start.y,
                               request->goal.z - request->start.z};
    const RgnPathPoint start = {request->start, direction, direction, 1.0F, 1.0F};
    const RgnPathPoint goal = {request->goal, direction, direction, 1.0F, 0.0F};
    return request->writer.append(request->writer.context, &start) == RGN_PLUGIN_SUCCESS
                   && request->writer.append(request->writer.context, &goal) == RGN_PLUGIN_SUCCESS
               ? RGN_PLUGIN_PATH_SUCCESS
               : RGN_PLUGIN_PATH_INVALID_REQUEST;
}

static RgnPluginStatus load(const RgnPluginHostApi* host, void* plugin_data) {
    (void)plugin_data;
    static const char name[] = "consumer.direct";
    const RgnPluginPlannerDescriptor planner = {sizeof(RgnPluginPlannerDescriptor),
                                                RGN_PLUGIN_STRUCT_VERSION_1,
                                                {name, sizeof(name) - 1},
                                                NULL,
                                                plan,
                                                0};
    uint64_t extension = 0;
    return host->register_planner(host->context, &planner, &extension);
}

// Loaded by exported symbol name; internal linkage would break plugin discovery.
// NOLINTBEGIN(misc-use-internal-linkage)
RGN_PLUGIN_EXPORT RgnPluginStatus RGN_PLUGIN_CALL
rgn_plugin_get_descriptor(RgnPluginDescriptor* descriptor) {
    static const char id[] = "consumer.reference";
    static const char name[] = "Installed consumer plugin";
    if (descriptor == NULL || descriptor->struct_size < sizeof(RgnPluginDescriptor))
        return RGN_PLUGIN_INVALID_ARGUMENT;
    const RgnPluginDescriptor empty = RGN_PLUGIN_DESCRIPTOR_INIT;
    *descriptor = empty;
    descriptor->struct_size = sizeof(*descriptor);
    descriptor->struct_version = RGN_PLUGIN_STRUCT_VERSION_1;
    descriptor->required_api_major = RGN_PLUGIN_API_VERSION_MAJOR;
    descriptor->required_api_minor = RGN_PLUGIN_API_VERSION_MINOR;
    descriptor->id = (RgnPluginStringView){id, sizeof(id) - 1};
    descriptor->name = (RgnPluginStringView){name, sizeof(name) - 1};
    descriptor->version_major = 1;
    descriptor->capabilities = RGN_PLUGIN_CAPABILITY_PLANNER;
    descriptor->load = load;
    return RGN_PLUGIN_SUCCESS;
}
// NOLINTEND(misc-use-internal-linkage)
