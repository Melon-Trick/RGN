#include <rgn/engine/configuration/modifier_setup.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <utility>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace rgn;
namespace {
void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
void routeContract(const INavigationProvider& provider, Vec3 start, Vec3 goal) {
    NavigationModifierSystem store;
    const auto configured = modifierVolume({{-4, -4, -4}, {4, 4, 4}}, [](auto& setup) {
        setup.id(7)
            .bounds({{-5, -5, -5}, {5, 5, 5}})
            .costMultiplier(2)
            .usageFlags(1)
            .enabled(false);
    });
    const auto usage = usagePolicy([](auto& setup) { setup.allowed(3).required(1).blocked(2); });
    check(configured.id == 7 && configured.bounds.min.x == -5 && configured.costMultiplier == 2
              && configured.usageFlags == 1 && !configured.enabled && usage.allowed == 3
              && usage.required == 1 && usage.blocked == 2,
          "all builder fields");
    auto id = store.add({0, {{-10, -10, -10}, {10, 10, 10}}, 3.F, 4, true});
    check(id.has_value(), "add");
    auto captured = store.snapshot();
    auto policy = std::make_shared<NavigationModifierQueryFilter>(captured);
    QueryOptions options;
    options.customPolicy(policy);
    QueryOptions baseline;
    baseline.customPolicy(
        std::make_shared<NavigationModifierQueryFilter>(NavigationModifierSystem{}.snapshot()));
    for (int direction = 0; direction < 2; ++direction) {
        auto normal = provider.findPath(start, goal, baseline);
        auto weighted = provider.findPath(start, goal, options);
        check(normal && weighted, "weighted route");
        std::cout << "domain " << provider.domain().value() << " base " << normal.path.cost
                  << " weighted " << weighted.path.cost << "\n";
        check(std::abs(weighted.path.cost - normal.path.cost * 3.F) < 0.01F, "native shared cost");
        options.customPolicy(std::make_shared<NavigationModifierQueryFilter>(
            captured, NavigationUsagePolicy{~0U, 0, 4}));
        check(!provider.findPath(start, goal, options), "blocked route");
        options.customPolicy(policy);
        std::swap(start, goal);
    }
    store.clear();
    check(policy->evaluate({provider.domain(),
                            0,
                            0,
                            0,
                            0,
                            start,
                            goal,
                            0,
                            0,
                            QueryPolicyOperation::traversalCost,
                            2})
              == 6,
          "retained policy");
    check(captured->volumes().size() == 1 && store.snapshot()->volumes().empty(),
          "isolated snapshot");
}
void nativeDomains() {
    auto volume = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {1.F}).volume;
    routeContract(VolumeNavigationProvider(volume), {-2.5F, -1.5F, -0.5F}, {2.5F, 1.5F, -0.5F});
    TriangleSoup floor(
        {{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}, {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
    SurfaceNavigationProvider surface;
    check(static_cast<bool>(surface.build(floor)), "surface build");
    routeContract(surface, {-2, -1, 0}, {2, 1, 0});
#if defined(RGN_HAS_GROUND)
    GroundNavigationProvider ground;
    check(static_cast<bool>(ground.build(floor, {{-4, -4, -1}, {4, 4, 2}})), "ground build");
    routeContract(ground, {-2, -1, 0}, {2, 1, 0});
#endif
    NavigationModifierSystem store;
    check(store.add({0, {{-4, -4, -4}, {4, 4, 4}}, 2, 1, true}).has_value(), "legacy add");
    NavigationModifierQueryFilter filter(store.snapshot(), {~0U, 1, 0});
    QueryPolicyContext context{};
    context.to = volume->voxelCenter({2, 2, 2});
    context.operation = QueryPolicyOperation::filter;
    context.defaultValue = 1;
    check(filter.allow(*volume, {1, 1, 1}, {2, 2, 2}) == (filter.evaluate(context) == 1),
          "legacy filter parity");
    context.operation = QueryPolicyOperation::traversalCost;
    context.defaultValue = 1;
    check(filter.costMultiplier(*volume, {1, 1, 1}, {2, 2, 2}) == filter.evaluate(context),
          "legacy cost parity");
}
void detour(const char* output) {
    auto volume = Volume::empty({{0, 0, 0}, {12, 6, 3}}, {1.F}).volume;
    VolumeNavigationProvider provider(volume);
    NavigationModifierSystem store;
    check(store
              .add(modifierVolume({{4, 2, 0}, {8, 4, 3}},
                                  [](auto& setup) { setup.costMultiplier(15); }))
              .has_value(),
          "detour zone");
    const auto zone = store.snapshot()->volumes().front();
    auto policy = std::make_shared<NavigationModifierQueryFilter>(store.snapshot());
    QueryOptions modified;
    modified.search.algorithm = SearchAlgorithm::aStar;
    modified.customPolicy(policy);
    modified.postProcessing.shortcutPath = false;
    QueryOptions legacy;
    legacy.search.algorithm = SearchAlgorithm::aStar;
    legacy.policies.queryFilter = policy;
    legacy.postProcessing.shortcutPath = false;
    std::ofstream file;
    if (output) {
        file.open(output);
        check(file.good(), "trace output");
        file
            << "direction,route,x,y,z,cost,length,min_x,min_y,min_z,max_x,max_y,max_z,multiplier\n";
    }
    Vec3 start{1.5F, 2.5F, 1.5F}, goal{10.5F, 2.5F, 1.5F};
    for (int direction = 0; direction < 2; ++direction) {
        auto normal = provider.findPath(start, goal, {});
        auto weighted = provider.findPath(start, goal, modified);
        auto old = provider.findPath(start, goal, legacy);
        check(normal && weighted && old, "detour paths");
        check(weighted.path.cost == old.path.cost
                  && weighted.path.points.size() == old.path.points.size(),
              "legacy route parity");
        bool detoured = false;
        for (std::size_t i = 0; i < weighted.path.points.size(); ++i) {
            const auto p = weighted.path.points[i].position;
            check(p == old.path.points[i].position, "legacy points parity");
            detoured = detoured || p.y < 2 || p.y >= 4;
        }
        check(detoured, "semantic cost changes route");
        if (file.is_open())
            for (int route = 0; route < 2; ++route) {
                const auto& path = route == 0 ? normal.path : weighted.path;
                for (const auto& p : path.points)
                    file << direction << ',' << route << ',' << p.position.x << ',' << p.position.y
                         << ',' << p.position.z << ',' << path.cost << ',' << path.length << ','
                         << zone.bounds.min.x << ',' << zone.bounds.min.y << ','
                         << zone.bounds.min.z << ',' << zone.bounds.max.x << ','
                         << zone.bounds.max.y << ',' << zone.bounds.max.z << ','
                         << zone.costMultiplier << '\n';
            }
        std::swap(start, goal);
    }
}
void cContract() {
    RgnNavigationModifiers* store{};
    check(rgn_navigation_modifiers_create(1, &store) == 0, "C create");
    RgnModifierVolume zone = RGN_MODIFIER_VOLUME_INIT;
    zone.bounds = {{-4, -4, -4}, {4, 4, 4}};
    zone.cost_multiplier = 3;
    zone.usage_flags = 0x80000000U;
    uint64_t id{};
    check(rgn_navigation_modifiers_add(store, &zone, &id) == 0 && id != 0, "C add");
    zone.id = id;
    RgnModifierSnapshot* captured{};
    check(rgn_navigation_modifiers_snapshot(store, &captured) == 0, "C capture");
    RgnUsagePolicy usage = RGN_USAGE_POLICY_INIT;
    usage.required = zone.usage_flags;
    RgnNavigationQueryPolicy* policy{};
    check(rgn_navigation_modifier_snapshot_policy(captured, &usage, &policy) == 0, "C policy");
    RgnModifierSnapshotInfo info = RGN_MODIFIER_SNAPSHOT_INFO_INIT;
    check(rgn_navigation_modifier_snapshot_info(captured, &info) == 0 && info.count == 1, "C info");
    RgnModifierVolume copy = RGN_MODIFIER_VOLUME_INIT;
    check(rgn_navigation_modifier_snapshot_volume(captured, 0, &copy) == 0 && copy.id == id
              && copy.usage_flags == zone.usage_flags,
          "C copy");
    RgnVec3 point{};
    uint32_t flags{};
    float cost{};
    check(rgn_navigation_modifier_snapshot_sample(captured, &point, &flags, &cost) == 0
              && flags == zone.usage_flags && cost == 3,
          "C sample");
    usage.blocked = usage.required;
    RgnNavigationQueryPolicy* invalid{};
    check(rgn_navigation_modifier_snapshot_policy(captured, &usage, &invalid)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !invalid,
          "C conflicting policy");
    zone.enabled = 0;
    check(rgn_navigation_modifiers_update(store, &zone) == 0, "C update");
    check(rgn_navigation_modifiers_remove(store, id) == 0, "C remove");
    check(rgn_navigation_modifiers_remove(store, id) == RGN_NAVIGATION_NOT_READY,
          "C absent removal");
    check(rgn_navigation_modifiers_clear(store) == 0, "C clear");
    rgn_navigation_modifiers_destroy(store);
    rgn_navigation_modifier_snapshot_destroy(captured);
    RgnNavigationQueryPolicy* retained{};
    check(rgn_navigation_query_policy_retain(policy, &retained) == 0, "C retain");
    rgn_navigation_query_policy_destroy(policy);
    RgnQueryPolicyContext context{};
    context.struct_size = sizeof(context);
    context.struct_version = 1;
    context.domain = navigation_domains::volume.value();
    context.operation = RGN_QUERY_POLICY_TRAVERSAL_COST;
    context.default_value = 2;
    check(rgn_navigation_query_policy_evaluate(retained, &context, &cost) == 0 && cost == 6,
          "C retained evaluate");
    rgn_navigation_query_policy_destroy(retained);
}
} // namespace
int main(int argc, char** argv) {
    try {
        nativeDomains();
        detour(argc > 1 ? argv[1] : nullptr);
        cContract();
        std::cout << "modifiers shared contracts passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
