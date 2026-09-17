#include <beyond_the_stars/engine/plugins/plugin_navigation_planner.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/plugin_api.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
using namespace beyond_the_stars;
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Observer final : NavigationQueryObserver {
    int calls{};
    VolumeId source{};
    Int3 coordinate{};
    float cost{};
    void expanded(VolumeId value, Int3 point, float accumulated) noexcept override {
        ++calls;
        source = value;
        coordinate = point;
        cost = accumulated;
    }
};
struct Cost final : NavigationPathTraversalCostCalculator {
    float cost(const Volume&, Int3, Int3) const noexcept override {
        return 7;
    }
};
struct Heuristic final : NavigationPathHeuristicCalculator {
    float estimate(Int3, Int3, float) const noexcept override {
        return 11;
    }
};
struct Filter final : NavigationQueryFilter {
    bool allow(const Volume&, Int3, Int3) const noexcept override {
        return true;
    }
    float costMultiplier(const Volume&, Int3, Int3) const noexcept override {
        return 2;
    }
};
struct Host {
    int calls{};
    bool malformed{}, ignoreFailure{};
};
BtsPluginPathStatus search(void* data, const BtsPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(data);
    ++host.calls;
    const auto* services = request->services;
    check(services && services->available_features == BTS_PLUGIN_QUERY_SERVICE_FEATURES,
          "service availability");
    BtsQueryPolicyContext context{sizeof(BtsQueryPolicyContext),
                                  1,
                                  1,
                                  23,
                                  5,
                                  0,
                                  0,
                                  request->start,
                                  request->goal,
                                  4,
                                  9,
                                  BTS_QUERY_POLICY_TRAVERSAL_COST,
                                  3};
    float output{};
    if (host.malformed)
        context.default_value = std::numeric_limits<float>::quiet_NaN();
    const auto status = services->evaluate_policy(services->context, &context, &output);
    if (!host.ignoreFailure)
        check(status == BTS_PLUGIN_SUCCESS && output == 8, "spatial service");
    if (!host.malformed && !host.ignoreFailure) {
        for (std::uint32_t operation = 0; operation < 4; ++operation) {
            const float expected[] = {1, 7, 11, 2};
            check(services->evaluate_voxel(
                      services->context, operation, {1, 1, 1}, {2, 2, 2}, 1, &output)
                          == BTS_PLUGIN_SUCCESS
                      && output == expected[operation],
                  "voxel service");
        }
        check(services->expanded(services->context, {1, 1, 1}, 3) == BTS_PLUGIN_SUCCESS,
              "observer service");
    }
    BtsPathPoint point{};
    point.position = request->start;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "write result");
    point.position = request->goal;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "write goal");
    return BTS_PLUGIN_PATH_SUCCESS;
}
void run() {
    const auto world = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 4096});
    check(static_cast<bool>(world), "world");
    auto host = std::make_shared<Host>();
    BtsPluginPlannerDescriptor descriptor = BTS_PLUGIN_PLANNER_DESCRIPTOR_INIT;
    descriptor.name = {"services", 8};
    descriptor.user_data = host.get();
    descriptor.plan = search;
    QueryOptions options;
    auto policy = std::make_shared<NavigationQueryCallbacks>();
    policy->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue + 5; });
    options.policies.generic = policy;
    options.policies.traversalCostCalculator = std::make_shared<Cost>();
    options.policies.heuristicCalculator = std::make_shared<Heuristic>();
    options.policies.queryFilter = std::make_shared<Filter>();
    auto observer = std::make_shared<Observer>();
    options.execution.observer = observer;
    auto planner = plugin_detail::makePlanner(descriptor, host);
    check(planner.has_value(), "legacy declaration");
    auto query = [&] {
        return planner->execute(
            planner->context, *world.volume, {1.5F, 1.5F, 1.5F}, {6.5F, 6.5F, 6.5F}, options);
    };
    check(query().status == PathStatus::invalidRequest && host->calls == 0,
          "undeclared services executed");
    descriptor.query_services = BTS_PLUGIN_QUERY_SERVICE_FEATURES;
    planner = plugin_detail::makePlanner(descriptor, host);
    check(planner.has_value() && static_cast<bool>(query()) && observer->calls == 1,
          "services query");
    check(observer->source == world.volume->id() && observer->coordinate == Int3{1, 1, 1}
              && observer->cost == 3,
          "observer snapshot provenance");
    host->malformed = true;
    host->ignoreFailure = true;
    check(query().status == PathStatus::invalidRequest, "ignored malformed service accepted");
    host->malformed = false;
    policy->traversalCost(
        [](const QueryPolicyContext&) -> float { throw std::runtime_error("policy"); });
    check(query().status == PathStatus::invalidRequest, "ignored policy exception accepted");
    descriptor.query_services = UINT64_C(1) << 63U;
    check(!plugin_detail::makePlanner(descriptor, host), "unknown services accepted");
    descriptor.struct_size = offsetof(BtsPluginPlannerDescriptor, query_services);
    check(plugin_detail::makePlanner(descriptor, host).has_value(),
          "legacy descriptor read service tail");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "query services passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
