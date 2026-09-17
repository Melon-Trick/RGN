#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <stddef.h>
#include <stdint.h>

static BtsPluginPathStatus plan(void* user_data, const BtsPluginPathRequest* request) {
    (void)user_data;
    if (request == NULL || request->writer.append == NULL)
        return BTS_PLUGIN_PATH_INVALID_REQUEST;
    if (request->control.cancelled != NULL && request->control.cancelled(request->control.context))
        return BTS_PLUGIN_PATH_CANCELLED;
    if (request->control.remaining_time_nanoseconds == 0)
        return BTS_PLUGIN_PATH_TIMED_OUT;
    const BtsVec3 direction = {request->goal.x - request->start.x,
                               request->goal.y - request->start.y,
                               request->goal.z - request->start.z};
    const BtsPathPoint start = {request->start, direction, direction, 1.0F, 1.0F};
    const BtsPathPoint goal = {request->goal, direction, direction, 1.0F, 0.0F};
    return request->writer.append(request->writer.context, &start) == BTS_PLUGIN_SUCCESS
                   && request->writer.append(request->writer.context, &goal) == BTS_PLUGIN_SUCCESS
               ? BTS_PLUGIN_PATH_SUCCESS
               : BTS_PLUGIN_PATH_INVALID_REQUEST;
}

static BtsPluginStatus load(const BtsPluginHostApi* host, void* plugin_data) {
    (void)plugin_data;
    static const char name[] = "consumer.direct";
    const BtsPluginPlannerDescriptor planner = {sizeof(BtsPluginPlannerDescriptor),
                                                BTS_PLUGIN_STRUCT_VERSION_1,
                                                {name, sizeof(name) - 1},
                                                NULL,
                                                plan,
                                                0};
    uint64_t extension = 0;
    return host->register_planner(host->context, &planner, &extension);
}

// Loaded by exported symbol name; internal linkage would break plugin discovery.
// NOLINTBEGIN(misc-use-internal-linkage)
BTS_PLUGIN_EXPORT BtsPluginStatus BTS_PLUGIN_CALL
bts_plugin_get_descriptor(BtsPluginDescriptor* descriptor) {
    static const char id[] = "consumer.reference";
    static const char name[] = "Installed consumer plugin";
    if (descriptor == NULL || descriptor->struct_size < sizeof(BtsPluginDescriptor))
        return BTS_PLUGIN_INVALID_ARGUMENT;
    const BtsPluginDescriptor empty = BTS_PLUGIN_DESCRIPTOR_INIT;
    *descriptor = empty;
    descriptor->struct_size = sizeof(*descriptor);
    descriptor->struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
    descriptor->required_api_major = BTS_PLUGIN_API_VERSION_MAJOR;
    descriptor->required_api_minor = BTS_PLUGIN_API_VERSION_MINOR;
    descriptor->id = (BtsPluginStringView){id, sizeof(id) - 1};
    descriptor->name = (BtsPluginStringView){name, sizeof(name) - 1};
    descriptor->version_major = 1;
    descriptor->capabilities = BTS_PLUGIN_CAPABILITY_PLANNER;
    descriptor->load = load;
    return BTS_PLUGIN_SUCCESS;
}
// NOLINTEND(misc-use-internal-linkage)
