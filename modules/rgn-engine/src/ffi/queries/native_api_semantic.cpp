#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_handle.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/semantic/navigation_semantic.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnSemanticLayer {
    NavigationSemanticLayer value;
};
struct RgnSemanticSnapshot {
    std::shared_ptr<const NavigationSemanticLayer> value;
    // Indexed transport view; the policy retains only the native generation.
    std::vector<NavAreaMatch> areas;
};
namespace {
RgnSemanticArea writeArea(const NavAreaMatch& area) {
    return {sizeof(RgnSemanticArea),
            RGN_NATIVE_STRUCT_VERSION_1,
            area.id,
            {convert(area.bounds.min), convert(area.bounds.max)},
            area.metadata.action.value(),
            area.metadata.userData,
            static_cast<uint32_t>(area.metadata.semantic),
            area.metadata.traversalCostMultiplier,
            area.metadata.priority,
            area.metadata.blocked ? 1U : 0U};
}
RgnNavigationStatus writeMatch(const std::optional<NavAreaMatch>& area, RgnSemanticArea* output) {
    if (!area)
        return fail(RGN_NAVIGATION_NOT_READY, "semantic area not found");
    *output = writeArea(*area);
    return RGN_NAVIGATION_SUCCESS;
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_create(RgnSemanticLayer** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantic output");
    *output = nullptr;
    return protect([&] {
        *output = new RgnSemanticLayer;
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_semantic_destroy(RgnSemanticLayer* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_put(RgnSemanticLayer* value,
                                                                const RgnSemanticArea* area,
                                                                uint64_t* output) {
    if (!value || !output || !validStructure(area, sizeof(*area)) || area->blocked > 1
        || area->semantic > RGN_SEMANTIC_RESTRICTED)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic area");
    const Aabb bounds{convert(area->bounds.min), convert(area->bounds.max)};
    const NavAreaMetadata metadata{static_cast<NavSemantic>(area->semantic),
                                   NavAction::fromValue(area->action),
                                   area->traversal_cost_multiplier,
                                   area->priority,
                                   area->blocked != 0,
                                   area->user_data};
    if (!bounds.valid() || !metadata.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic bounds or cost");
    return protect([&]() -> RgnNavigationStatus {
        if (area->id) {
            if (!value->value.updateArea(area->id, bounds, metadata))
                return fail(RGN_NAVIGATION_NOT_READY, "semantic area not found");
            *output = area->id;
        } else {
            const auto id = value->value.addArea(bounds, metadata);
            if (!id)
                return fail(RGN_NAVIGATION_NOT_READY, "semantic identity exhausted");
            *output = *id;
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_remove(RgnSemanticLayer* value,
                                                                   uint64_t id) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&]() -> RgnNavigationStatus {
        return value->value.removeArea(id)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_NOT_READY, "semantic area not found");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_clear(RgnSemanticLayer* value) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&] {
        value->value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_revision(const RgnSemanticLayer* value,
                                                                     uint64_t* output) {
    if (!value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic revision output");
    *output = value->value.revision();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot(const RgnSemanticLayer* value,
                                                                     RgnSemanticSnapshot** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantic snapshot output");
    *output = nullptr;
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantics");
    return protect([&] {
        auto captured = value->value.snapshot();
        auto areas = captured->areas();
        *output = new RgnSemanticSnapshot{std::move(captured), std::move(areas)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_destroy(RgnSemanticSnapshot* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_info(
    const RgnSemanticSnapshot* value, uint64_t* revision, uint64_t* count) {
    if (!value || !revision || !count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic snapshot info");
    *revision = value->value->revision();
    *count = value->areas.size();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_area(
    const RgnSemanticSnapshot* value, uint64_t index, RgnSemanticArea* output) {
    if (!value || !validStructure(output, sizeof(*output)) || index >= value->areas.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic area index");
    *output = writeArea(value->areas[static_cast<std::size_t>(index)]);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_find(
    const RgnSemanticSnapshot* value, uint64_t id, RgnSemanticArea* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic lookup");
    return protect([&] { return writeMatch(value->value->area(id), output); });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_resolve(
    const RgnSemanticSnapshot* value, const RgnVec3* point, RgnSemanticArea* output) {
    if (!value || !point || !convert(*point).finite() || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic point");
    return protect([&] { return writeMatch(value->value->resolve(convert(*point)), output); });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot_annotate(const RgnSemanticSnapshot* value,
                                          const RgnNavigationPath* path,
                                          RgnSemanticAnnotation* output,
                                          uint64_t capacity,
                                          uint64_t* count) {
    if (!value || !path || !count || !validBuffer(output, capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic annotation buffer");
    return protect([&]() -> RgnNavigationStatus {
        const auto annotations = value->value->annotate(path->value);
        *count = annotations.size();
        if (!output && !capacity)
            return RGN_NAVIGATION_SUCCESS;
        if (capacity < annotations.size())
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
        return copyRange(std::span<const NavigationPathAnnotation>(annotations),
                         0,
                         annotations.size(),
                         output,
                         [](const auto& in) {
                             return RgnSemanticAnnotation{in.pathPointIndex, writeArea(in.area)};
                         });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot_policy(const RgnSemanticSnapshot* value,
                                        const RgnSemanticPolicySettings* settings,
                                        RgnNavigationQueryPolicy** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null semantic policy output");
    *output = nullptr;
    if (!value || !validStructure(settings, sizeof(*settings)) || settings->allow_blocked_areas > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid semantic policy");
    return protect([&] {
        *output = new RgnNavigationQueryPolicy{std::make_shared<NavigationSemanticPolicy>(
            value->value,
            NavigationSemanticPolicySettings{settings->allowed_semantics_mask,
                                             settings->allow_blocked_areas != 0})};
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
