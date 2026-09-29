#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/semantic/navigation_semantic.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsSemanticLayer {
    NavigationSemanticLayer value;
};
struct BtsSemanticSnapshot {
    std::shared_ptr<const NavigationSemanticLayer> value;
    // Indexed transport view; the policy retains only the native generation.
    std::vector<NavAreaMatch> areas;
};
namespace {
BtsSemanticArea writeArea(const NavAreaMatch& area) {
    return {sizeof(BtsSemanticArea),
            BTS_NATIVE_STRUCT_VERSION_1,
            area.id,
            {convert(area.bounds.min), convert(area.bounds.max)},
            area.metadata.action.value(),
            area.metadata.userData,
            static_cast<uint32_t>(area.metadata.semantic),
            area.metadata.traversalCostMultiplier,
            area.metadata.priority,
            area.metadata.blocked ? 1U : 0U};
}
BtsNavigationStatus writeMatch(const std::optional<NavAreaMatch>& area, BtsSemanticArea* output) {
    if (!area)
        return fail(BTS_NAVIGATION_NOT_READY, "semantic area not found");
    *output = writeArea(*area);
    return BTS_NAVIGATION_SUCCESS;
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_create(BtsSemanticLayer** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantic output");
    *output = nullptr;
    return protect([&] {
        *output = new BtsSemanticLayer;
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_semantic_destroy(BtsSemanticLayer* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_put(BtsSemanticLayer* value,
                                                                const BtsSemanticArea* area,
                                                                uint64_t* output) {
    if (!value || !output || !validStructure(area, sizeof(*area)) || area->blocked > 1
        || area->semantic > BTS_SEMANTIC_RESTRICTED)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic area");
    const Aabb bounds{convert(area->bounds.min), convert(area->bounds.max)};
    const NavAreaMetadata metadata{static_cast<NavSemantic>(area->semantic),
                                   NavAction::fromValue(area->action),
                                   area->traversal_cost_multiplier,
                                   area->priority,
                                   area->blocked != 0,
                                   area->user_data};
    if (!bounds.valid() || !metadata.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic bounds or cost");
    return protect([&]() -> BtsNavigationStatus {
        if (area->id) {
            if (!value->value.updateArea(area->id, bounds, metadata))
                return fail(BTS_NAVIGATION_NOT_READY, "semantic area not found");
            *output = area->id;
        } else {
            const auto id = value->value.addArea(bounds, metadata);
            if (!id)
                return fail(BTS_NAVIGATION_NOT_READY, "semantic identity exhausted");
            *output = *id;
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_remove(BtsSemanticLayer* value,
                                                                   uint64_t id) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&]() -> BtsNavigationStatus {
        return value->value.removeArea(id)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_NOT_READY, "semantic area not found");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_clear(BtsSemanticLayer* value) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&] {
        value->value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_revision(const BtsSemanticLayer* value,
                                                                     uint64_t* output) {
    if (!value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic revision output");
    *output = value->value.revision();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot(const BtsSemanticLayer* value,
                                                                     BtsSemanticSnapshot** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantic snapshot output");
    *output = nullptr;
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&] {
        auto captured = value->value.snapshot();
        auto areas = captured->areas();
        *output = new BtsSemanticSnapshot{std::move(captured), std::move(areas)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_semantic_snapshot_destroy(BtsSemanticSnapshot* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_info(
    const BtsSemanticSnapshot* value, uint64_t* revision, uint64_t* count) {
    if (!value || !revision || !count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic snapshot info");
    *revision = value->value->revision();
    *count = value->areas.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_area(
    const BtsSemanticSnapshot* value, uint64_t index, BtsSemanticArea* output) {
    if (!value || !validStructure(output, sizeof(*output)) || index >= value->areas.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic area index");
    *output = writeArea(value->areas[static_cast<std::size_t>(index)]);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_find(
    const BtsSemanticSnapshot* value, uint64_t id, BtsSemanticArea* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic lookup");
    return protect([&] { return writeMatch(value->value->area(id), output); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_resolve(
    const BtsSemanticSnapshot* value, const BtsVec3* point, BtsSemanticArea* output) {
    if (!value || !point || !convert(*point).finite() || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic point");
    return protect([&] { return writeMatch(value->value->resolve(convert(*point)), output); });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_snapshot_annotate(const BtsSemanticSnapshot* value,
                                          const BtsNavigationPath* path,
                                          BtsSemanticAnnotation* output,
                                          uint64_t capacity,
                                          uint64_t* count) {
    if (!value || !path || !count || !validBuffer(output, capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic annotation buffer");
    return protect([&]() -> BtsNavigationStatus {
        const auto annotations = value->value->annotate(path->value);
        *count = annotations.size();
        if (!output && !capacity)
            return BTS_NAVIGATION_SUCCESS;
        if (capacity < annotations.size())
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        return copyRange(std::span<const NavigationPathAnnotation>(annotations),
                         0,
                         annotations.size(),
                         output,
                         [](const auto& in) {
                             return BtsSemanticAnnotation{in.pathPointIndex, writeArea(in.area)};
                         });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_snapshot_policy(const BtsSemanticSnapshot* value,
                                        const BtsSemanticPolicySettings* settings,
                                        BtsNavigationQueryPolicy** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null semantic policy output");
    *output = nullptr;
    if (!value || !validStructure(settings, sizeof(*settings)) || settings->allow_blocked_areas > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid semantic policy");
    return protect([&] {
        *output = new BtsNavigationQueryPolicy{std::make_shared<NavigationSemanticPolicy>(
            value->value,
            NavigationSemanticPolicySettings{settings->allowed_semantics_mask,
                                             settings->allow_blocked_areas != 0})};
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
