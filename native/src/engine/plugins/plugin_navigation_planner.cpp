#include <beyond_the_stars/engine/plugins/plugin_descriptor.h>
#include <beyond_the_stars/engine/plugins/plugin_navigation_planner.h>
#include <beyond_the_stars/engine/plugins/plugin_path_query.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
namespace beyond_the_stars::plugin_detail {
namespace {
struct PlannerContext {
    BtsPluginPlannerDescriptor descriptor;
    std::shared_ptr<const void> lifetime;
    std::string name;
    PlannerContext(BtsPluginPlannerDescriptor value,
                   std::shared_ptr<const void> owner,
                   std::string text)
        : descriptor(value), lifetime(std::move(owner)), name(std::move(text)) {
        descriptor.name = {name.data(), name.size()};
    }
};
PathResult execute(
    const void* context, const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) {
    const auto* planner = static_cast<const PlannerContext*>(context);
    return invokePlanner(planner->descriptor, &volume, start, goal, options);
}
} // namespace
std::optional<NavigationPlannerDescriptor> makePlanner(const BtsPluginPlannerDescriptor& descriptor,
                                                       std::shared_ptr<const void> lifetime) {
    if (!validStructure(&descriptor,
                        offsetof(BtsPluginPlannerDescriptor, plan) + sizeof(descriptor.plan))
        || !descriptor.plan)
        return std::nullopt;
    BtsPluginPlannerDescriptor copied = BTS_PLUGIN_PLANNER_DESCRIPTOR_INIT;
    copied.name = descriptor.name;
    copied.user_data = descriptor.user_data;
    copied.plan = descriptor.plan;
    if (descriptor.struct_size
        >= offsetof(BtsPluginPlannerDescriptor, query_services) + sizeof(descriptor.query_services))
        copied.query_services = descriptor.query_services;
    if ((copied.query_services & ~BTS_PLUGIN_QUERY_SERVICE_FEATURES) != 0)
        return std::nullopt;
    auto name = copyString(descriptor.name);
    if (!name)
        return std::nullopt;
    auto context = std::make_shared<PlannerContext>(copied, std::move(lifetime), std::move(*name));
    return NavigationPlannerDescriptor{
        context->name, std::nullopt, &execute, context.get(), context};
}
} // namespace beyond_the_stars::plugin_detail
