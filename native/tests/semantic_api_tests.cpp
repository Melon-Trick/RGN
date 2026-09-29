
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/semantic/navigation_semantic.h>
#include <beyond_the_stars/planning/semantic/semantic_setup.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#if defined(BEYONDTHESTARS_HAS_GROUND)
#endif
#include <iostream>
#include <stdexcept>

using namespace beyond_the_stars;
namespace {
void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
template <class T>
T output() {
    T value{};
    value.struct_size = sizeof(value);
    value.struct_version = 1;
    return value;
}
void domain(const std::shared_ptr<const INavigationProvider>& native,
            Vec3 start,
            Vec3 goal,
            BtsNavigationQueryPolicy* policy,
            const std::shared_ptr<const NavigationQueryPolicy>& common) {
    BtsNavigationProvider provider{native};
    QueryOptions config;
    config.customPolicy(common);
    QueryOptions baseline;
    baseline.customPolicy(
        std::make_shared<NavigationSemanticPolicy>(NavigationSemanticLayer{}.snapshot()));
    for (int direction = 0; direction < 2; ++direction) {
        const auto expected = native->findPath(start, goal, config);
        const auto unweighted = native->findPath(start, goal, baseline);
        std::cout << "domain=" << native->domain().value() << " direction=" << direction
                  << " default=" << native->findPath(start, goal, {}).path.cost
                  << " empty-policy=" << unweighted.path.cost << " weighted=" << expected.path.cost
                  << '\n';
        check(expected && unweighted
                  && std::abs(expected.path.cost - 3.F * unweighted.path.cost) < .01F,
              "semantic cost affects native search in every domain");
        BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
        query.start = plugin_detail::convert(start);
        query.goal = plugin_detail::convert(goal);
        query.custom_policy = policy;
        BtsNavigationPath* actual{};
        check(bts_navigation_provider_find_path(&provider, &query, &actual) == 0 && actual
                  && expected,
              "semantic query in domain");
        check(std::abs(actual->value.cost - expected.path.cost) < .001F
                  && actual->value.points.size() == expected.path.points.size(),
              "C/C++ cost and route parity");
        for (std::size_t i = 0; i < actual->value.points.size(); ++i)
            check(actual->value.points[i].position == expected.path.points[i].position,
                  "same semantic route");
        bts_navigation_path_destroy(actual);
        std::swap(start, goal);
    }
}
void run() {
    const Aabb bounds{{-10, -10, -10}, {10, 10, 10}};
    auto configured = semanticArea(bounds, [](auto& s) {
        s.id(0)
            .bounds({{-10, -10, -10}, {10, 10, 10}})
            .semantic(NavSemantic::door)
            .action(NavAction::fromName("test.open"))
            .traversalCostMultiplier(3)
            .priority(17)
            .blocked(false)
            .userData(91);
    });
    NavigationSemanticLayer layer;
    check(layer.addArea(bounds, configured.metadata).has_value(), "native insertion");
    auto captured = layer.snapshot();
    auto common = std::make_shared<NavigationSemanticPolicy>(captured);
    NavigationSemanticPolicy live(layer);
    layer.clear();
    QueryPolicyContext context{};
    context.to = {};
    context.defaultValue = 2;
    context.operation = QueryPolicyOperation::traversalCost;
    check(common->evaluate(context) == 6 && live.evaluate(context) == 2,
          "frozen and historical live semantics");
    auto settings = semanticPolicySettings([](auto& s) {
        s.allowedSemanticsMask(semanticBit(NavSemantic::door)).allowBlockedAreas(true);
    });
    check(settings.allowBlockedAreas
              && settings.allowedSemanticsMask == semanticBit(NavSemantic::door),
          "native configuration");

    BtsSemanticLayer* store{};
    check(bts_navigation_semantic_create(&store) == 0, "store create");
    auto area = output<BtsSemanticArea>();
    area.bounds = {plugin_detail::convert(bounds.min), plugin_detail::convert(bounds.max)};
    area.semantic = BTS_SEMANTIC_DOOR;
    area.action = configured.metadata.action.value();
    area.traversal_cost_multiplier = 3;
    area.priority = 17;
    area.user_data = 91;
    uint64_t id{};
    check(bts_navigation_semantic_put(store, &area, &id) == 0 && id == 1, "stable insertion");
    BtsSemanticSnapshot* snapshot{};
    check(bts_navigation_semantic_snapshot(store, &snapshot) == 0, "capture");
    area.id = id;
    area.blocked = 1;
    area.priority = 21;
    check(bts_navigation_semantic_put(store, &area, &id) == 0, "update");
    BtsSemanticSnapshot* newer{};
    check(bts_navigation_semantic_snapshot(store, &newer) == 0, "new capture");
    auto read = output<BtsSemanticArea>();
    BtsVec3 point{};
    check(bts_navigation_semantic_snapshot_resolve(snapshot, &point, &read) == 0 && !read.blocked
              && read.action == area.action && read.user_data == 91 && read.priority == 17,
          "complete frozen metadata");
    check(bts_navigation_semantic_snapshot_find(newer, id, &read) == 0 && read.blocked
              && read.priority == 21,
          "new metadata");
    check(bts_navigation_semantic_snapshot_find(newer, 99, &read) == BTS_NAVIGATION_NOT_READY,
          "absent identity");
    point = {20, 0, 0};
    check(bts_navigation_semantic_snapshot_resolve(newer, &point, &read)
              == BTS_NAVIGATION_NOT_READY,
          "outside areas");
    uint64_t revision{}, count{};
    check(bts_navigation_semantic_snapshot_info(snapshot, &revision, &count) == 0 && revision == 2
              && count == 1,
          "snapshot counters");
    check(bts_navigation_semantic_revision(store, &revision) == 0 && revision == 3,
          "store revision");
    check(bts_navigation_semantic_snapshot_area(snapshot, 0, &read) == 0 && read.id == id,
          "indexed metadata");
    check(bts_navigation_semantic_snapshot_area(snapshot, 1, &read)
              == BTS_NAVIGATION_INVALID_ARGUMENT,
          "index refusal");
    BtsNavigationPath path;
    path.value.points = {{{0, 0, 0}}, {{20, 0, 0}}};
    BtsSemanticAnnotation annotation{};
    annotation.path_point_index = 99;
    check(bts_navigation_semantic_snapshot_annotate(snapshot, &path, &annotation, 0, &count)
                  == BTS_NAVIGATION_BUDGET_EXCEEDED
              && annotation.path_point_index == 99 && count == 1,
          "annotation transactional budget");
    check(bts_navigation_semantic_snapshot_annotate(snapshot, &path, nullptr, 0, &count) == 0
              && count == 1,
          "annotation sizing");
    check(bts_navigation_semantic_snapshot_annotate(snapshot, &path, &annotation, 1, &count) == 0
              && annotation.path_point_index == 0 && annotation.area.action == area.action,
          "native annotations");
    BtsSemanticPolicySettings policySettings = BTS_SEMANTIC_POLICY_SETTINGS_INIT;
    BtsNavigationQueryPolicy* policy{};
    check(bts_navigation_semantic_snapshot_policy(snapshot, &policySettings, &policy) == 0,
          "retained policy");
    BtsNavigationQueryPolicy* blocked{};
    check(bts_navigation_semantic_snapshot_policy(newer, &policySettings, &blocked) == 0,
          "blocked policy");
    context.operation = QueryPolicyOperation::filter;
    check(blocked->value->evaluate(context) == 0, "blocked admission");
    bts_navigation_query_policy_destroy(blocked);
    policySettings.allow_blocked_areas = 1;
    check(bts_navigation_semantic_snapshot_policy(newer, &policySettings, &blocked) == 0
              && blocked->value->evaluate(context) == 1,
          "blocked override");
    bts_navigation_query_policy_destroy(blocked);
    policySettings.allowed_semantics_mask = 0;
    check(bts_navigation_semantic_snapshot_policy(newer, &policySettings, &blocked) == 0
              && blocked->value->evaluate(context) == 0,
          "category mask still applies");
    bts_navigation_query_policy_destroy(blocked);
    area.traversal_cost_multiplier = .5F;
    check(bts_navigation_semantic_put(store, &area, &id) == BTS_NAVIGATION_INVALID_ARGUMENT,
          "invalid cost");
    check(bts_navigation_semantic_remove(store, id) == 0
              && bts_navigation_semantic_clear(store) == 0,
          "mutation operations");
    bts_navigation_semantic_destroy(store);
    bts_navigation_semantic_snapshot_destroy(snapshot);
    bts_navigation_semantic_snapshot_destroy(newer);
    auto volume = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {1.F}).volume;
    domain(std::make_shared<VolumeNavigationProvider>(volume),
           {-2.5F, -1.5F, -.5F},
           {2.5F, 1.5F, -.5F},
           policy,
           common);
    TriangleSoup floor(
        {{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}, {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    check(static_cast<bool>(surface->build(floor)), "surface build");
    domain(surface, {-2, -1, 0}, {2, 1, 0}, policy, common);
#if defined(BEYONDTHESTARS_HAS_GROUND)
    auto ground = std::make_shared<GroundNavigationProvider>();
    check(static_cast<bool>(ground->build(floor, {{-4, -4, -1}, {4, 4, 2}})), "ground build");
    domain(ground, {-2, -1, 0}, {2, 1, 0}, policy, common);
#endif
    bts_navigation_query_policy_destroy(policy);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Semantic API contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
